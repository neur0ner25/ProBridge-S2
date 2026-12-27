#include "BoardConfig.h"
#include "config_utils.h"
#include "GamepadConfig.h"
#include "addons/bootsel_button.h"
#include "settings_format.h"
#include "FlashPROM.h"
#include <cstring>

#define PREPROCESSOR_JOIN2(x, y) x ## y
#define PREPROCESSOR_JOIN(x, y) PREPROCESSOR_JOIN2(x, y)

#define INIT_UNSET_PROPERTY(parent, property, value) \
    if (!parent.PREPROCESSOR_JOIN(has_, property)) \
    { \
        parent.property = value; \
        parent.PREPROCESSOR_JOIN(has_, property) = true; \
    } \

#define INIT_UNSET_PROPERTY_STR(parent, property, str) \
    if (!parent.PREPROCESSOR_JOIN(has_, property)) \
    { \
        strncpy(parent.property, str, sizeof(parent.property)); \
        parent.property[sizeof(parent.property) - 1] = '\0'; \
        parent.PREPROCESSOR_JOIN(has_, property) = true; \
    } \

#define INIT_UNSET_PROPERTY_BYTES(parent, property, byteArray) \
    if (!parent.PREPROCESSOR_JOIN(has_, property)) \
    { \
        parent.property.size = sizeof(byteArray); \
        memcpy(parent.property.bytes, byteArray, std::min(sizeof(byteArray), sizeof(parent.property.bytes))); \
        parent.PREPROCESSOR_JOIN(has_, property) = true; \
    } \

#ifndef DEFAULT_INPUT_MODE
    #define DEFAULT_INPUT_MODE INPUT_MODE_XINPUT
#endif
#ifndef DEFAULT_INPUT_MODE_B1
    #define DEFAULT_INPUT_MODE_B1 INPUT_MODE_SWITCH
#endif
#ifndef DEFAULT_INPUT_MODE_B2
    #define DEFAULT_INPUT_MODE_B2 INPUT_MODE_XINPUT
#endif
#ifndef DEFAULT_INPUT_MODE_B3
    #define DEFAULT_INPUT_MODE_B3 INPUT_MODE_PS3
#endif
#ifndef DEFAULT_INPUT_MODE_B4
    #define DEFAULT_INPUT_MODE_B4 INPUT_MODE_PS4
#endif
#ifndef DEFAULT_INPUT_MODE_L1
    #define DEFAULT_INPUT_MODE_L1 -1
#endif
#ifndef DEFAULT_INPUT_MODE_L2
    #define DEFAULT_INPUT_MODE_L2 -1
#endif
#ifndef DEFAULT_INPUT_MODE_R1
    #define DEFAULT_INPUT_MODE_R1 -1
#endif
#ifndef DEFAULT_INPUT_MODE_R2
    #define DEFAULT_INPUT_MODE_R2 INPUT_MODE_KEYBOARD
#endif
#ifndef DEFAULT_DPAD_MODE
    #define DEFAULT_DPAD_MODE DPAD_MODE_DIGITAL
#endif
#ifndef DEFAULT_SOCD_MODE
    #define DEFAULT_SOCD_MODE SOCD_MODE_NEUTRAL
#endif
#ifndef DEFAULT_FORCED_SETUP_MODE
    #define DEFAULT_FORCED_SETUP_MODE FORCED_SETUP_MODE_OFF
#endif
#ifndef DEFAULT_LOCK_HOTKEYS
    #define DEFAULT_LOCK_HOTKEYS false
#endif
#ifndef DEFAULT_PS4CONTROLLER_TYPE
    #define DEFAULT_PS4CONTROLLER_TYPE PS4_CONTROLLER
#endif

#ifndef DEFAULT_DEBOUNCE_DELAY
    #define DEFAULT_DEBOUNCE_DELAY 5
#endif

#ifndef DEFAULT_PS4_REPORTHACK
    #define DEFAULT_PS4_REPORTHACK false
#endif

#ifndef DEFAULT_PS4AUTHENTICATION_TYPE
    #define DEFAULT_PS4AUTHENTICATION_TYPE INPUT_MODE_AUTH_TYPE_NONE
#endif

#ifndef DEFAULT_PS5AUTHENTICATION_TYPE
    #define DEFAULT_PS5AUTHENTICATION_TYPE INPUT_MODE_AUTH_TYPE_NONE
#endif

#ifndef DEFAULT_XINPUTAUTHENTICATION_TYPE
    #define DEFAULT_XINPUTAUTHENTICATION_TYPE INPUT_MODE_AUTH_TYPE_NONE
#endif

#ifndef DEFAULT_PS4_ID_MODE
    #define DEFAULT_PS4_ID_MODE PS4_ID_CONSOLE
#endif
#ifndef DEFAULT_GENERIC_DPAD_MODE
    #define DEFAULT_GENERIC_DPAD_MODE GENERIC_DPAD_HAT_AND_BUTTONS
#endif

#ifndef DEFAULT_SWITCH_PRO_CONTROLLER_TYPE
    #define DEFAULT_SWITCH_PRO_CONTROLLER_TYPE SWITCH_PRO_CONTROLLER_TYPE_PRO
#endif
#ifndef DEFAULT_SWITCH_PRO_COLOR_PRESET
    #define DEFAULT_SWITCH_PRO_COLOR_PRESET SWITCH_PRO_COLOR_STOCK
