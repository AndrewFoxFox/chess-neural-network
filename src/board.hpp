#pragma once

#include "bitboard.hpp"
#include "piece.hpp"

#include <array>
#include <optional>
#include <string_view>

// Which piece stands on each square, stored as one bitboard per kind of piece.
class Board {
public:
    // Reads the piece layout of a FEN string, the standard text format for
    // positions. Throws std::invalid_argument if the layout is malformed.
    static Board fromLayout(std::string_view layout);

    std::optional<Piece> pieceAt(Square square) const;
    void setPiece(Square square, std::optional<Piece> piece);

    Bitboard pieces(Color color, PieceType type) const {
        return pieces_[static_cast<std::size_t>(color)][static_cast<std::size_t>(type)];
    }
    Bitboard pieces(Color color) const { return byColor_[static_cast<std::size_t>(color)]; }
    Bitboard occupied() const { return byColor_[0] | byColor_[1]; }

    bool operator==(const Board&) const = default;

private:
    std::array<std::array<Bitboard, pieceTypeCount>, colorCount> pieces_{};
    std::array<Bitboard, colorCount> byColor_{};  // all pieces of one colour, kept in step with pieces_
};
