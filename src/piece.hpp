#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>

enum class Color : std::uint8_t { White, Black };
enum class PieceType : std::uint8_t { Pawn, Knight, Bishop, Rook, Queen, King };

inline constexpr std::size_t colorCount = 2;
inline constexpr std::size_t pieceTypeCount = 6;

constexpr Color opposite(Color color) {
    return color == Color::White ? Color::Black : Color::White;
}

struct Piece {
    Color color;
    PieceType type;

    bool operator==(const Piece&) const = default;
};

// Chess notation: uppercase letters are White, lowercase are Black.
std::optional<Piece> pieceFromLetter(char letter);
char letterFromPiece(Piece piece);
