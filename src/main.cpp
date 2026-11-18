#include <avr/interrupt.h>
#include <PuzzleBus/AvrTwi.h>

#include "Config.h"
#include "drivers/Board.h"
#include "game/Display.h"
#include "communication/PuzzleLink.h"

int main()
{
    using namespace Wires;

    Game game;
    Display display;
    PuzzleBus::PuzzleNode node(PuzzleBus::PuzzleType::Wires);
    PuzzleBus::AvrTwiNode bus(node);
    PuzzleLink link(game, node);

    Hardware::beginBoard();
    Hardware::beginClock();
    if (!bus.begin(Config::I2C_ADDRESS)) {
        Hardware::debug(Hardware::Diagnostic::BusError);
        return 1;
    }
    sei();
    Hardware::debug(Hardware::Diagnostic::Startup);

    for (;;) {
        bus.update();
        link.update(Hardware::millis(), Hardware::openWires());
        bus.update();
        display.update(game, Hardware::millis());
    }
}
