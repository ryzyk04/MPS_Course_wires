#include "MockBoard.h"
#include "drivers/Board.h"

namespace Wires {
namespace Hardware {

void debug(Diagnostic) {}
void debugRound(uint16_t, uint8_t, uint8_t) {}

bool showPixels(const uint8_t *data, uint8_t size)
{
    ++Mock::showCalls;
    Mock::pixels.assign(data, data + size);
    return Mock::showSuccess;
}

} // namespace Hardware
} // namespace Wires
