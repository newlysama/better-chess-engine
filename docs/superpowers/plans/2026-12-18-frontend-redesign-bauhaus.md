# Frontend Redesign "Bauhaus" Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Rebuild the better-than-chess.pro web interface in the validated Bauhaus direction (classic pieces, engine characters, EN+FR, rematch, keyboard board, light GSAP + Three.js), without changing the server.

**Architecture:** Keep the data layer (`store.ts`, `protocol/`, `lib/`) and the WebSocket protocol. Replace the view layer: design tokens in Tailwind `@theme`, a house `Board` that replaces react-chessboard, a tiny i18n dictionary, new Home / Game / Invite / End screens. All delight (sound, GSAP, Three.js) sits in Part B, lazy-loaded, and switched off under `prefers-reduced-motion`.

**Tech Stack:** React 19, Vite 8, Tailwind 4, zustand 5, zod 4, chess.js, Vitest, Playwright. Added: `@fontsource-variable/jost`, `gsap` + `@gsap/react`, `three`, a QR library (Task 9). Removed: `react-chessboard`.

**Spec (read all before Task 1):**
- `PRODUCT.md` — users, principles, accessibility floor.
- `.impeccable/surfaces/frontend-src.md` — the direction contract (palette, type, first viewport). This is the visual source of truth.
- Mockups: https://claude.ai/artifact/KdT13WC3KDUkgAnxQmoMXk (direction B "Bauhaus", desktop and states boards).
- `docs/redesign/phase-0-states.md` — UI states and the 22-scenario behaviour contract.
- `docs/redesign/phase-0-baseline.md` — Lighthouse, bundle, critique findings F1–F20, competitors.

## Global Constraints

- No server change. Protocol is `docs/server-protocol.md`.
- Node 26.15.1 (machine default). `engines.node` stays `>=20.19`.
- Palette: ground `#f6f4ef`, ink `#121212`, red `#d7261e` (actions only), blue `#1f4e9e` (end of game, Zug), yellow `#f2b705` (last move, Pépin). Board squares `#ecebe5` / `#b9b6ad`. Square corners, 2px rules.
- Type: Jost, self-hosted via `@fontsource-variable/jost`. No CDN font.
- Pieces: classic Staunton SVG set (not Unicode glyphs: U+265F renders as emoji on iOS). Record source + license in `frontend/src/board/pieces/LICENSE.md`.
- Characters: easy = Pépin (yellow triangle), medium = Gambit (red square), hard = Zug (blue circle).
- Languages: EN + FR. FR when `navigator.language` starts with `fr`, else EN. User choice persists in localStorage.
- **Frozen EN copy** (e2e reads these, they must render verbatim in EN): "Waiting for your opponent", "Your opponent's turn", "Your turn", "White to move", "Game over", "The engine is thinking…", "Offer a draw", "Draw offered", "Decline", "Accept", "Resign", "Confirm", "Leave", "Create a game", "Use it here", "Draw", "By agreement", "You lost", "You won!", "White wins", "Checkmate", "Resignation", "alice offers a draw" (template `{name} offers a draw`), "Engine (Easy)" (template `Engine ({level})`), "engine", "Send this code to your opponent", "Waiting for a player…", "Browsing history", "Room not found: ZZZZZZ" (server text), "disconnected", "This game has already started : you are watching it", "This session is open in another tab or window.", "Your name", "Save", "Invitation code", "Play", "Watch", "Your color", "Engine level", "Your color against the engine", "Play the engine", "Choose the promotion piece", "Promote to queen|rook|bishop|knight".
- **Frozen DOM hooks:** testids `status`, `room-code`, `result-headline`, `result-detail`; `[data-square="e2"]` on each square; the move list is the only `<ol>` on the game page and shows English SAN in EN.
- Playwright pins `locale: "en-US"`.
- **No page scroll** (user request, 2026-12-18): home, game, end and invite screens fit the viewport (`100dvh`) at 390×844 and 1440×900, and stay usable down to 375×667. Long content (move list) scrolls inside its own box. Secondary home flows (invite a friend, join by code) open in a sheet/dialog, not below the fold.
- **Home 3D** (user request): the home board is a real Three.js scene (Task 12 scene pulled forward), not the CSS iso board.
- Motion: every animation checks `prefers-reduced-motion: reduce` and becomes instant. No Lenis. No smooth scroll.
- Budget: main JS chunk gzip ≤ 148.45 KB (baseline). `three` lives only in lazy chunks. Lighthouse mobile ≥ 96 / 100 / 100 / 92.
- Accessibility: WCAG 2.2 AA, colour never the only cue, every control reachable by keyboard.
- Skills per task: read `craft-floor.md` (impeccable) before any UI edit; `gsap-skills:gsap-react` + `gsap-performance` before GSAP code; check the `react-bits` catalogue before a hand-made effect.
- Commit after each task on `feature/frontend-redesign`. Do not push.

