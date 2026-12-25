#include "piece.hpp"

#include <cstddef>
#include <string_view>

namespace {
// Same order as PieceType, so a letter's position is its piece type.
constexpr std::string_view whiteLetters = "PNBRQK";
constexpr std::string_view blackLetters = "pnbrqk";
}

std::optional<Piece> pieceFromLetter(char letter) {
    if (const auto i = whiteLetters.find(letter); i != std::string_view::npos) {
        return Piece{Color::White, static_cast<PieceType>(i)};
    }
    if (const auto i = blackLetters.find(letter); i != std::string_view::npos) {
        return Piece{Color::Black, static_cast<PieceType>(i)};
    }
    return std::nullopt;
}

char letterFromPiece(Piece piece) {
    const auto& letters = piece.color == Color::White ? whiteLetters : blackLetters;
    return letters[static_cast<std::size_t>(piece.type)];
}