#endif
#ifndef DEFAULT_SWITCH_PRO_BODY_COLOR
    #define DEFAULT_SWITCH_PRO_BODY_COLOR 0x333333
#endif
#ifndef DEFAULT_SWITCH_PRO_BUTTONS_COLOR
    #define DEFAULT_SWITCH_PRO_BUTTONS_COLOR 0xFFFFFF
#endif
#ifndef DEFAULT_SWITCH_PRO_LEFT_GRIP_COLOR
    #define DEFAULT_SWITCH_PRO_LEFT_GRIP_COLOR 0xEC008C
#endif
#ifndef DEFAULT_SWITCH_PRO_RIGHT_GRIP_COLOR
    #define DEFAULT_SWITCH_PRO_RIGHT_GRIP_COLOR 0x00FF00
#endif
#ifndef DEFAULT_SWITCH_PRO_JOYCON_COLOR_PRESET
    #define DEFAULT_SWITCH_PRO_JOYCON_COLOR_PRESET SWITCH_PRO_JOYCON_COLOR_GREY
#endif
#ifndef DEFAULT_SWITCH_PRO_JOYCON_LEFT_BODY_COLOR
    #define DEFAULT_SWITCH_PRO_JOYCON_LEFT_BODY_COLOR 0x0AB9E6
#endif
#ifndef DEFAULT_SWITCH_PRO_JOYCON_LEFT_BUTTONS_COLOR
    #define DEFAULT_SWITCH_PRO_JOYCON_LEFT_BUTTONS_COLOR 0x0F0F0F
#endif
#ifndef DEFAULT_SWITCH_PRO_JOYCON_RIGHT_BODY_COLOR
    #define DEFAULT_SWITCH_PRO_JOYCON_RIGHT_BODY_COLOR 0xFF3C28
#endif
#ifndef DEFAULT_SWITCH_PRO_JOYCON_RIGHT_BUTTONS_COLOR
    #define DEFAULT_SWITCH_PRO_JOYCON_RIGHT_BUTTONS_COLOR 0x0F0F0F
#endif
#ifndef DEFAULT_SWITCH2_PRO_IDENTITY
    #define DEFAULT_SWITCH2_PRO_IDENTITY SWITCH2_PRO_IDENTITY_PRO
#endif
#ifndef DEFAULT_SWITCH2_PRO_COLOR_PRESET
    #define DEFAULT_SWITCH2_PRO_COLOR_PRESET SWITCH2_PRO_COLOR_STOCK
#endif
#ifndef DEFAULT_SWITCH2_PRO_BODY_COLOR
    #define DEFAULT_SWITCH2_PRO_BODY_COLOR 0x232323
#endif
#ifndef DEFAULT_SWITCH2_PRO_BUTTONS_COLOR
    #define DEFAULT_SWITCH2_PRO_BUTTONS_COLOR 0xA0A0A0
#endif
#ifndef DEFAULT_SWITCH2_PRO_HIGHLIGHT_COLOR
    #define DEFAULT_SWITCH2_PRO_HIGHLIGHT_COLOR 0xE6E6E6
#endif
#ifndef DEFAULT_SWITCH2_PRO_GRIP_COLOR
    #define DEFAULT_SWITCH2_PRO_GRIP_COLOR 0x323232
#endif
#ifndef DEFAULT_SWITCH2_PRO_LEFT_SHOULDER_COLOR
    #define DEFAULT_SWITCH2_PRO_LEFT_SHOULDER_COLOR 0xE6E6E6
#endif
#ifndef DEFAULT_SWITCH2_PRO_RIGHT_SHOULDER_COLOR
    #define DEFAULT_SWITCH2_PRO_RIGHT_SHOULDER_COLOR 0xE6E6E6
#endif
#ifndef DEFAULT_SWITCH2_PRO_STICK_COLOR
    #define DEFAULT_SWITCH2_PRO_STICK_COLOR 0x232323
#endif
#ifndef DEFAULT_SWITCH2_PRO_LEFT_RING_COLOR
    #define DEFAULT_SWITCH2_PRO_LEFT_RING_COLOR 0xE6E6E6
#endif
#ifndef DEFAULT_SWITCH2_PRO_RIGHT_RING_COLOR
    #define DEFAULT_SWITCH2_PRO_RIGHT_RING_COLOR 0xE6E6E6
#endif
#ifndef DEFAULT_SWITCH2_PRO_JOYCON2_COLOR_PRESET
    #define DEFAULT_SWITCH2_PRO_JOYCON2_COLOR_PRESET SWITCH2_PRO_JOYCON2_COLOR_STOCK
#endif
#ifndef DEFAULT_SWITCH2_PRO_JOYCON2_LEFT_BODY_COLOR
    #define DEFAULT_SWITCH2_PRO_JOYCON2_LEFT_BODY_COLOR 0x323232
#endif
#ifndef DEFAULT_SWITCH2_PRO_JOYCON2_LEFT_BUTTONS_COLOR
    #define DEFAULT_SWITCH2_PRO_JOYCON2_LEFT_BUTTONS_COLOR 0xAAAAAA
#endif
#ifndef DEFAULT_SWITCH2_PRO_JOYCON2_LEFT_ACCENT_COLOR
    #define DEFAULT_SWITCH2_PRO_JOYCON2_LEFT_ACCENT_COLOR 0x9BE1E6
