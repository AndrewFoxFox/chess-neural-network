#include "position.hpp"

#include "attacks.hpp"

#include <cstdlib>
#include <sstream>
#include <stdexcept>

namespace {

constexpr int kingFile = 4;
constexpr int lastFile = boardSize - 1;

constexpr int homeRank(Color color) { return color == Color::White ? 0 : boardSize - 1; }

}

Position Position::fromFen(const std::string& fen) {
    std::istringstream fields(fen);
    std::string layout, turn, castling, enPassant;
    if (!(fields >> layout >> turn >> castling >> enPassant)) {
        throw std::invalid_argument("FEN needs a layout, side to move, castling and en passant");
    }

    Position position;
    position.board_ = Board::fromLayout(layout);

    if (turn != "w" && turn != "b") {
        throw std::invalid_argument("Side to move must be w or b");
    }
    position.sideToMove_ = turn == "w" ? Color::White : Color::Black;

    if (castling != "-") {
        for (const char letter : castling) {
            switch (letter) {
                case 'K': position.castling_[0].kingSide = true; break;
                case 'Q': position.castling_[0].queenSide = true; break;
                case 'k': position.castling_[1].kingSide = true; break;
                case 'q': position.castling_[1].queenSide = true; break;
                default: throw std::invalid_argument("Unknown castling letter");
            }
        }
    }

    if (enPassant != "-") {
        position.enPassant_ = squareFromName(enPassant);
        if (!position.enPassant_) {
            throw std::invalid_argument("Unknown en passant square");
        }
    }

    if (!(fields >> std::ws).eof() &&
        (!(fields >> position.quietMoves_) || position.quietMoves_ < 0)) {
        throw std::invalid_argument("The move counter must be a positive number or zero");
    }

    position.validate();
    if (position.enPassant_) {
        position.setEnPassant(*position.enPassant_, opposite(position.sideToMove_));
    }
    return position;
}

// Move generation trusts these facts, so a bad FEN has to be stopped here.
void Position::validate() const {
    for (const Color color : {Color::White, Color::Black}) {
        if (std::popcount(board_.pieces(color, PieceType::King)) != 1) {
            throw std::invalid_argument("Each side needs exactly one king");
        }

        const auto hasPiece = [&](int file, PieceType type) {
            return contains(board_.pieces(color, type), makeSquare(file, homeRank(color)));
        };
        const CastlingRights rights = castlingRights(color);
        const bool kingMoved = !hasPiece(kingFile, PieceType::King);
        if ((rights.kingSide && (kingMoved || !hasPiece(lastFile, PieceType::Rook))) ||
            (rights.queenSide && (kingMoved || !hasPiece(0, PieceType::Rook)))) {
            throw std::invalid_argument("Castling needs the king and rook on their home squares");
        }
    }

    const Bitboard pawns = board_.pieces(Color::White, PieceType::Pawn) |
                           board_.pieces(Color::Black, PieceType::Pawn);
    constexpr Bitboard firstAndLastRank = 0xFF000000000000FF;
    if ((pawns & firstAndLastRank) != 0) {
        throw std::invalid_argument("Pawns cannot stand on the first or last rank");
    }

    const Color opponent = opposite(sideToMove_);
    if (isInCheck(opponent)) {
        throw std::invalid_argument("The side that just moved is still in check");
    }

    if (enPassant_) {
        const int forward = opponent == Color::White ? 1 : -1;
        const int jumpedRank = homeRank(opponent) + 2 * forward;
        if (rankOf(*enPassant_) != jumpedRank || contains(board_.occupied(), *enPassant_) ||
            !contains(board_.pieces(opponent, PieceType::Pawn), *enPassant_ + forward * boardSize)) {
            throw std::invalid_argument("No pawn just jumped over the en passant square");
        }
    }
}