## Review Focus

1. **Socket not yet open when the user taps a CTA** (cold load, slow network): the tap must queue, not toast "Not connected to the server" and drop. Test in Task 6.
2. **Rematch when the engine capacity is full (32 games)**: the server error must show as a readable message on the end screen, and the user stays on it. Test in Task 8.
3. **Promotion by keyboard and by drag** both open the dialog, and Escape cancels without sending a move. Test in Task 3.
4. **Locale switch mid-game**: SAN in the move list and the frozen hooks stay intact; only copy changes. Test in Task 2 (unit) and Task 10 (e2e FR).
5. **WebGL missing or slow device** (Three.js home scene): the static board fallback renders, no console error, CTA still above the fold at 390×844. Test in Task 12.

---

## File Structure

```
frontend/src/
  i18n/en.ts, fr.ts, index.ts        dictionary + useT() + locale store          (Task 2)
  i18n/i18n.test.ts
  board/Board.tsx                    64 square buttons, click/drag/keyboard        (Task 3)
  board/PromotionDialog.tsx
  board/pieces/*.svg, LICENSE.md, Piece.tsx
  board/useBoardKeys.ts              roving tabindex logic (pure reducer)
  board/useBoardKeys.test.ts
  characters.ts, characters.test.ts  level → character + reactions                (Task 4)
  components/Shape.tsx               triangle/square/circle primitive              (Task 4)
  lib/settings.ts, settings.test.ts  persisted engine level, colour, sound, motion (Task 5)
  store.ts                           + send queue, rematch()                       (Tasks 6, 8)
  pages/HomePage.tsx                 board-first home                              (Task 7)
  pages/GamePage.tsx                 game + end screen                             (Task 8)
  components/EndScreen.tsx                                                         (Task 8)
  components/InvitePanel.tsx         code tiles, QR, share, copy                   (Task 9)
  components/SettingsDialog.tsx      name, language, sound, motion                 (Task 7)
  lib/sound.ts                       WebAudio blips                                (Task 11)
  three/HomeScene.tsx, VictoryScene.tsx   lazy                                     (Tasks 12, 13)
```

Removed: `components/ChessBoard.tsx`, `components/ResultCard.tsx` (replaced), dependency `react-chessboard`.

---

# Part A — Core (shippable on its own)

### Task 0: Green baseline under Node 26

**Files:** Modify `frontend/playwright.config.ts` (`use` block).

- [ ] **Step 1:** Build the server: `meson setup build -Dmode=release -Dserver=true && ninja -C build` (repo root). Expected: `build/src/main/chess` exists. If meson is missing: `brew install meson ninja`.
- [ ] **Step 2:** In `frontend/`: `pnpm install --frozen-lockfile && pnpm lint && pnpm test && pnpm build`. Expected: all pass; record the gzip size of `dist/assets/index-*.js` (baseline 148.45 KB).
- [ ] **Step 3:** Add `locale: "en-US"` to `use` in `playwright.config.ts`.
- [ ] **Step 4:** `pnpm test:e2e`. Expected: all specs pass. If any fail before any change, stop and report: the baseline is not green.
- [ ] **Step 5:** Commit `test: pin e2e locale to en-US`. Also commit `PRODUCT.md`, `docs/redesign/`, `.impeccable/` and this plan in a separate `docs: redesign phase 0 and plan` commit.