#endif
#ifndef DEFAULT_SWITCH2_PRO_JOYCON2_LEFT_STICK_COLOR
    #define DEFAULT_SWITCH2_PRO_JOYCON2_LEFT_STICK_COLOR 0x323232
#endif
#ifndef DEFAULT_SWITCH2_PRO_JOYCON2_RIGHT_BODY_COLOR
    #define DEFAULT_SWITCH2_PRO_JOYCON2_RIGHT_BODY_COLOR 0x323232
#endif
#ifndef DEFAULT_SWITCH2_PRO_JOYCON2_RIGHT_BUTTONS_COLOR
    #define DEFAULT_SWITCH2_PRO_JOYCON2_RIGHT_BUTTONS_COLOR 0xAAAAAA
#endif
#ifndef DEFAULT_SWITCH2_PRO_JOYCON2_RIGHT_ACCENT_COLOR
    #define DEFAULT_SWITCH2_PRO_JOYCON2_RIGHT_ACCENT_COLOR 0xFF8C5F
#endif
#ifndef DEFAULT_SWITCH2_PRO_JOYCON2_RIGHT_STICK_COLOR
    #define DEFAULT_SWITCH2_PRO_JOYCON2_RIGHT_STICK_COLOR 0x323232
#endif

#ifndef DEFAULT_ERM_RUMBLE_MODE
    #ifdef ERM_RUMBLE_MODE
        #define DEFAULT_ERM_RUMBLE_MODE ERM_RUMBLE_MODE
    #else
        #define DEFAULT_ERM_RUMBLE_MODE 0
    #endif
#endif
#ifndef DEFAULT_ERM_RUMBLE_MOTOR_FLOOR
    #ifdef ERM_RUMBLE_MOTOR_FLOOR
        #define DEFAULT_ERM_RUMBLE_MOTOR_FLOOR ERM_RUMBLE_MOTOR_FLOOR
    #elif defined(ERM_RUMBLE_LEFT_MOTOR_FLOOR)
        #define DEFAULT_ERM_RUMBLE_MOTOR_FLOOR ERM_RUMBLE_LEFT_MOTOR_FLOOR
    #else
        #define DEFAULT_ERM_RUMBLE_MOTOR_FLOOR 0
    #endif
#endif
#ifndef DEFAULT_ERM_RUMBLE_KICKSTART_MS
    #ifdef ERM_RUMBLE_KICKSTART_MS
        #define DEFAULT_ERM_RUMBLE_KICKSTART_MS ERM_RUMBLE_KICKSTART_MS
    #elif defined(ERM_RUMBLE_LEFT_KICKSTART_MS)
        #define DEFAULT_ERM_RUMBLE_KICKSTART_MS ERM_RUMBLE_LEFT_KICKSTART_MS
    #else
        #define DEFAULT_ERM_RUMBLE_KICKSTART_MS 0
    #endif
#endif
#ifndef DEFAULT_ERM_RUMBLE_SUSTAIN_MS
    #ifdef ERM_RUMBLE_SUSTAIN_MS
        #define DEFAULT_ERM_RUMBLE_SUSTAIN_MS ERM_RUMBLE_SUSTAIN_MS
    #elif defined(ERM_RUMBLE_LEFT_SUSTAIN_MS)
        #define DEFAULT_ERM_RUMBLE_SUSTAIN_MS ERM_RUMBLE_LEFT_SUSTAIN_MS
    #else
        #define DEFAULT_ERM_RUMBLE_SUSTAIN_MS 0
    #endif
#endif
#ifndef DEFAULT_ERM_RUMBLE_RIGHT_MOTOR_FLOOR
    #ifdef ERM_RUMBLE_RIGHT_MOTOR_FLOOR
        #define DEFAULT_ERM_RUMBLE_RIGHT_MOTOR_FLOOR ERM_RUMBLE_RIGHT_MOTOR_FLOOR
    #else
        #define DEFAULT_ERM_RUMBLE_RIGHT_MOTOR_FLOOR 0
    #endif
#endif
#ifndef DEFAULT_ERM_RUMBLE_RIGHT_KICKSTART_MS
    #ifdef ERM_RUMBLE_RIGHT_KICKSTART_MS
        #define DEFAULT_ERM_RUMBLE_RIGHT_KICKSTART_MS ERM_RUMBLE_RIGHT_KICKSTART_MS
    #else
        #define DEFAULT_ERM_RUMBLE_RIGHT_KICKSTART_MS 0
    #endif
#endif
#ifndef DEFAULT_ERM_RUMBLE_RIGHT_SUSTAIN_MS
    #ifdef ERM_RUMBLE_RIGHT_SUSTAIN_MS
        #define DEFAULT_ERM_RUMBLE_RIGHT_SUSTAIN_MS ERM_RUMBLE_RIGHT_SUSTAIN_MS
    #else
        #define DEFAULT_ERM_RUMBLE_RIGHT_SUSTAIN_MS 0
    #endif
#endif
#ifndef DEFAULT_ERM_RUMBLE_BOOST_PERCENT
    #ifdef ERM_RUMBLE_BOOST_PERCENT
        #define DEFAULT_ERM_RUMBLE_BOOST_PERCENT ERM_RUMBLE_BOOST_PERCENT
    #else
        #define DEFAULT_ERM_RUMBLE_BOOST_PERCENT 0
    #endif
