// Perft counts every position reachable in a number of moves. The right answers
// are published, so one wrong move rule anywhere shows up as a wrong total.
#include "check.hpp"
#include "move_generator.hpp"

#include <chrono>
#include <cstdint>
#include <string>

namespace {

struct KnownCount {
    std::string name;
    std::string fen;
    int depth;
    std::uint64_t positions;
};

std::uint64_t countPositions(const Position& position, int depth) {
    const MoveList moves = legalMoves(position);
    if (depth == 1) {
        return moves.size();
    }
    std::uint64_t total = 0;
    for (const Move move : moves) {
        total += countPositions(position.afterMove(move), depth - 1);
    }
    return total;
}

}

int main() {
    // From https://www.chessprogramming.org/Perft_Results
    const KnownCount knownCounts[] = {
        {"start, 1 deep", Position::startingFen, 1, 20},
        {"start, 2 deep", Position::startingFen, 2, 400},
        {"start, 3 deep", Position::startingFen, 3, 8'902},
        {"start, 4 deep", Position::startingFen, 4, 197'281},
        {"start, 5 deep", Position::startingFen, 5, 4'865'609},
        {"castling and pins", "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq -", 4, 4'085'603},
        {"en passant pins", "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - -", 5, 674'624},
        {"promotions", "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq -", 4, 422'333},
        {"promotion with check", "rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ -", 4, 2'103'487},
        {"quiet middlegame", "r4rk1/1pp1qppp/p1np1n2/2b1p1B1/2B1P1b1/P1NP1N2/1PP1QPPP/R4RK1 w - -", 4, 3'894'594},
    };

    std::uint64_t counted = 0;
    const auto begin = std::chrono::steady_clock::now();
    for (const auto& known : knownCounts) {
        const auto positions = countPositions(Position::fromFen(known.fen), known.depth);
        counted += positions;
        check(positions == known.positions,
              known.name + ": expected " + std::to_string(known.positions) + ", got " +
                  std::to_string(positions));
    }
    const std::chrono::duration<double> elapsed = std::chrono::steady_clock::now() - begin;
    std::cout << counted << " positions in " << elapsed.count() << " s\n";
    return finish();
}
