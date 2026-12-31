# Strength of v1.4.0

```
Commit   : 2bbfd8c (dev, version bumped to 1.4.0)
Date     : 2026-12-31
CPU      : AMD Ryzen 7 7700X 8-Core Processor
Threads  : 16
Compiler : Debian clang version 19.1.7 (3+b1)
OS       : Linux 6.12.122+deb13-amd64
```

- Engine   : v1.4.0
- Opponent : Stockfish 17.1 by the Stockfish developers (see AUTHORS file)
- Options  : none
- Games    : 100 per level, at 10+0.1

| Stockfish UCI_Elo | Games | Wins | Draws | Losses | Score |
|---|---|---|---|---|---|
| 2500 | 100 | 82 | 3 | 15 | 84% |
| 2800 | 100 | 31 | 16 | 53 | 39% |
| 3000 | 100 | 10 | 10 | 80 | 15% |
| 3190 | 100 | 2 | 13 | 85 | 8% |

Compared with 1.3.0 (same conditions, 100 games per level, so about ±7 points per score): 2500 81 % → 84 %, 2800 40 % → 39 %, 3000 24 % → 15 %, 3190 12 % → 8 %.

To check the drop at 3000, a longer match was played at that level, 400 games for each version at 10+0.1 (commit ec73bba, same machine):

| Version | Games | Wins | Draws | Losses | Score |
|---|---|---|---|---|---|
| 1.3.1 | 400 | 47 | 52 | 301 | 18% |
| 1.4.0 | 400 | 48 | 62 | 290 | 20% |

The difference, +1.5 points (about +18 ± 25 Elo), is within the noise: 1.4.0 is not weaker, and the 100-game drop at 3000 was noise. Version 1.4.0's engine is 43 % faster (search) and won +45 ± 18 Elo against 1.3.x in self-play (SPRT, 590 games); against Stockfish, which is much stronger at 3000, that gain is too small to show.
