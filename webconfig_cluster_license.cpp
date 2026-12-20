#include "webconfig_cluster_license.h"

#include "access_control.h"
#include "cluster.h"
#include "license.h"
#include "license_policy.h"
#include "psram_alloc.h"
#include "logger.h"
#include "recorder.h"
#include "support_links.h"

extern int cfg_web_auth_enabled;
extern String cfg_hostname;

namespace {

WebServer *g_server = nullptr;
String (*g_header)() = nullptr;
String (*g_footer)() = nullptr;

// Collective files bigger than this are refused (about 100 codes).
const size_t kMaxCodesText = 24U * 1024U;

bool requireAdmin()
{
    if (cfg_web_auth_enabled && accessControlWebRole(*g_server) != SENSORFORGE_ACCESS_ADMIN) {
        g_server->send(403, "text/plain; charset=utf-8", "Administrator access required");
        return false;
    }
    return true;
}

bool requireCoordinator()
{
    if (clusterLocalIsCoordinator())
        return true;
    g_server->send(403, "text/plain; charset=utf-8",
                   supportText("Nur am aktiven Coordinator verfügbar.", "Only available on the active coordinator."));
    return false;
}

String jsonEscape(const String &value)
{
    String out;
    out.reserve(value.length() + 4);
    for (size_t i = 0; i < value.length(); ++i) {
        const char c = value[i];
        switch (c) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if ((uint8_t)c < 0x20U) {
                    char buf[7];
                    snprintf(buf, sizeof(buf), "\\u%04x", (unsigned)(uint8_t)c);
                    out += buf;
                } else {
                    out += c;
                }
        }
    }
    return out;
}

// About 23 KB for 100 devices: kept in PSRAM, freed after the request.
struct Snapshot {
    ClusterLicenseEntry *entries = nullptr;
    size_t count = 0;
    ~Snapshot() { heap_caps_free(entries); }
};

bool takeSnapshot(Snapshot &snap)
{
    const size_t capacity = clusterFirmwareSnapshotCapacity();
    snap.entries = static_cast<ClusterLicenseEntry *>(sfPsramCalloc(capacity, sizeof(ClusterLicenseEntry)));
    if (!snap.entries)
        return false;
    snap.count = clusterLicenseSnapshot(snap.entries, capacity);
    return true;
}

// Ask every reachable node for its hardware id and licence state.
size_t queryAll(const Snapshot &snap, size_t &failed)
{
    size_t sent = 0;
    failed = 0;
    for (size_t i = 0; i < snap.count; ++i) {
        const ClusterLicenseEntry &e = snap.entries[i];
        if (e.local || !e.online)
            continue;
        String error;
        if (clusterRequestNodeLicense(String(e.integrationId), String(), error))
            ++sent;
        else
            ++failed;
    }
    return sent;
}

void handleStatus()
{
    if (!requireAdmin() || !requireCoordinator())
        return;
    Snapshot snap;
    if (!takeSnapshot(snap)) {
        g_server->send(503, "application/json; charset=utf-8", "{\"ok\":false}");
        return;
    }
    String json;
    json.reserve(220 + snap.count * 260);
    json += "{\"ok\":true,\"devices\":[";
    for (size_t i = 0; i < snap.count; ++i) {
        const ClusterLicenseEntry &e = snap.entries[i];
        if (i)
            json += ',';
        json += "{\"id\":\"" + jsonEscape(e.integrationId) + "\",\"hostname\":\"" + jsonEscape(e.hostname) +
            "\",\"release\":\"" + jsonEscape(e.release) + "\",\"hwid\":\"" + jsonEscape(e.hardwareId) +
            "\",\"edition\":\"" + jsonEscape(e.edition) + "\",\"status\":\"" + jsonEscape(e.status) +
            "\",\"expiry\":\"" + jsonEscape(e.expiry) + "\",\"result\":" + String((unsigned)e.result) +
            ",\"local\":" + (e.local ? "true" : "false") + ",\"online\":" + (e.online ? "true" : "false") +
            ",\"asked\":" + (e.asked ? "true" : "false") + ",\"answered\":" + (e.answered ? "true" : "false") +
            ",\"waiting_ms\":" + String((unsigned long)e.waitingMs) + "}";
    }
    json += "]}";
    g_server->sendHeader("Cache-Control", "no-store");
    g_server->send(200, "application/json; charset=utf-8", json);
}

