#include "check.hpp"
#include "game.hpp"

#include <initializer_list>

namespace {

Outcome outcomeOf(const std::string& fen) { return Game(Position::fromFen(fen)).outcome(); }

void playAll(Game& game, std::initializer_list<const char*> moves) {
    for (const std::string move : moves) {
        game.play({*squareFromName(move.substr(0, 2)), *squareFromName(move.substr(2, 2)), {}});
    }
}

}

int main() {
    check(outcomeOf(Position::startingFen) == Outcome::Ongoing, "start is ongoing");
    check(outcomeOf("rnb1kbnr/pppp1ppp/8/4p3/6Pq/5P2/PPPPP2P/RNBQKBNR w KQkq -") == Outcome::BlackWins, "fool's mate");
    check(outcomeOf("R5k1/5ppp/8/8/8/8/8/6K1 b - -") == Outcome::WhiteWins, "back rank mate");
    check(outcomeOf("k7/8/1Q6/8/8/8/8/K7 b - -") == Outcome::Draw, "stalemate");
    check(outcomeOf("k7/8/8/8/8/8/8/KN6 w - -") == Outcome::Draw, "a knight cannot mate");
    check(outcomeOf("k7/8/8/8/8/8/8/KR6 w - -") == Outcome::Ongoing, "a rook can mate");
    check(outcomeOf("k7/8/8/8/8/8/8/KR6 w - - 99 80") == Outcome::Ongoing, "99 quiet moves");
    check(outcomeOf("k7/8/8/8/8/8/8/KR6 w - - 100 80") == Outcome::Draw, "100 quiet moves");
    check(outcomeOf("R5k1/5ppp/8/8/8/8/8/6K1 b - - 100 80") == Outcome::WhiteWins, "mate beats the 50-move rule");

    Game shuffle(Position::fromFen(Position::startingFen));
    playAll(shuffle, {"g1f3", "g8f6", "f3g1", "f6g8", "g1f3", "g8f6", "f3g1"});
    check(shuffle.outcome() == Outcome::Ongoing, "start position seen twice");
    playAll(shuffle, {"f6g8"});
    check(shuffle.outcome() == Outcome::Draw, "start position seen three times");

    // No black pawn can capture on e3, so the position after e2e4 counts too.
    Game jump(Position::fromFen(Position::startingFen));
    playAll(jump, {"e2e4", "g8f6", "g1f3", "f6g8", "f3g1", "g8f6", "g1f3", "f6g8", "f3g1"});
    check(jump.outcome() == Outcome::Draw, "repetition starting with a pawn jump");
    return finish();
}
