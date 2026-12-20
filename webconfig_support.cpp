#include "webconfig_support.h"

#include "branding.h"
#include "cluster.h"
#include "config.h"
#include "firmware_security.h"
#include "license.h"
#include "license_policy.h"
#include "license_usage.h"
#include "log_storage.h"
#include "logger.h"
#include "recorder.h"
#include "reset_diagnostics.h"
#include "storage_guard.h"
#include "support_links.h"
#include "zip_stream_writer.h"

#include <WiFi.h>
#include <esp_task_wdt.h>

extern bool sdReady;

namespace {

WebServer *g_server = nullptr;
String (*g_header)() = nullptr;
String (*g_footer)() = nullptr;

// End of the current log that goes into the package (the log itself rotates
// at 5 MiB). Keeps the package around 1 MB.
const uint64_t kLogTailBytes = 1024ULL * 1024ULL;

String htmlEscape(const String &value)
{
    String out;
    out.reserve(value.length() + 8);
    for (size_t i = 0; i < value.length(); ++i) {
        const char c = value[i];
        switch (c) {
            case '&': out += "&amp;"; break;
            case '<': out += "&lt;"; break;
            case '>': out += "&gt;"; break;
            case '"': out += "&quot;"; break;
            case '\'': out += "&#39;"; break;
            default: out += c;
        }
    }
    return out;
}

// Only a WebConfig path ("/cluster"), nothing else, goes into the help link.
String safePagePath(const String &value)
{
    if (!value.startsWith("/") || value.length() > 64)
        return "/";
    for (size_t i = 0; i < value.length(); ++i) {
        const char c = value[i];
        if (!(isalnum((unsigned char)c) || c == '/' || c == '_' || c == '-'))
            return "/";
    }
    return value;
}

bool secretConfigKey(String key)
{
    key.toLowerCase();
    static const char *const kParts[] = {"pass", "secret", "private", "psk", "token", "_key", "credential"};
    for (const char *part : kParts)
        if (key.indexOf(part) >= 0)
            return true;
    return false;
}

// Settings without secrets: values of secret keys and every encrypted value
// (SFSEC1) are replaced, so the package can be sent to support as is.
String redactedConfig()
{
    String text, error;
    if (!configReadInternalText(text, error))
        return "# settings not readable: " + error + "\n";
    String out = "# ExaPan Sensor settings - secrets removed\n";
    out.reserve(text.length() + 64);
    int start = 0;
    while (start < (int)text.length()) {
        int end = text.indexOf('\n', start);
        if (end < 0)
            end = text.length();
        String line = text.substring(start, end);
        start = end + 1;
        line.trim();
        const int eq = line.indexOf('=');
        if (eq > 0) {
            const String key = line.substring(0, eq);
            const String value = line.substring(eq + 1);
            if (value.length() && (secretConfigKey(key) || value.startsWith("SFSEC1:")))
                line = key + "=<removed>";
        }
        out += line;
        out += '\n';
    }
    return out;
}

String yesNo(bool value)
{
    return value ? "yes" : "no";
}

String deviceStatusText()
{
    String s;
    s.reserve(2048);
    s += "ExaPan Sensor - diagnostic package\n";
    s += "product: " SENSORFORGE_APP_NAME_LITERAL "\n";
    s += "release: " SENSORFORGE_RELEASE_TAG "\n";
    s += "build: " + firmwareBuildTimestamp() + "\n";
    s += "installed: " + firmwareInstallTimestamp() + " (" + firmwareInstallSource() + ")\n";
    s += "board: " + String(firmwareSecurityLocalBoardId()) + "\n";
    s += "hostname: " + cfg_hostname + "\n";
    s += "hardware_id: " + licenseHardwareId() + "\n";
    s += "licence_mode: " + String(licenseProductModeName()) + "\n";
    s += "licence_status: " + String(licenseStatusName()) + "\n";
    s += "licence_format: " + licenseCodeFormatName() + "\n";
    s += "licence_valid_until: " + licenseExpiryDateText() + "\n";
    s += "usage: " + licenseUsageDiagnosticSummary() + "\n";
    s += "uptime_s: " + String((unsigned long)(millis() / 1000UL)) + "\n";
    s += "last_reset: " + String(resetDiagnosticsReasonName()) + "\n";
    s += "abnormal_resets: " + String((unsigned long)resetDiagnosticsAbnormalCount()) +
        ", brownouts: " + String((unsigned long)resetDiagnosticsBrownoutCount()) + "\n";
    s += "heap_free: " + String((unsigned long)ESP.getFreeHeap()) +
        ", heap_min: " + String((unsigned long)ESP.getMinFreeHeap()) +
        ", heap_largest: " + String((unsigned long)ESP.getMaxAllocHeap()) + "\n";
    s += "psram_free: " + String((unsigned long)ESP.getFreePsram()) +
        " of " + String((unsigned long)ESP.getPsramSize()) + "\n";
    s += "sd_ready: " + yesNo(sdReady) + ", sd_config: " + String(configSdStatusName()) + "\n";
    s += "recording: " + yesNo(recorderIsOpen()) + ", storage_locked: " + yesNo(g_storageLocked) + "\n";
    s += "cluster_active: " + yesNo(clusterRuntimeActive()) +
        ", coordinator: " + yesNo(clusterLocalIsCoordinator()) +
        ", peers: " + String((unsigned long)clusterAuthenticatedPeerCount()) + "\n";
    const bool wifi = WiFi.status() == WL_CONNECTED;
    s += "wifi_connected: " + yesNo(wifi);
    if (wifi)
        s += ", rssi_dbm: " + String(WiFi.RSSI()) + ", channel: " + String(WiFi.channel());
    s += "\n";
    s += "language: " + cfg_web_language + "\n";
    return s;
}

String packageName()
{
    String hw = licenseHardwareId();
    hw.replace("-", "");
    time_t now = time(nullptr);
    struct tm t = {};
    char stamp[24] = "unknown-time";
    if (now > 1609459200 && gmtime_r(&now, &t))
        strftime(stamp, sizeof(stamp), "%Y%m%d-%H%M%SZ", &t);
    return "exapan-sensor_diag_" + hw + "_" + stamp + ".zip";
}

// End of the current log. The reader resynchronises to the next complete
// record, so starting in the middle of the file is safe (log_storage.h).
bool writeLogTail(ZipStreamWriter &zip, String &note)
{
    if (recorderIsOpen()) {
        note = "log skipped: recording active";
        return true;
    }
    if (g_storageLocked || !sdReady) {
        note = "log skipped: storage not available";
        return true;
    }
    logFlush();
    const String path = cfg_log_file.length() ? cfg_log_file : String("/log.txt");
    uint64_t size = 0;
    bool encrypted = false;
    String generation, error;
    if (!logStorageGetInfo(path, size, encrypted, generation, error)) {
        note = "log not readable: " + error;
        return true;
    }
    uint64_t cursor = size > kLogTailBytes ? size - kLogTailBytes : 0;
    if (!zip.beginEntry("log.txt"))
        return false;
    if (cursor)
        zip.write("[... start of the log omitted, last " + String((unsigned long)(kLogTailBytes / 1024)) +
                  " KB follow ...]\n");
    uint64_t written = 0;
    bool more = true;
    while (more && g_server->client().connected() && written < kLogTailBytes + 65536ULL) {
        String body;
        uint64_t next = cursor, physical = 0;
        bool reset = false, recovered = false;
        if (!logStorageReadChunk(path, cursor, 16U * 1024U, body, next, physical, more, reset, encrypted,
                                 generation, recovered, error)) {
            zip.write("\n[log read stopped: " + error + "]\n");
            break;
        }
        if (body.length() && !zip.write(body))
            return false;
        written += body.length();
        if (next <= cursor && more)
            break;
        cursor = next;
        esp_task_wdt_reset();
    }
    note = "log: " + path + ", " + String((unsigned long)(written / 1024)) + " KB";
    return zip.endEntry();
}

void handleDiagnostics()
{
    const String name = packageName();
    g_server->sendHeader("Content-Disposition", "attachment; filename=\"" + name + "\"");
    g_server->sendHeader("Cache-Control", "no-store");
    g_server->setContentLength(CONTENT_LENGTH_UNKNOWN);
    g_server->send(200, "application/zip", "");

    ZipStreamWriter zip([](const uint8_t *data, size_t length) {
        if (!g_server->client().connected())
            return false;
        g_server->sendContent(reinterpret_cast<const char *>(data), length);
        return true;
    });
    String status = deviceStatusText();
    String logNote;
    zip.addFile("settings.txt", redactedConfig());
    writeLogTail(zip, logNote);
    status += logNote + "\n";
    zip.addFile("device_status.txt", status);
    zip.finish();
    g_server->sendContent("");
    logWrite("SUPPORT | diagnostic package downloaded | " + name);
}

void handlePage()
{
    const bool de = strcmp(uiLanguageCode(), "de") == 0;
    const String page = safePagePath(g_server->arg("page"));
    const String hw = licenseHardwareId();
    const String mode = licenseProductModeName();
    const bool licensed = mode == "FULL" || mode == "SERVICE";

    String html = g_header();
    html.reserve(html.length() + 5000);
    html += String("<div class='page-title'><div><h2>") + (de ? "Hilfe &amp; Support" : "Help &amp; support") +
        "</h2><p>" +
        (de ? "Anleitungen, Hilfe-Videos und Unterstützung bei Problemen"
            : "Guides, help videos and support with problems") +
        "</p></div></div>";

    html += String("<section class='settings-section'><h3>") + (de ? "Dieses Gerät" : "This device") +
        "</h3><p>" SENSORFORGE_APP_NAME_LITERAL " · " SENSORFORGE_RELEASE_TAG " · Board " +
        htmlEscape(firmwareSecurityLocalBoardId()) + " · " + htmlEscape(cfg_hostname) + "</p><p>Hardware-ID: "
        "<code>" + htmlEscape(hw) + "</code></p></section>";

    html += String("<section class='settings-section'><h3>") +
        (de ? "Hilfe und Problem melden" : "Help and report a problem") + "</h3><p class='muted'>" +
        (de ? "Die Hilfe-Seite zeigt passende Videos zu dieser Seite. Bei einem Problem dort „Problem melden“ "
              "wählen und das Diagnosepaket anhängen – damit sehen wir den Zustand des Geräts ohne Rückfragen."
            : "The help page shows videos for the page you came from. For a problem choose “Report a problem” "
              "there and attach the diagnostic package – it shows us the state of the device without "
              "further questions.") +
        "</p><ol class='support-steps'><li><a class='button' href='/support_diag'>" +
        (de ? "Diagnosepaket herunterladen (.zip)" : "Download diagnostic package (.zip)") + "</a><div class='muted'>" +
        (de ? "Gerätestatus, Einstellungen ohne Passwörter und Schlüssel, Ende des Logs. Meist unter 1 MB."
            : "Device status, settings without passwords and keys, end of the log. Usually below 1 MB.") +
        "</div></li><li><a class='button primary' target='_blank' rel='noopener' href='" +
        htmlEscape(supportHelpUrl(page)) + "'>" + (de ? "Hilfe-Seite öffnen ↗" : "Open the help page ↗") +
        "</a><div class='muted'>" +
        (de ? "Öffnet care.exapan.net in einem neuen Fenster. Ihr Browser braucht dafür Internet; das Gerät "
              "selbst sendet nichts."
            : "Opens care.exapan.net in a new window. Your browser needs internet access for it; the device "
              "itself sends nothing.") +
        "</div></li></ol></section>";

    html += String("<section class='settings-section'><h3>") + (de ? "Lizenz" : "Licence") + "</h3><p>" +
        (de ? "Aktueller Stand: " : "Current state: ") + "<strong>" + htmlEscape(mode) + "</strong>" +
        (licenseExpiryDateText().length() && licenseExpiryDateText() != "never"
             ? String(de ? " · gültig bis " : " · valid until ") + htmlEscape(licenseExpiryDateText())
             : String()) +
        "</p><p>";
    if (!licensed)
        html += String("<a class='button' target='_blank' rel='noopener' href='") +
            htmlEscape(supportTrialUrl(hw)) + "'>" +
            (de ? "Kostenlose Testverlängerung anfordern ↗" : "Request a free trial extension ↗") + "</a> ";
    html += String("<a class='button' target='_blank' rel='noopener' href='") +
        htmlEscape(supportRequestUrl("quote")) + "'>" + (de ? "Angebot anfordern ↗" : "Request a quote ↗") +
        "</a> <a class='button' href='/license'>" + (de ? "Lizenzcode eingeben" : "Enter licence code") + "</a>";
    if (clusterLocalIsCoordinator())
        html += String(" <a class='button' href='/cluster_licenses'>") +
            (de ? "Lizenzen im Cluster" : "Licences in the cluster") + "</a>";
    html += "</p></section>";

    html += "<style>.support-steps{padding-left:22px}.support-steps li{margin:0 0 14px}"
            ".support-steps .muted{margin-top:2px}</style>";
    html += g_footer();
    g_server->sendHeader("Cache-Control", "no-store");
    g_server->send(200, "text/html; charset=utf-8", html);
}

} // namespace

void webconfigSupportRegisterRoutes(WebServer &server, String (*htmlHeader)(), String (*htmlFooter)())
{
    g_server = &server;
    g_header = htmlHeader;
    g_footer = htmlFooter;
    server.on("/support", HTTP_GET, handlePage);
    server.on("/support_diag", HTTP_GET, handleDiagnostics);
}
