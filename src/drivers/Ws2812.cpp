#include "drivers/Board.h"
#include "drivers/Pins.h"
#include "Config.h"

#include <avr/io.h>
#include <avr/interrupt.h>

static_assert(F_CPU == 16000000UL, "WS2812 cycle timing requires 16 MHz");

namespace {

// 20 тактов на бит при 16 МГц. HIGH занимает 5 тактов для 0 и 11 для 1.
// Последние 8 тактов каждого байта используются для загрузки следующего.
#define PIXEL_BIT(bit) \
    "out %[port], %[high]\n\t" \
    "nop\n\tnop\n\tnop\n\t" \
    "sbrs %[value], " #bit "\n\t" \
    "out %[port], %[low]\n\t" \
    "nop\n\tnop\n\tnop\n\tnop\n\tnop\n\t" \
    "out %[port], %[low]\n\t"

#define PIXEL_PADDING "nop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop\n\t"

void transmit(const uint8_t *data, uint8_t remaining, uint8_t pinMask)
{
    uint8_t value;
    const uint8_t low = PORTB & uint8_t(~pinMask);
    const uint8_t high = low | pinMask;

    asm volatile(
        "ld %[value], Z+\n\t"
        "1:\n\t"
        PIXEL_BIT(7) PIXEL_PADDING
        PIXEL_BIT(6) PIXEL_PADDING
        PIXEL_BIT(5) PIXEL_PADDING
        PIXEL_BIT(4) PIXEL_PADDING
        PIXEL_BIT(3) PIXEL_PADDING
        PIXEL_BIT(2) PIXEL_PADDING
        PIXEL_BIT(1) PIXEL_PADDING
        PIXEL_BIT(0)
        "nop\n\tnop\n\t"
        "dec %[remaining]\n\t"
        "breq 2f\n\t"
        "ld %[value], Z+\n\t"
        "rjmp 1b\n\t"
        "2:\n\t"
        : [data] "+&z" (data), [remaining] "+&r" (remaining),
          [value] "=&r" (value)
        : [port] "I" (_SFR_IO_ADDR(PORTB)),
          [high] "r" (high), [low] "r" (low)
        : "memory", "cc"
    );
}

#undef PIXEL_BIT
#undef PIXEL_PADDING

} // namespace

namespace Wires {
namespace Hardware {

bool showPixels(const uint8_t *data, uint8_t size)
{
    static uint32_t lastAttempt = 0;
    if (!data || size != Config::LED_FRAME_BYTES ||
        uint32_t(micros() - lastAttempt) < Config::LED_RESET_US) {
        return false;
    }

    const uint8_t saved = SREG;
    cli();

    // При адресованной транзакции TWI аппаратно удерживает SCL до ISR.
    // Первые пять пикселей идут на D8, последний — на D9.
    constexpr uint8_t WIRE_BYTES = Config::WIRE_PIXEL_COUNT * 3;
    transmit(data, WIRE_BYTES, Pins::WIRE_LEDS);
    transmit(data + WIRE_BYTES, 3, Pins::STATUS_LED);
    PORTB &= uint8_t(~Pins::LED_OUTPUTS);
    SREG = saved;
    lastAttempt = micros();
    return true;
}

} // namespace Hardware
} // namespace Wires
