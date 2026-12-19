#pragma once
// SFJC1 capture command: optional, explicitly versioned trailing fields.
//
//   SFJC1|tag|coordinator|coord_boot|epoch|node|node_boot|seq|utc_us                (9 fields, unchanged)
//   SFJC1|tag|coordinator|coord_boot|epoch|node|node_boot|seq|utc_us|<opt>[|<opt>]  (10/11 fields)
//
// Options (each at most once, any order):
// - "tp1": the node additionally emits its GPIO test pulse inside the real
//   capture path.
// - "v<ms>d<k>" (beta191): video clip - after the synchronized shot frame the
//   node keeps every k-th sensor frame for <ms> milliseconds (100..10000 ms,
//   k 1..4), e.g. "v2000d1".
// Without a request the coordinator sends the unchanged 9-field packet byte for
// byte. Firmware without an extension rejects the packet (strict field list), so
// a node that cannot honour the request never runs a silently different shot;
// the job then simply receives no acceptance.
// Pure parsing helper without Arduino/ESP-IDF dependencies (host test:
// test_cluster_capture_pulse.cpp.test).
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

namespace ClusterCaptureOptions {

constexpr size_t kBaseFields = 9;
constexpr const char *kTestPulseToken = "tp1";
constexpr uint32_t kVideoMinMs = 100;
constexpr uint32_t kVideoMaxMs = 10000;
constexpr uint8_t kVideoMaxDivider = 4;

struct Options {
    bool testPulse = false;
    uint32_t videoMs = 0;     // 0 = photo only
    uint8_t videoDivider = 1; // keep every k-th sensor frame
};

// "v<ms>d<k>" with plain decimal digits, no sign, no leading zero.
inline bool parseVideoToken(const char *t, uint32_t &ms, uint8_t &divider) {
    if (!t || t[0] != 'v' || t[1] < '1' || t[1] > '9') return false;
    uint32_t value = 0;
    const char *p = t + 1;
    for (; *p >= '0' && *p <= '9'; ++p) {
        value = value * 10 + (uint32_t)(*p - '0');
        if (value > kVideoMaxMs) return false;
    }
    if (*p != 'd' || p[1] < '1' || p[1] > '0' + kVideoMaxDivider || p[2] != '\0') return false;
    if (value < kVideoMinMs) return false;
    ms = value;
    divider = (uint8_t)(p[1] - '0');
    return true;
}

// Writes the video token ("v2000d1"); empty for a photo.
inline void formatVideoToken(uint32_t ms, uint8_t divider, char *out, size_t length) {
    if (!out || !length) return;
    out[0] = '\0';
    if (ms >= kVideoMinMs && ms <= kVideoMaxMs && divider >= 1 && divider <= kVideoMaxDivider)
        snprintf(out, length, "v%lud%u", (unsigned long)ms, (unsigned)divider);
}

// Returns false for every field layout other than the documented ones.
inline bool parse(size_t fieldCount, const char *const *fields, Options &out) {
    out = Options{};
    if (fieldCount == kBaseFields) return true;
    if (fieldCount < kBaseFields + 1 || fieldCount > kBaseFields + 2 || !fields) return false;
    for (size_t i = kBaseFields; i < fieldCount; ++i) {
        const char *t = fields[i];
        if (!t) return false;
        if (strcmp(t, kTestPulseToken) == 0) {
            if (out.testPulse) return false;
            out.testPulse = true;
        } else if (t[0] == 'v') {
            if (out.videoMs || !parseVideoToken(t, out.videoMs, out.videoDivider)) return false;
        } else {
            return false;
        }
    }
    return true;
}

// Test-pulse-only view (older callers and the host test).
inline bool parse(size_t fieldCount, const char *const *fields, bool &testPulse) {
    Options o;
    const bool ok = parse(fieldCount, fields, o);
    testPulse = ok && o.testPulse;
    return ok;
}

}  // namespace ClusterCaptureOptions
