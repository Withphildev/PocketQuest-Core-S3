#pragma once

#include <FS.h>
#include <M5Unified.h>
#include <cstdint>

namespace cores3 {

enum class Button : std::uint8_t {
    Up = 0x01, Down = 0x02, Left = 0x04, Right = 0x08,
    A = 0x10, B = 0x20, Select = 0x40, Start = 0x80
};

struct GamepadState {
    std::uint8_t heldMask = 0;
    std::uint8_t pressedMask = 0;
    std::uint8_t releasedMask = 0;
    bool connected = false;

    bool held(Button button) const { return heldMask & static_cast<std::uint8_t>(button); }
    bool pressed(Button button) const { return pressedMask & static_cast<std::uint8_t>(button); }
    bool released(Button button) const { return releasedMask & static_cast<std::uint8_t>(button); }
};

struct Config {
    std::uint8_t rotation = 1;
    std::uint8_t brightness = 96;
    std::uint8_t speakerVolume = 64;
    std::uint8_t gamepadAddress = 0x08;
};

class Device {
public:
    Device() = default;
    Device(const Device&) = delete;
    Device& operator=(const Device&) = delete;

    void begin(const Config& config = {});
    void update();

    const GamepadState& gamepad() const { return gamepad_; }
    const m5::Touch_Class& touch() const { return M5.Touch; }
    M5GFX& display() const { return M5.Display; }
    m5::Speaker_Class& speaker() const { return M5.Speaker; }

    // Returns nullptr when unavailable. Internal flash never auto-formats.
    fs::FS* mountInternalFlash();
    fs::FS* mountMicroSD();
    void unmountMicroSD();
    std::uint64_t microSDCapacityBytes() const;

private:
    GamepadState gamepad_;
    std::uint32_t lastPollMs_ = 0;
    std::uint8_t gamepadAddress_ = 0x08;
    bool initialized_ = false;
    bool flashMounted_ = false;
    bool sdMounted_ = false;
};

}  // namespace cores3
