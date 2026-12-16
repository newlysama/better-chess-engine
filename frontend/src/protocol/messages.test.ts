import { describe, expect, it } from "vitest";

import { normalizeRoomCode, parseServerMessage } from "./messages";

const STATE = {
  type: "state",
  room: {
    code: "K7MQ2X",
    phase: "playing",
    startFen: "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",
    fen: "rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq e3 0 1",
    moves: ["e2e4"],
    sideToMove: "black",
    check: false,
    legalMoves: ["a7a6", "a7a5"],
    players: { white: { name: "alice", connected: true }, black: null },
    spectators: 2,
    drawOffer: null,
    canClaimDraw: false,
    result: null,
  },
};

describe("parseServerMessage", () => {
  it("parses every server message", () => {
    expect(parseServerMessage('{"type":"welcome","token":"abc","name":"alice"}')).toEqual({
      type: "welcome",
      token: "abc",
      name: "alice",
    });
    expect(parseServerMessage('{"type":"room_joined","code":"K7MQ2X","role":"spectator"}')?.type).toBe("room_joined");
    expect(parseServerMessage('{"type":"room_left"}')?.type).toBe("room_left");
    expect(parseServerMessage('{"type":"error","message":"It is not your turn"}')).toEqual({
      type: "error",
      message: "It is not your turn",
    });
  });

  it("parses a room state", () => {
    const message = parseServerMessage(JSON.stringify(STATE));
    expect(message?.type).toBe("state");
    if (message?.type === "state") {
      expect(message.room.players.black).toBeNull();
      expect(message.room.moves).toEqual(["e2e4"]);
    }
  });

  it("parses a finished game", () => {
    const finished = {
      ...STATE,
      room: { ...STATE.room, phase: "finished", result: { winner: null, reason: "agreement" } },
    };
    const message = parseServerMessage(JSON.stringify(finished));
    expect(message?.type === "state" && message.room.result).toEqual({ winner: null, reason: "agreement" });
  });

  it("parses the engine's seat", () => {
    const engine = {
      ...STATE,
      room: {
        ...STATE.room,
        players: { ...STATE.room.players, black: { name: "Engine (Hard)", connected: true, ai: true, level: "hard" } },
      },
    };
    const message = parseServerMessage(JSON.stringify(engine));
    expect(message?.type === "state" && message.room.players.black).toEqual({
      name: "Engine (Hard)",
      connected: true,
      ai: true,
      level: "hard",
    });
  });

  it("rejects invalid messages", () => {
    expect(parseServerMessage("not json")).toBeNull();
    expect(parseServerMessage("[]")).toBeNull();
    expect(parseServerMessage('{"type":"unknown"}')).toBeNull();
    expect(parseServerMessage('{"type":"welcome","name":"alice"}')).toBeNull();
    expect(parseServerMessage(JSON.stringify({ ...STATE, room: { ...STATE.room, phase: "paused" } }))).toBeNull();
  });
});

describe("normalizeRoomCode", () => {
  it("accepts codes in any case, with spaces around", () => {
    expect(normalizeRoomCode(" k7mq2x ")).toBe("K7MQ2X");
  });

  it("rejects codes of the wrong length or with ambiguous characters", () => {
    expect(normalizeRoomCode("K7MQ2")).toBeNull();
    expect(normalizeRoomCode("K7MQ2XA")).toBeNull();
    expect(normalizeRoomCode("K0MQ2X")).toBeNull();
    expect(normalizeRoomCode("KIMQ2X")).toBeNull();
  });
});
