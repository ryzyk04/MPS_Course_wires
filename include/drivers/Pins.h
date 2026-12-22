#pragma once

#include <avr/io.h>
#include <stdint.h>

namespace Wires {
namespace Pins {

// D3–D7 — пять проводов, замыкающихся на GND.
constexpr uint8_t WIRES = (1 << PD3) | (1 << PD4) | (1 << PD5)
                        | (1 << PD6) | (1 << PD7);

// D8 — цветные пиксели проводов, D9 — индикатор состояния.
constexpr uint8_t WIRE_LEDS = (1 << PB0);
constexpr uint8_t STATUS_LED = (1 << PB1);
constexpr uint8_t LED_OUTPUTS = WIRE_LEDS | STATUS_LED;

// A0–A3 свободны на плате, A4 и A5 заняты шиной I²C.
constexpr uint8_t RANDOM_INPUTS = (1 << PC0) | (1 << PC1) | (1 << PC2) | (1 << PC3);
constexpr uint8_t TWI_PINS = (1 << PC4) | (1 << PC5);

} // namespace Pins
} // namespace Wires
