#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>

// Order is the on-flash v1 ABI. Tags are the legacy GamepadOptions field numbers.
// Never reorder/add fields without bumping Version and providing migration.
#define BRIDGE_SETTINGS_FIELDS(X) \
    X(dpadMode, 2, 2) \
    X(socdMode, 3, 4) \
    X(invertXAxis, 4, 1) \
    X(invertYAxis, 5, 1) \
    X(lockHotkeys, 7, 1) \
    X(fourWayMode, 8, 1) \
    X(switch2ProColorPreset, 34, 3) \
    X(switch2ProBodyColor, 35, 0xFFFFFF) \
    X(switch2ProButtonsColor, 36, 0xFFFFFF) \
    X(switch2ProHighlightColor, 37, 0xFFFFFF) \
    X(switch2ProGripColor, 38, 0xFFFFFF) \
    X(switch2ProIdentity, 39, 3) \
    X(switch2ProJoyCon2ColorPreset, 51, 5) \
    X(switch2ProJoyCon2LeftBodyColor, 52, 0xFFFFFF) \
    X(switch2ProJoyCon2LeftButtonsColor, 53, 0xFFFFFF) \
    X(switch2ProJoyCon2LeftAccentColor, 54, 0xFFFFFF) \
    X(switch2ProJoyCon2LeftStickColor, 55, 0xFFFFFF) \
    X(switch2ProJoyCon2RightBodyColor, 56, 0xFFFFFF) \
    X(switch2ProJoyCon2RightButtonsColor, 57, 0xFFFFFF) \
    X(switch2ProJoyCon2RightAccentColor, 58, 0xFFFFFF) \
    X(switch2ProJoyCon2RightStickColor, 59, 0xFFFFFF) \
    X(switch2ProLeftShoulderColor, 61, 0xFFFFFF) \
    X(switch2ProRightShoulderColor, 62, 0xFFFFFF) \
    X(switch2ProStickColor, 63, 0xFFFFFF) \
    X(switch2ProLeftRingColor, 64, 0xFFFFFF) \
    X(switch2ProRightRingColor, 65, 0xFFFFFF) \
    X(ermRumbleMotorFloor, 66, 255) \
    X(ermRumbleKickstartMs, 67, 500) \
    X(ermRumbleSustainMs, 68, 500) \
    X(ermRumbleBoostPercent, 69, 100) \
    X(ermRumbleMode, 70, 2) \
    X(ermRumbleRightMotorFloor, 71, 255) \
    X(ermRumbleRightKickstartMs, 72, 500) \
    X(ermRumbleRightSustainMs, 73, 500)