### Task 1: Design tokens and font

**Files:** Modify `frontend/src/index.css`, `frontend/package.json`, `frontend/src/main.tsx`. Fix `frontend/src/components/ui.tsx:60` (F20).

**Interfaces — Produces:** Tailwind tokens `bg-ground`, `text-ink`, `bg-act` (red), `bg-end` (blue), `bg-mark` (yellow), `bg-sq-light`, `bg-sq-dark`, `font-sans` = Jost, `border-2` rules, `--radius: 0`.

- [ ] **Step 1:** `pnpm add @fontsource-variable/jost`; import it in `main.tsx`.
- [ ] **Step 2:** In `index.css` `@theme`: define `--color-ground #f6f4ef`, `--color-ink #121212`, `--color-act #d7261e`, `--color-end #1f4e9e`, `--color-mark #f2b705`, `--color-sq-light #ecebe5`, `--color-sq-dark #b9b6ad`, `--font-sans "Jost Variable", system-ui, sans-serif`. Set body `bg-ground text-ink`. Placeholder colour must reach ≥ 4.5:1 on ground (use ink at 70%).
- [ ] **Step 3:** `pnpm build && pnpm test:e2e`. Expected: green (visual change only).
- [ ] **Step 4:** Commit `feat(ui): bauhaus tokens and self-hosted Jost`.

### Task 2: i18n dictionary

**Files:** Create `src/i18n/en.ts`, `src/i18n/fr.ts`, `src/i18n/index.ts`, `src/i18n/i18n.test.ts`.

**Interfaces — Produces:**
- `type Locale = "en" | "fr"`
- `const en` — flat `Record<string, string>`, keys like `status.yourTurn`; templates use `{name}`.
- `const fr: Record<keyof typeof en, string>` (type error if a key is missing).
- `detectLocale(nav: string | undefined, stored: string | null): Locale`
- `useLocale(): [Locale, (l: Locale) => void]` (persists to localStorage key `bce.locale`, sets `<html lang>`).
- `useT(): (key: keyof typeof en, vars?: Record<string, string | number>) => string`
- `t(locale, key, vars)` pure function behind `useT`.

- [ ] **Step 1: Failing tests** in `i18n.test.ts`:
  - `detectLocale("fr-FR", null) === "fr"`, `detectLocale("en-US", null) === "en"`, `detectLocale("fr-FR", "en") === "en"`, `detectLocale(undefined, null) === "en"`.
  - `t("en", "draw.offered", { name: "alice" }) === "alice offers a draw"`.
  - Every frozen EN string of Global Constraints appears as a value of `en` (loop over a literal array copied from Global Constraints, templates written with their placeholder).
  - `Object.keys(fr).sort()` equals `Object.keys(en).sort()`.
- [ ] **Step 2:** `pnpm test src/i18n` → FAIL (module missing).
- [ ] **Step 3:** Implement. Move every user-visible string of the existing components into `en`; write `fr`. SAN is never translated.
- [ ] **Step 4:** `pnpm test src/i18n` → PASS.
- [ ] **Step 5:** Commit `feat(i18n): EN/FR dictionary with locale detection`.

Components switch to `useT()` as each later task rewrites them; Task 10 removes any literal left.

### Task 3: House Board (replaces react-chessboard)

**Files:** Create `src/board/Board.tsx`, `PromotionDialog.tsx`, `Piece.tsx`, `pieces/*.svg` (12 files), `pieces/LICENSE.md`, `useBoardKeys.ts`, `useBoardKeys.test.ts`. Modify `pages/GamePage.tsx` (swap component). Delete `components/ChessBoard.tsx`. `pnpm remove react-chessboard`.

