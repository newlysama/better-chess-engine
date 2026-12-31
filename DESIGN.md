---
name: Better Chess
description: Chess as a Bauhaus object. Primary colours, pure geometry, one idea per block.
colors:
  ground: "#f6f4ef"
  ink: "#121212"
  act: "#d7261e"
  act-press: "#c2221b"
  end: "#1f4e9e"
  mark: "#f2b705"
  sq-light: "#ecebe5"
  sq-dark: "#b9b6ad"
typography:
  display:
    fontFamily: "Jost Variable, system-ui, sans-serif"
    fontSize: "40px"
    fontWeight: 800
    lineHeight: 1.02
    letterSpacing: "-0.01em"
  headline:
    fontFamily: "Jost Variable, system-ui, sans-serif"
    fontSize: "24px"
    fontWeight: 700
    lineHeight: 1.33
  title:
    fontFamily: "Jost Variable, system-ui, sans-serif"
    fontSize: "17px"
    fontWeight: 700
    lineHeight: 1.4
  body:
    fontFamily: "Jost Variable, system-ui, sans-serif"
    fontSize: "15px"
    fontWeight: 400
    lineHeight: 1.33
  label:
    fontFamily: "Jost Variable, system-ui, sans-serif"
    fontSize: "13px"
    fontWeight: 400
    lineHeight: 1.25
rounded:
  none: "0px"
  full: "9999px"
spacing:
  xs: "8px"
  sm: "14px"
  md: "20px"
  gutter: "16px"
  gutter-md: "40px"
  lg: "48px"
components:
  button-cta:
    backgroundColor: "{colors.act}"
    textColor: "#ffffff"
    rounded: "{rounded.none}"
    padding: "0 20px"
    height: "58px"
  button-cta-hover:
    backgroundColor: "{colors.act-press}"
  button-solid:
    backgroundColor: "{colors.ink}"
    textColor: "{colors.ground}"
    rounded: "{rounded.none}"
    height: "52px"
  button-outline:
    backgroundColor: "{colors.ground}"
    textColor: "{colors.ink}"
    rounded: "{rounded.none}"
    padding: "0 12px"
    height: "48px"
  character-tile:
    backgroundColor: "{colors.ground}"
    textColor: "{colors.ink}"
    rounded: "{rounded.none}"
    padding: "10px"
    height: "104px"
  character-tile-selected:
    backgroundColor: "{colors.ink}"
    textColor: "{colors.ground}"
  segmented-option:
    backgroundColor: "{colors.ground}"
    textColor: "{colors.ink}"
    rounded: "{rounded.none}"
    height: "44px"
  segmented-option-selected:
    backgroundColor: "{colors.ink}"
    textColor: "{colors.ground}"
  player-bar:
    backgroundColor: "{colors.ground}"
    textColor: "{colors.ink}"
    rounded: "{rounded.none}"
    padding: "0 12px"
    height: "56px"
  player-bar-turn:
    backgroundColor: "{colors.ink}"
    textColor: "{colors.ground}"
  input-code:
    backgroundColor: "{colors.ground}"
    textColor: "{colors.ink}"
    rounded: "{rounded.none}"
    height: "56px"
---

# Design System: Better Chess

## Overview

**Creative North Star: "The Bauhaus Game Board"**

Chess as a Bauhaus object: an off-white ground, ink, three primary colours, and three shapes (triangle, square, circle). Each block of a screen carries one idea. Colour is a signal with one job each: red acts, blue ends, yellow marks. The board comes first on every screen, and every screen fits the viewport with no page scroll.

The register is playful, a game and not a tool. Delight lives in the game itself: the piece glide, the tile press, short sound blips, the three geometric characters and their lines. 3D and motion are optional extras, loaded late, and they turn off for reduced motion, weak devices, software rendering, and no WebGL. The direction refuses the category default: no dark UI, no wood or green board, no card grid of options.

