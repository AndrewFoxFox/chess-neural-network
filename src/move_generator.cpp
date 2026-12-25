#include "move_generator.hpp"

#include "attacks.hpp"

namespace {

void addMoves(MoveList& moves, Square from, Bitboard targets) {
    while (targets != 0) {
        moves.add({from, popFirstSquare(targets), std::nullopt});
    }
}

void addPawnMoves(MoveList& moves, const Position& position) {
    const Color us = position.sideToMove();
    const Board& board = position.board();
    const int forward = us == Color::White ? boardSize : -boardSize;
    const int startRank = us == Color::White ? 1 : boardSize - 2;
    const int promotionRank = us == Color::White ? boardSize - 1 : 0;

    Bitboard capturable = board.pieces(opposite(us));
    if (const auto enPassant = position.enPassantSquare()) {
        capturable |= bitOf(*enPassant);
    }

    Bitboard pawns = board.pieces(us, PieceType::Pawn);
    while (pawns != 0) {
        const Square from = popFirstSquare(pawns);
        Bitboard targets = pawnAttacks(us, from) & capturable;

        const Square oneAhead = from + forward;
        if (!contains(board.occupied(), oneAhead)) {
            targets |= bitOf(oneAhead);
            const Square twoAhead = oneAhead + forward;
            if (rankOf(from) == startRank && !contains(board.occupied(), twoAhead)) {
                targets |= bitOf(twoAhead);
            }
        }

        if (rankOf(oneAhead) != promotionRank) {
            addMoves(moves, from, targets);
            continue;
        }
        while (targets != 0) {
            const Square to = popFirstSquare(targets);
            for (const PieceType type :
                 {PieceType::Queen, PieceType::Rook, PieceType::Bishop, PieceType::Knight}) {
                moves.add({from, to, type});
            }
        }
    }
}

void addPieceMoves(MoveList& moves, const Position& position) {
    const Color us = position.sideToMove();
    const Board& board = position.board();
    for (const PieceType type : {PieceType::Knight, PieceType::Bishop, PieceType::Rook,
                                 PieceType::Queen, PieceType::King}) {
        Bitboard pieces = board.pieces(us, type);
        while (pieces != 0) {
            const Square from = popFirstSquare(pieces);
            addMoves(moves, from, pieceAttacks(type, from, board.occupied()) & ~board.pieces(us));
        }
    }
}

void addCastlingMoves(MoveList& moves, const Position& position) {
    const Color us = position.sideToMove();
    const CastlingRights rights = position.castlingRights(us);
    if ((!rights.kingSide && !rights.queenSide) || position.isInCheck(us)) {
        return;
    }

    const Square king = firstSquare(position.board().pieces(us, PieceType::King));
    const auto isEmpty = [&](Square square) {
        return !contains(position.board().occupied(), square);
    };
    // The king may not pass through an attacked square. Its final square is
    // checked with every other move in legalMoves.
    const auto isSafe = [&](Square square) { return !position.isAttacked(square, opposite(us)); };

    if (rights.kingSide && isEmpty(king + 1) && isEmpty(king + 2) && isSafe(king + 1)) {
        moves.add({king, king + 2, std::nullopt});
    }
    if (rights.queenSide && isEmpty(king - 1) && isEmpty(king - 2) && isEmpty(king - 3) &&
        isSafe(king - 1)) {
        moves.add({king, king - 2, std::nullopt});
    }
}

}

MoveList legalMoves(const Position& position) {
    MoveList candidates;
    addPawnMoves(candidates, position);
    addPieceMoves(candidates, position);
    addCastlingMoves(candidates, position);

    // A move is illegal if it leaves your own king in check.
    MoveList legal;
    for (const Move move : candidates) {
        if (!position.afterMove(move).isInCheck(position.sideToMove())) {
            legal.add(move);
        }
    }
    return legal;
}
