#include <stdint.h>
#include <algorithm>
#include <cstring>
#include <iostream>

#include "Test.h"
#include "MockBoard.h"
#include "Config.h"
#include "game/Game.h"
#include "game/Display.h"
#include "communication/PuzzleLink.h"
#include <PuzzleBus/AvrTwi.h>
#include <avr/io.h>
#include <util/twi.h>

using namespace Wires;

namespace {

void makeReady(Game &game, uint16_t seed = 42, Difficulty difficulty = EASY)
{
    CHECK(game.start(seed, difficulty, 0, 0));
    CHECK(game.update(0, 0) == Result::None);
    game.update(Config::READY_MS - 1, 0);
    CHECK(game.state() == State::WaitingForWires);
    game.update(Config::READY_MS, 0);
    CHECK(game.state() == State::Playing);
}

Result cut(Game &game, uint8_t mask, uint32_t now)
{
    game.update(now, mask);
    return game.update(now + Config::WIRE_DEBOUNCE_MS, mask);
}

uint8_t firstBit(uint8_t mask)
{
    return uint8_t(mask & uint8_t(-mask));
}

void logicTests()
{
    run("generation matches AVR random sequence and preserves output on invalid input", [] {
        struct Expected {
            uint16_t seed;
            uint8_t count, mask;
            uint8_t colors[5];
        };
        const Expected expected[] = {
            {0, 4, 27, {8, 6, 8, 8, 0}},
            {1, 4, 15, {7, 3, 6, 6, 0}},
            {42, 3, 28, {2, 4, 0, 0, 0}},
            {1234, 5, 31, {7, 8, 6, 6, 0}},
            {9999, 5, 31, {6, 4, 6, 2, 6}}
        };
        for (const Expected &entry : expected) {
            Puzzle puzzle;
            CHECK(generatePuzzle(entry.seed, EASY, puzzle));
            CHECK(puzzle.count == entry.count);
            CHECK(puzzle.activeMask == entry.mask);
            for (uint8_t index = 0; index < entry.count; ++index) {
                CHECK(puzzle.colors[index] == entry.colors[index]);
            }
            const Puzzle before = puzzle;
            CHECK(!generatePuzzle(10000, EASY, puzzle));
            CHECK(!generatePuzzle(0, Difficulty(255), puzzle));
            CHECK(std::memcmp(&puzzle, &before, sizeof(Puzzle)) == 0);
        }
    });

    run("all 30000 seed and difficulty combinations are deterministic", [] {
        for (uint8_t difficulty = 0; difficulty < 3; ++difficulty) {
            for (uint16_t seed = 0; seed <= 9999; ++seed) {
                Puzzle first, second;
                CHECK(generatePuzzle(seed, Difficulty(difficulty), first));
                CHECK(generatePuzzle(seed, Difficulty(difficulty), second));
                CHECK(first.count >= 3 && first.count <= 5);
                CHECK(first.activeMask == second.activeMask);
                CHECK(first.targetMask == second.targetMask);
                CHECK(first.targetMask != 0);
                CHECK(!(first.targetMask & uint8_t(~first.activeMask)));
                CHECK(__builtin_popcount(unsigned(first.targetMask)) <= 2);
                for (uint8_t index = 0; index < first.count; ++index) {
                    CHECK(first.colors[index] == second.colors[index]);
                }
            }
        }
    });

    run("2082024 layouts match fingerprints captured from the original rules", [] {
        struct Expected { uint8_t difficulty; uint16_t seed; uint64_t hash; };
        const Expected expected[] = {
            {0,0,14553892786399554001ULL}, {0,1234,16850913193013655747ULL},
            {0,9876,994132309882401443ULL}, {0,2357,6994243124478585070ULL},
            {0,4173,8346988581162835846ULL}, {0,6098,14553892786399554001ULL},
            {0,1111,6994243124478585070ULL}, {1,0,14242276687577165817ULL},
            {1,1234,15660193863003659089ULL}, {1,9876,9791349094001917241ULL},
            {1,2357,15986289176551118085ULL}, {1,4173,5718536825725166889ULL},
            {1,6098,17821627381138963549ULL}, {1,1111,4896155768670276749ULL},
            {2,0,16875183680783941791ULL}, {2,1234,11669036222040726737ULL},
            {2,9876,6679910096474310853ULL}, {2,2357,13387601340201012788ULL},
            {2,4173,13436726337059673804ULL}, {2,6098,6369464388478908195ULL},
            {2,1111,4545311114893593734ULL}
        };
        for (const Expected &entry : expected) {
            Puzzle puzzle;
            puzzle.seed = entry.seed;
            puzzle.difficulty = Difficulty(entry.difficulty);
            uint16_t seed = entry.seed;
            for (int index = 3; index >= 0; --index) {
                puzzle.digits[index] = seed % 10;
                seed /= 10;
            }
            uint64_t hash = 1469598103934665603ULL;
            uint32_t cases = 0;
            for (uint8_t mask = 1; mask < 32; ++mask) {
                const uint8_t count = uint8_t(__builtin_popcount(unsigned(mask)));
                if (count < 3) {
                    continue;
                }
                puzzle.activeMask = mask;
                puzzle.count = count;
                uint8_t active = 0;
                for (uint8_t position = 0; position < 5; ++position) {
                    if (mask & wireBit(position)) {
                        puzzle.positions[active++] = position;
                    }
                }
                uint32_t layouts = 1;
                for (uint8_t index = 0; index < count; ++index) { layouts *= COLOR_COUNT; }
                for (uint32_t layout = 0; layout < layouts; ++layout) {
                    uint32_t value = layout;
                    for (uint8_t index = 0; index < count; ++index) {
                        puzzle.colors[index] = uint8_t(value % COLOR_COUNT);
                        value /= COLOR_COUNT;
                    }
                    const uint8_t result = chooseTargets(puzzle);
                    CHECK(result != 0 && !(result & uint8_t(~mask)));
                    CHECK(__builtin_popcount(unsigned(result)) <= 2);
                    hash ^= result;
                    hash *= 1099511628211ULL;
                    ++cases;
                }
            }
            CHECK(cases == 99144);
            CHECK(hash == entry.hash);
        }
    });

    run("game startup readiness debounce outcome priority and terminal states", [] {
        Game game;
        CHECK(game.state() == State::WaitingForCommand);
        CHECK(game.update(1000, 31) == Result::None);
        CHECK(game.start(42, EASY, 0, 31));
        game.update(1000, 31);
        CHECK(game.state() == State::WaitingForWires);
        game.update(1100, 0);
        game.update(1249, 0);
        CHECK(game.state() == State::WaitingForWires);
        game.update(1250, 0);
        CHECK(game.state() == State::Playing);

        const uint8_t targets = game.puzzle().targetMask;
        CHECK(cut(game, targets, 1400) == Result::Solved);
        CHECK(game.update(2000, 31) == Result::None);
        CHECK(game.state() == State::Solved);

        makeReady(game);
        const uint8_t forbidden = firstBit(game.puzzle().activeMask &
                                          uint8_t(~game.puzzle().targetMask));
        CHECK(forbidden != 0);
        CHECK(cut(game, forbidden | game.puzzle().targetMask, 300) == Result::Failed);
        CHECK(game.update(1000, 0) == Result::None);
        CHECK(game.state() == State::Failed);
    });

    run("game bounce inactive cuts and pending forbidden cut", [] {
        Game game;
        makeReady(game);
        game.update(200, game.puzzle().targetMask);
        game.update(239, 0);
        game.update(300, 0);
        CHECK(game.cutMask() == 0);

        const uint8_t inactive = uint8_t(~game.puzzle().activeMask) & 31;
        CHECK(cut(game, inactive, 400) == Result::None);
        CHECK(game.cutMask() == 0);

        const uint8_t forbidden = firstBit(game.puzzle().activeMask &
                                          uint8_t(~game.puzzle().targetMask));
        game.update(500, game.puzzle().targetMask);
        game.update(530, game.puzzle().targetMask | forbidden);
        CHECK(game.update(540, game.puzzle().targetMask | forbidden) == Result::None);
        CHECK(game.update(570, game.puzzle().targetMask | forbidden) == Result::Failed);
    });

    run("game two-wire solutions work in either order and time wraps", [] {
        uint16_t seed = 0;
        Puzzle puzzle;
        do {
            CHECK(generatePuzzle(seed++, EASY, puzzle));
        } while (__builtin_popcount(unsigned(puzzle.targetMask)) != 2);

        for (bool reverse : {false, true}) {
            Game game;
            makeReady(game, seed - 1);
            const uint8_t first = firstBit(game.puzzle().targetMask);
            const uint8_t second = game.puzzle().targetMask ^ first;
            CHECK(cut(game, reverse ? second : first, 200) == Result::None);
            CHECK(cut(game, first | second, 300) == Result::Solved);
        }

        Game game;
        CHECK(game.start(42, EASY, UINT32_MAX - 74, 0));
        game.update(UINT32_MAX - 74, 0);
        game.update(74, 0);
        CHECK(game.state() == State::WaitingForWires);
        game.update(75, 0);
        CHECK(game.state() == State::Playing);
        CHECK(cut(game, game.puzzle().targetMask, UINT32_MAX - 19) == Result::Solved);
    });
}

void interrupt(uint8_t status)
{
    TWSR = status;
    PuzzleBus::AvrTwiNode::handleInterrupt();
}

void writeCommand(const PuzzleBus::Frame &frame)
{
    uint8_t bytes[PuzzleBus::FRAME_SIZE];
    CHECK(PuzzleBus::encode(frame, bytes, sizeof(bytes)));
    interrupt(TW_SR_SLA_ACK);
    for (uint8_t byte : bytes) {
        TWDR = byte;
        interrupt(TW_SR_DATA_ACK);
    }
    interrupt(TW_SR_STOP);
}

PuzzleBus::Status readStatus()
{
    uint8_t bytes[PuzzleBus::FRAME_SIZE];
    interrupt(TW_ST_SLA_ACK);
    for (size_t index = 0; index < sizeof(bytes); ++index) {
        bytes[index] = TWDR;
        if (index + 1 < sizeof(bytes)) {
            interrupt(TW_ST_DATA_ACK);
        }
    }
    interrupt(TW_ST_DATA_NACK);
    PuzzleBus::Frame frame;
    CHECK(PuzzleBus::decode(bytes, sizeof(bytes), frame) == PuzzleBus::DecodeResult::Ok);
    CHECK(frame.operation == PuzzleBus::Operation::Status);
    return frame.status;
}

void busTests()
{
    using PuzzleBus::Operation;
    using PuzzleBus::PuzzleType;
    using BusState = PuzzleBus::State;
    run("standalone generates a local round without I2C", [] {
        for (uint8_t difficulty = 0; difficulty < 3; ++difficulty) {
            Game game;
            PuzzleBus::PuzzleNode node(PuzzleType::Wires);
            PuzzleLink link(game, node);
            CHECK(link.startStandalone(uint32_t(difficulty) * 10000 + 42 + difficulty));
            link.update(0, 0);
            CHECK(node.status().state == BusState::Preparing);
            CHECK(game.puzzle().seed == 42 + difficulty);
            CHECK(game.puzzle().difficulty == difficulty);
            link.update(Config::READY_MS, 0);
            CHECK(node.status().state == BusState::Playing);
            const uint8_t targets = game.puzzle().targetMask;
            link.update(200, targets);
            link.update(200 + Config::WIRE_DEBOUNCE_MS, targets);
            CHECK(node.status().state == BusState::Solved);
        }
    });
    run("I2C node reports physical readiness, results and handles repeated rounds", [] {
        Game game;
        PuzzleBus::PuzzleNode node(PuzzleType::Wires);
        PuzzleBus::AvrTwiNode bus(node);
        PuzzleLink link(game, node);
        CHECK(bus.begin(Config::I2C_ADDRESS));
        CHECK(TWAR == 0x20);
        CHECK(readStatus().state == BusState::Waiting);
        auto tick = [&](uint32_t now, uint8_t openMask) {
            bus.update();
            link.update(now, openMask);
            bus.update();
        };
        PuzzleBus::Frame frame;
        frame.operation = Operation::Generate;
        frame.status.type = PuzzleType::Wires;
        frame.status.round = {4294967296ULL, 42, 1};
        writeCommand(frame);
        tick(0, 1);
        CHECK(readStatus().state == BusState::Preparing);
        tick(200, 0);
        writeCommand(frame);
        tick(349, 0);
        CHECK(readStatus().state == BusState::Preparing);
        tick(350, 0);
        CHECK(readStatus().state == BusState::Playing);
        const uint8_t forbidden = firstBit(game.puzzle().activeMask & ~game.puzzle().targetMask);
        CHECK(forbidden);
        tick(360, forbidden);
        tick(400, forbidden);
        auto status = readStatus();
        CHECK(status.state == BusState::Failed && status.bigErrors == 1);
        writeCommand(frame);
        tick(450, 0);
        CHECK(readStatus().state == BusState::Failed && readStatus().bigErrors == 1);

        ++frame.status.round.id;
        writeCommand(frame);
        tick(500, 0);
        tick(650, 0);
        CHECK(readStatus().bigErrors == 0 && readStatus().state == BusState::Playing);
        const uint8_t targets = game.puzzle().targetMask;
        tick(660, targets);
        tick(700, targets);
        CHECK(readStatus().state == BusState::Solved);
        frame.operation = Operation::Reset;
        frame.status.round = {};
        writeCommand(frame);
        tick(710, 0);
        CHECK(readStatus().state == BusState::Waiting);
        CHECK(game.state() == State::WaitingForCommand);
    });
}

void displayTests()
{
    run("display retries and clears after stopping", [] {
        Mock::reset();
        Game game;
        Display display;
        Mock::showSuccess = false;
        display.update(game, 0);
        CHECK(Mock::showCalls == 1);
        Mock::showSuccess = true;
        display.update(game, 1);
        display.update(game, 2);
        CHECK(Mock::showCalls == 2);
        CHECK(Mock::pixels == std::vector<uint8_t>(Config::LED_FRAME_BYTES, 0));
        makeReady(game);
        display.update(game, 200);
        CHECK(Mock::pixels.size() == Config::LED_FRAME_BYTES);
        constexpr uint8_t status = Config::STATUS_PIXEL * 3;
        CHECK(Mock::pixels[status] == Config::STATUS_BRIGHTNESS);
        CHECK(Mock::pixels[status + 1] == Config::STATUS_BRIGHTNESS);
        CHECK(Mock::pixels[status + 2] == 0);
        for (uint8_t pos = 0; pos < WIRE_COUNT; ++pos) {
            const bool lit = Mock::pixels[pos * 3] || Mock::pixels[pos * 3 + 1] ||
                             Mock::pixels[pos * 3 + 2];
            CHECK(lit == bool(game.puzzle().activeMask & wireBit(pos)));
        }
        CHECK(cut(game, game.puzzle().targetMask, 300) == Result::Solved);
        display.update(game, 340);
        CHECK(Mock::pixels[status] == Config::STATUS_BRIGHTNESS);
        CHECK(Mock::pixels[status + 1] == 0 && Mock::pixels[status + 2] == 0);
        makeReady(game);
        const uint8_t forbidden = firstBit(game.puzzle().activeMask & ~game.puzzle().targetMask);
        CHECK(cut(game, forbidden, 400) == Result::Failed);
        display.update(game, 440);
        CHECK(Mock::pixels[status] == 0 && Mock::pixels[status + 2] == 0);
        CHECK(Mock::pixels[status + 1] == Config::STATUS_BRIGHTNESS);
        game.stop();
        display.update(game, 441);
        CHECK(Mock::pixels == std::vector<uint8_t>(Config::LED_FRAME_BYTES, 0));
    });
}

} // namespace

int main(int argc, char **argv)
{
    try {
        const std::string group = argc > 1 ? argv[1] : "all";
        if (group == "all" || group == "logic") { logicTests(); displayTests(); }
        if (group == "all" || group == "bus") { busTests(); }
        std::cout << "Passed " << cases << " groups, " << checks << " checks\n";
        return 0;
    } catch (const std::exception &error) {
        std::cerr << "FAIL " << error.what() << "\n";
        return 1;
    }
}
