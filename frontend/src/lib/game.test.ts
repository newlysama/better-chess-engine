import { describe, expect, it } from "vitest";

import {
  computeMaterial,
  describeResult,
  findKing,
  groupLegalMoves,
  isPromotion,
  pairMoves,
  pieceColorAt,
  replayGame,
  splitUci,
} from "./game";

const START = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";

describe("splitUci", () => {
  it("splits normal moves and promotions", () => {
    expect(splitUci("e2e4")).toEqual({ from: "e2", to: "e4", promotion: undefined });
    expect(splitUci("e7e8q")).toEqual({ from: "e7", to: "e8", promotion: "q" });
  });
});

describe("replayGame", () => {
  it("gives the algebraic notation and position of every move", () => {
    const moves = replayGame(START, ["f2f3", "e7e5", "g2g4", "d8h4"]);
    expect(moves.map((move) => move.san)).toEqual(["f3", "e5", "g4", "Qh4#"]);
    expect(moves[3]?.fen).toBe("rnb1kbnr/pppp1ppp/8/4p3/6Pq/5P2/PPPPP2P/RNBQKBNR w KQkq - 1 3");
  });

  it("handles castling and promotions", () => {
    expect(replayGame("4k3/8/8/8/8/8/8/4K2R w K - 0 1", ["e1g1"])[0]?.san).toBe("O-O");
    expect(replayGame("8/P6k/8/8/8/8/8/K7 w - - 0 1", ["a7a8n"])[0]?.san).toBe("a8=N");
  });

  it("keeps the UCI notation of moves it can't replay", () => {
    const moves = replayGame(START, ["e2e4", "e2e4", "e7e5"]);
    expect(moves.map((move) => move.san)).toEqual(["e4", "e2e4", "e7e5"]);
  });
});

describe("computeMaterial", () => {
  it("is balanced at the start", () => {
    expect(computeMaterial(START)).toEqual({ extra: { white: [], black: [] }, advantage: 0 });
  });

  it("gives the extra pieces of each side and the advantage", () => {
    // White took a knight and two pawns, black took a pawn
    const material = computeMaterial("r1bqkbnr/ppp2ppp/8/8/8/8/PPPP1PPP/RNBQKBNR w KQkq - 0 1");
    expect(material.extra.white).toEqual(["n", "p"]);
    expect(material.extra.black).toEqual([]);
    expect(material.advantage).toBe(4);
  });

  it("counts promoted pieces as pieces, not as captured pawns", () => {
    // White promoted its h pawn to a knight, after taking two pawns
    const material = computeMaterial("rnbqkbNr/1ppppp2/8/8/p7/8/PPPPPPP1/RNBQKBNR b KQq - 0 5");
    expect(material.extra.white).toEqual(["n", "n", "p"]);
    expect(material.extra.black).toEqual([]);
    expect(material.advantage).toBe(7);
  });
});

describe("board helpers", () => {
  it("finds the kings", () => {
    expect(findKing(START, "white")).toBe("e1");
    expect(findKing(START, "black")).toBe("e8");
  });

  it("gets the color of a piece", () => {
    expect(pieceColorAt(START, "a1")).toBe("white");
    expect(pieceColorAt(START, "h7")).toBe("black");
    expect(pieceColorAt(START, "e4")).toBeNull();
  });

  it("groups the legal moves by starting square", () => {
    const moves = groupLegalMoves(["e2e3", "e2e4", "g1f3", "a7a8q", "a7a8r", "a7a8b", "a7a8n"]);
    expect([...moves.get("e2")!]).toEqual(["e3", "e4"]);
    expect([...moves.get("a7")!]).toEqual(["a8"]);
    expect(isPromotion(["a7a8q", "a7a8n"], "a7", "a8")).toBe(true);
    expect(isPromotion(["e2e4"], "e2", "e4")).toBe(false);
  });
});

describe("pairMoves", () => {
  it("pairs the moves by full move", () => {
    expect(pairMoves(["e4", "e5", "Nf3"], START)).toEqual([
      { number: 1, white: "e4", black: "e5" },
      { number: 2, white: "Nf3", black: undefined },
    ]);
  });

  it("starts with black when the start position says so", () => {
    expect(pairMoves(["e5", "Nf3"], "8/8/8/8/8/8/8/K6k b - - 0 12")).toEqual([
      { number: 12, black: "e5" },
      { number: 13, white: "Nf3", black: undefined },
    ]);
  });
});

describe("describeResult", () => {
  it("describes wins and draws", () => {
    expect(describeResult("white", "checkmate")).toEqual({ title: "White wins", detail: "Checkmate" });
    expect(describeResult(null, "threefold_repetition")).toEqual({ title: "Draw", detail: "Threefold repetition" });
  });
});
