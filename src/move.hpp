#pragma once

#include "piece.hpp"
#include "square.hpp"

#include <optional>
#include <string>

struct Move {
    Square from;
    Square to;
    std::optional<PieceType> promotion;

    bool operator==(const Move&) const = default;
};

// UCI notation, which chess programs use to talk to each other: e2e4, e7e8q.
inline std::string moveName(Move move) {
    std::string name = squareName(move.from) + squareName(move.to);
    if (move.promotion) {
        name += letterFromPiece({Color::Black, *move.promotion});
    }
    return name;
}