bool Position::isAttacked(Square square, Color attacker) const {
    // Attacks work both ways: a knight on this square would attack exactly the
    // squares from which a knight attacks it.
    const auto attackedBy = [&](PieceType type) { return board_.pieces(attacker, type); };
    const Bitboard queens = attackedBy(PieceType::Queen);
    const Bitboard occupied = board_.occupied();

    return (pawnAttacks(opposite(attacker), square) & attackedBy(PieceType::Pawn)) != 0 ||
           (pieceAttacks(PieceType::Knight, square, occupied) & attackedBy(PieceType::Knight)) != 0 ||
           (pieceAttacks(PieceType::King, square, occupied) & attackedBy(PieceType::King)) != 0 ||
           (pieceAttacks(PieceType::Bishop, square, occupied) & (attackedBy(PieceType::Bishop) | queens)) != 0 ||
           (pieceAttacks(PieceType::Rook, square, occupied) & (attackedBy(PieceType::Rook) | queens)) != 0;
}

bool Position::isInCheck(Color color) const {
    return isAttacked(firstSquare(board_.pieces(color, PieceType::King)), opposite(color));
}

Position Position::afterMove(Move move) const {
    const auto piece = board_.pieceAt(move.from);
    if (!piece) {
        throw std::invalid_argument("No piece on the square to move from");
    }

    Position next = *this;
    const bool isQuiet =
        piece->type != PieceType::Pawn && !contains(board_.occupied(), move.to);
    next.quietMoves_ = isQuiet ? quietMoves_ + 1 : 0;
    next.board_.setPiece(move.from, std::nullopt);
    next.board_.setPiece(move.to, Piece{piece->color, move.promotion.value_or(piece->type)});
    next.enPassant_.reset();

    if (piece->type == PieceType::Pawn) {
        if (move.to == enPassant_) {
            // The captured pawn is beside the start square, not on the target.
            next.board_.setPiece(makeSquare(fileOf(move.to), rankOf(move.from)), std::nullopt);
        }
        if (std::abs(rankOf(move.to) - rankOf(move.from)) == 2) {
            next.setEnPassant((move.from + move.to) / 2, piece->color);
        }
    }

    const int filesMoved = fileOf(move.to) - fileOf(move.from);
    if (piece->type == PieceType::King && std::abs(filesMoved) == 2) {
        const int rank = rankOf(move.from);
        const int rookFile = filesMoved > 0 ? lastFile : 0;
        next.board_.setPiece(makeSquare(rookFile, rank), std::nullopt);
        next.board_.setPiece((move.from + move.to) / 2, Piece{piece->color, PieceType::Rook});
    }

    next.updateCastlingRights(move);
    next.sideToMove_ = opposite(sideToMove_);
    return next;
}

bool Position::repeats(const Position& other) const {
    return board_ == other.board_ && sideToMove_ == other.sideToMove_ &&
           castling_ == other.castling_ && enPassant_ == other.enPassant_;
}

// Only remembered when a capture is possible. Otherwise the same position would
// look different after a pawn jump, and repetitions would be missed.
void Position::setEnPassant(Square jumped, Color jumper) {
    const Bitboard capturers = pawnAttacks(jumper, jumped);
    enPassant_.reset();
    if ((capturers & board_.pieces(opposite(jumper), PieceType::Pawn)) != 0) {
        enPassant_ = jumped;
    }
}

// Any move from or to a king or rook home square means that piece has moved or
// been captured, so castling with it is gone for good.
void Position::updateCastlingRights(Move move) {
    for (const Color color : {Color::White, Color::Black}) {
        const auto touches = [&](int file) {
            const Square square = makeSquare(file, homeRank(color));
            return move.from == square || move.to == square;
        };
        CastlingRights& rights = castling_[static_cast<std::size_t>(color)];
        if (touches(kingFile) || touches(lastFile)) {
            rights.kingSide = false;
        }
        if (touches(kingFile) || touches(0)) {
            rights.queenSide = false;
        }
    }
}
