#include "config.pb.h"
#include "pb_encode.h"
#include "settings_format.h"
#include <array>
#include <cassert>
#include <cstdio>
#include <cstring>

int main() {
    // Encode with the original schema/runtime rather than our own wire writer.
    Config old = Config_init_zero;
    old.has_gamepadOptions = true;
    auto& g = old.gamepadOptions;
    g.has_socdMode = true; g.socdMode = SOCD_MODE_SECOND_INPUT_PRIORITY;
    g.has_switch2ProIdentity = true; g.switch2ProIdentity = SWITCH2_PRO_IDENTITY_JOYCON2_RIGHT;
    g.has_ermRumbleMode = true; g.ermRumbleMode = 2;
    g.has_switch2ProUserCalib = true; g.switch2ProUserCalib.size = 256;
    for (unsigned i = 0; i < 256; ++i) g.switch2ProUserCalib.bytes[i] = i;
    // Include unrelated large legacy submessages to exercise skipping.
    old.has_addonOptions = true; old.addonOptions.has_gamepadUSBHostOptions = true;
    old.addonOptions.gamepadUSBHostOptions.has_enabled = true;
    old.addonOptions.gamepadUSBHostOptions.enabled = true;
    std::array<uint8_t, BridgeSettings::LegacySize> region{};
    pb_ostream_t stream = pb_ostream_from_buffer(region.data(), region.size() - 12);
    assert(pb_encode(&stream, Config_fields, &old));
    auto* footer = region.data() + region.size() - 12;
    memmove(footer - stream.bytes_written, region.data(), stream.bytes_written);
    BridgeSettings::put32(footer, stream.bytes_written);
    BridgeSettings::put32(footer + 4, BridgeSettings::crc32(footer - stream.bytes_written, stream.bytes_written));
    BridgeSettings::put32(footer + 8, 0xD2F1E365);
    BridgeSettings::Values migrated{};
    assert(BridgeSettings::migrateLegacy(region.data(), region.size(), migrated));
    assert(migrated.socdMode == 2 && migrated.switch2ProIdentity == 3 && migrated.ermRumbleMode == 2);
    assert(migrated.hasCalibration && memcmp(migrated.calibration, g.switch2ProUserCalib.bytes, 256) == 0);
    puts("PASS: migration from original nanopb-encoded Config preserves all 256 calibration bytes");
}