void handleHardwareIds()
{
    if (!requireAdmin() || !requireCoordinator())
        return;
    Snapshot snap;
    if (!takeSnapshot(snap)) {
        g_server->send(503, "text/plain; charset=utf-8", "out of memory");
        return;
    }
    String text = "# ExaPan Sensor - hardware ids (" + cfg_hostname + ")\n"
                  "# One hardware id per line; '#' starts a comment.\n";
    size_t known = 0;
    for (size_t i = 0; i < snap.count; ++i) {
        const ClusterLicenseEntry &e = snap.entries[i];
        if (!e.hardwareId[0])
            continue;
        text += "# " + String(e.hostname) + (e.local ? " (coordinator)" : "") + ", " + e.edition + "\n";
        text += String(e.hardwareId) + "\n";
        ++known;
    }
    if (!known)
        text += "# no hardware id known yet - open the page and wait for the answers\n";
    g_server->sendHeader("Content-Disposition", "attachment; filename=\"exapan-sensor_hardware-ids.txt\"");
    g_server->sendHeader("Cache-Control", "no-store");
    g_server->send(200, "text/plain; charset=utf-8", text);
}

// One line of a collective code file -> result object.
String applyLine(size_t lineNumber, const String &line, const Snapshot &snap, size_t &sent, size_t &problems)
{
    String hwid, error, device, state, text;
    if (!licenseCodeTargetHardwareId(line, hwid, error)) {
        state = "invalid";
        text = error;
    } else {
        const ClusterLicenseEntry *target = nullptr;
        for (size_t i = 0; i < snap.count && !target; ++i)
            if (strcmp(snap.entries[i].hardwareId, hwid.c_str()) == 0)
                target = &snap.entries[i];
        if (!target) {
            state = "no_device";
            text = supportText("Kein Gerät mit dieser Hardware-ID im Cluster (offline oder noch nicht abgefragt).",
                               "No device with this hardware id in the cluster (offline or not asked yet).");
        } else {
            device = target->hostname;
            if (target->local) {
                if (recorderIsOpen()) {
                    state = "refused";
                    text = supportText("Coordinator nimmt gerade auf – später erneut versuchen.",
                                       "Coordinator is recording - try again later.");
                } else {
                    LicenseStatus st = LICENSE_STATUS_INVALID_FORMAT;
                    if (licenseInstallCode(line, error, &st)) {
                        state = "installed";
                        text = String(licenseProductModeName());
                        logWrite("LICENSE | installed from collective file | hardware_id=" + hwid +
                                 " | edition=" + text);
                    } else {
                        state = "refused";
                        text = String(licenseStatusName(st)) + (error.length() ? " – " + error : String());
                    }
                }
            } else {
                if (clusterRequestNodeLicense(String(target->integrationId), line, error)) {
                    state = "sent";
                    ++sent;
                } else {
                    state = "refused";
                    text = error;
                }
            }
        }
    }
    if (state != "sent" && state != "installed")
        ++problems;
    return "{\"line\":" + String((unsigned long)lineNumber) + ",\"hwid\":\"" + jsonEscape(hwid) +
        "\",\"device\":\"" + jsonEscape(device) + "\",\"state\":\"" + state + "\",\"text\":\"" +
        jsonEscape(text) + "\"}";
}

void handleAction()
{
    if (!requireAdmin() || !requireCoordinator())
        return;
    const String action = g_server->arg("action");
    Snapshot snap;
    if (!takeSnapshot(snap)) {
        g_server->send(503, "application/json; charset=utf-8", "{\"ok\":false,\"message\":\"out of memory\"}");
        return;
    }
    String json;
    if (action == "query") {
        size_t failed = 0;
        const size_t sent = queryAll(snap, failed);
        json = "{\"ok\":true,\"sent\":" + String((unsigned long)sent) + ",\"failed\":" +
            String((unsigned long)failed) + "}";
    } else if (action == "apply") {
        const String codes = g_server->arg("codes");
        if (codes.length() > kMaxCodesText) {
            g_server->send(413, "application/json; charset=utf-8",
                           String("{\"ok\":false,\"message\":\"") +
                           supportText("Datei zu groß.", "File too large.") + "\"}");
            return;
        }
        json.reserve(200 + codes.length());
        json = "{\"ok\":true,\"lines\":[";
        size_t lineNumber = 0, codesSeen = 0, sent = 0, problems = 0;
        int start = 0;
        while (start <= (int)codes.length()) {
            int end = codes.indexOf('\n', start);
            if (end < 0)
                end = codes.length();
            String line = codes.substring(start, end);
            start = end + 1;
            ++lineNumber;
            line.trim();
            if (!line.length() || line.startsWith("#"))
                continue;
            // Inline comment after the code ("IL1:… # camera 3").
            const int hash = line.indexOf('#');
            if (hash > 0) {
                line = line.substring(0, hash);
                line.trim();
            }
            if (codesSeen++)
                json += ',';
            json += applyLine(lineNumber, line, snap, sent, problems);
            if (end >= (int)codes.length())
                break;
        }
        json += "],\"codes\":" + String((unsigned long)codesSeen) + ",\"sent\":" + String((unsigned long)sent) +
            ",\"problems\":" + String((unsigned long)problems) + "}";
    } else {
        json = "{\"ok\":false,\"message\":\"unknown action\"}";
    }
    g_server->sendHeader("Cache-Control", "no-store");
    g_server->send(200, "application/json; charset=utf-8", json);
}