#endif

#ifndef DEFAULT_USB_DESC_OVERRIDE
   #define DEFAULT_USB_DESC_OVERRIDE false
#endif

#ifndef DEFAULT_USB_DESC_PRODUCT
   #define DEFAULT_USB_DESC_PRODUCT "GP2040-CE (Custom)"
#endif

#ifndef DEFAULT_USB_DESC_MANUFACTURER
   #define DEFAULT_USB_DESC_MANUFACTURER "Open Stick Community"
#endif

#ifndef DEFAULT_USB_DESC_VERSION
   #define DEFAULT_USB_DESC_VERSION "1.0"
#endif

#ifndef DEFAULT_USB_ID_OVERRIDE
   #define DEFAULT_USB_ID_OVERRIDE false
#endif

#ifndef DEFAULT_USB_VENDOR_ID
   #define DEFAULT_USB_VENDOR_ID 0x10C4
#endif

#ifndef DEFAULT_USB_PRODUCT_ID
   #define DEFAULT_USB_PRODUCT_ID 0x82C0
#endif

#ifndef MINI_MENU_GAMEPAD_INPUT
   #define MINI_MENU_GAMEPAD_INPUT 0
#endif

#ifndef GPIO_INVERTED_PIN_MASK
    #define GPIO_INVERTED_PIN_MASK 0
#endif


