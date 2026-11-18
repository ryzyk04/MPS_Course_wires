#include "Test.h"
#include "drivers/Board.h"
#include <avr/io.h>

int main()
{
    using namespace Wires::Hardware;
    try {
        run("wire inputs, LED output and I2C pin configuration", [] {
            DDRC = 0xFF;
            PORTC = 0xFF;
            beginBoard();
            CHECK((DDRD & 0xF8) == 0 && (PORTD & 0xF8) == 0xF8);
            CHECK((DDRB & _BV(PB0)) && !(PORTB & _BV(PB0)));
            CHECK((DDRC & 0x30) == 0 && (PORTC & 0x30) == 0);
            PIND = 0xA8;
            CHECK(openWires() == 0x15);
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
