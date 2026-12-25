#pragma once

#include <optional>
#include <string>
#include <string_view>

inline constexpr int boardSize = 8;
inline constexpr int squareCount = boardSize * boardSize;

// Squares are numbered 0 to 63 from White's side: a1 = 0, b1 = 1, h8 = 63.
using Square = int;

constexpr bool isOnBoard(int file, int rank) {
    return file >= 0 && file < boardSize && rank >= 0 && rank < boardSize;
}

constexpr Square makeSquare(int file, int rank) { return rank * boardSize + file; }
constexpr int fileOf(Square square) { return square % boardSize; }
constexpr int rankOf(Square square) { return square / boardSize; }

inline std::string squareName(Square square) {
    return {static_cast<char>('a' + fileOf(square)), static_cast<char>('1' + rankOf(square))};
}

constexpr std::optional<Square> squareFromName(std::string_view name) {
    if (name.size() != 2 || !isOnBoard(name[0] - 'a', name[1] - '1')) {
        return std::nullopt;
    }
    return makeSquare(name[0] - 'a', name[1] - '1');
}
