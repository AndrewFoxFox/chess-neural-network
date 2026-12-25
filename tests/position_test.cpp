#include "check.hpp"
#include "position.hpp"

int main() {
    const auto rejects = [](const std::string& fen) {
        return isRejected([&] { Position::fromFen(fen); });
    };
    check(!rejects(Position::startingFen), "starting position is accepted");
    check(rejects(""), "empty FEN");
    check(rejects("4k3/8/8/8/8/8/8/4K3 x - -"), "unknown side to move");
    check(rejects("8/8/8/8/8/8/8/4K3 w - -"), "missing king");
    check(rejects("4k3/8/8/8/8/8/8/4K3 w K -"), "castling without a rook");
    check(rejects("4k3/8/8/8/8/8/8/P3K3 w - -"), "pawn on the first rank");
    check(rejects("4k3/8/8/8/8/8/8/4R1K1 w - -"), "side that just moved is in check");
    check(rejects("4k3/8/8/8/8/8/8/4K3 w - e6"), "en passant without a pawn");
    check(!rejects("4k3/8/8/4p3/8/8/8/4K3 w - e6"), "en passant after a pawn jump");
    return finish();
}
