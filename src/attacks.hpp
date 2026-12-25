#pragma once

#include "bitboard.hpp"
#include "piece.hpp"

// The squares a pawn of this colour attacks. Pawns capture diagonally, so this
// does not include the squares they move to.
Bitboard pawnAttacks(Color color, Square from);

// The squares any other piece attacks. Bishops, rooks and queens stop at the
// first occupied square in each direction, and that square is included.
Bitboard pieceAttacks(PieceType type, Square from, Bitboard occupied);
