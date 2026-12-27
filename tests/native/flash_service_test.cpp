#include "FlashPROM.h"
#include <array>
#include <cassert>
#include <cstdio>
#include <cstring>

std::array<uint8_t, 2 * 1024 * 1024> mockFlash;
static uint32_t now;
static unsigned erases, programs;
static bool locked, irqDisabled, failProgram;
unsigned get_core_num() { return 0; }
uint32_t get_absolute_time() { return now; }
uint32_t to_ms_since_boot(uint32_t t) { return t; }
void multicore_lockout_start_blocking() { assert(!locked); locked = true; }
void multicore_lockout_end_blocking() { assert(locked && !irqDisabled); locked = false; }
uint32_t save_and_disable_interrupts() { assert(locked && !irqDisabled); irqDisabled = true; return 7; }
void restore_interrupts(uint32_t saved) { assert(irqDisabled && saved == 7); irqDisabled = false; }
void flash_range_erase(uint32_t offset, size_t size) {
    assert(locked && irqDisabled && size == 4096);
    assert(offset == BridgeSettings::SlotOffset || offset == BridgeSettings::SlotOffset + 4096);
    memset(mockFlash.data() + offset, 0xFF, size); ++erases;
}
void flash_range_program(uint32_t offset, const uint8_t* data, size_t size) {
    assert(locked && irqDisabled && size == 512);
    for (size_t i = 0; i < (failProgram ? 100 : size); ++i) mockFlash[offset + i] &= data[i];
    ++programs;
}
int main() {
    using namespace BridgeSettings;
    mockFlash.fill(0xFF);
    // Original legacy region must never be changed by writes, retries or resets.
    memset(mockFlash.data() + 0x1F8000, 0xA5, LegacySize);
    FlashPROM flash; flash.start();
    Values value{}, loaded{};
    assert(!flash.load(loaded));
    value.hasCalibration = true; value.calibration[0] = 0x87; value.socdMode = 1;
    assert(flash.commit(value)); assert(erases == 0 && programs == 0);
    now = 49; assert(!flash.service()); assert(erases == 0);
    now = 50; assert(flash.service()); assert(erases == 1 && programs == 1);
    assert(flash.load(loaded) && loaded.calibration[0] == 0x87 && loaded.socdMode == 1);
    assert(flash.commit(value) && flash.service(true)); assert(erases == 1);
    // Cancel an unflushed edit back to active data without extra wear.
    value.socdMode = 2; assert(flash.commit(value));
    value.socdMode = 1; assert(flash.commit(value) && flash.service(true)); assert(erases == 1);
    // Coalesced commits retain only the latest snapshot.
    value.socdMode = 2; assert(flash.commit(value));
    value.socdMode = 3; assert(flash.commit(value));
    now += 50; failProgram = true;
    assert(!flash.service()); assert(erases == 2);
    assert(flash.load(loaded) && loaded.socdMode == 1);
    FlashPROM rebooted; rebooted.start();
    assert(rebooted.load(loaded) && loaded.socdMode == 1);
    failProgram = false;
    now += 999; assert(!flash.service()); assert(erases == 2);
    now += 1; assert(flash.service()); assert(erases == 3 && programs == 3);
    rebooted.start(); assert(rebooted.load(loaded) && loaded.socdMode == 3);
    // Alternate back into slot A and preserve calibration in both generations.
    value.socdMode = 4; assert(flash.commit(value) && flash.service(true));
    rebooted.start(); assert(rebooted.load(loaded) && loaded.socdMode == 4 && loaded.calibration[0] == 0x87);
    value.socdMode = 99; assert(!flash.commit(value));
    for (size_t i = 0x1F8000; i < mockFlash.size(); ++i) assert(mockFlash[i] == 0xA5);
    assert(!locked && !irqDisabled);
    puts("PASS: actual FlashPROM service deferral, coalescing, dedup, verify/retry, reboot recovery, legacy preservation");
}