**Interfaces:**
- Consumes: `groupLegalMoves`, `isPromotion`, `pieceColorAt`, `findKing` from `lib/game.ts`.
- Produces: `<Board fen: string; orientation: Color; legalMoves: string[]; lastMove?: {from, to}; check?: string; interactive: boolean; onMove(uci: string): void />`.
- `moveFocus(square: string, key: "ArrowUp"|"ArrowDown"|"ArrowLeft"|"ArrowRight", orientation: Color): string` in `useBoardKeys.ts` — pure, clamps at edges, arrows follow screen direction (flipped for black).

Behaviour (copy from the current ChessBoard where it exists):
- Each square is a `<button data-square="e2" aria-label="e2, white pawn">` (empty: `"e2"`). Roving tabindex: one square has `tabIndex=0`.
- Click/Enter/Space on own piece selects it, shows legal targets (dot; capture = ring). Second activation on a target sends the move.
- Pointer drag: starts after 4 px movement; drop on a legal square sends the move; else snaps back.
- Promotion: `role="dialog"` named "Choose the promotion piece", buttons "Promote to queen|rook|bishop|knight". Escape closes without move.
- Last move squares use `bg-mark` at 55% + a 2px inset ink outline (colour is not the only cue). Check square: red inset ring.
- Pieces: pick a classic SVG set with a permissive license (e.g. Cburnett, CC BY-SA 3.0 / GPL — attribution in LICENSE.md and in the site footer). Fill white pieces `#f6f4ef` with ink stroke, black pieces ink.
- Board history keys (ArrowLeft/End etc. in `game.spec.ts:93`) stay on the page, not on squares: handle them only when focus is not inside the board.

- [ ] **Step 1: Failing tests** `useBoardKeys.test.ts`: `moveFocus("e2","ArrowUp","white")==="e3"`, `moveFocus("e2","ArrowUp","black")==="e1"`, `moveFocus("a1","ArrowLeft","white")==="a1"`, `moveFocus("h8","ArrowRight","black")==="g8"`.
- [ ] **Step 2:** Run → FAIL.
- [ ] **Step 3:** Implement `moveFocus`, then `Board`, `Piece`, `PromotionDialog`.
- [ ] **Step 4:** Add e2e in `game.spec.ts`: `test("plays a move with the keyboard")` — focus `[data-square="e2"]`, press Enter, ArrowUp ×2, Enter; expect `sanMoves()` toEqual `["e4"]`. Add `test("Escape cancels a promotion")` using the existing promotion setup: open dialog, press Escape, expect dialog hidden and move count unchanged.
- [ ] **Step 5:** `pnpm test && pnpm test:e2e` → all PASS (existing drag and promotion specs included).
- [ ] **Step 6:** Commit `feat(board): accessible house board, drop react-chessboard`.

### Task 4: Characters and Shape

**Files:** Create `src/characters.ts`, `src/characters.test.ts`, `src/components/Shape.tsx`.

**Interfaces — Produces:**
- `type CharacterId = "pepin" | "gambit" | "zug"`
- `characterFor(level: EngineLevel): { id; name: string; shape: "triangle"|"square"|"circle"; color: "mark"|"act"|"end"; tagKey: keyof typeof en }`
- `reactionKey(event: "start"|"capture"|"check"|"engineWins"|"playerWins"|"draw", id: CharacterId, seed: number): keyof typeof en` — picks one of ≥2 lines per event, deterministic on `seed` (use move count).
- `levelAfter(level: EngineLevel): EngineLevel | null` (easy→medium→hard→null).
- `<Shape kind size className />` — inline SVG, `aria-hidden`.

- [ ] **Step 1: Failing tests:** `characterFor("easy").name === "Pépin"`, `characterFor("hard").shape === "circle"`, `levelAfter("hard") === null`, `reactionKey("check","gambit",0) !== reactionKey("check","gambit",1)`, every returned key exists in `en` and `fr`.
- [ ] **Step 2:** Run → FAIL. **Step 3:** Implement; add reaction lines to `en.ts`/`fr.ts` (tone: playful, short, never mocking the player). **Step 4:** Run → PASS.
- [ ] **Step 5:** Commit `feat: engine characters Pépin, Gambit, Zug`.

