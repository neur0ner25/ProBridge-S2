/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: Copyright (c) 2024 OpenStickCommunity (gp2040-ce.info)
 */

#include "storagemanager.h"

#include "BoardConfig.h"
#include "FlashPROM.h"
#include "drivermanager.h"
#include "peripheralmanager.h"
#include "system.h"
#include "hardware/gpio.h"
#include "config.pb.h"
#include "hardware/watchdog.h"
#include "types.h"

#include "config_utils.h"

void Storage::init() {
	systemFlashSize = System::getPhysicalFlash(); // System Flash Size must be called once
	EEPROM.start();
	ConfigUtils::load(config);
}

// Queue a settings snapshot. Actual flash writes run from GP2040::run().
bool Storage::save()
{
	return save(false);
}

// The legacy force argument is retained for existing callers; all saves are deferred.
bool Storage::save(const bool /*force*/) {
	return ConfigUtils::save(config);
}

void Storage::ResetSettings()
{
	config = {};
	ConfigUtils::initUnsetPropertiesWithDefaults(config);
	if (!save(true) || !EEPROM.service(true)) return; // do not reboot after a failed write
	watchdog_reboot(0, SRAM_END, 2000);
}

bool Storage::setProfile(const uint32_t profileNum) { return profileNum == 1; }
void Storage::nextProfile() {}
void Storage::previousProfile() {}
char* Storage::currentProfileLabel() { return config.gpioMappings.profileLabel; }

Mask_t __not_in_flash_func(Storage::getPressedGpios)() const
{
	return ~gpio_get_all64() ^ invertedPins;
}

void Storage::setFunctionalPinMappings() {
    for (Pin_t pin = 0; pin < (Pin_t)NUM_BANK0_GPIOS; ++pin)
        functionalPinMappings[pin] = config.gpioMappings.pins[pin];
    invertedPins = 0;
}
void Storage::setBootModeFunctionalPinMappings() { setFunctionalPinMappings(); }

void Storage::SetGamepad(Gamepad * newpad)
{
	gamepad = newpad;
}

Gamepad * __not_in_flash_func(Storage::GetGamepad)()
{
	return gamepad;
}

void Storage::SetProcessedGamepad(Gamepad * newpad)
{
	processedGamepad = newpad;
}

Gamepad * __not_in_flash_func(Storage::GetProcessedGamepad)()
{
	return processedGamepad;
}
