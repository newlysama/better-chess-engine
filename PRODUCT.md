# Product

<!-- impeccable:product-schema 1 -->

## Platform

web

## Users

- **Primary:** a casual player who wants to play a game of chess against the computer right now, on a phone or a laptop, without an account. Often a short session (a few minutes), sometimes a series of games against the same level.
- **Secondary:** a player who wants to play a friend: they create a game, send a link, and the friend lands in the game in one tap.
- **Spectators** can watch a game with a link (rare).

## Product Purpose

better-than-chess.pro is the online game built on top of a home-made chess engine (C++23, bitboards, magic bitboards). It lets anyone play the engine at three levels, or a friend through an invitation link. No account, no install. Success: a visitor makes their first move within seconds, plays again after a game, and comes back.

## Positioning

The engine is the project's own, not Stockfish: the site is the playable face of an engine whose speed and strength are measured and published. No account, no popup, no paywall, nothing between the visitor and the board: chess.com gates friend games behind a sign-up, lichess adds a setup modal.

## Operating Context

- Phone first (one hand, short sessions), laptop second.
- The server is authoritative: the client only renders the room state and sends actions (`docs/server-protocol.md`). It works over a WebSocket that can drop and reconnect (mobile tabs suspended).
- Sessions are anonymous: a name in `localStorage`, a token per tab.

## Capabilities and Constraints

- Opponents: the engine (`easy`: 2 plies + 20 % random moves, `medium`: 0.5 s per move, `hard`: 1.5 s per move) or a human via a 6-character code / link. Color: white, black or random.
- Game actions: move (click or drag, promotion choice), resign, offer / accept / decline a draw (the engine refuses draw offers), claim a draw (threefold, fifty moves). Nine end reasons.
- Spectator mode, opponent disconnection, session taken over by another tab.
- Not available (needs a backend change): clocks, takeback, engine evaluation or principal variation, saved games, accounts, ratings. The engine runs at most 32 games at once.
- Rematch is possible client-side (a new room with the same settings).
- Languages: English and French (French detected from the browser).
- The existing Playwright scenarios (`frontend/e2e/`, 22 tests) are the behavior contract.
- Stack: open ("carte blanche"), currently React 19, Vite, Tailwind 4, zustand, react-chessboard, chess.js.

## Brand Commitments

- Name: "Better Chess" (site `better-than-chess.pro`).
- Tone: playful, a game, not a tool. Light, optional 3D and motion: "not too much".
- The three engine levels become light characters (avatar, name, short reactions), without popups.

## Evidence on Hand

- Engine benchmarks, `benchmarks/v1.1.0/strength.md` and `benchmarks/README.md`: about even with Stockfish 17.1 limited to UCI_Elo 2500 at 10+0.1 (48 % score); 85 % vs 1900, 13 % vs 2800. This is a fast-time-control engine comparison, **not a human rating**: never present it as an Elo of the levels.
- Speed: perft 1.69 billion nodes/s (16 threads), search 3.99 M nodes/s (1 thread), on an AMD Ryzen 7 7700X.
- No user testimonials, no usage numbers, no human ratings of the levels exist: do not invent any.

## Product Principles

1. The board comes first: one tap from arrival to the first move against the engine.
2. Never a dead end: every end of game offers to play again.
3. Nothing between the visitor and the game: no account, no modal, no cookie wall.
4. Delight lives in the game itself (move feel, sound, the engine's character), never in decoration that slows play.
5. Fast on a mid-range phone: motion and 3D are optional extras, loaded on demand.

## Accessibility & Inclusion

- WCAG 2.2 AA. The current site scores 100 on Lighthouse accessibility: the redesign must not regress.
- The board must be playable with the keyboard, and moves announced to screen readers.
- `prefers-reduced-motion` turns off 3D and non-essential motion.
- Colour is never the only cue for last move, check, or legal moves.
