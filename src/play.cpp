// Plays the network against Maia, many games at once.
// Both run in Python, which answers over standard input and output (network/play.py).
#include "game.hpp"
#include "move_generator.hpp"

#include <algorithm>
#include <cstdint>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

namespace {

enum class Request : std::int32_t { Finished, Network, Maia };

constexpr std::size_t maiaHistory = 8;
constexpr std::size_t maiaMoves = 64 * 64 + 8 * 8 * 4;  // from-to pairs, then promotions

Bitboard flipped(Bitboard squares) {
    Bitboard result = 0;
    for (int rank = 0; rank < 8; ++rank) {
        result = (result << 8) | ((squares >> (8 * rank)) & 0xFF);
    }
    return result;
}

// The 768 inputs: my pieces, then theirs, with the board flipped for Black.
void addInputs(std::vector<Bitboard>& inputs, const Position& position) {
    const Color me = position.sideToMove();
    for (const Color color : {me, opposite(me)}) {
        for (std::size_t type = 0; type < pieceTypeCount; ++type) {
            const Bitboard pieces = position.board().pieces(color, static_cast<PieceType>(type));
            inputs.push_back(me == Color::White ? pieces : flipped(pieces));
        }
    }
}

// Maia's number for a move. It also sees the board flipped for Black.
std::int32_t maiaIndex(Move move, Color mover) {
    const int flip = mover == Color::White ? 0 : 56;
    if (!move.promotion) {
        return (move.from ^ flip) * 64 + (move.to ^ flip);
    }
    const int piece = static_cast<int>(PieceType::Queen) - static_cast<int>(*move.promotion);
    return 64 * 64 + fileOf(move.from) * 32 + fileOf(move.to) * 4 + piece;
}

template <typename Value>
void send(const std::vector<Value>& values) {
    std::cout.write(reinterpret_cast<const char*>(values.data()),
                    static_cast<std::streamsize>(values.size() * sizeof(Value)));
}

void sendHeader(Request request, std::size_t count) {
    send(std::vector{static_cast<std::int32_t>(request), static_cast<std::int32_t>(count)});
}

template <typename Value>
std::vector<Value> receive(std::size_t count) {
    std::cout.flush();
    std::vector<Value> values(count);
    if (!std::cin.read(reinterpret_cast<char*>(values.data()),
                       static_cast<std::streamsize>(count * sizeof(Value)))) {
        throw std::runtime_error("Python stopped answering");
    }
    return values;
}

// The network scores the position after each legal move, for the player to move
// next. That is the opponent, so the lowest score is the best move.
void playNetworkMoves(const std::vector<Game*>& games) {
    std::vector<Bitboard> inputs;
    std::size_t count = 0;
    for (const Game* game : games) {
        for (const Move move : legalMoves(game->position())) {
            addInputs(inputs, game->position().afterMove(move));
            ++count;
        }
    }
    sendHeader(Request::Network, count);
    send(inputs);
    const auto scores = receive<float>(count);

    auto first = scores.begin();
    for (Game* game : games) {
        const MoveList moves = legalMoves(game->position());
        const auto last = first + static_cast<std::ptrdiff_t>(moves.size());
        game->play(moves.begin()[std::min_element(first, last) - first]);
        first = last;
    }
}

void playMaiaMoves(const std::vector<Game*>& games) {
    std::vector<Bitboard> inputs;
    std::vector<Bitboard> legal(games.size() * maiaMoves / 64);
    for (std::size_t i = 0; i < games.size(); ++i) {
        const auto& positions = games[i]->positions();
        for (std::size_t back = maiaHistory; back-- > 0;) {
            addInputs(inputs, positions[positions.size() - 1 - std::min(back, positions.size() - 1)]);
        }
        for (const Move move : legalMoves(games[i]->position())) {
            const auto index = static_cast<std::size_t>(maiaIndex(move, games[i]->position().sideToMove()));
            legal[(i * maiaMoves + index) / 64] |= Bitboard{1} << (index % 64);
        }
    }
    sendHeader(Request::Maia, games.size());
    send(inputs);
    send(legal);
    const auto choices = receive<std::int32_t>(games.size());

    for (std::size_t i = 0; i < games.size(); ++i) {
        const Color mover = games[i]->position().sideToMove();
        const MoveList moves = legalMoves(games[i]->position());
        const auto move = std::ranges::find_if(
            moves, [&](Move m) { return maiaIndex(m, mover) == choices[i]; });
        if (move == moves.end()) {
            throw std::runtime_error("Maia chose an illegal move");
        }
        games[i]->play(*move);
    }
}

// One line per game: the network's result (1, 0.5 or 0), then the moves.
std::string describe(const Game& game, Color network) {
    const Outcome win = network == Color::White ? Outcome::WhiteWins : Outcome::BlackWins;
    std::string line = game.outcome() == Outcome::Draw ? "0.5" : game.outcome() == win ? "1" : "0";
    for (const Move move : game.moves()) {
        line += ' ' + moveName(move);
    }
    return line + '\n';
}

}

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Usage: play <games>, started by network/play.py\n";
        return 1;
    }
    try {
#ifdef _WIN32
        _setmode(_fileno(stdin), _O_BINARY);
        _setmode(_fileno(stdout), _O_BINARY);
#endif
        std::vector<Game> games(std::stoul(argv[1]), Game(Position::fromFen(Position::startingFen)));
        const auto networkColor = [](std::size_t i) { return i % 2 == 0 ? Color::White : Color::Black; };

        while (true) {
            std::vector<Game*> network, maia;
            for (std::size_t i = 0; i < games.size(); ++i) {
                if (games[i].outcome() == Outcome::Ongoing) {
                    const bool isNetwork = games[i].position().sideToMove() == networkColor(i);
                    (isNetwork ? network : maia).push_back(&games[i]);
                }
            }
            if (network.empty() && maia.empty()) {
                break;
            }
            if (!network.empty()) {
                playNetworkMoves(network);
            }
            if (!maia.empty()) {
                playMaiaMoves(maia);
            }
        }

        std::string results;
        for (std::size_t i = 0; i < games.size(); ++i) {
            results += describe(games[i], networkColor(i));
        }
        sendHeader(Request::Finished, results.size());
        std::cout << results << std::flush;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
