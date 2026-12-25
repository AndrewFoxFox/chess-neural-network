#include "game.hpp"

#include "move_generator.hpp"

#include <algorithm>

int countRepeats(std::span<const Position> earlier, const Position& position) {
    // Nothing before the last capture or pawn move can ever come back.
    const auto reachable = std::min(earlier.size(), static_cast<std::size_t>(position.quietMoves()));
    return static_cast<int>(std::ranges::count_if(
        earlier.last(reachable), [&](const Position& past) { return past.repeats(position); }));
}

bool isInsufficientMaterial(const Board& board) {
    const auto both = [&](PieceType type) {
        return board.pieces(Color::White, type) | board.pieces(Color::Black, type);
    };
    if ((both(PieceType::Pawn) | both(PieceType::Rook) | both(PieceType::Queen)) != 0) {
        return false;
    }
    return std::popcount(both(PieceType::Knight) | both(PieceType::Bishop)) <= 1;
}

Outcome Game::outcome() const {
    const Color loser = position().sideToMove();
    if (legalMoves(position()).empty()) {
        if (!position().isInCheck(loser)) {
            return Outcome::Draw;  // stalemate
        }
        return loser == Color::White ? Outcome::BlackWins : Outcome::WhiteWins;
    }

    const std::span earlier(positions_.data(), positions_.size() - 1);
    const bool isDraw = position().quietMoves() >= quietMoveLimit ||
                        countRepeats(earlier, position()) >= 2 ||
                        isInsufficientMaterial(position().board());
    return isDraw ? Outcome::Draw : Outcome::Ongoing;
}
