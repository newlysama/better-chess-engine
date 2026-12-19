# Phase 2: redesign results

Measured on 2026-12-19, branch `feature/frontend-redesign`. Baseline: [phase-0-baseline.md](phase-0-baseline.md).

## Lighthouse (12.8.2, mobile, headless Chrome)

Run on `vite preview` (port 4317) with the local game server behind its `/ws` proxy. The baseline was measured on the live site (nginx), so transfer sizes and compression are not strictly comparable.

| Page | Perf / A11y / Best practices / SEO | FCP / LCP | TBT | CLS | Speed Index |
|---|---|---|---|---|---|
| Home, phase 0 baseline (live site) | 96 / 100 / 100 / 92 | 1.9 s / 1.9 s | 0 ms | 0.063 | 3.4 s |
| Home, now (median of 3) | **97 / 100 / 100 / 100** | 1.8 s / 2.3 s | 70 ms | 0.001 | 1.8 s |
| Game, phase 0 | not measured | | | | |
| Game, now (3 runs, all equal) | **98 / 100 / 100 / 100** | 1.8 s / 2.0 s | 0 ms | 0 | 1.8 s |

Home runs: 82, 97, 97 for performance. The low run had a 357 ms long task from the lazy `HomeScene` chunk inside the TBT window (TBT 610 ms): the scene starts on `requestIdleCallback` (2 s timeout), so whether its setup lands before Lighthouse's quiet window varies from run to run.

Game page: each run opened a fresh room created by a script holding white, so Lighthouse joined as black in a live game.

## Bundle (`pnpm build`, Vite 8)

| File | Raw | Gzip |
|---|---|---|
| Main JS, phase 0 (single chunk) | 488.85 kB | 148.45 kB |
| Main JS, now (`index-*.js`) | 450.53 kB | **138.49 kB** |
| `three.module` (lazy) | 563.16 kB | 140.99 kB |
| `HomeScene` (lazy) | 11.73 kB | 4.54 kB |
| `VictoryScene` (lazy) | 1.66 kB | 0.96 kB |
| `qrcode` (lazy) | 20.61 kB | 7.29 kB |
| CSS, phase 0 | 29.51 kB | 6.13 kB |
| CSS, now | 31.27 kB | 6.99 kB |

`three` lives only in lazy chunks. Fonts (Jost, self-hosted) and piece SVGs are separate assets.

## Tests

| Suite | Result |
|---|---|
| `pnpm lint` | pass |
| `pnpm test` (Vitest) | 66 / 66 in 11 files |
| `pnpm test:e2e --workers=2` (Playwright, Chromium) | 48 / 48 (45 before, plus 3 a11y tests) |

## Accessibility (axe, `@axe-core/playwright` 4.14.1)

`e2e/a11y.spec.ts` checks home (390×844) and its invite sheet, the invite panel while waiting for a player, the game page (desktop and phone) and the end screen after a resignation (both sides). Result: **0 serious or critical violations**, no rule excluded.

Fixes made on the way:

- Board coordinates moved out of the square buttons into an `aria-hidden` overlay. The visible rank digit inside `a8, Black rook` failed `label-content-name-mismatch` (WCAG 2.5.3).
- Spectator count: a screen-reader label next to it; a `title` alone is not read by most screen readers.
- Player bar: no empty second line when a player has only a name (the name now centres in the bar).
- Home character tiles: the press scale now also follows the site's own motion setting, not only the OS one.

## Detector (`impeccable`)

- `detect --json --changed`: `[]`.
- `first-viewport` at 390×844 and 1440×900: pass on home (thesis: the opponent section; action: "Play the engine") and on the game page (thesis: the board; action: square e2). Each check: thesis 100 % in view, action wholly in view and answers a click.

## Known limits

- Lighthouse ran locally on `vite preview`, not on the deployed nginx site; rerun on production after deploy for a like-for-like comparison.
- Home performance varies with the idle-time Three.js scene (one run in three at 82).
- axe does not cover a game with spectators present, the promotion dialog, the settings dialog, or the French locale.
- The motion setting reaches the home tiles on the next render of the home page: the settings dialog keeps its own state and does not notify the page.
