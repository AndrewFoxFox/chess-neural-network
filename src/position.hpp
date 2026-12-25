#pragma once

#include "board.hpp"
#include "move.hpp"

#include <array>
#include <optional>
#include <string>

struct CastlingRights {
    bool kingSide = false;
    bool queenSide = false;

    bool operator==(const CastlingRights&) const = default;
};

// The board plus everything else that decides which moves are legal.
class Position {
public:
    static constexpr const char* startingFen =
        "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";

    // Throws std::invalid_argument if the text is malformed or the position is
    // impossible. The full move number at the end of a FEN is ignored.
    static Position fromFen(const std::string& fen);

    const Board& board() const { return board_; }
    Color sideToMove() const { return sideToMove_; }
    CastlingRights castlingRights(Color color) const {
        return castling_[static_cast<std::size_t>(color)];
    }
    // The square a pawn just jumped over, if an enemy pawn stands ready to capture it.
    std::optional<Square> enPassantSquare() const { return enPassant_; }
    // Moves by either side since the last capture or pawn move.
    int quietMoves() const { return quietMoves_; }

    // Whether this counts as a repeat of the other position under the draw rules.
    bool repeats(const Position& other) const;

    bool isAttacked(Square square, Color attacker) const;
    bool isInCheck(Color color) const;

    // Expects a move that follows the rules of movement for its piece.
    Position afterMove(Move move) const;

private:
    void validate() const;
    void updateCastlingRights(Move move);
    void setEnPassant(Square jumped, Color jumper);

    Board board_;
    Color sideToMove_ = Color::White;
    std::array<CastlingRights, colorCount> castling_{};
    std::optional<Square> enPassant_;
    int quietMoves_ = 0;
};
