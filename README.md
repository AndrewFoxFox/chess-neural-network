# Chess Neural Network

[![Tests](https://github.com/AndrewFoxFox/chess-neural-network/actions/workflows/tests.yml/badge.svg)](https://github.com/AndrewFoxFox/chess-neural-network/actions/workflows/tests.yml)
[![License: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)

A neural network that chooses chess moves, in development in PyTorch. A C++ rules engine finds the legal moves and plays the network against [Maia-3](https://github.com/CSSLab/maia3).

## Current stage

| Component | Status |
|---|---|
| Move generation and game rules | Complete, verified with perft on 16 million positions |
| Games against Maia-3 | Complete |
| Web interface | Board complete, waiting for the network |
| Neural network | In development |

## Stack

- **Neural network:** PyTorch, CUDA
- **Rules engine:** C++20, CMake
- **Web interface:** React, TypeScript, Vite

## Project structure

| Folder | Contents |
|---|---|
| `network/` | Neural network, Maia-3 and the connection to the rules engine |
| `src/` | Board representation, move generation, game rules and parallel games |
| `tests/` | Rules engine tests, including perft |
| `web/` | Web interface |

## Setup

### Rules engine

Requires CMake 3.25 or later and a C++20 compiler.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

### Python

Requires Python 3.10 or later and Git. For GPU support on Windows, install PyTorch from [pytorch.org](https://pytorch.org/get-started/locally/) first.

```bash
pip install -r network/requirements.txt
```

Set the `RULES_ENGINE` environment variable to the path of the `play` program built above.

### Web interface

Requires Node.js 22.12 or later.

```bash
cd web
npm install
npm run dev
```

Open http://localhost:5173.

## License

The code in this repository is released under the [MIT License](LICENSE).

Maia-3 is installed separately and is licensed under AGPL-3.0. Its terms apply if you distribute or host this project together with it.

## Acknowledgements

- Maia-3: Monroe et al., [Chessformer: A Unified Architecture for Chess Modeling](https://openreview.net/forum?id=2ltBRzEHyd), ICLR 2026.
- Perft reference counts: [Chess Programming Wiki](https://www.chessprogramming.org/Perft_Results).
