#pragma once

#include "move.hpp"
#include "position.hpp"

#include <array>
#include <cstddef>

// A list of moves with fixed storage, so building one never allocates memory.
class MoveList {
public:
    void add(Move move) { moves_[size_++] = move; }

    std::size_t size() const { return size_; }
    bool empty() const { return size_ == 0; }
    Move* begin() { return moves_.data(); }
    Move* end() { return moves_.data() + size_; }
    const Move* begin() const { return moves_.data(); }
    const Move* end() const { return moves_.data() + size_; }

private:
    // No reachable position has more than 218 legal moves.
    std::array<Move, 256> moves_;
    std::size_t size_ = 0;
};

MoveList legalMoves(const Position& position);
