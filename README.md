# ♟️ Better Chess Engine

A chess engine written in **C++23**, built around **bitboards** and **magic bitboards** for fast, rigorously tested legal move generation (validated via *perft*), and the online game built on top of it: a WebSocket game server, a web interface (React + TypeScript) and a console client. The project also includes a parallelized benchmark suite and a comprehensive test suite.

> ♟️ **Play now: [better-than-chess.pro](https://better-than-chess.pro)**: create a game and send the invitation link to a friend, or play the engine. No account needed.

> 🤖 **The AI**: the engine evaluates positions and searches for the best move (see [Evaluation and search](#-evaluation-and-search)). Play it on the website at four levels (easy, medium, hard, and max: full strength), or use it in chess GUIs and engine matches through the **UCI protocol** (see [Engine (UCI)](#engine-uci)).

---

## Table of Contents

- [Features](#features)
- [What's not implemented yet](#whats-not-implemented-yet)
- [Project architecture](#project-architecture)
- [Requirements](#requirements)
- [Installing dependencies](#installing-dependencies)
- [Building](#building)
- [Usage](#usage)
- [How to play online](#how-to-play-online)
- [Web interface](#web-interface)
- [Deployment](#deployment)
- [Engine (UCI)](#engine-uci)
- [Branches and releases](#branches-and-releases)
- [How to play in the console](#how-to-play-in-the-console)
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
The board state continuously computes squares attacked by the opponent, pieces giving check to the king, blocking squares against a check from a sliding piece, and the pieces pinned to their king (a pinned piece only moves on the line through its king) — ensuring only strictly legal moves are generated.

### ↩️ Make / unmake system with a search stack
When exploring positions with perft, every move made through a `SearchStack` saves the previous state needed to undo it: castling rights, en passant square, move counters, check-related flags, captured piece, legal moves list, etc. This stack (up to 256 plies deep from the exploration's root) allows instant move undo without recomputing the position. Each exploration thread owns its own `SearchStack`. The search keeps the same undo information, plus one legal moves list per ply, generated only when a node needs its moves (most quiescence nodes stop before). The quiescence search generates only the captures and promotions (every move when in check).

### 🎯 Game history and end of game detection
Moves actually played in a game go through `Game::playMove` / `Game::playUciMove`, which validate them and record them in an unbounded history (`Game::undoMove` replays the game from its starting position). The game status is computed after each move:
- **Automatic end**: checkmate, stalemate, insufficient material, fivefold repetition, 75-move rule
- **Claimable draws**: threefold repetition, 50-move rule

Repetitions are detected with **Zobrist hashing** (the en passant square only counts when the capture is actually possible). The hash is **incremental**: kept up to date by every `makeMove` / `unmakeMove` (a few XORs per move), so positions explored by a search can be compared to the game's history, or looked up in a transposition table.

### 📥 FEN parsing, validation and export
A position can be initialized from a standard **FEN** string, with strict validation of every field (piece placement, side to move, castling rights, en passant square, move counters) and explicit error messages when the FEN is invalid. Any position can be exported back to FEN (`Game::toFen`).

### 🔤 UCI move notation
Moves can be converted to and from **UCI** notation (`e2e4`, `e7e8q`), with explicit error messages for malformed or illegal moves.

### 🤖 Evaluation and search
The engine can find the best move of a position (`src/engine/search/`), the first building block of the AI:
- **Evaluation** (`evaluate`): material and piece-square tables (PeSTO), with middle game and end game values blended according to the material left (tapered evaluation), plus:
  - **pieces**: bishop pair, rooks on open and semi-open files, mobility (squares a piece can go to, not counting the ones attacked by enemy pawns)
  - **king safety**: pawn shield in front of the castled king, and a danger growing with the square of the attacks on the squares around the king (from two attackers)
- **Search** (`Searcher`): negamax with alpha-beta pruning (principal variation search), iterative deepening with aspiration windows, quiescence search on captures and promotions (with delta pruning), check extension
- **Selectivity**: null move pruning, late move reductions, reverse futility and futility pruning: unpromising moves are searched shallower, or not at all, to search the others deeper
- **Move ordering**: transposition table move, captures by MVV-LVA, promotions, killer moves, history heuristic; captures losing material, by static exchange evaluation (SEE), come last and are skipped in the quiescence search
- **Transposition table**: fixed size cache of the searched positions, indexed by the incremental Zobrist hash, in buckets of 4 entries (one cache line). A new position replaces the least useful entry: empty, then from an older search, then shallower
- **Time management**: a target time, scaled by the best move's stability (more time when it keeps changing, less when it doesn't), past which no new depth starts, and a hard limit that stops the search
- **Evaluation cache**: the evaluations of the positions already evaluated, by their Zobrist hash (512 KiB): the same position is often evaluated again, by another move order or the next depth
- **Draws**: repetitions (including the game's history), 50-move rule, insufficient material
- **Limits**: depth, time, number of nodes, or `stop()` from another thread; a legal move is always returned

For reference, it reaches depth 14 from the starting position in 1 second, on the development machine (depth 8 in 1.2.0, before selectivity).

### ♞ UCI protocol
A UCI build (`-Duci=true`) speaks the standard **UCI protocol** on stdin / stdout, so the engine can be used in chess GUIs (Cute Chess, Arena, En Croissant...) and played against other engines with match tools (fastchess, cutechess-cli), to measure its strength. See [Engine (UCI)](#engine-uci).

### 🖥️ Playable console interface
A console mode (`-Dconsole=true`) renders the board with colored Unicode pieces inside an ASCII grid, and lets you play against the engine (or two human players against each other, with `--pvp`):
- Your color (white, black or random) and the engine's level (easy, medium, hard or max), asked at startup or given as options (`--white --easy`)
- Moves entered as "from square + to square", e.g. `A2B3`
- Undo the last move (`U`), and the engine's answer
- Claim (against the engine) or offer (to the other player) a draw after the 50-move rule (`draw`)
- Interactive prompt for the promotion piece
- Automatic end of game on checkmate and automatic draws
- Online games, against browser or console players (`--connect`, see [How to play online](#how-to-play-online))

### 🌐 Online game server
A server mode (`-Dserver=true`) lets anyone play online, with **JSON over WebSocket** (Boost.Beast), from the [web interface](#web-interface), the console (`--connect`, see [How to play online](#how-to-play-online)) or any WebSocket client:
- Create a room and share its **invitation code**; the second player joins with it and the game starts
- Or play **against the engine** (easy, medium, hard or max), which searches its moves on a pool of threads, away from the network thread
- **Spectate** any game with the same code
- Server-authoritative moves (UCI notation), resignation, draw offers and claims
- Reconnection with a session token: a disconnected player keeps their seat
- Inactive rooms are purged automatically, `GET /health` for monitoring

The protocol is documented in [`docs/server-protocol.md`](docs/server-protocol.md).

### 🎨 Web interface
A web interface (`frontend/`, **React + TypeScript**, Vite, Tailwind CSS) to play online from a browser:
- Create a game (choose your color) and share its code, its invitation link or its spectator link
- Play the engine: choose its level and your color
- Moves by click or drag and drop, legal moves highlighted, promotion piece picker
- Move list in algebraic notation, history browsing (buttons or arrow keys), material balance
- Draw offers and claims, resignation, end of game
- Automatic reconnection: a reloaded tab gets its seat back
- Works on desktop and mobile

The server stays the single source of truth: the interface only plays the legal moves it sends. `chess.js` is only used for display (algebraic notation, past positions). See [Web interface](#web-interface).

### 🚀 Performance benchmarks
Two benchmark modes run on the same 35 varied positions:
- **Move generation** (`--bench perft <depth>`): the exhaustive count of reachable positions (*perft*), **parallelized with Intel oneTBB** across the root moves.
- **Search** (`--bench search [<depth>]`): a single-threaded search at a fixed depth. Its total node count is deterministic, a *signature* that only changes when the search's behavior does.

Scripts in `scripts/` record each version's results in `benchmarks/`, test engine changes by playing matches (SPRT) and measure the engine's strength against Stockfish. See [Performance](#performance).

### 🧪 Test suites
Engine tests (GoogleTest, `test_engine`) cover:
- FEN parsing, empty squares included (`test_fen_constructor.cpp`), and export (`test_fen_export.cpp`)
- Make/unmake symmetry through the search stack (`test_make_unmake.cpp`)
- Incremental Zobrist hash, checked against the hash computed from scratch at every node of perft trees, null moves included (`test_hash.cpp`)
- Evaluation: balance, symmetry between a position and its mirror, material, bishop pair, rooks on open files, mobility, king attacks and pawn shield (`test_evaluation.cpp`)
- Search: mates in 1 and 2, tactics, draws by insufficient material and repetition, legal principal variations, depth, time and nodes limits, stop from another thread, transposition table buckets and replacement (`test_search.cpp`)
- Static exchange evaluation: winning, losing and equal captures, x-rays, the king recapturing last, en passant (`test_see.cpp`)
- The engine as a player: levels, chosen moves (`test_engine_player.cpp`)
- Benchmarks: perft counts, parallel perft, the search's deterministic node count (`test_benchmark.cpp`)
- UCI move notation (`test_uci.cpp`)
- Game history, undo and end of game detection (`test_game_status.cpp`)
- Move generation, the check state computed without it, and the captures-only generation, checked against the full one at every node of perft trees (`test_movegen.cpp`)
- Perft-based validation with detailed per-move-type counters — captures, castles, en passant, promotions, checks (`test_perft.cpp`)

UCI tests (GoogleTest, `test_uci`) cover the protocol: `go` parameters and time management, `position` parsing, `info` lines (centipawns and mates), and the engine's answers (handshake, searches, `go infinite` / `stop`, `quit`, errors).

Server tests (GoogleTest, `test_server`) cover the rooms (seats, moves, draws, resignation, clock: `test_room.cpp`), the lobby (the whole JSON protocol, reconnection, purge, clocks, games against the engine: `test_lobby.cpp`) without any network.

Options tests (GoogleTest, `test_options`) cover the command-line options: the console's color, level, FEN and two-player mode, in any order, the refused conflicts, and the benchmarks (`test_options.cpp`).

Web interface tests (Vitest, `pnpm test`) cover the parsing of the server's messages, the display helpers (algebraic notation, material balance) and the routes.

End-to-end tests (Playwright, `pnpm test:e2e`) play real games in real browsers, against the real game server: creating and joining games, moves by click and drag and drop, illegal moves, checkmate seen by the players and a spectator, promotion, history browsing, draw offers, resignation, reconnection after a reload, invitation links to started games, a session moved to another tab, and games against the engine.

### 📝 Logging (spdlog)
The project uses **spdlog** for logging. In `debug`/`profile` mode, logs (trace level) are printed to the console; in `release`/`test` mode, only `warning`-level logs and above are kept, written to `logs/engine.log`.

The online server has its own `server` logger (`SERVER_LOG_*` macros), filtered at runtime instead of compile time, so its `info` logs (connections, rooms, game results) are kept in `release` mode, where they go to stdout and to `logs/server.log` (5 rotating files of 10 MiB). Refused client actions and played moves are logged at `debug` level. Session tokens are never logged.

### 🔧 Continuous integration
A GitHub Actions pipeline (`.github/workflows/build.yml`) automatically builds the project across every relevant combination of modes and options, runs the test suites, lints, tests and builds the web interface, and runs the end-to-end tests against a freshly built server, on every pull request to `main` or `dev`.

---

## What's not implemented yet

- **Disconnection**: a disconnected player is never declared forfeit (on a clock, their time keeps running).
- **Persistence**: games are kept in memory only: restarting the server ends the running games, and finished games aren't saved.
- **Accounts and rating**: players are anonymous (a name per session).
- **TLS in the console client**: it only supports `ws://`, so it can't connect to a server deployed behind HTTPS, like [better-than-chess.pro](https://better-than-chess.pro).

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
│   │   ├── search/          # Evaluation, search, transposition table (the AI)
│   │   ├── magics_generator/# Magic number generation
│   │   └── benchmark/       # Benchmarks: move generation (parallel perft, TBB) and search
│   ├── client/              # WebSocket client (online console mode)
│   ├── logging/             # spdlog wrapper
│   ├── uci/                 # UCI protocol (commands, time management)
│   ├── server/
│   │   ├── core/            # Rooms, lobby, JSON protocol, engine player (no network)
│   │   └── network/         # WebSocket server (Boost.Beast), engine's thread pool
│   ├── main/
│   │   ├── main.cpp         # Entry point, dispatch based on build mode
│   │   ├── options.h        # CLI argument parsing
│   │   ├── console_runner/  # Console game loop
│   │   ├── online_runner/   # Online game loop in the console
│   │   └── server_runner/   # Online server startup
│   ├── ui/console/          # Board rendering in the console (ANSI + Unicode)
│   └── utils/               # Various utility functions
├── frontend/                  # Web interface (React + TypeScript, Vite)
│   ├── src/protocol/          # Server messages, validated with zod
│   ├── src/lib/               # Connection, display helpers, routing
│   ├── src/components/        # Board, players, moves, actions...
│   ├── src/pages/             # Home and game pages
│   ├── e2e/                   # End-to-end tests (Playwright)
│   ├── Dockerfile             # Web interface image (nginx)
│   └── nginx.conf.template    # nginx: static files, /ws proxy, limits, origin check
├── .github/workflows/         # CI (GitHub Actions)
├── githooks/                  # Git hooks (clang-format before each commit)
├── docs/                      # Online server protocol
├── benchmarks/                # Performance results of each version (perft, search, strength)
├── scripts/                   # Performance scripts: benchmarks, SPRT matches, strength
├── tests/
│   ├── engine/                # GoogleTest unit tests (engine)
│   ├── server/                # GoogleTest unit tests (rooms, lobby)
│   ├── uci/                   # GoogleTest unit tests (UCI protocol)
│   └── main/                  # GoogleTest unit tests (console options)
├── Dockerfile                 # Build environment image
├── Dockerfile.server          # Game server image
├── docker-compose.yml         # Server, web interface and build environment
├── docker-compose.prod.yml    # Production: Caddy (HTTPS) in front (see Deployment)
├── Caddyfile                  # Caddy configuration
├── .env.example               # Production settings, to copy to .env
├── meson.build                # Main build file
├── meson_options.txt         # Build options (mode, console, server, generate_magics)
└── requirements.txt           # Required system packages (spdlog, gtest, oneTBB, json, Boost)
```

---

## Requirements

The project targets **Linux** (tested on Ubuntu 24.04 and Debian 13) and requires:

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
| [Node.js](https://nodejs.org/) ≥ 20.19 and [pnpm](https://pnpm.io/) (through `corepack`) | Required only for the web interface |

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

### Or: use Docker

No local toolchain needed. Every image is managed with **Docker Compose** (`docker-compose.yml`):

| Service | Image | Description |
|---|---|---|
| `server` | `bce-server` (`Dockerfile.server`) | The online server, compiled in release and shipped alone in a small image (~90 MB), on port `8080` |
| `web` | `bce-web` (`frontend/Dockerfile`) | The web interface, served by nginx on port `8000`, which also proxies `/ws` to the server |
| `builder` | `bce-builder` (`Dockerfile`) | The build environment (same packages as CI), with the repository mounted. `dev` profile: not started by `up` |

```bash
docker compose up -d --build     # start the server and the web interface (http://localhost:8000)
docker compose logs -f server    # follow the server's logs
docker compose down              # stop everything
docker compose --profile dev down --volumes --rmi all   # stop everything, and remove the images and the logs volume
```

The ports can be changed with `SERVER_PORT` / `WEB_PORT` (e.g. `WEB_PORT=9000 docker compose up -d`). The server's log files are kept in the `server-logs` volume. The output of the containers (`docker compose logs`) is rotated too: 5 files of 10 MB per container.

To build or test anything inside the build environment:

```bash
HOST_UID=$(id -u) HOST_GID=$(id -g) docker compose run --rm builder
# inside the container:
meson setup build -Dmode=release -Dconsole=true
ninja -C build
./build/src/main/chess
```

`HOST_UID` / `HOST_GID` keep build artifacts owned by you instead of root.

> ⚠️ Release builds use `-march=native`: the server image only runs on CPUs of the same family as the machine that built it.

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
| `-Duci` | `true` \| `false` | Builds the UCI engine (for chess GUIs and tools) |

> ⚠️ `generate_magics` is incompatible with every other option and with the `test` mode, and `server` is incompatible with the `test` mode. `uci` can't be combined with any other option nor the `test` mode. `console` and `server` can be combined into a single binary.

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
./build/src/main/chess                         # local game against the engine, in the console
./build/src/main/chess --server --port 8080    # online server
./build/src/main/chess --connect ws://localhost:8080 --name alice   # play on a server, from the console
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
| *(none)*: start a game against the engine, asking your color and its level (or the server, in server-only builds) | `-Dconsole=true` builds |
| `--white`, `--black` or `--random`: your color against the engine | `-Dconsole=true` builds |
| `--easy`, `--medium`, `--hard` or `--max`: the engine's level | `-Dconsole=true` builds |
| `--pvp`: two players on the same console, no engine | `-Dconsole=true` builds |
| `--fen <fen>`: start from a position, with any of the options above | `-Dconsole=true` builds |
| `--server`: start the online server (optional in server-only builds, which always start it) | `-Dserver=true` builds |
| `--address <ip>` (default `127.0.0.1`), `--port <port>` (default `8080`), after `--server` | `-Dserver=true` builds |
| `--connect <url> [--name <name>] [--token <token>]`: play on an online server from the console | `-Dconsole=true -Dserver=true` builds |
| *(none)*: speak UCI on stdin / stdout | `-Duci=true` builds |
| `--bench perft <depth>` (1 to 10): move generation benchmark | every build except `-Dgenerate_magics=true` |
| `--bench search [<depth>]` (1 to 20, default 7): search benchmark | every build except `-Dgenerate_magics=true` |

```bash
# Play the engine: your color and its level are asked (console build)
./build/src/main/chess

# Play White against the easy engine, without questions (options in any order)
./build/src/main/chess --white --easy

# Play the hard engine from a custom FEN position, with a random color
./build/src/main/chess --fen "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1" --random --hard

# Two players on the same console
./build/src/main/chess --pvp

# Benchmark move generation (perft) at a given depth (1 to 10), console build or not
./build/src/main/chess --bench perft 6

# Benchmark the search at a fixed depth (default 7)
./build/src/main/chess --bench search
```

```bash
# Start the online server, reachable from other machines on port 9000 (server build)
./build/src/main/chess --server --address 0.0.0.0 --port 9000
```

The server runs until `Ctrl+C` / `SIGTERM`. In production, put it behind a reverse proxy handling TLS (`wss://`): see [Deployment](#deployment).

The benchmark doesn't need the console, so you can build a benchmark-only binary:

```bash
meson setup build-bench -Dmode=release
ninja -C build-bench
./build-bench/src/main/chess --bench perft 6
```

Both benchmarks report, for each of the 35 test positions, the number of nodes, the elapsed time and the nodes per second (and the search's best move and score), followed by a summary: total nodes, total time, overall speed, slowest and fastest positions. See [Performance](#performance).

---

## How to play online

Two players (and any number of spectators) play through a server, each one from their browser (see [Web interface](#web-interface)) or their own console. Browser and console players can play against each other.

The quickest way: open **[better-than-chess.pro](https://better-than-chess.pro)**, create a game and send the invitation link (or the code) to your opponent. Spectators use the spectator link, or *Watch* with the code.

To run your own server instead, with Docker only:

```bash
docker compose up -d --build
```

Then open http://localhost:8000, create a game and send the invitation link. Games on the website can be played on a clock (3+2, 5+3, 10+5 or 15+10: minutes + seconds per move, or no limit), against a friend or the engine; the engine's weaker levels take 1 to 3 s per move, as a human would (see [the protocol](docs/server-protocol.md#clock)). The rest of this section is about playing from the console.

**Where to connect, locally:**

| To play from | Address | Needs |
|---|---|---|
| A browser (Docker) | http://localhost:8000 | `docker compose up -d --build` (or `docker compose up -d --build web` if the server already runs) |
| A browser (development) | http://localhost:5173 | `pnpm dev` in `frontend/` (see [Web interface](#web-interface)) |
| The console | `ws://localhost:8080` | `./build/src/main/chess --connect ws://localhost:8080` |

> 💡 Port `8080` only speaks WebSocket: opening http://localhost:8080 in a browser gives a `404` (only http://localhost:8080/health answers `ok`). The browser goes through the web interface, which forwards `/ws` to the server.

To try a game alone, open two browser tabs: each tab is a different player. Browser and console players can also play against each other.

### 1. Build the console + server binary

The online console mode needs a binary built with **both** `console` and `server` options:

```bash
meson setup build -Dmode=release -Dconsole=true -Dserver=true
ninja -C build
```

> 💡 If `build/` already exists with other options, reconfigure it instead: `meson setup --reconfigure build -Dmode=release -Dconsole=true -Dserver=true && ninja -C build`. A binary built without these options answers `--connect` with a usage error.

### 2. Start a server

Either run it yourself, in its own terminal:

```bash
./build/src/main/chess --server --port 8080
```

Or with Docker, in the background (no local build needed for the server itself):

```bash
docker compose up -d --build server
docker compose logs -f server      # follow its logs
```

The server listens on port `8080` by default. If the port is already taken (another server, an old container...), pick another one: `--port 9000`, or `SERVER_PORT=9000 docker compose up -d --build server`, and use that port in the next step.

### 3. Connect each player

Each player runs, in their own terminal:

```bash
./build/src/main/chess --connect ws://localhost:8080 --name alice
```

Then:

1. The first player creates a game: `create` (random color), `create white` or `create black`. The console prints the game's **invitation code** (e.g. `K7MQ2X`).
2. The second player joins it with this code: `join K7MQ2X`. The game starts.
3. Anyone else can spectate it: `watch K7MQ2X`.

### 4. Play

The board is the local console's one, redrawn after each move (your opponent's included):

| Command | Action |
|---|---|
| `E2E4`, `e2e4` | Play a move (from square + to square) |
| `e7e8q` | Promote to a queen (`q`, `r`, `b`, `n`). Without the piece, it is asked |
| `resign` | Resign the game |
| `draw` | Offer a draw, or accept your opponent's offer |
| `decline` | Decline your opponent's draw offer |
| `claim` | Claim a draw by threefold repetition or 50-move rule (when available) |
| `board` | Redraw the board |
| `leave` | Leave the room (once the game is over, or before it starts) |
| `create`, `join <code>`, `watch <code>` | Start or join another game, once the current one is over |
| `quit` | Quit the console |

### 5. Quit and come back

When connecting, the console prints your **session token**. If you quit or lose the connection during a game, your seat is kept: reconnect with this token to get back to your game.

```bash
./build/src/main/chess --connect ws://localhost:8080 --token <token>
```

A room without any connected player is removed after 10 minutes.

### 6. Stop the server

- Started yourself: `Ctrl+C` in its terminal.
- Started with Docker: `docker compose down`. To also remove the images and the logs volume: `docker compose --profile dev down --volumes --rmi all`.

### Playing with someone on another machine

The server must listen on every network interface: `./build/src/main/chess --server --address 0.0.0.0 --port 8080` (the Docker image already does). The other player connects with your machine's address, e.g. `--connect ws://192.168.1.20:8080`, provided the port is reachable (firewall, router). Only `ws://` URLs are supported (no TLS).

### From a browser

See [Web interface](#web-interface). With Docker, other players only need a browser: they open `http://<your address>:8000`.

---

## Web interface

The web interface lives in `frontend/`. It talks to the server through `/ws` on its own host: in development, Vite proxies it to the server; in production, nginx does (see `frontend/nginx.conf.template`).

### Development

Start a server (see [How to play online](#how-to-play-online)), then:

```bash
cd frontend
corepack enable          # once, provides the pnpm version pinned in package.json
pnpm install
pnpm dev                 # http://localhost:5173, /ws proxied to ws://127.0.0.1:8080
```

To use another server: `CHESS_SERVER=ws://127.0.0.1:9000 pnpm dev`.

| Command | Action |
|---|---|
| `pnpm dev` | Development server, with hot reload |
| `pnpm build` | Type-check and build the static files in `dist/` |
| `pnpm preview` | Serve `dist/` (with the same `/ws` proxy) |
| `pnpm test` | Unit tests (Vitest) |
| `pnpm test:e2e` | End-to-end tests (Playwright), see [Tests](#tests) |
| `pnpm lint` / `pnpm format` | ESLint / Prettier |

### Production

`docker compose up -d --build` builds the `bce-web` image (static files served by nginx) and starts it with the server. To put it online with HTTPS, see [Deployment](#deployment). To serve `dist/` some other way, the web server must proxy `/ws` to the game server (WebSocket upgrade), and fall back to `index.html` for unknown paths (`/game/<code>` links). The server address can also be set at build time with `VITE_SERVER_URL=wss://example.com/ws pnpm build`.

### Browser sessions

The name is kept in the browser (`localStorage`). The session token is kept per tab (`sessionStorage`): a reloaded tab gets its seat back, while two tabs are two different players. If the same session is opened twice (a duplicated tab), the older tab offers to take it back.

---

## Deployment

To put the game online on a server (a VPS), with HTTPS. Everything runs in Docker: the server only needs Docker and git.

```
Internet ──443──> caddy (HTTPS, Let's Encrypt certificates)
                    └──> web (nginx: web interface, /ws)
                              └──> server (game server, port 8080, internal)
```

| File | Role |
|---|---|
| `docker-compose.prod.yml` | Adds `caddy` on top of `docker-compose.yml`, and stops publishing the ports of `server` and `web`: only ports `80` and `443` are reachable |
| `Caddyfile` | HTTPS for `DOMAIN` (certificates obtained and renewed automatically), compression and security headers |
| `.env.example` | Settings to copy to `.env`: the domain, and the compose files to use |
| `frontend/nginx.conf.template` | Per address limits on `/ws` (20 WebSockets at once, 1 new one per second with bursts of 20, `429` beyond), and origin check (`403` for a page of another site) |

### 1. Requirements

- A Linux server (Debian 13 or 12, Ubuntu...) with **2 GB of RAM**, or swap: the game server is compiled on the machine itself.
- A **domain name** whose DNS record (`A`, and `AAAA` for IPv6) points to the server's address. It must be active before the first start, for Caddy to get the certificate.

### 2. Prepare the server

```bash
sudo apt update && sudo apt upgrade -y
sudo apt install -y git ufw
curl -fsSL https://get.docker.com | sudo sh
sudo usermod -aG docker $USER            # use docker without sudo (log in again afterwards)
sudo ufw allow OpenSSH && sudo ufw allow 80 && sudo ufw allow 443 && sudo ufw enable
```

> ⚠️ Docker bypasses `ufw` for the ports it publishes: that's why the production configuration only publishes Caddy's ports.

With less than 2 GB of RAM, add swap:

```bash
sudo fallocate -l 2G /swapfile && sudo chmod 600 /swapfile && sudo mkswap /swapfile && sudo swapon /swapfile
echo '/swapfile none swap sw 0 0' | sudo tee -a /etc/fstab
```

### 3. Deploy

```bash
git clone https://github.com/newlysama/better-chess-engine.git    # main: the released version
cd better-chess-engine
cp .env.example .env
nano .env                                # set DOMAIN
docker compose up -d --build             # .env selects the production configuration
```

The first build takes several minutes (the game server is compiled with `-march=native`, for the server's CPU).

### 4. Check

- `https://<DOMAIN>` opens, with a valid certificate. `http://` redirects to `https://`.
- `docker compose ps`: `server` is `healthy`.
- `docker compose logs -f server caddy`: connections, certificate issuance.
- From another machine, port `8080` must **not** answer.

### 5. Update

After a new release (see [Branches and releases](#branches-and-releases)):

```bash
cd better-chess-engine
git pull                                 # on main
docker compose up -d --build
```

> ⚠️ Games are kept in memory: restarting the server ends the running games.

### Notes

- The certificates are kept in the `caddy-data` volume: don't remove it (`down --volumes`) on the server, Let's Encrypt limits the number of certificates issued per domain.
- The console client only supports `ws://` (no TLS): it can't connect to a deployed server, whose WebSocket is only reachable in `wss://` through Caddy.
- To try the production configuration locally: `DOMAIN=localhost HTTP_PORT=8081 HTTPS_PORT=8443 docker compose -f docker-compose.yml -f docker-compose.prod.yml up -d --build`, then https://localhost:8443 (Caddy's local certificate authority: the browser warns about it).

---

## Branches and releases

| Branch | Role |
|---|---|
| `main` | The released version, deployed on [better-than-chess.pro](https://better-than-chess.pro). Only updated by merging `dev` |
| `dev` | Integration: every change is merged here first |
| `feature/*`, `fix/*` | One branch per change, created from `dev`, merged into `dev` through a pull request (the CI must pass) |

The project's version is set once, in `meson.build` (`version`): the engine reports it (UCI `id name`, benchmarks). Before a release, it is bumped on `dev` and the version's performance is recorded in `benchmarks/` (`scripts/bench.sh`, `scripts/strength.sh`).

A release is a pull request from `dev` to `main`. Once merged, its merge commit is tagged (`vMAJOR.MINOR.PATCH`, e.g. `v1.0.0`), a GitHub release is published with the notes, and the server is updated (see [Deployment](#deployment)). The releases are listed on the [releases page](https://github.com/newlysama/better-chess-engine/releases).

Commit messages follow the `type: description` convention (`feat`, `fix`, `test`, `docs`, `build`, `ci`, `refactor`, `bench`...). The `githooks/pre-commit` hook formats the staged C++ files with `clang-format`; enable it once with:

```bash
git config core.hooksPath githooks
```

---

## Engine (UCI)

The UCI build turns the engine into a standard chess engine, usable by any tool speaking the [UCI protocol](https://backscattering.de/chess/uci/).

```bash
meson setup build-uci -Dmode=release -Duci=true
ninja -C build-uci
./build-uci/src/main/chess        # then type UCI commands, e.g.:
```

```
uci
position startpos moves e2e4 e7e5
go movetime 1000
```

```
info depth 1 score cp 36 nodes 40 nps 40000 time 0 pv g1f3
...
info depth 7 score cp 36 nodes 721611 nps 3419957 time 211 pv g1f3 g8f6 b1c3 f8d6 d2d4 b8c6 c1e3
bestmove g1f3
```

| Command | Support |
|---|---|
| `uci`, `isready`, `ucinewgame`, `quit` | Yes |
| `position startpos \| fen <fen> [moves ...]` | Yes (FENs without move counters are accepted) |
| `go` | `wtime`, `btime`, `winc`, `binc`, `movestogo`, `movetime`, `depth`, `nodes`, `infinite`; `ponder` and `searchmoves` are ignored |
| `stop` | Yes, also during `go infinite` (the best move is only sent after `stop`) |
| `setoption name Hash value <MiB>` | Transposition table size, 1 to 1024 MiB (default 16) |
| `setoption name Level value <level>` | Plays like the website's level: `easy`, `medium`, `hard`, `max`, or `none` (default: full strength, with the clock). A level uses its own limits and ignores the clock |
| `d` | Not UCI: prints the current position's FEN (`info string fen ...`) |

**Time management**: with `movetime`, the engine uses that time minus 30 ms (kept for the communication with the GUI). With a clock, it aims at the remaining time divided by the moves to go (30 if unknown), plus 3/4 of the increment: no new depth starts past that target, scaled from 75 % (a stable best move) to 150 % (a best move that just changed). A search in progress is stopped at 3 times the target, never more than the remaining time minus 30 ms. Errors (invalid position, unknown command...) are reported as `info string` lines, and leave the engine's state unchanged.

### Use it in a GUI

Add `build-uci/src/main/chess` as a new UCI engine in Cute Chess, Arena or En Croissant, then play against it, or make it play other engines.

### Measure a change

Engine changes are measured by playing many games against the previous version, with [fastchess](https://github.com/Disservin/fastchess) and a statistical test (SPRT), as most engines do. `scripts/sprt.sh` builds both versions and runs the match:

```bash
scripts/setup-tools.sh        # once: fastchess and an openings book, in ~/.cache/better-chess-engine
scripts/sprt.sh . dev         # the working tree against the dev branch
```

To estimate its strength, `scripts/strength.sh` plays it against Stockfish limited to several levels (`UCI_Elo`). See [Performance](#performance).

---

## How to play (in the console)

By default, you play against the engine. The program asks your color (`white`, `black` or `random`) and the engine's level (`easy`, `medium`, `hard` or `max`), unless the options gave them (`--white --easy`, see [Usage](#usage)):

| Level | How the engine plays |
|---|---|
| Easy | About 1000 Elo: a 1-ply search, and a random move one time out of five |
| Medium | About 1500 Elo: a 3-ply search, and a random move 6 % of the time |
| Hard | About 2000 Elo: 8,000 nodes per move |
| Max | Full strength: about 1 s per move (1.5 s at most) |

The levels are calibrated against Stockfish limited by `UCI_Elo`, at 60+0.6, 100 games each (`ENGINE_OPTIONS="option.Level=hard" TC=60+0.6 scripts/strength.sh . 2000`): a rough measure (±70 Elo), not a human rating. Depths and nodes, not times: a level plays as well on a slow server as on a fast machine.

Then the board is displayed. The engine plays its moves by itself (first, if it has White), and the program waits for yours:

- **Play a move**: enter the starting square followed by the destination square, e.g. `A2B3` for a pawn push, or `E1G1` for White's kingside castle.
- **Undo the last move**: type `U`. Against the engine, your last move and its answer are undone: it's your turn again.
- **Draw**: type `draw` (only available once the half-move clock without a capture or pawn push has reached 100, i.e. the 50-move rule). Against the engine, the game ends on a draw; between two players, the opponent must answer `yes` or `no`.
- **Promotion**: if your move pushes a pawn to the last rank, the program will prompt you for the promotion piece (`queen`, `rook`, `bishop`, or `knight`).

The game ends automatically on checkmate, and on the automatic draws (stalemate, insufficient material, fivefold repetition, 75-move rule).

With `--pvp`, two players play on the same console, each one in turn. To play online from the console, see [How to play online](#how-to-play-online).

---

## Tests

Build and run the test suite using the dedicated `test` mode:

```bash
meson setup build-test -Dmode=test
ninja -C build-test
./build-test/tests/test_engine
./build-test/tests/test_server
./build-test/tests/test_uci
./build-test/tests/test_options
```

Or via Meson's built-in test command:

```bash
meson test -C build-test
```

The tests notably validate move generation by comparing results against known **perft** reference values (node counts and per-move-type breakdowns at various depths) on a set of well-known test positions.

### Web interface

```bash
cd frontend
pnpm test                # unit tests (Vitest)
```

### End-to-end

The end-to-end tests (`frontend/e2e/`) drive real browsers (Chromium) through whole games. By default, they start the game server themselves, from a `-Dserver=true` build in `build/`, and the built web interface (`vite preview`):

```bash
meson setup build -Dmode=release -Dserver=true && ninja -C build    # once (or a console + server build)
cd frontend
pnpm exec playwright install chromium                                # once
pnpm test:e2e
```

| Variable | Effect |
|---|---|
| `CHESS_SERVER_BIN` | Game server binary to start (default: `../build/src/main/chess`) |
| `E2E_BASE_URL` | Test an already running site instead, e.g. `E2E_BASE_URL=http://localhost:8000 pnpm test:e2e` for `docker compose`. Nothing is started, and the tests run one at a time: behind nginx, the test browsers share one address, limited to 1 new WebSocket per second |

The tests are in `frontend/e2e/`: page objects (`pages/`), fixtures to open several players at once (`fixtures.ts`), and one file per area (`home`, `game`, `actions`, `session`, `engine`). On failure, `test-results/` keeps a screenshot, a video and (on retries) a trace of each test; in CI, they are uploaded as the `playwright-report` artifact.

---

## Performance

The results of each version are in [`benchmarks/`](benchmarks/README.md), measured on the project's development machine (AMD Ryzen 7 7700X, 16 threads):

| Version | Move generation (perft 6, 16 threads) | Search (depth 7, 1 thread) |
|---|---|---|
| 1.0.0 | 1.78 billion nodes/s | (no search) |
| 1.1.0 | 1.71 billion nodes/s | 3.98 million nodes/s |
| 1.2.0 | 1.69 billion nodes/s | 3.99 million nodes/s |
| 1.3.0 | 1.68 billion nodes/s | 3.60 million nodes/s (prunes much more: not comparable, see [`benchmarks/`](benchmarks/README.md)) |
| 1.3.1 | 1.66 billion nodes/s | 3.67 million nodes/s (same engine as 1.3.0) |
| 1.4.0 | 2.18 billion nodes/s | 5.40 million nodes/s |

The move generation benchmark is still useful next to the search one: it measures move generation alone (generation, make / unmake), which the search's speed depends on but hides behind everything else it does.

To record a new version's results, or test a change:

```bash
scripts/bench.sh                     # benchmarks/v<version>/perft.txt and search.txt (version from meson.build)
scripts/strength.sh . 1900 2200      # score against Stockfish limited to these levels
scripts/sprt.sh . dev                # is the working tree stronger than dev ?
```

These numbers depend heavily on the hardware (core count, clock speed, cache size): rerun the benchmarks on your own machine to compare versions.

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
