#include "board.hpp"

#include <cstddef>
#include <stdexcept>

Board Board::fromLayout(std::string_view layout) {
    Board board;
    // A layout starts at Black's side (rank 8) and works down to rank 1.
    int file = 0;
    int rank = boardSize - 1;

    for (const char symbol : layout) {
        if (symbol == '/') {
            if (file != boardSize || rank == 0) {
                throw std::invalid_argument("Layout needs 8 ranks of 8 squares");
            }
            file = 0;
            --rank;
        } else if (symbol >= '1' && symbol <= '8') {
            file += symbol - '0';  // a digit means that many empty squares
        } else if (const auto piece = pieceFromLetter(symbol)) {
            if (file >= boardSize) {
                throw std::invalid_argument("Too many squares in a rank");
            }
            board.setPiece(makeSquare(file, rank), piece);
            ++file;
        } else {
            throw std::invalid_argument("Unknown symbol in layout");
        }
    }

    if (file != boardSize || rank != 0) {
        throw std::invalid_argument("Layout needs 8 ranks of 8 squares");
    }
    return board;
}

std::optional<Piece> Board::pieceAt(Square square) const {
    for (const Color color : {Color::White, Color::Black}) {
        if (!contains(pieces(color), square)) {
            continue;
        }
        for (std::size_t type = 0; type < pieceTypeCount; ++type) {
            if (contains(pieces(color, static_cast<PieceType>(type)), square)) {
                return Piece{color, static_cast<PieceType>(type)};
            }
        }
    }
    return std::nullopt;
}

void Board::setPiece(Square square, std::optional<Piece> piece) {
    for (std::size_t color = 0; color < colorCount; ++color) {
        byColor_[color] &= ~bitOf(square);
        for (Bitboard& squares : pieces_[color]) {
            squares &= ~bitOf(square);
        }
    }
    if (piece) {
        const auto color = static_cast<std::size_t>(piece->color);
        byColor_[color] |= bitOf(square);
        pieces_[color][static_cast<std::size_t>(piece->type)] |= bitOf(square);
    }
}
