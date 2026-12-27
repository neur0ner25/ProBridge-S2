#include "settings_format.h"
#include <array>
#include <cassert>
#include <cstdio>
#include <vector>

using namespace BridgeSettings;
using Record = std::array<uint8_t, RecordSize>;

static int choose(const Record& a, const Record& b) {
    Values v;
    uint32_t ga = 0, gb = 0;
    const bool va = decode(a.data(), v, ga), vb = decode(b.data(), v, gb);
    return vb && (!va || newer(gb, ga)) ? 1 : va ? 0 : -1;
}
static void varint(std::vector<uint8_t>& out, uint64_t v) {
    do {
        const uint8_t b = v & 127; v >>= 7;
        out.push_back(b | (v ? 128 : 0));
    } while (v);
}
static void scalar(std::vector<uint8_t>& out, unsigned tag, uint64_t v) {
    varint(out, uint64_t(tag) << 3); varint(out, v);
}
static void bytes(std::vector<uint8_t>& out, unsigned tag, const std::vector<uint8_t>& data) {
    varint(out, (uint64_t(tag) << 3) | 2); varint(out, data.size());
    out.insert(out.end(), data.begin(), data.end());
}
static std::vector<uint8_t> legacy(const std::vector<uint8_t>& options) {
    std::vector<uint8_t> message;
    scalar(message, 127, 123456); // unknown fields must be skipped
    bytes(message, 2, options);
    std::vector<uint8_t> region(LegacySize, 0xFF);
    auto* footer = region.data() + region.size() - 12;
    memcpy(footer - message.size(), message.data(), message.size());
    put32(footer, message.size()); put32(footer + 4, crc32(message.data(), message.size()));
    put32(footer + 8, 0xD2F1E365);
    return region;
}
int main() {
    const uint8_t check[] = "123456789";
    assert(crc32(check, 9) == 0xCBF43926);
    Values input{};
    input.hasCalibration = true;
    for (unsigned i = 0; i < 256; ++i) input.calibration[i] = uint8_t(i ^ 0xA5);
#define MAX_FIELD(name, tag, max) input.name = max;
    BRIDGE_SETTINGS_FIELDS(MAX_FIELD)
#undef MAX_FIELD
    Record a, b;
    encode(a.data(), input, UINT32_MAX);
    Values out; uint32_t generation;
    assert(decode(a.data(), out, generation) && generation == UINT32_MAX);
    assert(out.hasCalibration && memcmp(input.calibration, out.calibration, 256) == 0);
#define SAME_FIELD(name, tag, max) assert(out.name == input.name);
    BRIDGE_SETTINGS_FIELDS(SAME_FIELD)
#undef SAME_FIELD
    encode(b.data(), input, 0);
    assert(choose(a, b) == 1); // generation rollover
    assert(!newer(0, 0) && newer(0, UINT32_MAX) && !newer(UINT32_MAX, 0));
    // All individual bit corruptions, including header/CRC/padding, are rejected.
    for (size_t bit = 0; bit < RecordSize * 8; ++bit) {
        Record damaged = b;
        damaged[bit / 8] ^= 1u << (bit % 8);
        assert(!decode(damaged.data(), out, generation));
        assert(choose(a, damaged) == 0);
    }
    // Power loss at every prefix of a sequential 2-page program. The active
    // sector survives even if erasure/programming of the other sector is torn.
    for (size_t written = 0; written < RecordSize; ++written) {
        Record torn; torn.fill(0xFF);
        memcpy(torn.data(), b.data(), written);
        const int selected = choose(a, torn);
        assert(selected == 0 || selected == 1);
        if (selected == 1) assert(torn == b); // remaining bytes already erased padding
    }
    for (size_t erased = 0; erased <= RecordSize; ++erased) {
        Record torn = a;
        memset(torn.data(), 0xFF, erased);
        assert(choose(b, torn) == 0);
    }
    Record erased; erased.fill(0xFF);
    assert(choose(erased, erased) == -1);
    // CRC-valid but unsupported/invalid records must not override the fallback.
    auto reject = [&](size_t offset, uint32_t value) {
        Record bad = b; put32(bad.data() + offset, value);
        put32(bad.data() + 20, crc32(bad.data(), RecordSize, 20));
        assert(!decode(bad.data(), out, generation));
    };
    reject(4, Version + 1); reject(8, PayloadSize + 4);
    reject(16, 1); reject(HeaderSize, 2); reject(HeaderSize + 260, 99);
    // Legacy migration uses real wire tags, footer layout and CRC.
    std::vector<uint8_t> options;
#define OLD_FIELD(name, tag, max) scalar(options, tag, input.name);
    BRIDGE_SETTINGS_FIELDS(OLD_FIELD)
#undef OLD_FIELD
    bytes(options, 74, {input.calibration, input.calibration + 256});
    bytes(options, 126, {1, 2, 3});
    auto region = legacy(options);
    Values migrated{};
    assert(migrateLegacy(region.data(), region.size(), migrated));
    assert(migrated.hasCalibration && memcmp(migrated.calibration, input.calibration, 256) == 0);
#define MIGRATED_FIELD(name, tag, max) assert(migrated.name == input.name);
    BRIDGE_SETTINGS_FIELDS(MIGRATED_FIELD)
#undef MIGRATED_FIELD
    region[region.size() - 13] ^= 1;
    assert(!migrateLegacy(region.data(), region.size(), migrated));
    // Missing old fields preserve board defaults.
    options.clear(); scalar(options, 3, 2);
    region = legacy(options); migrated.ermRumbleMode = 2;
    assert(migrateLegacy(region.data(), region.size(), migrated));
    assert(migrated.socdMode == 2 && migrated.ermRumbleMode == 2);
    options.clear(); bytes(options, 74, {1, 2, 3}); region = legacy(options);
    assert(!migrateLegacy(region.data(), region.size(), migrated));
    options.clear(); scalar(options, 3, 100); region = legacy(options);
    assert(!migrateLegacy(region.data(), region.size(), migrated));
    options = {0x80}; region = legacy(options);
    assert(!migrateLegacy(region.data(), region.size(), migrated));
    options = {0}; region = legacy(options);
    assert(!migrateLegacy(region.data(), region.size(), migrated));
    options = {0xD2, 0x04, 0xFF, 0xFF, 0x7F}; region = legacy(options);
    assert(!migrateLegacy(region.data(), region.size(), migrated));
    // Bounded parser robustness on deterministic garbage with a valid outer CRC.
    uint32_t seed = 1;
    for (unsigned n = 0; n < 20000; ++n) {
        options.resize(n % 300);
        for (auto& x : options) { seed = seed * 1664525u + 1013904223u; x = seed >> 24; }
        region = legacy(options);
        migrateLegacy(region.data(), region.size(), migrated);
    }
    puts("PASS: settings CRC, roundtrip, validation, A/B rollover, torn writes, legacy migration, parser fuzz");
}
