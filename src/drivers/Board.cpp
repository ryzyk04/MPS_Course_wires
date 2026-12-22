#include "drivers/Board.h"
#include "drivers/Pins.h"
#include "Config.h"

#include <avr/io.h>
#include <avr/pgmspace.h>
namespace {

void character(char value)
{
    while (!(UCSR0A & (1 << UDRE0))) {}
    UDR0 = value;
}

void flashText(const char *text)
{
    char value;
    while ((value = char(pgm_read_byte(text++)))) {
        character(value);
    }
}

} // namespace

namespace Wires {
namespace Hardware {

void beginBoard()
{
    // Провода D3–D7: входы с внутренней подтяжкой к питанию.
    DDRD &= ~Pins::WIRES;
    PORTD |= Pins::WIRES;

    // Светодиоды D8 и D9: выходы, начальный уровень LOW.
    PORTB &= ~Pins::LED_OUTPUTS;
    DDRB |= Pins::LED_OUTPUTS;

    // I²C на A4 и A5: входы с внешними подтяжками на шине.
    DDRC &= ~Pins::TWI_PINS;
    PORTC &= ~Pins::TWI_PINS;

    // USART: передача в USB Serial Monitor, 115200 бод, 8N1.
    UCSR0A = (1 << U2X0);
    UBRR0H = 0;
    UBRR0L = 16;
    UCSR0B = (1 << TXEN0);
    UCSR0C = (1 << UCSZ01) | (1 << UCSZ00);
}

uint8_t openWires()
{
    // Единица в маске означает разомкнутый провод.
    return (PIND & Pins::WIRES) >> PD3;
}

uint32_t randomStartupValue()
{
    // Читаем шум свободных аналоговых входов A0–A3.
    DDRC &= ~Pins::RANDOM_INPUTS;
    PORTC &= ~Pins::RANDOM_INPUTS;
    ADCSRA = (1 << ADEN) | (1 << ADPS2) | (1 << ADPS1) | (1 << ADPS0);

    // Смешиваем отсчёты АЦП и таймера в 32-битное значение.
    uint32_t randomValue = 2166136261UL;
    for (uint8_t sample = 0; sample < 32; ++sample) {
        ADMUX = (1 << REFS0) | (sample % 4);
        ADCSRA |= (1 << ADSC);
        while (ADCSRA & (1 << ADSC)) {}
        randomValue ^= (uint32_t(ADC) << 8) | TCNT0;
        randomValue *= 16777619UL;
    }

    ADCSRA = 0;
    return randomValue;
}

void debug(Diagnostic event)
{
    switch (event) {
        case Diagnostic::Startup:
            if (Config::STANDALONE) {
                flashText(PSTR("WIRES AVR: standalone\r\n"));
            } else {
                flashText(PSTR("WIRES AVR: I2C slave SDA=A4 SCL=A5\r\n"));
            }
            break;
        case Diagnostic::Ready: flashText(PSTR("READY\r\n")); break;
        case Diagnostic::Solved: flashText(PSTR("SOLVED\r\n")); break;
        case Diagnostic::Failed: flashText(PSTR("FAILED\r\n")); break;
        case Diagnostic::BusError: flashText(PSTR("I2C INIT FAILED\r\n")); break;
    }
}

void debugRound(uint16_t seed, uint8_t difficulty, uint8_t targets)
{
    // Сид всегда содержит четыре цифры, включая ведущие нули.
    flashText(PSTR("seed="));
    for (uint16_t place = 1000; place > 0; place /= 10) {
        character('0' + (seed / place) % 10);
    }
    flashText(PSTR(" difficulty="));
    character('0' + difficulty);
    if (Config::DEBUG_SOLUTION) {
        flashText(PSTR(" targets: "));
        for (uint8_t position = 0; position < 5; ++position) {
            if (targets & (1U << position)) {
                character('1' + position);
                character(' ');
            }
        }
    }
    flashText(PSTR("\r\n"));
}

} // namespace Hardware
} // namespace Wires
