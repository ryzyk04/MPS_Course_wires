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

    // Настраиваем GPIO, UART и системный таймер.
    Hardware::beginBoard();
    Hardware::beginClock();
    if (!Config::STANDALONE && !bus.begin(Config::I2C_ADDRESS)) {
        Hardware::debug(Hardware::Diagnostic::BusError);
        return 1;
    }
    sei();
    Hardware::debug(Hardware::Diagnostic::Startup);

    // При автономном запуске параметры выбираются из шума свободных входов АЦП.
    if (Config::STANDALONE) {
        link.startStandalone(Hardware::randomStartupValue());
    }

    // Основной цикл обслуживает связь, провода и светодиоды.
    for (;;) {
        if (!Config::STANDALONE) {
            bus.update();
        }
        link.update(Hardware::millis(), Hardware::openWires());
        if (!Config::STANDALONE) {
            bus.update();
        }
        display.update(game, Hardware::millis());
    }
}
