import { describe, expect, it } from "vitest";

import type { RoomState } from "../protocol/messages";
import { soundFor } from "./sound";

const START = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";

function room(patch: Partial<RoomState>): RoomState {
  return {
    code: "ABCD",
    phase: "playing",
    startFen: START,
    fen: START,
    moves: [],
    sideToMove: "white",
    check: false,
    legalMoves: [],
    players: { white: null, black: null },
    spectators: 0,
    drawOffer: null,
    canClaimDraw: false,
    result: null,
    ...patch,
  };
}

// 1. e4 d5 2. exd5
const BEFORE = room({ fen: "rnbqkbnr/ppp1pppp/8/3p4/4P3/8/PPPP1PPP/RNBQKBNR w KQkq - 0 2", moves: ["e2e4", "d7d5"] });
const CAPTURED = "rnbqkbnr/ppp1pppp/8/3P4/8/8/PPPP1PPP/RNBQKBNR b KQkq - 0 2";

describe("soundFor", () => {
  it("plays a move for one more move without capture", () => {
    const next = room({ fen: "rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq - 0 1", moves: ["e2e4"] });
    expect(soundFor(room({}), next)).toBe("move");
  });

  it("plays a capture when material drops", () => {
    expect(soundFor(BEFORE, room({ fen: CAPTURED, moves: [...BEFORE.moves, "e4d5"] }))).toBe("capture");
  });

  it("prefers check over capture", () => {
    const next = room({ fen: CAPTURED, moves: [...BEFORE.moves, "e4d5"], check: true });
    expect(soundFor(BEFORE, next)).toBe("check");
  });

  it("plays the end when the game finishes", () => {
    const next = room({ phase: "finished", result: { winner: "black", reason: "resignation" } });
    expect(soundFor(room({}), next)).toBe("end");
  });

  it("stays silent for the same state", () => {
    expect(soundFor(BEFORE, BEFORE)).toBeNull();
  });
});
