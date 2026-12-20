#pragma once

// Minimal streaming ZIP writer (method "stored", no compression). Each entry
// is written as local header + data + data descriptor, so the size and CRC
// need not be known in advance and nothing has to be buffered: suitable for
// sending a ZIP straight into an HTTP response. Entry names are UTF-8.
// Limits: fewer than 65535 entries and 4 GiB in total (no ZIP64).

#include <Arduino.h>
#include <functional>
#include <time.h>
#include <vector>

class ZipStreamWriter {
public:
    using Sink = std::function<bool(const uint8_t *data, size_t length)>;

    explicit ZipStreamWriter(Sink sink) : sink_(std::move(sink))
    {
        time_t now = time(nullptr);
        struct tm t = {};
        if (now > 1609459200 && localtime_r(&now, &t)) {
            dosTime_ = (uint16_t)((t.tm_hour << 11) | (t.tm_min << 5) | (t.tm_sec / 2));
            dosDate_ = (uint16_t)(((t.tm_year - 80) << 9) | ((t.tm_mon + 1) << 5) | t.tm_mday);
        }
    }

    bool beginEntry(const String &name)
    {
        if (open_ || !ok_)
            return false;
        Entry e;
        e.name = name;
        e.offset = offset_;
        uint8_t h[30];
        put32(h, 0x04034b50UL);
        put16(h + 4, 20);
        put16(h + 6, kFlags);
        put16(h + 8, 0);
        put16(h + 10, dosTime_);
        put16(h + 12, dosDate_);
        put32(h + 14, 0);
        put32(h + 18, 0);
        put32(h + 22, 0);
        put16(h + 26, (uint16_t)name.length());
        put16(h + 28, 0);
        entries_.push_back(e);
        open_ = true;
        return emit(h, sizeof(h)) && emit(reinterpret_cast<const uint8_t *>(name.c_str()), name.length());
    }

    bool write(const uint8_t *data, size_t length)
    {
        if (!open_ || !ok_)
            return false;
        Entry &e = entries_.back();
        e.crc = crcUpdate(e.crc, data, length);
        e.size += (uint32_t)length;
        return emit(data, length);
    }

    bool write(const String &text)
    {
        return write(reinterpret_cast<const uint8_t *>(text.c_str()), text.length());
    }

    bool endEntry()
    {
        if (!open_)
            return false;
        open_ = false;
        const Entry &e = entries_.back();
        uint8_t d[16];
        put32(d, 0x08074b50UL);
        put32(d + 4, e.crc);
        put32(d + 8, e.size);
        put32(d + 12, e.size);
        return emit(d, sizeof(d));
    }

    bool addFile(const String &name, const String &text)
    {
        return beginEntry(name) && write(text) && endEntry();
    }

    bool finish()
    {
        if (open_ && !endEntry())
            return false;
        const uint32_t centralStart = offset_;
        for (const Entry &e : entries_) {
            uint8_t c[46];
            put32(c, 0x02014b50UL);
            put16(c + 4, 20);
            put16(c + 6, 20);
            put16(c + 8, kFlags);
            put16(c + 10, 0);
            put16(c + 12, dosTime_);
            put16(c + 14, dosDate_);
            put32(c + 16, e.crc);
            put32(c + 20, e.size);
            put32(c + 24, e.size);
            put16(c + 28, (uint16_t)e.name.length());
            put16(c + 30, 0);
            put16(c + 32, 0);
            put16(c + 34, 0);
            put16(c + 36, 0);
            put32(c + 38, 0);
            put32(c + 42, e.offset);
            if (!emit(c, sizeof(c)) ||
                !emit(reinterpret_cast<const uint8_t *>(e.name.c_str()), e.name.length()))
                return false;
        }
        uint8_t end[22];
        put32(end, 0x06054b50UL);
        put16(end + 4, 0);
        put16(end + 6, 0);
        put16(end + 8, (uint16_t)entries_.size());
        put16(end + 10, (uint16_t)entries_.size());
        put32(end + 12, offset_ - centralStart);
        put32(end + 16, centralStart);
        put16(end + 20, 0);
        return emit(end, sizeof(end));
    }

    bool ok() const { return ok_; }

private:
    // Bit 3: sizes/CRC in the data descriptor; bit 11: UTF-8 names.
    static constexpr uint16_t kFlags = 0x0808;

    struct Entry {
        String name;
        uint32_t offset = 0;
        uint32_t crc = 0;
        uint32_t size = 0;
    };

    static void put16(uint8_t *p, uint16_t v) { p[0] = v & 0xFF; p[1] = v >> 8; }
    static void put32(uint8_t *p, uint32_t v) { put16(p, v & 0xFFFF); put16(p + 2, v >> 16); }

    static uint32_t crcUpdate(uint32_t crc, const uint8_t *data, size_t length)
    {
        crc ^= 0xFFFFFFFFUL;
        for (size_t i = 0; i < length; ++i) {
            crc ^= data[i];
            for (int b = 0; b < 8; ++b)
                crc = (crc & 1) ? (0xEDB88320UL ^ (crc >> 1)) : (crc >> 1);
        }
        return crc ^ 0xFFFFFFFFUL;
    }

    bool emit(const uint8_t *data, size_t length)
    {
        if (!ok_)
            return false;
        if (length && !sink_(data, length))
            ok_ = false;
        offset_ += (uint32_t)length;
        return ok_;
    }

    Sink sink_;
    std::vector<Entry> entries_;
    uint32_t offset_ = 0;
    uint16_t dosTime_ = 0;
    uint16_t dosDate_ = (1 << 5) | 1;  // 1980-01-01 while the clock is unset
    bool open_ = false;
    bool ok_ = true;
};
