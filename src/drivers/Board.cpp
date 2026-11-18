#include "drivers/Board.h"
#include "Config.h"

#include <avr/io.h>
#include <avr/pgmspace.h>
namespace {

void character(char value)
{
    while (!(UCSR0A & _BV(UDRE0))) {}
    UDR0 = value;
}

void flashText(const char *text)
{
    char value;
    while ((value = char(pgm_read_byte(text++)))) {
        character(value);
    }
}

void number(uint16_t value)
{
    char digits[6];
    uint8_t position = 5;
    digits[position] = 0;
    do {
        digits[--position] = char('0' + value % 10);
        value /= 10;
    } while (value);
    while (digits[position]) {
        character(digits[position++]);
    }
}

} // namespace

namespace Wires {
namespace Hardware {

void beginBoard()
{
    DDRD &= uint8_t(~0xF8); // D3..D7, замкнутый провод соединяет вход с GND.
    PORTD |= 0xF8;
    DDRB |= _BV(PB0); // D8 LEDs.
    PORTB &= uint8_t(~_BV(PB0));
    DDRC &= uint8_t(~(_BV(PC4) | _BV(PC5))); // A4 SDA, A5 SCL.
    PORTC &= uint8_t(~(_BV(PC4) | _BV(PC5))); // Подтяжки на шине.

    UCSR0A = _BV(U2X0);
    UBRR0H = 0;
    UBRR0L = 16; // USB debug, 115200 8N1.
    UCSR0B = _BV(TXEN0);
    UCSR0C = _BV(UCSZ01) | _BV(UCSZ00);
}

uint8_t openWires()
{
    return uint8_t(PIND >> 3) & 0x1F;
}

void debug(Diagnostic event)
{
    switch (event) {
        case Diagnostic::Startup: flashText(PSTR("WIRES AVR: I2C slave SDA=A4 SCL=A5\r\n")); break;
        case Diagnostic::Ready: flashText(PSTR("READY\r\n")); break;
        case Diagnostic::Solved: flashText(PSTR("SOLVED\r\n")); break;
        case Diagnostic::Failed: flashText(PSTR("FAILED\r\n")); break;
        case Diagnostic::BusError: flashText(PSTR("I2C INIT FAILED\r\n")); break;
    }
}

void debugRound(uint16_t seed, uint8_t difficulty, uint8_t targets)
{
    flashText(PSTR("Seed: "));
    number(seed);
    flashText(PSTR(" level: "));
    number(difficulty);
    if (Config::DEBUG_SOLUTION) {
        flashText(PSTR(" targets: "));
        for (uint8_t position = 0; position < 5; ++position) {
            if (targets & (1U << position)) {
                number(position + 1);
                character(' ');
            }
        }
    }
    flashText(PSTR("\r\n"));
}

} // namespace Hardware
} // namespace Wires