Note: the engine player name shown in `PlayerBar` keeps the frozen template `Engine ({level})` as its accessible text; the character name is shown visually beside it.

### Task 5: Persisted settings

**Files:** Create `src/lib/settings.ts`, `src/lib/settings.test.ts`. (`lib/storage.ts` stays for name/token.)

**Interfaces — Produces:** `type Settings = { level: EngineLevel; color: Color | "random"; sound: boolean; motion: "auto" | "off" }`, `loadSettings(): Settings` (zod-validated, defaults `{level:"medium", color:"white", sound:true, motion:"auto"}`), `saveSettings(p: Partial<Settings>): Settings`, `reducedMotion(s: Settings): boolean` (true when `motion==="off"` or media query matches).

- [ ] **Step 1: Failing tests:** corrupt JSON in localStorage → defaults; `saveSettings({level:"hard"})` then `loadSettings().level === "hard"`; unknown level value → default.
- [ ] **Step 2–4:** FAIL → implement → PASS.
- [ ] **Step 5:** Commit `feat: persisted play settings`.

### Task 6: Store send queue (optimistic CTAs)

**Files:** Modify `src/store.ts` (`send()` and `onOpen`). Test: create `src/store.test.ts`. Modify `e2e/pages/HomePage.ts` (`goto()` ready signal).

**Interfaces — Produces:** store keeps `queue: ClientMessage[]` (max 1 room action: a new `create_room`/`join_room` replaces a queued one). `send()` when not open: push to queue, no toast. `onOpen` → after `welcome`, flush queue in order. `ConnectionBanner` shows only after 1500 ms of not-connected.

- [ ] **Step 1: Failing test** `store.test.ts`: with a fake `Connection` (status closed), call `createRoom("white","easy")`; expect no toast and `queue.length===1`; simulate welcome; expect the fake sent `create_room` once and queue empty. Second test: two `createRoom` calls queued → only the last is sent.
- [ ] **Step 2–4:** FAIL → implement → PASS.
- [ ] **Step 5:** CTAs are no longer disabled while connecting. Change `HomePage.goto()`: wait for `page.getByRole("button", { name: "Play the engine" })` to be visible, instead of waiting for "Create a game" to be enabled. Add e2e `home.spec.ts`: `test("a tap before the socket opens still starts the game")` — route `/ws` with a 1 s delay (`page.routeWebSocket` delaying connect), click "Play the engine" immediately, expect `status` to reach "Your turn" or "The engine is thinking…".
- [ ] **Step 6:** `pnpm test && pnpm test:e2e` → PASS. Commit `feat(store): queue room actions until the socket is ready`.

### Task 7: Home (board-first) and Settings dialog

Load skills first: `frontend-design:frontend-design`, impeccable `craft-floor.md`.

**Files:** Rewrite `src/pages/HomePage.tsx`. Create `src/components/SettingsDialog.tsx`. Modify `src/components/Header.tsx`.

**Interfaces — Consumes:** `characterFor`, `Shape`, `loadSettings/saveSettings`, `useT`, `useLocale`, store `createRoom`, `joinRoom`, `setName`.

Layout (390×844, match the mockup "Bauhaus" phone board):
1. Header: wordmark, player name (e2e reads it in `header`), settings button (gear, label from dict).
2. Board visual (static CSS iso board in Part A; Task 12 swaps in Three.js). ≤ 330 px tall.
3. `radiogroup` "Engine level": 3 tiles 104 px, each radio labelled "Easy"/"Medium"/"Hard" + character name + tagline.
4. `radiogroup` "Your color against the engine": White / Random / Black.
5. Red full-width button. Visible text, line 1 "Play the engine" (FR "Jouer contre le moteur"), line 2 "against {character}". No `aria-label`: the accessible name is the visible text (WCAG 2.5.3), and the page object matches "Play the engine" as a substring.
6. Secondary row: "Invite a friend" disclosure containing radiogroup "Your color" + button "Create a game"; "I have a code" disclosure with input "Invitation code" + buttons "Play" / "Watch". Note `home.spec.ts` sees "Create a game" directly on home: the friend section is open by default on ≥ 768 px and its button is visible on phone below the fold (not inside a closed disclosure). Keep "Create a game" always rendered.
7. SettingsDialog (`role="dialog"`): input "Your name" + "Save", language toggle EN/FR, sound toggle, motion toggle.

