#pragma once

#include "game/Game.h"
#include <PuzzleBus/Node.h>

namespace Wires {

class PuzzleLink {
public:
    PuzzleLink(Game &game, PuzzleBus::PuzzleNode &node) : game_(game), node_(node) {}
    bool startStandalone(uint32_t randomValue);
    void update(uint32_t now, uint8_t openMask);

private:
    Game &game_;
    PuzzleBus::PuzzleNode &node_;
};

} // namespace Wires