void ConfigUtils::initUnsetPropertiesWithDefaults(BridgeConfig& config) {
    // gamepadOptions
    INIT_UNSET_PROPERTY(config.gamepadOptions, inputMode, DEFAULT_INPUT_MODE);
    INIT_UNSET_PROPERTY(config.gamepadOptions, dpadMode, DEFAULT_DPAD_MODE);
    INIT_UNSET_PROPERTY(config.gamepadOptions, socdMode, DEFAULT_SOCD_MODE);
    INIT_UNSET_PROPERTY(config.gamepadOptions, invertXAxis, false);
    INIT_UNSET_PROPERTY(config.gamepadOptions, switchTpShareForDs4, false);
    INIT_UNSET_PROPERTY(config.gamepadOptions, lockHotkeys, DEFAULT_LOCK_HOTKEYS);
    INIT_UNSET_PROPERTY(config.gamepadOptions, fourWayMode, false);
    INIT_UNSET_PROPERTY(config.gamepadOptions, profileNumber, 1);
    INIT_UNSET_PROPERTY(config.gamepadOptions, ps4ControllerType, DEFAULT_PS4CONTROLLER_TYPE);
    INIT_UNSET_PROPERTY(config.gamepadOptions, debounceDelay, DEFAULT_DEBOUNCE_DELAY);
    INIT_UNSET_PROPERTY(config.gamepadOptions, inputModeB1, DEFAULT_INPUT_MODE_B1);
    INIT_UNSET_PROPERTY(config.gamepadOptions, inputModeB2, DEFAULT_INPUT_MODE_B2);
    INIT_UNSET_PROPERTY(config.gamepadOptions, inputModeB3, DEFAULT_INPUT_MODE_B3);
    INIT_UNSET_PROPERTY(config.gamepadOptions, inputModeB4, DEFAULT_INPUT_MODE_B4);
    INIT_UNSET_PROPERTY(config.gamepadOptions, inputModeL1, DEFAULT_INPUT_MODE_L1);
    INIT_UNSET_PROPERTY(config.gamepadOptions, inputModeL2, DEFAULT_INPUT_MODE_L2);
    INIT_UNSET_PROPERTY(config.gamepadOptions, inputModeR1, DEFAULT_INPUT_MODE_R1);
    INIT_UNSET_PROPERTY(config.gamepadOptions, inputModeR2, DEFAULT_INPUT_MODE_R2);
    INIT_UNSET_PROPERTY(config.gamepadOptions, ps4AuthType, DEFAULT_PS4AUTHENTICATION_TYPE);
    INIT_UNSET_PROPERTY(config.gamepadOptions, ps5AuthType, DEFAULT_PS5AUTHENTICATION_TYPE);
    INIT_UNSET_PROPERTY(config.gamepadOptions, xinputAuthType, DEFAULT_XINPUTAUTHENTICATION_TYPE);
    INIT_UNSET_PROPERTY(config.gamepadOptions, ps4ControllerIDMode, DEFAULT_PS4_ID_MODE);
    INIT_UNSET_PROPERTY(config.gamepadOptions, switchProControllerType, DEFAULT_SWITCH_PRO_CONTROLLER_TYPE);
    INIT_UNSET_PROPERTY(config.gamepadOptions, switchProColorPreset, DEFAULT_SWITCH_PRO_COLOR_PRESET);
    INIT_UNSET_PROPERTY(config.gamepadOptions, switchProBodyColor, DEFAULT_SWITCH_PRO_BODY_COLOR);
    INIT_UNSET_PROPERTY(config.gamepadOptions, switchProButtonsColor, DEFAULT_SWITCH_PRO_BUTTONS_COLOR);
    INIT_UNSET_PROPERTY(config.gamepadOptions, switchProLeftGripColor, DEFAULT_SWITCH_PRO_LEFT_GRIP_COLOR);
    INIT_UNSET_PROPERTY(config.gamepadOptions, switchProRightGripColor, DEFAULT_SWITCH_PRO_RIGHT_GRIP_COLOR);
    INIT_UNSET_PROPERTY(config.gamepadOptions, switchProJoyConColorPreset, DEFAULT_SWITCH_PRO_JOYCON_COLOR_PRESET);
    INIT_UNSET_PROPERTY(config.gamepadOptions, switchProJoyConLeftBodyColor, DEFAULT_SWITCH_PRO_JOYCON_LEFT_BODY_COLOR);
    INIT_UNSET_PROPERTY(config.gamepadOptions, switchProJoyConLeftButtonsColor, DEFAULT_SWITCH_PRO_JOYCON_LEFT_BUTTONS_COLOR);
    INIT_UNSET_PROPERTY(config.gamepadOptions, switchProJoyConRightBodyColor, DEFAULT_SWITCH_PRO_JOYCON_RIGHT_BODY_COLOR);
    INIT_UNSET_PROPERTY(config.gamepadOptions, switchProJoyConRightButtonsColor, DEFAULT_SWITCH_PRO_JOYCON_RIGHT_BUTTONS_COLOR);
    INIT_UNSET_PROPERTY(config.gamepadOptions, switch2ProIdentity, DEFAULT_SWITCH2_PRO_IDENTITY);
    INIT_UNSET_PROPERTY(config.gamepadOptions, switch2ProColorPreset, DEFAULT_SWITCH2_PRO_COLOR_PRESET);
    INIT_UNSET_PROPERTY(config.gamepadOptions, switch2ProBodyColor, DEFAULT_SWITCH2_PRO_BODY_COLOR);
    INIT_UNSET_PROPERTY(config.gamepadOptions, switch2ProButtonsColor, DEFAULT_SWITCH2_PRO_BUTTONS_COLOR);
    INIT_UNSET_PROPERTY(config.gamepadOptions, switch2ProHighlightColor, DEFAULT_SWITCH2_PRO_HIGHLIGHT_COLOR);
    INIT_UNSET_PROPERTY(config.gamepadOptions, switch2ProGripColor, DEFAULT_SWITCH2_PRO_GRIP_COLOR);
    INIT_UNSET_PROPERTY(config.gamepadOptions, switch2ProLeftShoulderColor, DEFAULT_SWITCH2_PRO_LEFT_SHOULDER_COLOR);
    INIT_UNSET_PROPERTY(config.gamepadOptions, switch2ProRightShoulderColor, DEFAULT_SWITCH2_PRO_RIGHT_SHOULDER_COLOR);
    INIT_UNSET_PROPERTY(config.gamepadOptions, switch2ProStickColor, DEFAULT_SWITCH2_PRO_STICK_COLOR);
    INIT_UNSET_PROPERTY(config.gamepadOptions, switch2ProLeftRingColor, DEFAULT_SWITCH2_PRO_LEFT_RING_COLOR);
    INIT_UNSET_PROPERTY(config.gamepadOptions, switch2ProRightRingColor, DEFAULT_SWITCH2_PRO_RIGHT_RING_COLOR);
    INIT_UNSET_PROPERTY(config.gamepadOptions, switch2ProJoyCon2ColorPreset, DEFAULT_SWITCH2_PRO_JOYCON2_COLOR_PRESET);
    INIT_UNSET_PROPERTY(config.gamepadOptions, switch2ProJoyCon2LeftBodyColor, DEFAULT_SWITCH2_PRO_JOYCON2_LEFT_BODY_COLOR);
    INIT_UNSET_PROPERTY(config.gamepadOptions, switch2ProJoyCon2LeftButtonsColor, DEFAULT_SWITCH2_PRO_JOYCON2_LEFT_BUTTONS_COLOR);
    INIT_UNSET_PROPERTY(config.gamepadOptions, switch2ProJoyCon2LeftAccentColor, DEFAULT_SWITCH2_PRO_JOYCON2_LEFT_ACCENT_COLOR);
    INIT_UNSET_PROPERTY(config.gamepadOptions, switch2ProJoyCon2LeftStickColor, DEFAULT_SWITCH2_PRO_JOYCON2_LEFT_STICK_COLOR);
    INIT_UNSET_PROPERTY(config.gamepadOptions, switch2ProJoyCon2RightBodyColor, DEFAULT_SWITCH2_PRO_JOYCON2_RIGHT_BODY_COLOR);
    INIT_UNSET_PROPERTY(config.gamepadOptions, switch2ProJoyCon2RightButtonsColor, DEFAULT_SWITCH2_PRO_JOYCON2_RIGHT_BUTTONS_COLOR);
    INIT_UNSET_PROPERTY(config.gamepadOptions, switch2ProJoyCon2RightAccentColor, DEFAULT_SWITCH2_PRO_JOYCON2_RIGHT_ACCENT_COLOR);
    INIT_UNSET_PROPERTY(config.gamepadOptions, switch2ProJoyCon2RightStickColor, DEFAULT_SWITCH2_PRO_JOYCON2_RIGHT_STICK_COLOR);
    if (!config.gamepadOptions.has_switch2ProUserCalib) {
        memset(config.gamepadOptions.switch2ProUserCalib.bytes, 0xFF, sizeof(config.gamepadOptions.switch2ProUserCalib.bytes));
        config.gamepadOptions.switch2ProUserCalib.size = sizeof(config.gamepadOptions.switch2ProUserCalib.bytes);
        config.gamepadOptions.has_switch2ProUserCalib = true;
    }
    INIT_UNSET_PROPERTY(config.gamepadOptions, genericDpadMode, DEFAULT_GENERIC_DPAD_MODE);
    if (!config.gamepadOptions.has_ermRumbleMode) {
        config.gamepadOptions.has_ermRumbleMotorFloor = false;
        config.gamepadOptions.has_ermRumbleKickstartMs = false;
        config.gamepadOptions.has_ermRumbleSustainMs = false;
        config.gamepadOptions.has_ermRumbleBoostPercent = false;
    }
    INIT_UNSET_PROPERTY(config.gamepadOptions, ermRumbleMode, DEFAULT_ERM_RUMBLE_MODE);
    INIT_UNSET_PROPERTY(config.gamepadOptions, ermRumbleMotorFloor, DEFAULT_ERM_RUMBLE_MOTOR_FLOOR);
    INIT_UNSET_PROPERTY(config.gamepadOptions, ermRumbleKickstartMs, DEFAULT_ERM_RUMBLE_KICKSTART_MS);
    INIT_UNSET_PROPERTY(config.gamepadOptions, ermRumbleSustainMs, DEFAULT_ERM_RUMBLE_SUSTAIN_MS);
    INIT_UNSET_PROPERTY(config.gamepadOptions, ermRumbleRightMotorFloor, DEFAULT_ERM_RUMBLE_RIGHT_MOTOR_FLOOR);
    INIT_UNSET_PROPERTY(config.gamepadOptions, ermRumbleRightKickstartMs, DEFAULT_ERM_RUMBLE_RIGHT_KICKSTART_MS);
    INIT_UNSET_PROPERTY(config.gamepadOptions, ermRumbleRightSustainMs, DEFAULT_ERM_RUMBLE_RIGHT_SUSTAIN_MS);
    INIT_UNSET_PROPERTY(config.gamepadOptions, ermRumbleBoostPercent, DEFAULT_ERM_RUMBLE_BOOST_PERCENT);
    INIT_UNSET_PROPERTY(config.gamepadOptions, usbDescOverride, DEFAULT_USB_DESC_OVERRIDE);
    INIT_UNSET_PROPERTY_STR(config.gamepadOptions, usbDescProduct, DEFAULT_USB_DESC_PRODUCT);
    INIT_UNSET_PROPERTY_STR(config.gamepadOptions, usbDescManufacturer, DEFAULT_USB_DESC_MANUFACTURER);
    INIT_UNSET_PROPERTY_STR(config.gamepadOptions, usbDescVersion, DEFAULT_USB_DESC_VERSION);
    INIT_UNSET_PROPERTY(config.gamepadOptions, usbOverrideID, DEFAULT_USB_ID_OVERRIDE);
    INIT_UNSET_PROPERTY(config.gamepadOptions, usbVendorID, DEFAULT_USB_VENDOR_ID);
    INIT_UNSET_PROPERTY(config.gamepadOptions, usbProductID, DEFAULT_USB_PRODUCT_ID);
    INIT_UNSET_PROPERTY(config.gamepadOptions, miniMenuGamepadInput, MINI_MENU_GAMEPAD_INPUT);

    // hotkeyOptions
    HotkeyOptions& hotkeyOptions = config.hotkeyOptions;
    INIT_UNSET_PROPERTY(hotkeyOptions.hotkey01, auxMask, HOTKEY_01_AUX_MASK);
    INIT_UNSET_PROPERTY(hotkeyOptions.hotkey01, buttonsMask, HOTKEY_01_BUTTONS_MASK);
    INIT_UNSET_PROPERTY(hotkeyOptions.hotkey01, dpadMask, HOTKEY_01_DPAD_MASK);
    INIT_UNSET_PROPERTY(hotkeyOptions.hotkey01, action, GamepadHotkey(HOTKEY_01_ACTION));
    INIT_UNSET_PROPERTY(hotkeyOptions.hotkey02, auxMask, HOTKEY_02_AUX_MASK);
    INIT_UNSET_PROPERTY(hotkeyOptions.hotkey02, buttonsMask, HOTKEY_02_BUTTONS_MASK);
    INIT_UNSET_PROPERTY(hotkeyOptions.hotkey02, dpadMask, HOTKEY_02_DPAD_MASK);
    INIT_UNSET_PROPERTY(hotkeyOptions.hotkey02, action, GamepadHotkey(HOTKEY_02_ACTION));
    INIT_UNSET_PROPERTY(hotkeyOptions.hotkey03, auxMask, HOTKEY_03_AUX_MASK);
    INIT_UNSET_PROPERTY(hotkeyOptions.hotkey03, buttonsMask, HOTKEY_03_BUTTONS_MASK);
    INIT_UNSET_PROPERTY(hotkeyOptions.hotkey03, dpadMask, HOTKEY_03_DPAD_MASK);
    INIT_UNSET_PROPERTY(hotkeyOptions.hotkey03, action, GamepadHotkey(HOTKEY_03_ACTION));
    INIT_UNSET_PROPERTY(hotkeyOptions.hotkey04, auxMask, HOTKEY_04_AUX_MASK);
    INIT_UNSET_PROPERTY(hotkeyOptions.hotkey04, buttonsMask, HOTKEY_04_BUTTONS_MASK);
    INIT_UNSET_PROPERTY(hotkeyOptions.hotkey04, dpadMask, HOTKEY_04_DPAD_MASK);
    INIT_UNSET_PROPERTY(hotkeyOptions.hotkey04, action, GamepadHotkey(HOTKEY_04_ACTION));
    INIT_UNSET_PROPERTY(hotkeyOptions.hotkey05, auxMask, HOTKEY_05_AUX_MASK);
    INIT_UNSET_PROPERTY(hotkeyOptions.hotkey05, buttonsMask, HOTKEY_05_BUTTONS_MASK);
    INIT_UNSET_PROPERTY(hotkeyOptions.hotkey05, dpadMask, HOTKEY_05_DPAD_MASK);
    INIT_UNSET_PROPERTY(hotkeyOptions.hotkey05, action, GamepadHotkey(HOTKEY_05_ACTION));
    INIT_UNSET_PROPERTY(hotkeyOptions.hotkey06, auxMask, HOTKEY_06_AUX_MASK);
    INIT_UNSET_PROPERTY(hotkeyOptions.hotkey06, buttonsMask, HOTKEY_06_BUTTONS_MASK);
    INIT_UNSET_PROPERTY(hotkeyOptions.hotkey06, dpadMask, HOTKEY_06_DPAD_MASK);
    INIT_UNSET_PROPERTY(hotkeyOptions.hotkey06, action, GamepadHotkey(HOTKEY_06_ACTION));
    INIT_UNSET_PROPERTY(hotkeyOptions.hotkey07, auxMask, HOTKEY_07_AUX_MASK);
    INIT_UNSET_PROPERTY(hotkeyOptions.hotkey07, buttonsMask, HOTKEY_07_BUTTONS_MASK);
    INIT_UNSET_PROPERTY(hotkeyOptions.hotkey07, dpadMask, HOTKEY_07_DPAD_MASK);
    INIT_UNSET_PROPERTY(hotkeyOptions.hotkey07, action, GamepadHotkey(HOTKEY_07_ACTION));
    INIT_UNSET_PROPERTY(hotkeyOptions.hotkey08, auxMask, HOTKEY_08_AUX_MASK);
    INIT_UNSET_PROPERTY(hotkeyOptions.hotkey08, buttonsMask, HOTKEY_08_BUTTONS_MASK);
    INIT_UNSET_PROPERTY(hotkeyOptions.hotkey08, dpadMask, HOTKEY_08_DPAD_MASK);
    INIT_UNSET_PROPERTY(hotkeyOptions.hotkey08, action, GamepadHotkey(HOTKEY_08_ACTION));
    INIT_UNSET_PROPERTY(hotkeyOptions.hotkey09, auxMask, HOTKEY_09_AUX_MASK);
    INIT_UNSET_PROPERTY(hotkeyOptions.hotkey09, buttonsMask, HOTKEY_09_BUTTONS_MASK);
    INIT_UNSET_PROPERTY(hotkeyOptions.hotkey09, dpadMask, HOTKEY_09_DPAD_MASK);
    INIT_UNSET_PROPERTY(hotkeyOptions.hotkey09, action, GamepadHotkey(HOTKEY_09_ACTION));
    INIT_UNSET_PROPERTY(hotkeyOptions.hotkey10, auxMask, HOTKEY_10_AUX_MASK);
    INIT_UNSET_PROPERTY(hotkeyOptions.hotkey10, buttonsMask, HOTKEY_10_BUTTONS_MASK);
    INIT_UNSET_PROPERTY(hotkeyOptions.hotkey10, dpadMask, HOTKEY_10_DPAD_MASK);
    INIT_UNSET_PROPERTY(hotkeyOptions.hotkey10, action, GamepadHotkey(HOTKEY_10_ACTION));
    INIT_UNSET_PROPERTY(hotkeyOptions.hotkey11, auxMask, HOTKEY_11_AUX_MASK);
    INIT_UNSET_PROPERTY(hotkeyOptions.hotkey11, buttonsMask, HOTKEY_11_BUTTONS_MASK);
    INIT_UNSET_PROPERTY(hotkeyOptions.hotkey11, dpadMask, HOTKEY_11_DPAD_MASK);
    INIT_UNSET_PROPERTY(hotkeyOptions.hotkey11, action, GamepadHotkey(HOTKEY_11_ACTION));
    INIT_UNSET_PROPERTY(hotkeyOptions.hotkey12, auxMask, HOTKEY_12_AUX_MASK);
    INIT_UNSET_PROPERTY(hotkeyOptions.hotkey12, buttonsMask, HOTKEY_12_BUTTONS_MASK);
    INIT_UNSET_PROPERTY(hotkeyOptions.hotkey12, dpadMask, HOTKEY_12_DPAD_MASK);
    INIT_UNSET_PROPERTY(hotkeyOptions.hotkey12, action, GamepadHotkey(HOTKEY_12_ACTION));
    INIT_UNSET_PROPERTY(hotkeyOptions.hotkey13, auxMask, HOTKEY_13_AUX_MASK);
    INIT_UNSET_PROPERTY(hotkeyOptions.hotkey13, buttonsMask, HOTKEY_13_BUTTONS_MASK);
    INIT_UNSET_PROPERTY(hotkeyOptions.hotkey13, dpadMask, HOTKEY_13_DPAD_MASK);
    INIT_UNSET_PROPERTY(hotkeyOptions.hotkey13, action, GamepadHotkey(HOTKEY_13_ACTION));
    INIT_UNSET_PROPERTY(hotkeyOptions.hotkey14, auxMask, HOTKEY_14_AUX_MASK);
    INIT_UNSET_PROPERTY(hotkeyOptions.hotkey14, buttonsMask, HOTKEY_14_BUTTONS_MASK);
    INIT_UNSET_PROPERTY(hotkeyOptions.hotkey14, dpadMask, HOTKEY_14_DPAD_MASK);
    INIT_UNSET_PROPERTY(hotkeyOptions.hotkey14, action, GamepadHotkey(HOTKEY_14_ACTION));
    INIT_UNSET_PROPERTY(hotkeyOptions.hotkey15, auxMask, HOTKEY_15_AUX_MASK);
    INIT_UNSET_PROPERTY(hotkeyOptions.hotkey15, buttonsMask, HOTKEY_15_BUTTONS_MASK);
    INIT_UNSET_PROPERTY(hotkeyOptions.hotkey15, dpadMask, HOTKEY_15_DPAD_MASK);
    INIT_UNSET_PROPERTY(hotkeyOptions.hotkey15, action, GamepadHotkey(HOTKEY_15_ACTION));
    INIT_UNSET_PROPERTY(hotkeyOptions.hotkey16, auxMask, HOTKEY_16_AUX_MASK);
    INIT_UNSET_PROPERTY(hotkeyOptions.hotkey16, buttonsMask, HOTKEY_16_BUTTONS_MASK);
    INIT_UNSET_PROPERTY(hotkeyOptions.hotkey16, dpadMask, HOTKEY_16_DPAD_MASK);
    INIT_UNSET_PROPERTY(hotkeyOptions.hotkey16, action, GamepadHotkey(HOTKEY_16_ACTION));

    // forcedSetupMode
    INIT_UNSET_PROPERTY(config.forcedSetupOptions, mode, DEFAULT_FORCED_SETUP_MODE);


    config.gamepadOptions.inputMode = DEFAULT_INPUT_MODE;
    config.gamepadOptions.profileNumber = 1;
    config.addonOptions.bootselButtonOptions.enabled = BOOTSEL_BUTTON_ENABLED;
    config.addonOptions.bootselButtonOptions.buttonMap = BOOTSEL_BUTTON_MASK;
    config.addonOptions.gamepadUSBHostOptions.enabled = GAMEPAD_USB_HOST_ENABLED;
    config.peripheralOptions.blockUSB0.enabled = USB_PERIPHERAL_ENABLED;
    config.peripheralOptions.blockUSB0.dp = USB_PERIPHERAL_PIN_DPLUS;
    config.peripheralOptions.blockUSB0.order = USB_PERIPHERAL_PIN_ORDER;
    config.peripheralOptions.blockUSB0.enable5v = USB_PERIPHERAL_PIN_5V;
    for (auto& pin : config.gpioMappings.pins) pin.action = GpioAction::NONE;
    config.gpioMappings.pins[16].action = GpioAction::ASSIGNED_TO_ADDON;
    config.gpioMappings.pins[28].action = GpioAction::ASSIGNED_TO_ADDON;
    config.gpioMappings.pins[29].action = GpioAction::ASSIGNED_TO_ADDON;
}

