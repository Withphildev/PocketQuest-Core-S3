#include "CoreS3SDK.h"

#include <Arduino.h>
#include <LittleFS.h>
#include <SD.h>
#include <SPI.h>

namespace cores3 {
namespace {

constexpr std::uint32_t gamepadBusHz = 100000;
constexpr std::uint32_t pollIntervalMs = 8;
constexpr int sdSck = 36;
constexpr int sdMiso = 35;
constexpr int sdMosi = 37;
constexpr int sdChipSelect = 4;
constexpr std::uint32_t sdBusHz = 20000000;

}  // namespace

void Device::begin(const Config& config) {
    if (initialized_) return;

    auto settings = M5.config();
    settings.internal_spk = true;
    M5.begin(settings);
    display().setRotation(config.rotation);
    display().setBrightness(config.brightness);
    speaker().setVolume(config.speakerVolume);
    gamepadAddress_ = config.gamepadAddress;
    lastPollMs_ = millis() - pollIntervalMs;
    initialized_ = true;
}

void Device::update() {
    gamepad_.pressedMask = 0;
    gamepad_.releasedMask = 0;
    if (!initialized_) return;

    M5.update();
    const auto now = static_cast<std::uint32_t>(millis());
    if (now - lastPollMs_ < pollIntervalMs) return;
    lastPollMs_ = now;

    std::uint8_t activeLow = 0xFF;
    const auto& bus = M5.In_I2C;
    const bool readOk = bus.isEnabled() && gamepadAddress_ >= 0x08 && gamepadAddress_ <= 0x77
        && m5gfx::i2c::transactionRead(bus.getPort(), gamepadAddress_, &activeLow, 1, gamepadBusHz)
               .has_value();

    const auto held = readOk ? static_cast<std::uint8_t>(~activeLow) : std::uint8_t{0};
    gamepad_.pressedMask = readOk && gamepad_.connected ? held & ~gamepad_.heldMask : 0;
    gamepad_.releasedMask = gamepad_.heldMask & ~held;
    gamepad_.heldMask = held;
    gamepad_.connected = readOk;
}

fs::FS* Device::mountInternalFlash() {
    if (!initialized_) return nullptr;
    if (!flashMounted_) flashMounted_ = LittleFS.begin(false);
    return flashMounted_ ? &LittleFS : nullptr;
}

fs::FS* Device::mountMicroSD() {
    if (!initialized_) return nullptr;
    if (!sdMounted_) {
        // The display and slot share pins. Mount outside display write transactions.
        SPI.begin(sdSck, sdMiso, sdMosi, sdChipSelect);
        sdMounted_ = SD.begin(sdChipSelect, SPI, sdBusHz);
    }
    return sdMounted_ ? &SD : nullptr;
}

void Device::unmountMicroSD() {
    if (!sdMounted_) return;
    SD.end();
    sdMounted_ = false;
}

std::uint64_t Device::microSDCapacityBytes() const {
    return sdMounted_ ? SD.cardSize() : 0;
}

}  // namespace cores3