- [ ] **Step 1:** Update `HomePage.ts` page object: `setName()` opens the settings dialog first (button name from dict, e.g. "Settings"). Keep every other locator.
- [ ] **Step 2:** Implement. CTA top edge must be ≤ 700 px at 390×844 (F-P1 "engine CTA below the fold").
- [ ] **Step 3:** Add e2e `home.spec.ts`: `test("engine CTA is above the fold on a phone")` — viewport 390×844, `boundingBox().y + height <= 844`. `test("engine settings persist")` — pick Hard + Black, reload, expect radios still checked.
- [ ] **Step 4:** `pnpm test:e2e` → PASS. Run `impeccable detect --json --changed` → 0 findings.
- [ ] **Step 5:** Commit `feat(home): board-first home with engine characters`.

### Task 8: Game screen, end screen and rematch

Load `craft-floor.md` first.

**Files:** Rewrite `src/pages/GamePage.tsx`, `src/components/PlayerBar.tsx`, `src/components/GameActions.tsx`, `src/components/MoveList.tsx`. Create `src/components/EndScreen.tsx`. Delete `src/components/ResultCard.tsx`. Modify `src/store.ts` (add `rematch`, `lastSetup`). Test `src/store.test.ts`.

**Interfaces — Produces (store):**
- `lastSetup: { color: Color | "random"; engine?: EngineLevel } | null` — set by `createRoom`.
- `rematch(opts?: { levelUp?: boolean }): void` — engine game: `createRoom(swap(myColor), levelUp ? levelAfter(level) : level)`; friend game: `createRoom(swap(myColor))` then the invite panel shows (new room code, link to send). `swap` uses the colour actually played, not "random".

Layout: mobile = player bar (opponent) / board full-width / player bar (you) / action row / move list. Desktop ≥ 1024 px = board 744 px left, right panel (opponent bar with character reaction line, move grid, hint "← → to review moves", your bar, actions) as in the `BauhausDesktop` mockup.
- `status` testid keeps the frozen generic text. Character reaction is a separate `<p aria-live="polite">` beside the opponent bar.
- Resign: first tap turns into "Confirm" in a **different** position (move the confirm button to the other end of the row) and reverts after 3 s (F: Confirm in same spot as Resign).
- Tab title: `"{status} · Better Chess"` updated on each state.
- EndScreen: full `bg-end` field over the board area. Testids `result-headline` / `result-detail` kept. Trophy only on a win (F: trophy on loss). Buttons: "Rematch" (primary red; engine: "Rematch against {character}"; e2e locates it with `{ name: /^Rematch/ }` because `GamePage.button()` uses `exact: true`), "Level up: {next character}" when engine won is false and `levelAfter` not null, "Leave".
- Server error on rematch (capacity) → inline message under the buttons with the server text; stay on the end screen.

- [ ] **Step 1: Failing unit tests** in `store.test.ts`: after an engine game where I was white at "easy", `rematch()` sends `create_room {color:"black", opponent:"ai", level:"easy"}`; `rematch({levelUp:true})` sends level "medium"; friend game → `create_room {color:"black", opponent:"human"}`.
- [ ] **Step 2–4:** FAIL → implement → PASS.
- [ ] **Step 5:** e2e `engine.spec.ts`: `test("rematch against the engine swaps colours")` — play engine as white, resign, confirm, click "Rematch", expect `status` to show "The engine is thinking…" (engine is white). `actions.spec.ts`: `test("rematch after a friend game shows a new invitation")` — two players, resign, click "Rematch", expect `room-code` visible and different from the old one.
- [ ] **Step 6:** e2e for Review Focus 2: `test("rematch error stays on the end screen")` — intercept the WebSocket (`page.routeWebSocket`) to answer the rematch `create_room` with `{type:"error", message:"The server is busy"}`; expect that text visible and `result-headline` still visible.
- [ ] **Step 7:** `pnpm test && pnpm test:e2e` → PASS. Commit `feat(game): bauhaus game and end screens with rematch`.

