#include "drivers/Board.h"

#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/atomic.h>

static_assert(F_CPU == 16000000UL, "Clock and LED timings require 16 MHz");

namespace {
// Timer0: 16 МГц / 64 = 250000 отсчётов в секунду.
constexpr uint8_t COMPARE_VALUE = 249;
constexpr uint8_t TICK_US = 4;
volatile uint32_t ticks = 0;
}

ISR(TIMER0_COMPA_vect)
{
    ++ticks;
}

namespace Wires {
namespace Hardware {

void beginClock()
{
    // Режим CTC: прерывание сравнения каждую миллисекунду.
    TCCR0A = (1 << WGM01);
    TCCR0B = (1 << CS01) | (1 << CS00);
    TCNT0 = 0;
    OCR0A = COMPARE_VALUE;
    TIFR0 = (1 << OCF0A);
    TIMSK0 = (1 << OCIE0A);
}

uint32_t millis()
{
    // 32-битный счётчик читаем атомарно на 8-битном AVR.
    uint32_t value;
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        value = ticks;
    }
    return value;
}

uint32_t micros()
{
    uint32_t milliseconds;
    uint8_t fraction;
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        milliseconds = ticks;
        fraction = TCNT0;
        // Учитываем сравнение, если его прерывание ещё не обработано.
        if (TIFR0 & (1 << OCF0A)) {
            ++milliseconds;
            fraction = TCNT0;
        }
    }
    return milliseconds * 1000UL + uint32_t(fraction) * TICK_US;
}

} // namespace Hardware
} // namespace Wires