**Key Characteristics:**
- Off-white ground, ink text, flat colour fields, no gradients.
- Square corners everywhere; circles only where the shape is a circle.
- 2px ink rules draw every outline, divider and frame.
- Jost at four weights; sizes in a small px set (13 / 15 / 17 / 19 / 24 / 40).
- Four characters as pure shapes: Pépin (yellow triangle), Gambit (red square), Zug (blue circle), Kaïssa (black diamond).
- One screen, no scroll: long content (the move list) scrolls inside its own box.

## Colors

Three Bauhaus primaries on a warm off-white, each with one job.

### Primary
- **Signal Red** (`act`): actions only. The main CTA bar ("Play the engine", "Rematch", "Share"), confirm resign, the "Back to game" button, the check ring on the king square, the focus ring of text fields, an error line. Gambit's colour. Text on it is white, weight 700.
- **Pressed Red** (`act-press`): hover state of every red button. Not a fill on its own.

### Secondary
- **Bauhaus Blue** (`end`): the end of a game. The finished game paints a full-bleed blue field; the draw-offer panel; small spinning "waiting" squares; the board square focus outline. Zug's colour. Text on it is paper.

### Tertiary
- **Signal Yellow** (`mark`): the last move (55 % fill plus a 2px inset ink outline), the selected square (full fill), the active move underline in the move list, the "Browsing history" and "disconnected" chips, the win triangle, text selection (50 %). Pépin's colour. Text on it is always coal.

### Neutral
- **Ground** (`ground`): page background, text on ink, white-piece fill.
- **Ink** (`ink`): text, every rule and outline, selected tiles and segments, the player bar of the side to move, the connection banner, hover tint (`ink` at 5 %), press tint (`ink` at 10 %).
- **Light Square / Dark Square** (`sq-light`, `sq-dark`): board squares only (and the light chip behind captured-material pieces). The 3D scene uses the same two values.
- **Paper / Coal** (`paper`, `coal`): the off-white and the black that never change with the theme. Paper is the text on the red and blue fields, coal the text on yellow; the side squares of the player bars (white is paper, black is coal); dialog backdrops (`coal` at 50 %).

### Dark theme
A setting (Auto, Light, Dark; Auto follows the system) swaps only the neutrals: ground becomes a dark grey (`#313338`) and ink a light grey (`#f2f3f5`). The primaries, paper, coal, the board squares and the 3D scene keep their colours. An inline script in `index.html` sets `data-theme` on `<html>` before the first paint, so a dark page never flashes light. The accessibility E2E test runs axe in both themes.

### Named Rules
**The One Job Rule.** Red acts, blue ends, yellow marks. Never use red for decoration, blue for an action outside the end field, or yellow for anything that is not "this one, now".

**The Ink On Yellow Rule.** Text on yellow is ink; text on red and blue is ground or white. The invite code tiles cycle red / blue / yellow / ink under this rule.

**The Not Only Colour Rule.** Every colour signal has a second cue: last move has an ink outline, check a 4px ring, the side to move an ink fill plus the status line in words, the active move a bold weight.

## Typography

**Display Font:** Jost Variable (self-hosted `@fontsource-variable/jost`, no CDN), with system-ui fallback
**Body Font:** Jost Variable
**Label/Mono Font:** JetBrains Mono is declared in the theme but not used by any screen.

**Character:** A geometric sans that rhymes with the triangle, square and circle. Heavy weights for the few big words, regular for the rest.

### Hierarchy
- **Display** (800, 40px, 1.02, -0.01em; 60px from lg): the result headline only ("You won!"). Invite code tiles use the same weight at 56px (40px on short screens, 9rem on desktop).
- **Headline** (700, 24px): dialog and sheet titles, the desktop "Choose your opponent". The phone section title is 18px. The brand wordmark is 24px at 800.
- **Title** (700, 17px; 22px from lg): player names. The CTA label is 19px at 700, its sub-line 14px at 400.
- **Body** (400 or 500, 15px; 16-17px from lg): status line, move list, links, row buttons (500), descriptions.
- **Label** (400, 13px): level names, badges, material, character tags, spectator count, credit.

