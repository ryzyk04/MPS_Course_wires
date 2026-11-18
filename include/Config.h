#pragma once

#include <stdint.h>

namespace Wires {
namespace Config {

// Игровые задержки и яркость.
constexpr uint16_t WIRE_DEBOUNCE_MS = 40;
constexpr uint16_t READY_MS = 150;
constexpr uint16_t BLINK_MS = 400;
constexpr uint8_t STRIP_BRIGHTNESS = 40;
constexpr uint8_t STATUS_BRIGHTNESS = 30;
constexpr bool DEBUG_SOLUTION = false;

constexpr uint8_t I2C_ADDRESS = 0x10;
constexpr uint16_t LED_RESET_US = 300;

constexpr uint8_t STATUS_PIXEL = 6;
constexpr uint8_t DIFFICULTY_PIXEL = 7;

static_assert(BLINK_MS > 0, "Blink interval must be positive");
static_assert(STATUS_PIXEL >= 6 && STATUS_PIXEL < 8 &&
              DIFFICULTY_PIXEL >= 6 && DIFFICULTY_PIXEL < 8 &&
              STATUS_PIXEL != DIFFICULTY_PIXEL,
              "Status and difficulty must use distinct pixels 7 and 8");

} // namespace Config
} // namespace Wires
