#include "communication/PuzzleLink.h"
#include "drivers/Board.h"

namespace Wires {

// Автономный режим сам создаёт команду запуска с сидом и сложностью.
bool PuzzleLink::startStandalone(uint32_t randomValue)
{
    PuzzleBus::Frame frame;
    frame.operation = PuzzleBus::Operation::Generate;
    frame.status.type = PuzzleBus::PuzzleType::Wires;
    frame.status.round.id = 1;
    frame.status.round.seed = randomValue % 10000;
    frame.status.round.difficulty = (randomValue / 10000) % 3;
    return node_.receive(frame);
}

void PuzzleLink::update(uint32_t now, uint8_t openMask)
{
    // Получаем параметры раунда и генерируем задание.
    PuzzleBus::Command command;
    if (node_.takeCommand(command)) {
        if (command.operation == PuzzleBus::Operation::Generate) {
            const auto &round = command.round;
            if (game_.start(round.seed, Difficulty(round.difficulty), now, openMask)) {
                Hardware::debugRound(round.seed, round.difficulty, game_.puzzle().targetMask);
            }
        } else {
            game_.stop();
        }
    }

    // Обновляем входы и передаём готовность и результат в PuzzleBus.
    const State before = game_.state();
    const Result result = game_.update(now, openMask);
    if (before == State::WaitingForWires && game_.state() == State::Playing) {
        node_.ready();
        Hardware::debug(Hardware::Diagnostic::Ready);
    }
    if (result == Result::Failed) {
        node_.bigError();
    }
    if (result != Result::None) {
        const bool solved = result == Result::Solved;
        node_.finish(solved);
        Hardware::debug(solved ? Hardware::Diagnostic::Solved : Hardware::Diagnostic::Failed);
    }
}

} // namespace Wires