Room codes use `tabular-nums` with wide tracking (0.12em inline, 0.35em in the code input).

### Named Rules
**The Four Weights Rule.** 400 for reading, 500 for controls, 700 for names and buttons that commit, 800 for the brand, the result and the code. No other weights.

## Layout

- **One viewport, no page scroll.** The app shell is `h-dvh` flex column: header, optional connection banner, main. Home, game, end and invite screens fit at 390×844 and 1440×900 and stay usable at 375×667. Only the move list scrolls, inside its own box (`overscroll-contain`).
- **Board-first.** Phone home: 3D board panel (flexes, max 320px tall, shrinks first), then opponent tiles, colour control, time control, red CTA, two sheet links. Phone game: opponent bar, character line, board, your bar, status row, move list (takes the rest), actions. Desktop (lg, 64rem): board on the left, panel on the right as tall as the board (home: `1fr | 26rem`; game: `auto | 1fr`, board up to 744px).
- **The board sizes itself from the space left**, with container query units: `min(100cqw, 100cqh - var(--below))` on a phone, never from the page height.
- **Secondary flows open in a sheet**, not below the fold: "Invite a friend" and "I have a code" are a bottom sheet on a phone and a centred dialog from md.
- **Containers:** `max-w-6xl` (home), `max-w-7xl` (game); gutters 16px, 40px from md.
- **Rhythm:** 8px between related controls, 14px between home blocks, 20px dialog padding, 48px between desktop columns.
- **Breakpoints:** md 48rem (header gets its 2px bottom rule, wider gutters), lg 64rem (two columns), `short` variant (height < 720px and width < 64rem) tightens the invite screen.
- **Hit targets:** 44px minimum (`h-11`), 48px action row, 52px dialog buttons, 58px CTA (64px from lg).

## Elevation & Depth

Flat. Depth comes from ink fills and 2px rules, not shadows. Modals sit on an ink backdrop at 50 %; the promotion picker sits on ink at 45 % over the board.

### Shadow Vocabulary
- **Toast** (`box-shadow: 0 6px 16px rgb(18 18 18 / 0.16)`): sonner toasts only, the one floating surface.

The end field uses `box-shadow: 0 0 0 100vmax var(--color-end)` with a clip-path only to bleed the blue to both screen edges. It is a fill technique, not elevation.

### Named Rules
**The Flat Field Rule.** Surfaces are flat colour. Real light and shadow exist only inside the 3D home scene.

## Shapes

- **Square corners everywhere.** The theme sets `--radius: 0` and clears every radius token; `rounded-full` remains only for true circles (Zug, the blue logo dot, legal-move dots and capture rings).
- **2px ink rules** draw outlines (inset rings on buttons, tiles, bars, inputs), dividers between segmented options, the board frame, the desktop move-list rows and the header's bottom rule. Badges use a 1px rule.
- **The Shape primitive** (`components/Shape.tsx`): one SVG, 100×100 viewBox, `triangle | square | circle`, coloured by `currentColor`, always `aria-hidden`. It draws the characters on tiles, player bars and the win mark.
- **The logo** is a red square plus a blue circle before the wordmark.
- **The play triangle** (14×18, right-pointing) closes every red CTA bar.
- **Waiting indicator:** a 16px square (blue, or yellow in the connection banner) turning at 2.4s per turn, `motion-safe` only.

## Components