void handlePage()
{
    if (!requireAdmin() || !requireCoordinator())
        return;
    const bool de = strcmp(uiLanguageCode(), "de") == 0;
    String html = g_header();
    html.reserve(html.length() + 9000);
    html += de
        ? "<div class='page-title'><div><h2>Lizenzen im Cluster</h2><p>Hardware-IDs und Lizenzstand aller "
          "Geräte – Lizenzcodes für alle Geräte in einem Schritt einspielen</p></div></div>"
        : "<div class='page-title'><div><h2>Licences in the cluster</h2><p>Hardware ids and licence state of "
          "every device – install the licence codes of all devices in one step</p></div></div>";

    html += de
        ? "<section class='settings-section'><h3>1 · Geräte</h3><p class='muted'>Die Liste fragt beim Öffnen "
          "jedes erreichbare Gerät nach Hardware-ID und Lizenz. Für eine Lizenz oder ein Angebot die "
          "Hardware-IDs herunterladen und mitschicken.</p>"
        : "<section class='settings-section'><h3>1 · Devices</h3><p class='muted'>When the page opens, every "
          "reachable device is asked for its hardware id and licence. For a licence or a quote, download the "
          "hardware ids and send them along.</p>";
    html += String("<p><button type='button' id='licQuery'>") + (de ? "Erneut abfragen" : "Ask again") +
        "</button> <a class='button' href='/cluster_licenses_hwids'>" +
        (de ? "Hardware-IDs herunterladen (.txt)" : "Download hardware ids (.txt)") +
        "</a> <a class='button' target='_blank' rel='noopener' href='" + supportRequestUrl("quote") + "'>" +
        (de ? "Angebot anfordern ↗" : "Request a quote ↗") +
        "</a> <span id='licMsg' class='muted' role='status'></span></p>"
        "<div style='overflow-x:auto'><table class='data-table'><thead><tr><th>" +
        (de ? "Gerät" : "Device") + "</th><th>Hardware-ID</th><th>" + (de ? "Lizenz" : "Licence") +
        "</th><th>" + (de ? "Gültig bis" : "Valid until") + "</th><th>" + (de ? "Letzte Aktion" : "Last action") +
        "</th></tr></thead><tbody id='licRows'></tbody></table></div></section>";

    html += de
        ? "<section class='settings-section'><h3>2 · Lizenzcodes einspielen</h3><p class='muted'>Eine Datei mit "
          "einem Lizenzcode pro Zeile (<code>IL1:…</code>, Zeilen mit <code>#</code> sind Kommentare) – oder "
          "einzelne Codes hier einfügen. Jeder Code geht an das Gerät mit der passenden Hardware-ID; das Gerät "
          "prüft die Signatur selbst. Ein Neustart ist nicht nötig.</p>"
        : "<section class='settings-section'><h3>2 · Install licence codes</h3><p class='muted'>A file with one "
          "licence code per line (<code>IL1:…</code>, lines starting with <code>#</code> are comments) – or paste "
          "single codes here. Each code goes to the device with the matching hardware id; the device checks the "
          "signature itself. No restart is needed.</p>";
    html += String("<p><input type='file' id='licFile' accept='.txt,text/plain' style='width:auto'></p>"
        "<textarea id='licCodes' rows='6' autocomplete='off' autocapitalize='off' spellcheck='false' "
        "style='width:100%;font-family:monospace;resize:vertical' placeholder='IL1:…'></textarea>"
        "<p><button type='button' class='primary' id='licApply'>") +
        (de ? "Codes an die Geräte verteilen" : "Send codes to the devices") +
        "</button></p><div id='licReport'></div></section>";

    html += String("<p class='muted'>") +
        (de ? "Ein Gerät antwortet nicht? Es braucht Firmware ab v88-beta194 – über „Firmware im Cluster“ "
              "aktualisieren. Nimmt ein Gerät gerade auf, später erneut verteilen."
            : "A device does not answer? It needs firmware v88-beta194 or newer – update it via “Firmware in "
              "the cluster”. If a device is recording, send the codes again later.") +
        " <a href='/cluster_firmware'>" + (de ? "Firmware im Cluster" : "Firmware in the cluster") + "</a> · "
        "<a href='/support?page=/cluster_licenses'>" + (de ? "Hilfe &amp; Support" : "Help &amp; support") +
        "</a></p>";

    html += String("<script>var LIC_DE=") + (de ? "true" : "false") + ";</script>";
    html += R"__LIC__(<style>
.lic-badge{display:inline-block;padding:3px 9px;border-radius:999px;font-weight:700;font-size:.85rem;white-space:nowrap}
.lic-ok{background:#dcfce7;color:#166534}.lic-warn{background:#fef3c7;color:#92400e}.lic-bad{background:#fee2e2;color:#991b1b}
.lic-idle{background:#e2e8f0;color:#334155}.lic-wait{background:#dbeafe;color:#1e40af}
.lic-hwid{font-family:monospace;white-space:nowrap}
#licReport ul{margin:8px 0;padding-left:20px}
</style><script>(function(){
var T=function(de,en){return LIC_DE?de:en;};
var rows=document.getElementById('licRows'),msg=document.getElementById('licMsg'),report=document.getElementById('licReport'),timer=null,until=0;
function esc(s){return String(s==null?'':s).replace(/[&<>"']/g,function(c){return {'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c];});}
function say(t,bad){msg.textContent=t;msg.style.color=bad?'#b91c1c':'';}
function licBadge(n){var e=n.edition||'';if(!e)return '';
 var cls=(e==='FULL'||e==='SERVICE')?'lic-ok':(e==='TRIAL'||e==='EVALUATION')?'lic-warn':'lic-bad';
 var label={FULL:T('Vollversion','Full'),SERVICE:'Service',TRIAL:T('Testphase','Trial'),EVALUATION:T('Testverlängerung','Trial extension'),DEMO:'Demo',UNLICENSED:T('keine Lizenz','no licence')}[e]||e;
 return '<span class="lic-badge '+cls+'">'+esc(label)+'</span>';}
function action(n){if(n.local)return '<span class="lic-badge lic-idle">Coordinator</span>';
 if(!n.online)return '<span class="lic-badge lic-idle">offline</span>';
 if(n.asked&&!n.answered)return n.waiting_ms>8000?'<span class="lic-badge lic-bad">'+T('keine Antwort','no answer')+'</span>':'<span class="lic-badge lic-wait">'+T('wartet …','waiting …')+'</span>';
 if(!n.answered)return '';
 if(n.result===1)return '<span class="lic-badge lic-ok">✓ '+T('Code eingespielt','code installed')+'</span>';
 if(n.result===2)return '<span class="lic-badge lic-bad">✗ '+T('abgelehnt','refused')+': '+esc(n.status)+'</span>';
 if(n.result===3)return '<span class="lic-badge lic-warn">'+T('nimmt auf – später erneut','recording – try later')+'</span>';
 return '<span class="lic-badge lic-idle">'+T('abgefragt','asked')+'</span>';}
function expiry(v){return v==='never'?T('unbegrenzt','unlimited'):esc(v);}
function render(d){var pending=false;
 rows.innerHTML=(d.devices||[]).map(function(n){if(n.asked&&!n.answered&&n.waiting_ms<=8000)pending=true;
  return '<tr><td><strong>'+esc(n.hostname)+'</strong><div class="muted">'+esc(n.release)+'</div></td><td class="lic-hwid">'+(n.hwid?esc(n.hwid):'<span class="muted">–</span>')+'</td><td>'+licBadge(n)+'</td><td>'+expiry(n.expiry||'')+'</td><td>'+action(n)+'</td></tr>';}).join('');
 var known=(d.devices||[]).filter(function(n){return n.hwid;}).length,total=(d.devices||[]).length;
 say(known+' '+T('von','of')+' '+total+' '+T('Geräten mit Hardware-ID','devices with hardware id')+(pending?' · '+T('warte auf Antworten …','waiting for answers …'):''));
 clearTimeout(timer);if(pending||Date.now()<until)timer=setTimeout(load,1200);}
function load(){fetch('/cluster_licenses_status',{cache:'no-store',credentials:'same-origin'}).then(function(r){return r.json();}).then(render).catch(function(e){say(T('Status nicht abrufbar: ','Status unavailable: ')+(e.message||e),true);});}
function post(body){return fetch('/cluster_licenses_action',{method:'POST',body:new URLSearchParams(body),credentials:'same-origin',cache:'no-store'}).then(function(r){
 if(r.status===403)return r.text().then(function(t){if(/CSRF/i.test(t)){setTimeout(function(){location.reload();},1500);return {ok:false,message:T('Der Coordinator wurde neu gestartet – die Seite wird neu geladen.','The coordinator restarted – reloading the page.')};}return {ok:false,message:'HTTP 403 '+t};});
 return r.json().catch(function(){return {ok:false,message:'HTTP '+r.status};});});}
function query(){until=Date.now()+4000;post({action:'query'}).then(function(j){if(!j.ok)say('✗ '+(j.message||''),true);load();});}
document.getElementById('licQuery').addEventListener('click',query);
document.getElementById('licFile').addEventListener('change',function(){var f=this.files&&this.files[0];if(!f)return;
 if(f.size>24576){report.innerHTML='<p style="color:#b91c1c">✗ '+T('Datei zu groß.','File too large.')+'</p>';return;}
 var r=new FileReader();r.onload=function(){document.getElementById('licCodes').value=String(r.result||'');};r.readAsText(f);});
var STATE={sent:['lic-wait',T('gesendet – Antwort siehe Tabelle','sent – see the table for the answer')],installed:['lic-ok','✓ '+T('eingespielt','installed')],
 no_device:['lic-bad',T('kein passendes Gerät','no matching device')],invalid:['lic-bad',T('ungültig','invalid')],refused:['lic-bad',T('nicht gesendet','not sent')]};
document.getElementById('licApply').addEventListener('click',function(){var codes=document.getElementById('licCodes').value;
 if(!codes.trim()){report.innerHTML='<p class="muted">'+T('Bitte zuerst eine Datei wählen oder Codes einfügen.','Please choose a file or paste codes first.')+'</p>';return;}
 report.innerHTML='<p class="muted">'+T('Wird verteilt …','Sending …')+'</p>';
 post({action:'apply',codes:codes}).then(function(j){if(!j.ok){report.innerHTML='<p style="color:#b91c1c">✗ '+esc(j.message||'')+'</p>';return;}
  var head=j.codes+' '+T('Codes','codes')+': '+j.sent+' '+T('an Geräte gesendet','sent to devices')+(j.problems?' · <strong style="color:#b91c1c">'+j.problems+' '+T('mit Problem','with a problem')+'</strong>':'');
  report.innerHTML='<p>'+head+'</p><ul>'+(j.lines||[]).map(function(l){var s=STATE[l.state]||['lic-idle',l.state];
   return '<li>'+T('Zeile','Line')+' '+l.line+': '+(l.device?'<strong>'+esc(l.device)+'</strong> ':'')+(l.hwid?'<span class="lic-hwid muted">'+esc(l.hwid)+'</span> ':'')+'<span class="lic-badge '+s[0]+'">'+esc(s[1])+'</span> '+(l.text?'<span class="muted">'+esc(l.text)+'</span>':'')+'</li>';}).join('')+'</ul>';
  until=Date.now()+6000;load();});});
load();query();})();</script>)__LIC__";
    html += g_footer();
    g_server->sendHeader("Cache-Control", "no-store");
    g_server->send(200, "text/html; charset=utf-8", html);
}

} // namespace

void webconfigClusterLicenseRegisterRoutes(WebServer &server, String (*htmlHeader)(), String (*htmlFooter)())
{
    g_server = &server;
    g_header = htmlHeader;
    g_footer = htmlFooter;
    server.on("/cluster_licenses", HTTP_GET, handlePage);
    server.on("/cluster_licenses_status", HTTP_GET, handleStatus);
    server.on("/cluster_licenses_hwids", HTTP_GET, handleHardwareIds);
    server.on("/cluster_licenses_action", HTTP_POST, handleAction);
}
