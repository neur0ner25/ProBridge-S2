/* SPDX-License-Identifier: MIT */
#pragma once

#include "settings_format.h"

// Main-loop-only flash service. commit() queues a RAM snapshot; no IRQ writes.
class FlashPROM {
public:
    void start();
    bool load(BridgeSettings::Values& values) const;
    bool commit(const BridgeSettings::Values& values);
    bool service(bool force = false);
private:
    alignas(4) uint8_t pending[BridgeSettings::RecordSize]{};
    int activeSlot = -1;
    uint32_t generation = 0;
    uint32_t dueMs = 0;
    bool dirty = false;
};
inline FlashPROM EEPROM;
