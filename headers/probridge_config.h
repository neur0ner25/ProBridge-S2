#pragma once

#include "config.pb.h"

// Runtime state for this adapter only. The generated types are header-only;
// no Config object, nanopb runtime or legacy add-on buffers are instantiated.
struct BridgeConfig {
    GamepadOptions gamepadOptions{};
    HotkeyOptions hotkeyOptions{};
    ForcedSetupOptions forcedSetupOptions{};
    BootModeOptions bootModeOptions{};
    GpioMappings gpioMappings{};
    struct {
        BootselButtonOptions bootselButtonOptions{};
        GamepadUSBHostOptions gamepadUSBHostOptions{};
    } addonOptions;
    struct { PeripheralOptions_USBOptions blockUSB0{}; } peripheralOptions;
};
