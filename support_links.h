#pragma once

// Links to itakka LicenseCare (care.exapan.net) for help, problem reports,
// trial extension and quotes. The device never connects there itself: these
// are links the user's browser opens on a click (licensecare SCHNITTSTELLE.md
// §6). The hardware id travels only in such a link the user clicked.

#include <Arduino.h>

#include "language.h"
#include "license.h"
#include "sensorforge_version.h"

#define SENSORFORGE_CARE_BASE_URL "https://care.exapan.net"
// Public product id of ExaPan Sensor at LicenseCare (internal: sensorforge / 1).
#define SENSORFORGE_CARE_PRODUCT "exapan-sensor"

inline String supportUrlEncode(const String &value)
{
    static const char hex[] = "0123456789ABCDEF";
    String out;
    out.reserve(value.length() + 8);
    for (size_t i = 0; i < value.length(); ++i) {
        const uint8_t c = (uint8_t)value[i];
        if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') ||
            c == '-' || c == '_' || c == '.' || c == '~' || c == '/') {
            out += (char)c;
        } else {
            out += '%';
            out += hex[c >> 4];
            out += hex[c & 0x0F];
        }
    }
    return out;
}

inline String supportLanguage()
{
    return strcmp(uiLanguageCode(), "de") == 0 ? String("de") : String("en");
}

// Help page with the product's help videos and the "report a problem" form.
// page = WebConfig path the user came from (e.g. "/cluster").
inline String supportHelpUrl(const String &page)
{
    return String(SENSORFORGE_CARE_BASE_URL "/help?product=" SENSORFORGE_CARE_PRODUCT "&version=") +
        supportUrlEncode(SENSORFORGE_RELEASE_TAG) + "&hw=" + supportUrlEncode(licenseHardwareId()) +
        "&page=" + supportUrlEncode(page.length() ? page : String("/")) + "&lang=" + supportLanguage();
}

// One free 14-day trial extension per device (EVAL code by e-mail).
inline String supportTrialUrl(const String &hardwareId)
{
    return String(SENSORFORGE_CARE_BASE_URL "/device-trial?product=" SENSORFORGE_CARE_PRODUCT "&hw=") +
        supportUrlEncode(hardwareId) + "&lang=" + supportLanguage();
}

// Request form; kind = quote | demo | licence | news.
inline String supportRequestUrl(const char *kind)
{
    return String(SENSORFORGE_CARE_BASE_URL "/request?kind=") + kind +
        "&product=" SENSORFORGE_CARE_PRODUCT "&lang=" + supportLanguage();
}

// Bilingual UI text: German or English according to the WebConfig language.
inline const char *supportText(const char *de, const char *en)
{
    return strcmp(uiLanguageCode(), "de") == 0 ? de : en;
}
