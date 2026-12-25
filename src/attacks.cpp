#include "attacks.hpp"

#include <array>
#include <span>
#include <stdexcept>

namespace {

struct Step {
    int file;
    int rank;
};

constexpr std::array<Step, 2> whitePawnSteps{{{-1, 1}, {1, 1}}};
constexpr std::array<Step, 2> blackPawnSteps{{{-1, -1}, {1, -1}}};
constexpr std::array<Step, 8> knightSteps{
    {{1, 2}, {2, 1}, {2, -1}, {1, -2}, {-1, -2}, {-2, -1}, {-2, 1}, {-1, 2}}};
constexpr std::array<Step, 4> bishopSteps{{{1, 1}, {1, -1}, {-1, -1}, {-1, 1}}};
constexpr std::array<Step, 4> rookSteps{{{0, 1}, {1, 0}, {0, -1}, {-1, 0}}};
constexpr std::array<Step, 8> kingSteps{
    {{0, 1}, {1, 1}, {1, 0}, {1, -1}, {0, -1}, {-1, -1}, {-1, 0}, {-1, 1}}};

// Every square reached by taking one of these steps once.
constexpr Bitboard stepOnce(Square from, std::span<const Step> steps) {
    Bitboard reached = 0;
    for (const Step step : steps) {
        const int file = fileOf(from) + step.file;
        const int rank = rankOf(from) + step.rank;
        if (isOnBoard(file, rank)) {
            reached |= bitOf(makeSquare(file, rank));
        }
    }
    return reached;
}

// Every square reached by repeating each step until something is in the way.
// shortcut: walks square by square, use magic bitboards if move generation limits training speed
Bitboard slide(Square from, std::span<const Step> steps, Bitboard occupied) {
    Bitboard reached = 0;
    for (const Step step : steps) {
        int file = fileOf(from) + step.file;
        int rank = rankOf(from) + step.rank;
        while (isOnBoard(file, rank)) {
            const Square square = makeSquare(file, rank);
            reached |= bitOf(square);
            if (contains(occupied, square)) {
                break;
            }
            file += step.file;
            rank += step.rank;
        }
    }
    return reached;
}

using AttackTable = std::array<Bitboard, squareCount>;

constexpr AttackTable makeTable(std::span<const Step> steps) {
    AttackTable table{};
    for (Square square = 0; square < squareCount; ++square) {
        table[static_cast<std::size_t>(square)] = stepOnce(square, steps);
    }
    return table;
}

// Worked out by the compiler, so looking one up costs a single memory read.
constexpr AttackTable whitePawnTable = makeTable(whitePawnSteps);
constexpr AttackTable blackPawnTable = makeTable(blackPawnSteps);
constexpr AttackTable knightTable = makeTable(knightSteps);
constexpr AttackTable kingTable = makeTable(kingSteps);

}

Bitboard pawnAttacks(Color color, Square from) {
    const auto& table = color == Color::White ? whitePawnTable : blackPawnTable;
    return table[static_cast<std::size_t>(from)];
}

Bitboard pieceAttacks(PieceType type, Square from, Bitboard occupied) {
    switch (type) {
        case PieceType::Knight: return knightTable[static_cast<std::size_t>(from)];
        case PieceType::King: return kingTable[static_cast<std::size_t>(from)];
        case PieceType::Bishop: return slide(from, bishopSteps, occupied);
        case PieceType::Rook: return slide(from, rookSteps, occupied);
        case PieceType::Queen:
            return slide(from, bishopSteps, occupied) | slide(from, rookSteps, occupied);
        case PieceType::Pawn: break;
    }
    throw std::invalid_argument("Pawns need pawnAttacks, because their direction depends on colour");
}