namespace {
void applySettings(GamepadOptions& options, const BridgeSettings::Values& values) {
#define APPLY(name, tag, max) options.name = static_cast<decltype(options.name)>(values.name); options.has_##name = true;
    BRIDGE_SETTINGS_FIELDS(APPLY)
#undef APPLY
    options.has_switch2ProUserCalib = values.hasCalibration;
    options.switch2ProUserCalib.size = 256;
    memcpy(options.switch2ProUserCalib.bytes, values.calibration, 256);
}
BridgeSettings::Values readSettings(const GamepadOptions& options) {
    BridgeSettings::Values values{};
#define READ(name, tag, max) values.name = static_cast<uint32_t>(options.name);
    BRIDGE_SETTINGS_FIELDS(READ)
#undef READ
    values.hasCalibration = options.has_switch2ProUserCalib && options.switch2ProUserCalib.size == 256;
    memcpy(values.calibration, options.switch2ProUserCalib.bytes, 256);
    return values;
}
}

void ConfigUtils::load(BridgeConfig& config) {
    initUnsetPropertiesWithDefaults(config);
    BridgeSettings::Values values{};
    if (EEPROM.load(values)) {
        applySettings(config.gamepadOptions, values);
        return;
    }
    // The legacy 32 KiB region is read-only forever. In particular, do not erase
    // its footer before the first A/B record has been programmed and verified.
    values = readSettings(config.gamepadOptions);
    const auto* legacy = reinterpret_cast<const uint8_t*>(BridgeSettings::LegacyAddress);
    if (BridgeSettings::migrateLegacy(legacy, BridgeSettings::LegacySize, values)) {
        applySettings(config.gamepadOptions, values);
        EEPROM.commit(values);
    }
}

bool ConfigUtils::save(BridgeConfig& config) {
    return EEPROM.commit(readSettings(config.gamepadOptions));
}
