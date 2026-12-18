# Strength of v1.1.0

```
Commit   : b3c1374 (tag v1.1.0)
Date     : 2026-12-18
CPU      : AMD Ryzen 7 7700X 8-Core Processor
Threads  : 16
Compiler : Debian clang version 19.1.7 (3+b1)
OS       : Linux 6.12.121+deb13-amd64
```

- Engine   : v1.1.0
- Opponent : Stockfish 17.1 by the Stockfish developers (see AUTHORS file)
- Games    : 100 per level, at 10+0.1

| Stockfish UCI_Elo | Games | Wins | Draws | Losses | Score |
|---|---|---|---|---|---|
| 1900 | 100 | 82 | 6 | 12 | 85% |
| 2200 | 100 | 71 | 3 | 26 | 72% |
| 2500 | 100 | 44 | 9 | 47 | 48% |
| 2800 | 100 | 9 | 8 | 83 | 13% |

Measured with `scripts/strength.sh v1.1.0 1900 2200 2500 2800`. About even against Stockfish limited to 2500 at this fast time control: a rough measure to compare versions, not a human rating (Stockfish's `UCI_Elo` is calibrated at a longer time control).
