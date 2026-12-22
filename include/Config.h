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

// Пять пикселей на D8 и один отдельный пиксель на D9.
constexpr uint8_t WIRE_PIXEL_COUNT = 5;
constexpr uint8_t STATUS_PIXEL = WIRE_PIXEL_COUNT;
constexpr uint8_t LED_FRAME_BYTES = (WIRE_PIXEL_COUNT + 1) * 3;

static_assert(BLINK_MS > 0, "Blink interval must be positive");

#ifdef WIRES_STANDALONE
constexpr bool STANDALONE = true;
#else
constexpr bool STANDALONE = false;
#endif

} // namespace Config
} // namespace Wires