### Buttons
- **CTA bar (red):** full width, square, 58px (64px lg), label left and play triangle right; white 700 text. Hover `act-press`, press `translate-y-px`, disabled 70 %. One per screen.
- **Solid (ink):** 52px, ground text, hover ink 85 %, disabled 40 %. "Create a game", "Play", "Save".
- **Outline (row button):** 48px (52px lg), 2px inset ink ring, 500 weight, hover ink 5 %, press ink 10 %, disabled 40 %. On blue, the ring and text are ground and hover is ground 10 %.
- **Icon button:** 44px square, 2px ring, Lucide icon at 20px (settings gear, close, flip).
- **Text link:** 44px tall, underline at 4px offset on hover, hover turns red.
- **Focus:** 2px outline, 2px offset, ink (ground on blue and ink fields). Board squares use a 3px inset blue outline.

### Chips
- **Badge** ("you", "engine"): 13px, 1px current-colour ring, no fill.
- **State chip** ("Browsing history ×", "disconnected"): yellow fill, ink 13px text.

### Character tiles (signature)
Three-column radio group, 104px tall (128px lg). Shape (26px) top left, level top right, name (700) and tag below. Unselected: 2px inset ring; selected: ink fill, ground text. Press scales to 0.96 over 100ms, off under reduced motion or the site motion setting.

### Segmented control
Colour choice (White / Random / Black), time control (∞ / 3+2 / 5+3 / 10+5 / 15+10, tabular figures, ∞ read as "No limit") and language: a 2px ink ring, 2px dividers, 44px options; selected is ink fill.

### Inputs
Ground fill, 2px inset ink ring, square. Focus turns the ring red, no outline. The code input is 56px, 24px 700 centred, wide tracking, uppercase.

### Player bar
56px (88px lg). Side to move: ink fill, ground text, and the character shape turns (motion-safe). Idle: 2px inset ring. Leading mark: the character shape for the engine, else a square in the side's colour (outlined white, filled black). Second line: level, captured-material chip (light square fill so black pieces read on ink), `+N` advantage. Last, on a clock: the time left (`role="timer"`, 19px 700 tabular, 26px lg), `m:ss`, tenths under 10 s; under 20 s it sits on a red field (white text).

### Board
64 `<button data-square>` squares in an 8-column grid, 2px ink frame, coordinates in an `aria-hidden` overlay (10px, 600). Cburnett SVG pieces (GPLv2+ / CC BY-SA 3.0), loaded as URLs. Last move, selected, legal target (ink 55 % dot; capture = ring), drag hover (ink 15 %), check (4px red inset ring). Offline board drops to 55 % opacity. Promotion: four 64px (80px sm) piece buttons in a 2px-ruled strip over the board; Escape or outside tap cancels.

### End field
The game layout turns blue edge to edge: result headline (yellow triangle on a win only), detail, the character's last line, board with a 2px ground ring, then the red Rematch bar, a "Next level: {character}" outline button after a win or draw against the engine, and Leave. A rematch error shows as a ground-on-blue alert line.

### Invite panel
Replaces the board while waiting: the six-character code as coloured tiles (red / blue / yellow / ink), Share (red, when Web Share exists) else Copy link as the red bar, QR code in ink on ground, a waiting line.

### Sheets, dialogs, toasts, banner
Native `<dialog>`: ground fill, 2px ink ring, title 24px 700, 44px close button, ink 50 % backdrop; a bottom sheet on a phone, centred from md. Toasts: square, ground, 2px ink ring, 15px. Connection banner: ink bar under the header after 1.5s offline, yellow square marker, outline Retry on ink.