### Task 9: Invite panel

**Files:** Rewrite `src/components/InvitePanel.tsx`. Add a QR dependency: `qrcode-generator` (MIT, ~6 KB gzip, no deps) — lazy-import it inside the panel.

Behaviour: frozen text "Send this code to your opponent" and "Waiting for a player…". Code as 6 coloured tiles (cycle red/blue/yellow/ink, ink text on yellow), `room-code` testid on the wrapper with text content = code. Buttons: "Share" (`navigator.share` when present), "Copy link" (on failure show an inline error, F: silent clipboard failure), QR code (SVG), "Cancel" link → `leaveRoom()`. Copy button ≥ 44 px.

- [ ] **Step 1:** e2e `game.spec.ts`: `test("copy failure is visible")` — `page.context().grantPermissions([])` + override `navigator.clipboard.writeText` to reject; click Copy; expect an alert text.
- [ ] **Step 2:** Implement. **Step 3:** `pnpm test:e2e` → PASS (existing invite specs too).
- [ ] **Step 4:** Commit `feat(invite): code tiles, QR, share and copy feedback`.

### Task 10: States, FR pass and Part A gate

**Files:** `src/components/ConnectionBanner.tsx`, `src/App.tsx`, all components (remove literal strings), `e2e/i18n.spec.ts` (create).

- [ ] **Step 1:** Restyle the states from the `BauhausStates` mockup: connection lost banner, draw offer banner ("{name} offers a draw", Accept/Decline), spectator view with "disconnected" badge, session taken over ("Use it here"), rejoin loader on one line.
- [ ] **Step 2:** `grep -rnE '>[A-Z][a-z]+[^<{]*<' src/components src/pages` → no hits (all copy goes through `useT`).
- [ ] **Step 3:** Create `e2e/i18n.spec.ts` with `test.use({ locale: "fr-FR" })`: `test("French by default for a French browser")` — home shows "Jouer contre le moteur"; start an engine game, play e4, expect `sanMoves()` toEqual `["e4", …]` (SAN stays English) and `status` in French. `test("language choice persists")` — switch to EN in settings, reload, expect "Play the engine".
- [ ] **Step 4: Gate.** `pnpm lint && pnpm test && pnpm build && pnpm test:e2e` → all PASS. Main chunk gzip ≤ 148.45 KB. `impeccable detect --json --changed` → 0. Run impeccable `first-viewport` at 390×844 and 1440×900 and compare with the mockups.
- [ ] **Step 5:** Commit `feat: states and French locale`. Part A is shippable here.

---

# Part B — Delight (each task optional, each lazy)

### Task 11: Sound

**Files:** Create `src/lib/sound.ts`, `src/lib/sound.test.ts`; call from `GamePage.tsx`.

**Interfaces — Produces:** `soundFor(prev: RoomState, next: RoomState, me: Color): "move"|"capture"|"check"|"end"|null` (pure), `play(kind)` (WebAudio oscillator blips, < 120 ms, no audio files, no-op when `settings.sound === false` or no `AudioContext`).

- [ ] **Step 1: Failing tests** for `soundFor`: one more move without capture → "move"; material drops → "capture"; `check` set → "check" (check wins over capture); phase becomes finished → "end"; same state → null.
- [ ] **Step 2–4:** FAIL → implement → PASS. **Step 5:** Commit `feat: move sounds with mute`.

### Task 12: GSAP motion + Three.js home scene

