#pragma once

#include "square.hpp"

#include <bit>
#include <cstdint>

// A set of squares: bit n is 1 when square n is in the set.
using Bitboard = std::uint64_t;

constexpr Bitboard bitOf(Square square) { return Bitboard{1} << square; }

constexpr bool contains(Bitboard squares, Square square) {
    return (squares & bitOf(square)) != 0;
}

constexpr Square firstSquare(Bitboard squares) { return std::countr_zero(squares); }

// Removes the lowest square from the set and returns it.
constexpr Square popFirstSquare(Bitboard& squares) {
    const Square square = firstSquare(squares);
    squares &= squares - 1;
    return square;
}
