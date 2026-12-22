#pragma once

#include <stddef.h>
#include <stdint.h>

namespace Wires {
namespace Hardware {

enum class Diagnostic : uint8_t {
    Startup, Ready, Solved, Failed, BusError
};

// ATmega328P, 16 МГц. GPIO, TWI и аппаратный USART для USB.
void beginBoard();
uint8_t openWires();
uint32_t randomStartupValue();
void debug(Diagnostic event);
void debugRound(uint16_t seed, uint8_t difficulty, uint8_t targets);

// Timer0 даёт миллисекунды и микросекунды с учётом ожидающего прерывания.
void beginClock();
uint32_t millis();
uint32_t micros();

// Возвращает false, пока не истекла пауза сброса WS2812.
bool showPixels(const uint8_t *grb, uint8_t size);

} // namespace Hardware
} // namespace Wires
