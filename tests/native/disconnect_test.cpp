#include <cassert>
#include <cstdint>
#include <cstdio>

struct Gamepad {
    bool hasAnalogTriggers = true, hasLeftAnalogStick = true, hasRightAnalogStick = true;
    bool stateCleared = false, hapticsCleared = false;
    void clearState() { stateCleared = true; }
    void clearRumbleState() { hapticsCleared = true; }
};
struct Storage {
    Gamepad input, processed;
    static Storage& getInstance() { static Storage instance; return instance; }
    Gamepad* GetGamepad() { return &input; }
    Gamepad* GetProcessedGamepad() { return &processed; }
};
struct Host {
    static unsigned shutdowns, deletions;
    virtual ~Host() { ++deletions; }
    void shutdown() { ++shutdowns; }
};
unsigned Host::shutdowns = 0, Host::deletions = 0;
struct GamepadUSBHostListener {
    Host* _controller_host = nullptr;
    uint8_t _controller_dev_addr = 0, _controller_instance = 0;
    void unmount(uint8_t);
};
#include "listener_unmount.h"
int main() {
    GamepadUSBHostListener listener;
    listener._controller_host = new Host;
    listener._controller_dev_addr = 1; listener._controller_instance = 2;
    listener.unmount(2);
    auto& storage = Storage::getInstance();
    assert(listener._controller_host && !storage.input.stateCleared && Host::shutdowns == 0);
    listener.unmount(1);
    assert(listener._controller_host == nullptr && listener._controller_dev_addr == 0 && listener._controller_instance == 0);
    assert(Host::shutdowns == 1 && Host::deletions == 1);
    assert(storage.input.stateCleared && storage.input.hapticsCleared && storage.processed.hapticsCleared);
    assert(!storage.input.hasAnalogTriggers && !storage.input.hasLeftAnalogStick && !storage.input.hasRightAnalogStick);
    listener.unmount(1);
    assert(Host::shutdowns == 1 && Host::deletions == 1);
    puts("PASS: actual listener unmount clears input capabilities and both haptics states, ignores unrelated devices");
}
