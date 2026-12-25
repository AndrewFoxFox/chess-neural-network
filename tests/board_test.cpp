#include "board.hpp"
#include "check.hpp"

int main() {
    const auto start = Board::fromLayout("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR");
    check(start.pieceAt(*squareFromName("e1")) == Piece{Color::White, PieceType::King}, "white king on e1");
    check(start.pieceAt(*squareFromName("d8")) == Piece{Color::Black, PieceType::Queen}, "black queen on d8");
    check(!start.pieceAt(*squareFromName("e4")), "e4 starts empty");
    check(start.pieces(Color::White, PieceType::Pawn) == 0xFF00, "white pawns fill rank 2");
    check(start.occupied() == 0xFFFF00000000FFFF, "ranks 1, 2, 7 and 8 are occupied");

    auto board = Board::fromLayout("8/8/8/8/3n4/8/8/8");
    const Square d4 = *squareFromName("d4");
    check(board.pieceAt(d4) == Piece{Color::Black, PieceType::Knight}, "black knight on d4");
    board.setPiece(d4, Piece{Color::White, PieceType::Rook});
    check(board.pieceAt(d4) == Piece{Color::White, PieceType::Rook}, "white rook replaces it");
    check(board.pieces(Color::Black) == 0, "captured knight is gone");

    const auto rejects = [](std::string_view layout) {
        return isRejected([&] { Board::fromLayout(layout); });
    };
    check(rejects(""), "empty layout");
    check(rejects("8/8/8/8/8/8/8"), "only 7 ranks");
    check(rejects("8/8/8/8/8/8/8/8/8"), "9 ranks");
    check(rejects("8/8/8/8/8/8/8/7"), "short rank");
    check(rejects("8/8/8/8/8/8/8/8P"), "piece past the h-file");
    check(rejects("88/8/8/8/8/8/8/8"), "16-square rank");
    check(rejects("x7/8/8/8/8/8/8/8"), "unknown letter");

    return finish();
}
