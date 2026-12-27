/* SPDX-License-Identifier: MIT */
#include "FlashPROM.h"

#include "hardware/flash.h"
#include "hardware/sync.h"
#include "pico/multicore.h"
#include "pico/time.h"
#include <cassert>
#include <cstring>

namespace {
const uint8_t* slot(int index) {
    return reinterpret_cast<const uint8_t*>(XIP_BASE + BridgeSettings::SlotOffset +
                                             index * BridgeSettings::SectorSize);
}
// SDK flash routines restore XIP before returning. Neither IRQ handlers nor the
// other core may execute while the external flash is busy.
void __no_inline_not_in_flash_func(writeRecord)(int index, const uint8_t* bytes) {
    multicore_lockout_start_blocking();
    const uint32_t irq = save_and_disable_interrupts();
    const uint32_t offset = BridgeSettings::SlotOffset + index * BridgeSettings::SectorSize;
    flash_range_erase(offset, BridgeSettings::SectorSize);
    flash_range_program(offset, bytes, BridgeSettings::RecordSize);
    restore_interrupts(irq);
    multicore_lockout_end_blocking();
}
}

void FlashPROM::start() {
    BridgeSettings::Values values;
    uint32_t a = 0, b = 0;
    const bool validA = BridgeSettings::decode(slot(0), values, a);
    const bool validB = BridgeSettings::decode(slot(1), values, b);
    activeSlot = validB && (!validA || BridgeSettings::newer(b, a)) ? 1 : validA ? 0 : -1;
    generation = activeSlot == 1 ? b : activeSlot == 0 ? a : 0;
    dirty = false;
}

bool FlashPROM::load(BridgeSettings::Values& values) const {
    uint32_t ignored;
    return activeSlot >= 0 && BridgeSettings::decode(slot(activeSlot), values, ignored);
}

bool FlashPROM::commit(const BridgeSettings::Values& values) {
    assert(get_core_num() == 0);
    if (get_core_num() != 0 || !BridgeSettings::valid(values)) return false;
    BridgeSettings::encode(pending, values, generation + 1);
    // Compare the encoded payload rather than generation/CRC. Cancelling a queued
    // change back to the active value must not create an unnecessary erase.
    if (activeSlot >= 0 && memcmp(pending + BridgeSettings::HeaderSize,
        slot(activeSlot) + BridgeSettings::HeaderSize,
        BridgeSettings::RecordSize - BridgeSettings::HeaderSize) == 0) {
        dirty = false;
        return true;
    }
    dirty = true;
    dueMs = to_ms_since_boot(get_absolute_time()) + 50;
    return true; // queued, NOT a promise that flash has already been programmed
}

bool __not_in_flash_func(FlashPROM::service)(bool force) {
    assert(get_core_num() == 0);
    if (!dirty) return true;
    const uint32_t now = to_ms_since_boot(get_absolute_time());
    if (!force && int32_t(now - dueMs) < 0) return false;
    // Called only after Core1 has installed its lockout IRQ handler.
    const int target = activeSlot == 0 ? 1 : 0;
    writeRecord(target, pending);
    BridgeSettings::Values checked;
    uint32_t next;
    if (memcmp(slot(target), pending, sizeof(pending)) != 0 ||
        !BridgeSettings::decode(slot(target), checked, next)) {
        dueMs = to_ms_since_boot(get_absolute_time()) + 1000;
        return false; // retain RAM snapshot and retry; previous sector stays valid
    }
    activeSlot = target;
    generation = next;
    dirty = false;
    return true;
}