Load `gsap-skills:gsap-react`, `gsap-skills:gsap-performance`, check `react-bits` catalogue. `pnpm add gsap @gsap/react three`.

**Files:** Modify `src/board/Board.tsx` (glide), `src/pages/HomePage.tsx`. Create `src/three/HomeScene.tsx`, `src/three/supportsWebGL.ts`.

- **Glide:** on a new `lastMove`, animate the piece from the `from` square to `to` with `useGSAP`, 180 ms, `power2.out`, transforms only. Instant when `reducedMotion()`.
- **Character tiles:** small press squash (scale 0.96) on tap; nothing on idle.
- **HomeScene:** `React.lazy` + `Suspense` with the static iso board as fallback. A board with a few classic pieces (simple lathe geometry, flat Bauhaus materials, no textures), turns slowly (≈ 1 turn / 40 s), orthographic camera matching the mockup angle. Pause on `visibilitychange` hidden and when off-screen (IntersectionObserver). Render only when `supportsWebGL()` and not `reducedMotion()` and `navigator.hardwareConcurrency >= 4`; else keep the static board. `devicePixelRatio` capped at 2. Dispose renderer on unmount.

- [ ] **Step 1:** e2e `home.spec.ts`: `test("home works without WebGL")` — `page.addInitScript` makes `HTMLCanvasElement.prototype.getContext` return null for webgl/webgl2; expect static board visible, no console error, CTA above the fold (Review Focus 5). `test("reduced motion shows the static board")` with `test.use({ reducedMotion: "reduce" })`.
- [ ] **Step 2:** Implement. **Step 3:** `pnpm build`: `three` appears only in a lazy chunk; main chunk still ≤ 148.45 KB gzip. **Step 4:** `pnpm test:e2e` → PASS.
- [ ] **Step 5:** Run Lighthouse mobile on `vite preview` home: ≥ 96 / 100 / 100 / 92 (LCP must not wait for the scene).
- [ ] **Step 6:** Commit `feat(motion): piece glide and 3D home scene`.

### Task 13: Three.js victory scene

**Files:** Create `src/three/VictoryScene.tsx`; mount from `EndScreen.tsx`.

Behaviour: only when the player won, `reducedMotion()` is false and WebGL is present. Lazy chunk (shares `three` with Task 12). ~1.5 s: 20–30 triangles/squares/circles in the palette fall and bounce once over the blue field, then the canvas unmounts. `pointer-events: none`, `aria-hidden`. Buttons usable during the animation.

- [ ] **Step 1:** Winning against the engine in a test is not practical, so unit-test a pure `shouldCelebrate(result, me, settings, hasWebGL): boolean` in `src/three/celebrate.test.ts` — true only for a win with motion and WebGL.
- [ ] **Step 2–4:** FAIL → implement → PASS. Check by hand: win a friend game in two tabs (opponent resigns).
- [ ] **Step 5:** Commit `feat(motion): victory scene`.

### Task 14: Final verification

- [ ] **Step 1:** `pnpm lint && pnpm test && pnpm build && pnpm test:e2e` → all PASS; record main chunk gzip and lazy chunk sizes.
- [ ] **Step 2:** axe: add `@axe-core/playwright` dev dep and `e2e/a11y.spec.ts` checking home, game, end screen, invite → 0 serious/critical violations.
- [ ] **Step 3:** Lighthouse mobile home and game page ≥ baseline (96/100/100/92). Record in `docs/redesign/phase-2-results.md` next to the baseline.
- [ ] **Step 4:** `impeccable detect --json --changed` → 0; `first-viewport` at 390×844 and 1440×900.
- [ ] **Step 5:** Dispatch `impeccable:impeccable-finish-reviewer` against `.impeccable/surfaces/frontend-src.md` and the artifact; fix material items.
- [ ] **Step 6:** Dispatch `impeccable:impeccable-documenter` → `DESIGN.md`. Load `web-design-guidelines` and review the changed files.
- [ ] **Step 7:** Commit `docs: design system and redesign results`.
