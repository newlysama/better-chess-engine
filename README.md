# ♟️ Better Chess Engine

A chess engine written in **C++23**, built around **bitboards** and **magic bitboards** for fast, rigorously tested legal move generation (validated via *perft*). The project includes a playable console interface, a parallelized benchmark suite, and a comprehensive test suite.

> ⚠️ **Before you start**: this repository is a **rules and move-generation engine**, not (yet) an artificial intelligence. There is no evaluation function and no search algorithm (minimax / alpha-beta): you can play two human players locally, in the console.

---

## Table of Contents

- [Features](#features)
- [What's not implemented yet](#whats-not-implemented-yet)
- [Project architecture](#project-architecture)
- [Requirements](#requirements)
- [Installing dependencies](#installing-dependencies)
- [Building](#building)
- [Usage](#usage)
- [How to play](#how-to-play-in-the-console)
- [Tests](#tests)
- [Performance](#performance)
- [Generating magic numbers](#generating-magic-numbers-advanced)
- [License](#license)

---

## Features

### 🧠 Bitboard-based board representation
Each position is stored as a set of 64-bit `Bitboard`s (one bit per square), with a dedicated bitboard per color and per piece type. This representation enables very fast bitwise operations to compute occupancy, attacks, and moves.

### ⚡ Magic Bitboards for sliding pieces
Moves for rooks, bishops, and queens (which inherits from both) are computed using **magic bitboards**: precomputed "magic" numbers allow the attack bitboard for a given occupancy to be retrieved instantly via a single multiply-and-shift. A dedicated build mode (`generate_magics`) lets you regenerate these magic numbers from scratch.

### 📜 Full legal move generation
The engine generates legal moves piece by piece (pawns, knights, bishops, rooks, queens, king) and handles all special moves:
- Castling (kingside and queenside, for both colors)
- En passant capture
- Promotion (with piece selection)
- Pawn double push

### 🛡️ Check, double-check, and pin detection
The board state continuously computes squares attacked by the opponent, pieces giving check to the king, blocking squares against a check from a sliding piece, and the allowed destinations for each pinned piece — ensuring only strictly legal moves are generated.

### ↩️ Make / unmake system with a search stack
When exploring positions (perft, and later search), every move made through a `SearchStack` saves the previous state needed to undo it: castling rights, en passant square, move counters, check-related flags, captured piece, legal moves list, etc. This stack (up to 256 plies deep from the exploration's root) allows instant move undo without recomputing the position. Each exploration thread owns its own `SearchStack`.

### 🎯 Game history and end of game detection
Moves actually played in a game go through `Game::playMove` / `Game::playUciMove`, which validate them and record them in an unbounded history (`Game::undoMove` replays the game from its starting position). The game status is computed after each move:
- **Automatic end**: checkmate, stalemate, insufficient material, fivefold repetition, 75-move rule
- **Claimable draws**: threefold repetition, 50-move rule

Repetitions are detected with **Zobrist hashing** (the en passant square only counts when the capture is actually possible).

### 📥 FEN parsing, validation and export
A position can be initialized from a standard **FEN** string, with strict validation of every field (piece placement, side to move, castling rights, en passant square, move counters) and explicit error messages when the FEN is invalid. Any position can be exported back to FEN (`Game::toFen`).

### 🔤 UCI move notation
Moves can be converted to and from **UCI** notation (`e2e4`, `e7e8q`), with explicit error messages for malformed or illegal moves.

### 🖥️ Playable console interface
A console mode (`-Dconsole=true`) renders the board with colored Unicode pieces inside an ASCII grid, and lets two human players play against each other:
- Moves entered as "from square + to square", e.g. `A2B3`
- Undo the last move (`U`)
- Offer a draw after the 50-move rule (`draw`)
- Interactive prompt for the promotion piece
- Automatic end of game on checkmate and automatic draws

### 🌐 Online game server
A server mode (`-Dserver=true`) lets anyone play online, with **JSON over WebSocket** (Boost.Beast):
- Create a room and share its **invitation code**; the second player joins with it and the game starts
- **Spectate** any game with the same code
- Server-authoritative moves (UCI notation), resignation, draw offers and claims
- Reconnection with a session token: a disconnected player keeps their seat
- Inactive rooms are purged automatically, `GET /health` for monitoring

The protocol is documented in [`docs/server-protocol.md`](docs/server-protocol.md).

### 🚀 Performance benchmark (perft)
A benchmark mode runs the `perft` function (exhaustive count of reachable positions at a given depth) across 35 varied FEN positions, reporting nodes per second for each. The root-level computation is **parallelized with Intel oneTBB** to take advantage of multiple cores.

### 🧪 Test suite (GoogleTest)
Tests cover:
- FEN parsing (`test_fen_constructor.cpp`) and export (`test_fen_export.cpp`)
- Make/unmake symmetry through the search stack (`test_make_unmake.cpp`)
- UCI move notation (`test_uci.cpp`)
- Game history, undo and end of game detection (`test_game_status.cpp`)
- Move generation (`test_movegen.cpp`)
- Perft-based validation with detailed per-move-type counters — captures, castles, en passant, promotions, checks (`test_perft.cpp`)

### 📝 Logging (spdlog)
The project uses **spdlog** for logging. In `debug`/`profile` mode, logs (trace level) are printed to the console; in `release`/`test` mode, only `warning`-level logs and above are kept, written to `logs/engine.log`.

The online server has its own `server` logger (`SERVER_LOG_*` macros), filtered at runtime instead of compile time, so its `info` logs (connections, rooms, game results) are kept in `release` mode, where they go to stdout and to `logs/server.log` (5 rotating files of 10 MiB). Refused client actions and played moves are logged at `debug` level. Session tokens are never logged.

### 🔧 Continuous integration
A GitHub Actions pipeline (`.github/workflows/build.yml`) automatically builds the project across every relevant combination of modes and options, and runs the test suite on every pull request.

---

## What's not implemented yet

- **Web interface**: the server is ready, the web client (TypeScript) is not written yet.
- **Clocks**: games have no time control yet, and a disconnected player is never declared forfeit.
- **AI / automated opponent**: no search algorithm (minimax, alpha-beta, MCTS, etc.) or position evaluation function exists yet. The engine produces legal moves but doesn't "choose" a move for you.

---

## Project architecture

```
better-chess-engine/
├── src/
│   ├── conf/               # Configuration paths (logs, console header...)
│   ├── engine/
│   │   ├── board/          # Bitboards, masks, magic numbers, State
│   │   ├── core/           # Enums (Piece, Color, MoveType...), types, constants
│   │   ├── game/            # Game (make/unmake), Move, MoveList (generation)
│   │   ├── magics_generator/# Magic number generation
│   │   └── benchmark/       # Parallelized perft benchmark (TBB)
│   ├── logging/             # spdlog wrapper
│   ├── server/
│   │   ├── core/            # Rooms, lobby and JSON protocol (no network)
│   │   └── network/         # WebSocket server (Boost.Beast)
│   ├── main/
│   │   ├── main.cpp         # Entry point, dispatch based on build mode
│   │   ├── options.h        # CLI argument parsing
│   │   ├── console_runner/  # Console game loop
│   │   └── server_runner/   # Online server startup
│   ├── ui/console/          # Board rendering in the console (ANSI + Unicode)
│   └── utils/               # Various utility functions
├── docs/                      # Online server protocol
├── tests/
│   ├── engine/                # GoogleTest unit tests (engine)
│   └── server/                # GoogleTest unit tests (rooms, lobby)
├── meson.build                # Main build file
├── meson_options.txt         # Build options (mode, console, server, generate_magics)
└── requirements.txt           # Required system packages (spdlog, gtest, oneTBB)
```

---

## Requirements

The project targets **Linux** (tested on Ubuntu 24.04) and requires:

| Tool / Library | Purpose |
|---|---|
| C++23 compiler (Clang 19 or GCC 14 recommended) | Compilation |
| [Meson](https://mesonbuild.com/) | Build system |
| [Ninja](https://ninja-build.org/) | Build backend |
| [Intel oneTBB](https://github.com/oneapi-src/oneTBB) (`libtbb-dev`) | Parallelizes the perft benchmark and the `generate_magics` mode |
| [spdlog](https://github.com/gabime/spdlog) (`libspdlog-dev`) | Logging |
| [GoogleTest](https://github.com/google/googletest) (`libgtest-dev`) | Required only for the `test` mode |
| [nlohmann/json](https://github.com/nlohmann/json) (`nlohmann-json3-dev`) | JSON protocol, required for the `server` option and the `test` mode |
| [Boost](https://www.boost.org/) ≥ 1.81 (`libboost-dev`, Asio / Beast) | WebSocket server, required only for the `server` option |

---

## Installing dependencies

On Ubuntu/Debian:

```bash
sudo apt-get update
sudo apt-get install -y \
  meson ninja-build \
  clang-19 lld-19 g++-14 build-essential \
  libspdlog-dev libgtest-dev libtbb-dev \
  nlohmann-json3-dev libboost-dev
```

Then, to use Clang as the compiler (recommended, as done in CI):

```bash
export CC=clang-19
export CXX=clang++-19
```

### Or: build inside Docker

No local toolchain needed — the `Dockerfile` at the repo root carries the
same packages CI installs. Build the image once, then mount the repo into
it for any build:

```bash
docker build -t bce-builder .
docker run --rm -it --user "$(id -u):$(id -g)" -v "$PWD":/workspace bce-builder
# inside the container:
meson setup build -Dmode=release -Dconsole=true
ninja -C build
./build/src/main/chess
```

`--user "$(id -u):$(id -g)"` keeps build artifacts owned by you instead of
root (the container runs as root by default).

---

## Building

The project uses **Meson**, with a "single-mode build" system: each executable is compiled for **one** purpose at a time, selected via options passed to `meson setup`.

### Available build options

| Option | Values | Description |
|---|---|---|
| `-Dmode` | `debug` \| `profile` \| `release` \| `test` | Optimization and logging level |
| `-Dconsole` | `true` \| `false` | Builds the console-playable game |
| `-Dserver` | `true` \| `false` | Builds the online game server |
| `-Dgenerate_magics` | `true` \| `false` | Builds the magic-number generation tool |

> ⚠️ `generate_magics` is incompatible with every other option and with the `test` mode, and `server` is incompatible with the `test` mode. `console` and `server` can be combined into a single binary.

### Example: build the console-playable game (release)

```bash
meson setup build -Dmode=release -Dconsole=true
ninja -C build
```

The resulting executable is `build/src/main/chess`.

### Example: one binary to play locally and run the server

```bash
meson setup build -Dmode=release -Dconsole=true -Dserver=true
ninja -C build
./build/src/main/chess                         # local game in the console
./build/src/main/chess --server --port 8080    # online server
```

### Example: debug build (with sanitizers)

```bash
meson setup build -Dmode=debug -Dconsole=true
ninja -C build
```

To reconfigure an existing build directory with different options:

```bash
meson configure build -Dmode=release
ninja -C build
```

---

## Usage

The options accepted by the `chess` executable depend on how it was built:

| Option | Available in |
|---|---|
| *(none)*: start a game (or the server, in server-only builds) | `-Dconsole=true` builds |
| `--fen <fen>` | `-Dconsole=true` builds |
| `--server`: start the online server (optional in server-only builds, which always start it) | `-Dserver=true` builds |
| `--address <ip>` (default `127.0.0.1`), `--port <port>` (default `8080`), after `--server` | `-Dserver=true` builds |
| `--bench <depth>` | every build except `-Dgenerate_magics=true` |

```bash
# Start a game from the standard starting position (console build)
./build/src/main/chess

# Start a game from a custom FEN position (console build)
./build/src/main/chess --fen "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1"

# Run the performance benchmark (perft) at a given depth (1 to 10), console build or not
./build/src/main/chess --bench 6
```

```bash
# Start the online server, reachable from other machines on port 9000 (server build)
./build/src/main/chess --server --address 0.0.0.0 --port 9000
```

The server runs until `Ctrl+C` / `SIGTERM`. In production, put it behind a reverse proxy handling TLS (`wss://`).

The benchmark doesn't need the console, so you can build a benchmark-only binary:

```bash
meson setup build-bench -Dmode=release
ninja -C build-bench
./build-bench/src/main/chess --bench 6
```

The `--bench` mode runs a parallelized *perft* across 35 test positions and reports, for each one, the number of nodes searched, the elapsed time, and nodes per second, followed by an overall summary (min/max/average).

---

## How to play (in the console)

Once the game starts, the board is displayed and the program waits for input:

- **Play a move**: enter the starting square followed by the destination square, e.g. `A2B3` for a pawn push, or `E1G1` for White's kingside castle.
- **Undo the last move**: type `U`.
- **Offer a draw**: type `draw` (only available once the half-move clock without a capture or pawn push has reached 100, i.e. the 50-move rule); the opponent must answer `yes` or `no`.
- **Promotion**: if your move pushes a pawn to the last rank, the program will prompt you for the promotion piece (`queen`, `rook`, `bishop`, or `knight`).

The game ends automatically once checkmate is detected.

---

## Tests

Build and run the test suite using the dedicated `test` mode:

```bash
meson setup build-test -Dmode=test
ninja -C build-test
./build-test/tests/test_engine
./build-test/tests/test_server
```

Or via Meson's built-in test command:

```bash
meson test -C build-test
```

The tests notably validate move generation by comparing results against known **perft** reference values (node counts and per-move-type breakdowns at various depths) on a set of well-known test positions.

---

## Performance

The `--bench` mode included in the repository (depth 6, across the 35 test positions) reports the following, for reference, on the project's development machine:

- **~1.25 billion nodes/second** at peak
- **~750 million nodes/second** on average

Full results for each version are stored in `src/engine/benchmark/` (`v1.0/`, `v1.1/`, ...).

These numbers depend heavily on the hardware used (core count, clock speed, cache size); rerun `./build/src/main/chess --bench <depth>` on your own machine to get a representative measurement.

---

## Generating magic numbers (advanced)

The magic numbers used for rook and bishop attacks are normally already precomputed in the source code (`magic_const.h`). If you want to regenerate them (for example after modifying the attack masks), build with the dedicated option:

```bash
meson setup build-magics -Dmode=release -Dgenerate_magics=true
ninja -C build-magics
./build-magics/src/main/chess
```

The program searches, for each square and each sliding-piece type, for a valid magic number and prints the result to standard output — to be manually copied into the source code.

---

## License

This project is distributed under the **MIT License**. See the [`LICENSE`](./LICENSE) file for details.

---

*Author: Thibault Thomas*
