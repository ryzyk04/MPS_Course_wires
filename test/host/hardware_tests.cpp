#include "Test.h"
#include "drivers/Board.h"
#include "drivers/Pins.h"
#include <avr/io.h>

int main()
{
    using namespace Wires::Hardware;
    try {
        run("wire inputs, both LED outputs and I2C pin configuration", [] {
            using namespace Wires::Pins;
            DDRC = 0xFF;
            PORTC = 0xFF;
            DDRB = (1 << PB2);
            PORTB = 0xFF;
            beginBoard();
            CHECK((DDRD & WIRES) == 0 && (PORTD & WIRES) == WIRES);
            CHECK((DDRB & LED_OUTPUTS) == LED_OUTPUTS && !(PORTB & LED_OUTPUTS));
            CHECK((DDRB & (1 << PB2)) && (PORTB & (1 << PB2)));
            CHECK((DDRC & 0x30) == 0 && (PORTC & 0x30) == 0);
            for (uint8_t mask = 0; mask < 32; ++mask) {
                PIND = (mask << PD3) | 7;
                CHECK(openWires() == mask);
            }
        });
        run("startup entropy uses free ADC inputs and UART prints padded seed", [] {
            using namespace Wires::Pins;
            ADCSRA.sampleBase = 100;
            const uint32_t first = randomStartupValue();
            CHECK(ADCSRA.conversions == 32);
            CHECK(!(DDRC & RANDOM_INPUTS) && !(PORTC & RANDOM_INPUTS));
            CHECK(ADCSRA.value == 0);
            ADCSRA.conversions = 0;
            ADCSRA.sampleBase = 101;
            CHECK(randomStartupValue() != first);
            UCSR0A |= (1 << UDRE0);
            debugRound(7, 1, 0);
            CHECK(std::string(UDR0.bytes.begin(), UDR0.bytes.end()) == "seed=0007 difficulty=1\r\n");
        });
        run("clock accounts for pending compare and preserves interrupts", [] {
            beginClock();
            CHECK(OCR0A == 249);
            TCNT0 = 25;
            CHECK(micros() == 100);
            TIFR0.raise(_BV(OCF0A));
            CHECK(millis() == 0 && micros() == 1100);
            SREG = 0;
            CHECK(millis() == 0 && SREG == 0);
        });
        std::cout << "Passed " << cases << " hardware groups, " << checks << " checks\n";
    } catch (const std::exception &error) {
        std::cerr << "FAIL " << error.what() << "\n";
        return 1;
    }
}
