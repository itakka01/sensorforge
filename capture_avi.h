#pragma once
// MJPEG AVI 1.0 for the cluster video clip (beta191): RIFF/hdrl/movi/idx1.
// Every slot of the frame grid is one '00dc' chunk; a slot without a frame
// (dropped by the camera driver) is an empty chunk, which players show as the
// previous image, so playback keeps the real timing.
// Pure helper without Arduino/ESP-IDF dependencies (host test:
// test_capture_avi.cpp.test, checked with ffprobe).
#include <stddef.h>
#include <stdint.h>
#include <string.h>

namespace CaptureAvi {

struct Frame {
    const uint8_t *bytes;
    uint32_t length;
    uint16_t slot;  // position on the frame grid, strictly increasing
};

constexpr uint32_t kHeaderBytes = 12 + 8 + 192 + 12;  // RIFF, LIST hdrl, LIST movi head

inline uint16_t slotCount(const Frame *frames, uint16_t count) {
    return count ? (uint16_t)(frames[count - 1].slot + 1) : 0;
}

inline uint32_t moviBytes(const Frame *frames, uint16_t count) {
    uint32_t bytes = 4;  // 'movi'
    for (uint16_t i = 0; i < count; ++i) bytes += 8 + ((frames[i].length + 1) & ~1UL);
    return bytes + 8UL * (slotCount(frames, count) - count);
}

// Size of the complete file.
inline uint32_t totalBytes(const Frame *frames, uint16_t count) {
    return kHeaderBytes + (moviBytes(frames, count) - 4) + 8 + 16UL * slotCount(frames, count);
}

inline void put16(uint8_t *p, uint16_t v) { p[0] = v & 0xFF; p[1] = v >> 8; }
inline void put32(uint8_t *p, uint32_t v) { put16(p, v & 0xFFFF); put16(p + 2, v >> 16); }
inline void putTag(uint8_t *p, const char *t) { memcpy(p, t, 4); }

// Writes the file through out(const uint8_t *data, size_t length) -> bool.
// Stops at the first failed write and returns false.
template <class Out>
bool write(const Frame *frames, uint16_t count, uint32_t usPerFrame, uint16_t width, uint16_t height, Out &&out) {
    if (!count) return false;
    const uint16_t slots = slotCount(frames, count);
    const uint32_t movi = moviBytes(frames, count);
    uint32_t maxFrame = 0;
    for (uint16_t i = 0; i < count; ++i)
        if (frames[i].length > maxFrame) maxFrame = frames[i].length;
    uint8_t h[kHeaderBytes] = {};
    putTag(h, "RIFF"); put32(h + 4, totalBytes(frames, count) - 8); putTag(h + 8, "AVI ");
    putTag(h + 12, "LIST"); put32(h + 16, 192); putTag(h + 20, "hdrl");
    uint8_t *a = h + 24;
    putTag(a, "avih"); put32(a + 4, 56);
    put32(a + 8, usPerFrame);
    put32(a + 12, usPerFrame ? (uint32_t)((uint64_t)maxFrame * 1000000ULL / usPerFrame) : 0);
    put32(a + 20, 0x10);  // AVIF_HASINDEX
    put32(a + 24, slots); put32(a + 32, 1); put32(a + 36, maxFrame);
    put32(a + 40, width); put32(a + 44, height);
    uint8_t *l = a + 64;
    putTag(l, "LIST"); put32(l + 4, 116); putTag(l + 8, "strl");
    uint8_t *sh = l + 12;
    putTag(sh, "strh"); put32(sh + 4, 56); putTag(sh + 8, "vids"); putTag(sh + 12, "MJPG");
    put32(sh + 28, usPerFrame); put32(sh + 32, 1000000);  // scale / rate = frame time
    put32(sh + 40, slots); put32(sh + 44, maxFrame); put32(sh + 48, 0xFFFFFFFFUL);
    put16(sh + 60, width); put16(sh + 62, height);
    uint8_t *sf = sh + 64;
    putTag(sf, "strf"); put32(sf + 4, 40); put32(sf + 8, 40);
    put32(sf + 12, width); put32(sf + 16, height); put16(sf + 20, 1); put16(sf + 22, 24);
    putTag(sf + 24, "MJPG"); put32(sf + 28, (uint32_t)width * height * 3);
    uint8_t *m = sf + 48;
    putTag(m, "LIST"); put32(m + 4, movi); putTag(m + 8, "movi");
    if (!out(h, sizeof(h))) return false;

    static const uint8_t pad = 0;
    uint8_t chunk[16];
    uint16_t next = 0;
    for (uint16_t slot = 0; slot < slots; ++slot) {
        const bool have = next < count && frames[next].slot == slot;
        const uint32_t len = have ? frames[next].length : 0;
        putTag(chunk, "00dc"); put32(chunk + 4, len);
        if (!out(chunk, 8)) return false;
        if (have) {
            if (!out(frames[next].bytes, len) || ((len & 1) && !out(&pad, 1))) return false;
            ++next;
        }
    }
    putTag(chunk, "idx1"); put32(chunk + 4, 16UL * slots);
    if (!out(chunk, 8)) return false;
    uint32_t offset = 4;  // relative to 'movi'
    next = 0;
    for (uint16_t slot = 0; slot < slots; ++slot) {
        const bool have = next < count && frames[next].slot == slot;
        const uint32_t len = have ? frames[next].length : 0;
        putTag(chunk, "00dc"); put32(chunk + 4, have ? 0x10 : 0);  // AVIIF_KEYFRAME
        put32(chunk + 8, offset); put32(chunk + 12, len);
        if (!out(chunk, 16)) return false;
        offset += 8 + ((len + 1) & ~1UL);
        if (have) ++next;
    }
    return true;
}

}  // namespace CaptureAvi
