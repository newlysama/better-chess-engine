# Phase 0: baseline of the current frontend

Measured on 2026-12-18, `main` at `904700e`, live site https://better-than-chess.pro.

## Performance (Lighthouse 12, mobile, home page)

| Metric | Value |
|---|---|
| Performance / Accessibility / Best practices / SEO | 96 / 100 / 100 / 92 |
| FCP / LCP | 1.9 s / 1.9 s |
| TBT | 0 ms |
| CLS | 0.063 |
| Speed Index | 3.4 s |
| Total transfer | 159 KiB |
| Unused JS | ~94 KiB |
| SEO fail | `robots.txt` serves the SPA (16 errors) |

The game page was not measured (it needs a live room).

## Bundle (`pnpm build`, Vite 8)

| File | Raw | Gzip |
|---|---|---|
| JS (single chunk) | 488.85 kB | 148.45 kB |
| CSS | 29.51 kB | 6.13 kB |

## Detector (`impeccable detect`)

- Source scan: 0 findings (the detector cannot compute contrast from Tailwind classes).
- Live, 390x844 and 1440x900: 2 `low-contrast` warnings. The input placeholders are 4.0:1, AA needs 4.5:1 (`components/ui.tsx:60`, `placeholder:text-stone-500`).

## Design critique (Impeccable, Nielsen heuristics)

Total **24/40** (Acceptable). Detail and screenshots: see the critique report in chat; 19 findings, 1 P0, 4 P1.

Key findings:
- **P0** No rematch / play again after a game: the only exit is "Leave".
- **P1** The primary use case (vs engine) is the 4th card, secondary button, below the fold on phone (y≈1080 on 844 px).
- **P1** Cold load shows "Offline" + disabled CTAs while the WebSocket connects.
- **P1** The board cannot be played with the keyboard; squares have no accessible names.

## Time to first move (vs engine, phone)

Anonymous visitor, 390x844, from the home page. Times are rough (tool latency included).

| Site | vs engine: taps to first move | Friend link: taps | Blocker |
|---|---|---|---|
| better-than-chess.pro | 1 (+ a scroll: the CTA is below the fold) | 1 (+1 to copy) | none |
| lichess.org | 2 (button + confirm modal) | 2 (+1 to copy, QR code) | none |
| chess.com | 4 (cookies, bot, intro modal, play) + scroll back to the board | 4 to reach the gate | sign-up wall for friend games |

Ideas to take: lichess full-width "Rematch" + analysis on the end screen, QR code and "the first person who opens this link plays you" on the invite; chess.com bot personalities (avatar, name, rating, reactions) and big thumb actions; tab title that shows "Your turn".

To check by hand on a real phone: drag-and-drop (failed under Playwright), resign confirm tap (missed once).
