# Strength of v1.3.0

Measured on the engine of the search phase (phase 3) of 1.3.0, before the levels were added: version 1.3.0 searches exactly the same way at full strength (same search signature, 1,082,901 nodes at depth 7). The levels only change how the website, the console and the UCI `Level` option limit it.

```
Commit   : 5bf1cff (phase 3, measured from a build of it)
Date     : 2026-12-29
CPU      : AMD Ryzen 7 7700X 8-Core Processor
Threads  : 16
Compiler : Debian clang version 19.1.7 (3+b1)
OS       : Linux 6.12.122+deb13-amd64
```

- Engine   : v1.3.0 (phase 3 snapshot, same signature)
- Opponent : Stockfish 17.1 by the Stockfish developers (see AUTHORS file)
- Games    : 100 per level, at 10+0.1

| Stockfish UCI_Elo | Games | Wins | Draws | Losses | Score |
|---|---|---|---|---|---|
| 2500 | 100 | 79 | 4 | 17 | 81% |
| 2800 | 100 | 32 | 17 | 51 | 40% |
| 3000 | 100 | 15 | 17 | 68 | 24% |
| 3190 | 100 | 4 | 15 | 81 | 12% |

Compared with 1.1.0 / 1.2.0 (same conditions): 2500 48 % → 81 %, 2800 13 % → 40 %.

## Levels

Calibrated with the UCI option `Level`, at 60+0.6, 100 games each (about ±70 Elo):

| Level | Setting | Stockfish UCI_Elo | Score | Estimate |
|---|---|---|---|---|
| easy | 1-ply search, 20 % random moves | 1320 | 12% | ≈ 975 |
| medium | 3-ply search, 6 % random moves | 1500 | 45% | ≈ 1465 |
| hard | 8,000 nodes per move | 2000 | 56% | ≈ 2040 |
| max | full strength, 1 s target, 1.5 s at most | | | the table above |
