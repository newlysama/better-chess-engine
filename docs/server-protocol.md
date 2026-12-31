# Online server protocol

The server (`-Dserver=true` build) speaks **JSON over WebSocket**. Every message, in both directions, is a JSON object with a `"type"` field. Messages are limited to **4 KiB**: a bigger one closes the connection (WebSocket close code `1009`).

The server is **authoritative**: it validates every action against the engine, and sends the full room state after every change. The client never has to compute the game itself.

The WebSocket upgrade is accepted on any path: the web interface uses `/ws`, proxied to the server by its web server. Besides the WebSocket upgrade, the server answers `GET /health` with `200 ok` (for monitoring / reverse proxies). Any other plain HTTP request gets a `404`.

---

## Sessions

The first message of a connection must be `hello`. Any other message before it is answered with an error.

```json
{"type": "hello", "name": "alice"}
{"type": "hello", "token": "3f1c…", "name": "alice"}
```

| Field | Required | Description |
|---|---|---|
| `token` | no | Token of a previous session, to resume it (reconnection). An unknown token starts a new session. |
| `name` | no | Displayed name, 1 to 24 characters once trimmed, no control characters. Default: `Anonymous` (or the session's current name). |

The server answers with the session's token, which the client should store (e.g. in `localStorage`) to reconnect later:

```json
{"type": "welcome", "token": "3f1c…", "name": "alice"}
```

If the session was in a room, the server also sends `room_joined` and `state` right after `welcome`.

A session is used by one connection at a time: resuming it from another connection (another tab, a new network) disconnects the previous one from the session, which gets an `error`.

A disconnected player keeps their seat. The opponent sees `"connected": false` until they come back.

---

## Rooms

### Create a room

```json
{"type": "create_room", "color": "white", "opponent": "human"}
{"type": "create_room", "color": "black", "opponent": "ai", "level": "hard", "time": "10+5"}
```

| Field | Values | Default |
|---|---|---|
| `color` | `"white"`, `"black"`, `"random"` | `"random"` |
| `opponent` | `"human"`, `"ai"` (the engine) | `"human"` |
| `level` | `"easy"`, `"medium"`, `"hard"`, `"max"` (only with `"opponent": "ai"`) | `"medium"` |
| `time` | `"none"` (no clock), `"3+2"`, `"5+3"`, `"10+5"`, `"15+10"` (minutes for the game + seconds added per move) | `"none"` |

### Clock

With a time control, each player's clock runs during their turn, from the moment the game starts (both seats taken), connected or not. After a move, the increment is added. A player whose time runs out loses (`"reason": "timeout"`), or draws if the opponent can't checkmate: a lone king, or a king and a single minor piece. The server checks the clocks every 100 ms, and before every action: a move sent too late ends the game instead.

Answer: `room_joined` (with the 6-character invitation code), then `state`.

### Games against the engine

With `"opponent": "ai"`, the engine takes the other seat and the game starts at once. The engine thinks on the server, on its own threads, and its moves arrive like an opponent's: a `state` message after each of them.

| Level | The engine |
|---|---|
| `easy` | About 1000 Elo: searches 1 ply deep, and plays a random legal move 20% of the time |
| `medium` | About 1500 Elo: searches 3 plies deep, and plays a random legal move 6% of the time |
| `hard` | About 2000 Elo: searches 8,000 nodes per move |
| `max` | Full strength: searches about 1 s per move (1.5 s at most) |

The `easy`, `medium` and `hard` levels answer after a thinking delay, as a human would: 1 to 3 s at random (0.3 s for a forced move). `max` plays as soon as its search ends. On a clock, the engine never runs out of time: a move takes at most 1/30 of its time left plus half the increment (1/20 for `max`).

The engine refuses draw offers (`offer_draw` is answered with an error), but a player can still claim a draw (`claim_draw`). A room against the engine can be watched like any other. The number of running games against the engine is limited (32): beyond it, `create_room` is answered with an error.

### Join a room

```json
{"type": "join_room", "code": "K7MQ2X", "as": "player"}
{"type": "join_room", "code": "K7MQ2X", "as": "spectator"}
```

Codes are case insensitive. `as` defaults to `"player"`: it takes the free seat, and the game starts. A room whose game started can only be joined as a spectator.

Answer: `room_joined`, then `state` (sent to every participant).

```json
{"type": "room_joined", "code": "K7MQ2X", "role": "white"}
```

`role` is `"white"`, `"black"` or `"spectator"`.

### Leave a room

```json
{"type": "leave_room"}
```

Answer: `room_left`. A player can't leave a running game: they must resign first. Leaving a room whose game didn't start frees the seat; the room is removed once no player is seated.

A player can be in one room at a time. Creating or joining a room automatically leaves the current one (unless its game is running).

---

## Game actions

Only the seated players of a running game can play.

| Message | Description |
|---|---|
| `{"type": "move", "uci": "e2e4"}` | Play a move in [UCI notation](https://en.wikipedia.org/wiki/Universal_Chess_Interface): `e2e4`, `e1g1` (castling), `e7e8q` (promotion: `q`, `r`, `b`, `n`). Only on your turn. |
| `{"type": "resign"}` | Resign: the opponent wins. |
| `{"type": "offer_draw"}` | Offer a draw. Offering while the opponent's offer is pending accepts it. Any move cancels the pending offer. |
| `{"type": "accept_draw"}` | Accept the opponent's offer. |
| `{"type": "decline_draw"}` | Decline the opponent's offer. |
| `{"type": "claim_draw"}` | Claim a draw by threefold repetition or fifty-move rule (see `canClaimDraw`). |

Each valid action triggers a `state` message to every connected participant. An invalid one is answered with an `error` to its sender only.

---

## Room state

Sent to every connected participant (players and spectators) after every change.

```json
{
  "type": "state",
  "room": {
    "code": "K7MQ2X",
    "phase": "playing",
    "startFen": "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",
    "fen": "rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq e3 0 1",
    "moves": ["e2e4"],
    "sideToMove": "black",
    "check": false,
    "legalMoves": ["a7a6", "a7a5", "…"],
    "players": {
      "white": {"name": "alice", "connected": true, "ai": false},
      "black": {"name": "bob", "connected": false, "ai": false}
    },
    "spectators": 2,
    "drawOffer": null,
    "canClaimDraw": false,
    "result": null,
    "clock": {"white": 597200, "black": 600000, "increment": 5000, "control": "10+5"}
  }
}
```

| Field | Description |
|---|---|
| `phase` | `"waiting"` (a seat is free), `"playing"`, `"finished"` |
| `moves` | Every move played, in UCI notation |
| `legalMoves` | Legal moves of the side to move (empty unless `playing`). A promotion appears 4 times (`e7e8q`, `e7e8r`, `e7e8b`, `e7e8n`). |
| `players.<color>` | `null` while the seat is free. `"ai": true` when the engine holds the seat (its `name` is e.g. `"Engine (Medium)"`, and `level` gives its level) |
| `drawOffer` | Color offering a draw, or `null` |
| `result` | `null` until the game ends, then `{"winner": "white" \| "black" \| null, "reason": "…"}` |
| `clock` | `null` without a clock. Else the time left of each player in ms when the message was sent (the side to move's clock keeps running), the increment in ms, and the time control |

End reasons: `checkmate`, `stalemate`, `insufficient_material`, `fivefold_repetition`, `seventy_five_moves` (automatic), `threefold_repetition`, `fifty_moves` (claimed), `resignation`, `agreement`, `timeout`.

---

## Errors

```json
{"type": "error", "message": "It is not your turn"}
```

Errors never change the state: the client can show the message and keep going.

---

## Inactivity

Every minute, the server removes the rooms without any connected participant for more than 10 minutes, and the disconnected sessions without room for more than 10 minutes.