### Motion
- **Piece glide:** the moved piece animates from its origin square with WAAPI, 180ms, `cubic-bezier(0.33, 1, 0.68, 1)`, z-index 20. Only for a one-move step forward (castling, en passant, promotion included). A drag-drop, history jump, step back or flip snaps.
- **Tile press:** `active:scale-[0.96]`, 100ms.
- **Home 3D scene** (`three/HomeScene.tsx`, lazy chunk): a still poster `/home-board.webp` is the LCP image. On idle (2s timeout) the page tests `navigator.hardwareConcurrency >= 4`, then WebGL on a real GPU (software rendering keeps the poster). With motion allowed and a capable device the scene mounts, stays at opacity 0 until its first frame, then swaps with the poster in one commit: a hard cut, never a crossfade. The scene sways ±10° over 40s, pauses when hidden or off screen, adds light pointer parallax on a fine pointer only, and renders at most 2× DPR.
- **Victory scene** (`three/VictoryScene.tsx`, lazy): only for the winning player, with motion allowed and WebGL on a real GPU. 26 flat triangles, squares and circles in red, yellow, ink and ground fall over the blue field, bounce once, and leave within 1.5s. `aria-hidden`, no pointer events, GL context released at the end.
- **Motion gates:** `reducedMotion()` is true for the OS `prefers-reduced-motion: reduce` or the site setting "Motion: Off". Every animation checks it. Saving settings dispatches a `settings-change` window event; open screens (home scene, tile press) re-read it without a reload. No Lenis, no smooth scroll, no GSAP.

### Sound
WebAudio oscillator blips, no audio files: move 520Hz 50ms, capture 330Hz 80ms, check 880 then 660Hz, end 440 then 330Hz; gain 0.15 with exponential decay. One sound per new server move (a resync is silent). Created on first gesture; the "Sound" setting turns it off; failures never break the game.

### Characters
Engine levels as characters: easy = **Pépin** (yellow triangle, "Beginner"), medium = **Gambit** (red square, "Club player"), hard = **Zug** (blue circle, "Formidable"), max = **Kaïssa** (ink diamond, "Full strength": the engine at full strength; her shape turns to ground on an ink background). On a phone, the four level cards hide their level word (kept for screen readers). Names are proper nouns, identical in every language, marked `translate="no"`. Each speaks one of two lines per event (start, capture, check, engine wins, player wins, draw), chosen by move count so a reload says the same line. Lines appear inline (`aria-live="polite"`), never in a popup.

### i18n
- EN and FR, same key set (tests enforce). FR when the stored choice is `fr` or `navigator.language` starts with `fr`; the choice persists in `localStorage` (`bce.locale`) and sets `<html lang>`.
- FR uses tutoiement and French spacing: `\u00A0` before `:` and inside « », `\u202F` before `; ! ?`.
- Moves stay English SAN in both languages. Brand, character names and room codes carry `translate="no"`.
- The frozen EN strings in the plan's Global Constraints render verbatim.

### Accessibility
WCAG 2.2 AA; axe reports 0 serious or critical issues. The board is a labelled group with roving tabindex: arrows move focus (flipped for black), Enter or Space selects and moves; page arrow keys browse history only outside the board. Square labels read "e2, white pawn". Promotion and dialogs trap focus and close on Escape. Choice groups are `role="radiogroup"` with `aria-checked`. Status changes and copy results use live regions. Decorative shapes, pieces and scenes are `aria-hidden`.

### Frozen e2e hooks
Do not rename or remove: testids `status`, `room-code`, `result-headline`, `result-detail`, `clock-white`, `clock-black`; `data-square="<square>"` on each square button; the move list is the only `<ol>` on the game page.

## Do's and Don'ts

### Do:
- **Do** keep red for actions, blue for the end of a game, yellow for the last move and the current item.
- **Do** draw outlines with 2px ink rules and keep corners square (radius 0); round only true circles.
- **Do** fit every screen in `100dvh`; give long content its own scroll box.
- **Do** pair every colour cue with a shape, ring, weight or word.
- **Do** gate every animation on `reducedMotion()` and listen to `settings-change`.
- **Do** keep `three` in lazy chunks, behind a poster, and swap with a hard cut.
- **Do** keep SAN in English and character names untranslated.

### Don't:
- **Don't** add page scroll or a below-the-fold section; use a sheet.
- **Don't** add gradients, rounded cards, or shadows outside the toast.
- **Don't** use red for decoration or put white text on yellow.
- **Don't** crossfade the poster and the 3D scene.
- **Don't** add popups or modals for the characters' lines.
- **Don't** load fonts from a CDN or use Unicode piece glyphs.
