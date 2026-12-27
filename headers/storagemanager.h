 /*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: Copyright (c) 2024 OpenStickCommunity (gp2040-ce.info)
 */

#ifndef STORAGE_H_
#define STORAGE_H_

#include <stdint.h>
#include "FlashPROM.h"

#include "enums.h"
#include "helper.h"
#include "gamepad.h"

#include "probridge_config.h"
#include <atomic>
#include "pico/critical_section.h"

// Adapter-only runtime configuration and deferred persistent settings.
class Storage {
public:
	Storage(Storage const&) = delete;
	void operator=(Storage const&)  = delete;
	static Storage& getInstance() // Thread-safe storage ensures cross-thread talk
	{
		static Storage instance;
		return instance;
	}

	GamepadOptions& getGamepadOptions() { return config.gamepadOptions; }
	HotkeyOptions& getHotkeyOptions() { return config.hotkeyOptions; }
	ForcedSetupOptions& getForcedSetupOptions() { return config.forcedSetupOptions; }
	GpioMappings& getGpioMappings() { return config.gpioMappings; }
	auto& getAddonOptions() { return config.addonOptions; }
	GpioMappingInfo* getProfilePinMappings() { return functionalPinMappings; }
	Mask_t getPressedGpios() const;
	auto& getPeripheralOptions() { return config.peripheralOptions; }
	BootModeOptions& getBootModeOptions() { return config.bootModeOptions; }

	void init();
	bool save();
	bool save(const bool force);

	void SetGamepad(Gamepad *); 		// MPGS Gamepad Get/Set
	Gamepad * GetGamepad();

	void SetProcessedGamepad(Gamepad *); // MPGS Processed Gamepad Get/Set
	Gamepad * GetProcessedGamepad();

	bool setProfile(const uint32_t);		// profile support for multiple mappings
	void nextProfile();
	void previousProfile();
	void setFunctionalPinMappings();
	void setBootModeFunctionalPinMappings();
	char* currentProfileLabel();

	void ResetSettings(); 				// EEPROM Reset Feature

	uint32_t GetFlashSize() { return systemFlashSize; }

private:
	Storage() {}
	Gamepad * gamepad = nullptr;    		// Gamepad data
	Gamepad * processedGamepad = nullptr; // Gamepad with ONLY processed data
	BridgeConfig config;
	GpioMappingInfo functionalPinMappings[NUM_BANK0_GPIOS];
	Mask_t invertedPins = 0;
	uint32_t systemFlashSize;
};

#endif