namespace BridgeSettings {
constexpr uint32_t SlotOffset = 0x1F6000;
constexpr uint32_t SectorSize = 4096;
constexpr uint32_t LegacyAddress = 0x101F8000;
constexpr size_t LegacySize = 32768;
constexpr size_t RecordSize = 512;
constexpr uint32_t Magic = 0x32534250; // PBS2
constexpr uint32_t Version = 1;
constexpr size_t HeaderSize = 24;
constexpr size_t FieldCount = 34;
constexpr size_t PayloadSize = 4 + 256 + FieldCount * 4;
static_assert(HeaderSize + PayloadSize <= RecordSize);

struct Values {
    bool hasCalibration = false;
    uint8_t calibration[256]{};
#define FIELD(name, tag, max) uint32_t name = 0;
    BRIDGE_SETTINGS_FIELDS(FIELD)
#undef FIELD
};

inline uint32_t get32(const uint8_t* p) {
    return uint32_t(p[0]) | uint32_t(p[1]) << 8 | uint32_t(p[2]) << 16 | uint32_t(p[3]) << 24;
}
inline void put32(uint8_t* p, uint32_t v) {
    for (unsigned i = 0; i < 4; ++i) p[i] = uint8_t(v >> (i * 8));
}
inline uint32_t crc32(const uint8_t* data, size_t size, size_t skip = size_t(-1)) {
    uint32_t crc = ~uint32_t(0);
    for (size_t i = 0; i < size; ++i) {
        if (i >= skip && i - skip < 4) continue;
        crc ^= data[i];
        for (unsigned bit = 0; bit < 8; ++bit)
            crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
    }
    return ~crc;
}
inline bool valid(const Values& v) {
#define CHECK(name, tag, max) if (v.name > max) return false;
    BRIDGE_SETTINGS_FIELDS(CHECK)
#undef CHECK
    return true;
}
inline bool newer(uint32_t a, uint32_t b) {
    const uint32_t delta = a - b;
    return delta != 0 && delta < 0x80000000u;
}
inline void encode(uint8_t* record, const Values& v, uint32_t generation) {
    memset(record, 0xFF, RecordSize);
    put32(record, Magic);
    put32(record + 4, Version);
    put32(record + 8, PayloadSize);
    put32(record + 12, generation);
    put32(record + 16, 0); // reserved, covered by CRC
    put32(record + HeaderSize, v.hasCalibration ? 1 : 0);
    memcpy(record + HeaderSize + 4, v.calibration, 256);
    size_t pos = HeaderSize + 260;
#define ENCODE(name, tag, max) put32(record + pos, v.name); pos += 4;
    BRIDGE_SETTINGS_FIELDS(ENCODE)
#undef ENCODE
    put32(record + 20, crc32(record, RecordSize, 20));
}
inline bool decode(const uint8_t* record, Values& result, uint32_t& generation) {
    if (get32(record) != Magic || get32(record + 4) != Version ||
        get32(record + 8) != PayloadSize || get32(record + 16) != 0 ||
        get32(record + 20) != crc32(record, RecordSize, 20) ||
        get32(record + HeaderSize) > 1) return false;
    Values v{};
    v.hasCalibration = get32(record + HeaderSize) != 0;
    memcpy(v.calibration, record + HeaderSize + 4, 256);
    size_t pos = HeaderSize + 260;
#define DECODE(name, tag, max) v.name = get32(record + pos); pos += 4;
    BRIDGE_SETTINGS_FIELDS(DECODE)
#undef DECODE
    if (!valid(v)) return false;
    result = v;
    generation = get32(record + 12);
    return true;
}

// Bounded, read-only protobuf wire reader for the old Config/GamepadOptions.
// No nanopb objects, heap allocation, recursive messages or schema migrations.
class WireReader {
public:
    const uint8_t* p;
    const uint8_t* end;
    bool varint(uint64_t& value) {
        value = 0;
        for (unsigned shift = 0; shift < 70; shift += 7) {
            if (p == end) return false;
            const uint8_t b = *p++;
            if (shift == 63 && (b & 0xFE)) return false;
            value |= uint64_t(b & 0x7F) << shift;
            if (!(b & 0x80)) return true;
        }
        return false;
    }
    bool field(uint32_t& tag, unsigned& wire, uint64_t& scalar, const uint8_t*& bytes, size_t& length) {
        uint64_t key;
        if (!varint(key) || key > UINT32_MAX || (key >> 3) == 0) return false;
        tag = uint32_t(key >> 3);
        wire = unsigned(key & 7);
        scalar = 0; bytes = nullptr; length = 0;
        if (wire == 0) return varint(scalar);
        if (wire == 1) length = 8;
        else if (wire == 5) length = 4;
        else if (wire == 2) {
            uint64_t n;
            if (!varint(n) || n > uint64_t(end - p)) return false;
            length = size_t(n);
        } else return false;
        if (length > size_t(end - p)) return false;
        bytes = p; p += length;
        return true;
    }
};
inline bool readLegacyOptions(const uint8_t* data, size_t size, Values& v) {
    WireReader reader{data, data + size};
    while (reader.p != reader.end) {
        uint32_t tag; unsigned wire; uint64_t scalar; const uint8_t* bytes; size_t length;
        if (!reader.field(tag, wire, scalar, bytes, length)) return false;
        switch (tag) {
#define MIGRATE(name, number, max) case number: if (wire != 0 || scalar > max) return false; v.name = uint32_t(scalar); break;
            BRIDGE_SETTINGS_FIELDS(MIGRATE)
#undef MIGRATE
            case 74:
                if (wire != 2 || length != 256) return false;
                memcpy(v.calibration, bytes, 256); v.hasCalibration = true;
                break;
            default: break;
        }
    }
    return valid(v);
}
inline bool migrateLegacy(const uint8_t* region, size_t size, Values& result) {
    if (size < 12) return false;
    const uint8_t* footer = region + size - 12;
    const uint32_t length = get32(footer);
    if (get32(footer + 8) != 0xD2F1E365 || length > size - 12) return false;
    const uint8_t* data = footer - length;
    if (get32(footer + 4) != crc32(data, length)) return false;
    Values candidate = result;
    bool found = false;
    WireReader reader{data, footer};
    while (reader.p != reader.end) {
        uint32_t tag; unsigned wire; uint64_t scalar; const uint8_t* bytes; size_t n;
        if (!reader.field(tag, wire, scalar, bytes, n)) return false;
        if (tag == 2) {
            if (wire != 2 || !readLegacyOptions(bytes, n, candidate)) return false;
            found = true;
        }
    }
    if (!found) return false;
    result = candidate;
    return true;
}
} // namespace BridgeSettings
