# Benchmarks

The performance of each released version of the engine, measured on the project's development machine. One folder per version (`v<version>/`, the project's version from `meson.build`):

| File | What it measures | How |
|---|---|---|
| `perft.txt` | **Move generation**: generation, make / unmake, in nodes per second | `chess --bench perft 6`: a perft on 35 positions, parallelized across the root moves (all threads) |
| `search.txt` | **Search speed**, and its **signature** (total node count) | `chess --bench search`: a single-threaded search at depth 7 on the same 35 positions, from an empty table |
| `strength.md` | **Strength**: score against Stockfish limited to several levels | `scripts/strength.sh`: 100 games per level, at 10 s + 0.1 s per move |

The search's node count is deterministic: it doesn't depend on the machine, and changes only when the search's behavior does (pruning, move ordering, evaluation...). A change meant to only make the engine faster must keep it; any other engine change shows a new one.

## Results

Development machine: AMD Ryzen 7 7700X (8 cores, 16 threads), Debian 13, clang 19.

| Version | Perft 6 (16 threads) | Search depth 7 (1 thread) | Search signature | Strength |
|---|---|---|---|---|
| [1.0.0](v1.0.0/) | 1,783 M nodes/s | (no search) | | |
| [1.1.0](v1.1.0/) | 1,707 M nodes/s | 3.98 M nodes/s | 48,571,324 | [vs Stockfish](v1.1.0/strength.md) |
| [1.2.0](v1.2.0/) | 1,692 M nodes/s | 3.99 M nodes/s | 48,571,324 | same engine as 1.1.0 |
| [1.3.0](v1.3.0/) | 1,684 M nodes/s | 3.60 M nodes/s | 1,082,901 | [vs Stockfish](v1.3.0/strength.md), and the levels |
| [1.3.1](v1.3.1/) | 1,659 M nodes/s | 3.67 M nodes/s | 1,082,901 | same engine as 1.3.0 |
| [1.4.0](v1.4.0/) | 2,179 M nodes/s | 5.40 M nodes/s | 1,081,186 | [vs Stockfish](v1.4.0/strength.md) |

Notes:
- 1.0.0 was measured with the benchmark code of 1.1.0, built on the 1.0.0 engine, so that both versions run the same benchmark. Both count exactly the same nodes on every position.
- 1.1.0 is about 4 % slower at move generation than 1.0.0: making a move now updates the position's hash incrementally (for the transposition table and repetitions), which the search needs.
- 1.2.0 doesn't change the engine (console games against it, benchmarks): same signature as 1.1.0, and speeds within the measures' noise.
- 1.3.0 prunes much more (null move, LMR, futility...): depth 7 searches 45 times fewer nodes, and each node costs more (a richer evaluation), so its nodes per second can't be compared with 1.2.0's. Its strength can: +300 to +350 Elo.
- 1.4.0 makes the engine faster without changing its moves (pinned pieces in one bitboard, a captures-only generation for the quiescence search, an evaluation cache): +31 % perft, +47 % search. Only the quiescence search's captures-only generation changes the tree a little (stalemates are no longer seen there): 0.16 % fewer nodes, same best move and score on all 35 positions.
- From one run to the next, speeds vary by about 2 %: compare versions measured on the same machine, and only trust bigger differences.
- Before 1.1.0, the perft benchmark generated the moves of every position twice: its older results (about 750 M nodes/s, kept in the git history) can't be compared with these.

## Recording a version

On `dev`, once the version is bumped in `meson.build`, on a quiet machine (other programs slow the measures down):

```bash
scripts/setup-tools.sh                                   # once: fastchess and an openings book
scripts/bench.sh                                         # v<version>/perft.txt and search.txt
scripts/strength.sh . 1900 2200 2500 2800 > v<version>/strength.md
```

Then add the version's row to the table above.

## Testing a change

Each engine change is tested by playing the new version against the previous one, until a statistical test (SPRT) decides whether it is stronger:

```bash
scripts/sprt.sh . dev           # the working tree against dev, H0: +0 Elo, H1: +10 Elo
scripts/sprt.sh . dev -5 0      # a simplification: is it at least not weaker ?
```

The scripts build the versions themselves (release, UCI) from git refs (branches, tags, commits; `.` for the working tree), in `~/.cache/better-chess-engine`. Environment variables: `TC` (time control, default `10+0.1`), `CONCURRENCY` (games at a time, default half the threads minus one), `GAMES` (games per level of `strength.sh`, default 100).
