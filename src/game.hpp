#pragma once

#include "position.hpp"

#include <span>
#include <vector>

enum class Outcome { Ongoing, WhiteWins, BlackWins, Draw };

// How many of these earlier positions are the same as this one.
int countRepeats(std::span<const Position> earlier, const Position& position);

// Neither side has enough pieces left to give checkmate.
// shortcut: misses bishops that all stand on one colour, those games end by the 50-move rule
bool isInsufficientMaterial(const Board& board);

inline constexpr int quietMoveLimit = 100;  // the 50-move rule counts both sides

class Game {
public:
    explicit Game(const Position& start) : positions_{start} {}

    const Position& position() const { return positions_.back(); }
    // Every position so far, ending with the current one.
    const std::vector<Position>& positions() const { return positions_; }

    const std::vector<Move>& moves() const { return moves_; }

    void play(Move move) {
        positions_.push_back(position().afterMove(move));
        moves_.push_back(move);
    }
    Outcome outcome() const;

private:
    std::vector<Position> positions_;
    std::vector<Move> moves_;
};
