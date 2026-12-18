# Phase 0: UI states inventory and protocol limits

Source of truth: `docs/server-protocol.md`, `frontend/src/protocol/messages.ts`, `frontend/src/store.ts`, `frontend/e2e/*.spec.ts`.

## Screens

The app has 2 routes only: `/` (home) and `/game/<CODE>` (`?watch` for spectators). Unknown paths go home.

## States the redesign must render

| Area | State | Source | Shown today? |
|---|---|---|---|
| Connection | connecting | `status: "connecting"` | yes, `ConnectionBanner` |
| Connection | lost, reconnecting | `status: "closed"` | yes, `ConnectionBanner` |
| Connection | session taken over by another tab, take back | `error: SESSION_TAKEN_OVER` | yes, `ConnectionBanner` |
| Connection | action while offline | `send()` fails | toast only |
| Home | name (optional, 1-24 chars, kept in `localStorage`) | `setName` | yes |
| Home | create vs engine: color (white/black/random) + level (easy/medium/hard) | `create_room` | yes |
| Home | create vs friend: color | `create_room` | yes |
| Home | join by code (6 chars, no 0/O/1/I/L) | `normalizeRoomCode` | yes |
| Home | engine capacity reached (32 games) | `error` | toast only |
| Join | unknown code | `error`, back home | toast |
| Join | invite link to a started game, becomes spectator | `GAME_ALREADY_STARTED` | toast |
| Game | waiting for opponent, invite code + player link + spectator link | `phase: "waiting"` | yes, `InvitePanel` |
| Game | my turn / opponent's turn | `sideToMove` | yes |
| Game | engine thinking (0.5 s medium, 1.5 s hard, near instant easy) | `ai` seat + not my turn | yes, text |
| Game | move pending (sent, not confirmed) | local | yes, blocks input |
| Game | move by click and by drag, legal targets | `legalMoves` | yes |
| Game | illegal / out of turn move ignored | local + `error` | yes |
| Game | promotion picker (q/r/b/n) | 4 UCI variants | yes |
| Game | check (king square) | `check` | yes |
| Game | last move | `moves` | yes |
| Game | history browsing (keyboard), live vs past position | local `ply` | yes |
| Game | captured material | `lib/game.ts` Material | yes, `PlayerBar` |
| Game | opponent disconnected | `players.<c>.connected` | yes, badge |
| Game | spectators count | `spectators` | yes |
| Game | draw offered by me / by opponent (accept, decline) | `drawOffer` | yes |
| Game | engine refuses draw offers | `error` | e2e covers it |
| Game | claimable draw (threefold, fifty moves) | `canClaimDraw` | yes |
| Game | resign with confirmation | `resign` | yes |
| End | 9 end reasons, winner / loser / draw, player vs spectator wording | `result` | yes, `ResultCard` |
| End | leave a finished game | `leave_room` | yes |
| Spectator | read-only board, no actions | `role: "spectator"` | yes |

## Missing today (gaps, not protocol limits)

- No rematch / "play again" after a game. A rematch is only a new `create_room` with the same settings: possible client-side, no backend change.
- No sound.
- No move animation tuning, no celebration at the end.
- English only (`lang="en"`).
- `robots.txt` path returns the SPA (Lighthouse: 16 errors).

## Protocol limits (need a backend change to go further)

- No clocks / time control.
- No takeback.
- No engine evaluation or principal variation sent to the client: an eval bar or "what the engine thinks" needs a new message.
- No game persistence: no shareable replay after the server forgets the room (10 min).
- No accounts, no rating.

## Behavior contract

22 Playwright scenarios in `frontend/e2e/` (home 4, game 6, engine 5, actions 3, sessions 4). They use page objects (`e2e/pages/HomePage.ts`, `GamePage.ts`): the redesign may change the page objects' locators, but must keep every scenario.
