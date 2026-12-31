import { describe, expect, it } from "vitest";
import type { Settings } from "../lib/settings";
import type { RoomState } from "../protocol/messages";
import { shouldCelebrate } from "./celebrate";

const on: Settings = { level: "medium", color: "white", sound: true, motion: "auto", theme: "auto", time: "10+5" };
const off: Settings = { ...on, motion: "off" };
const whiteWins: NonNullable<RoomState["result"]> = { winner: "white", reason: "checkmate" };

describe("shouldCelebrate", () => {
  it("is true for a win with motion and WebGL", () => {
    expect(shouldCelebrate(whiteWins, "white", on, true)).toBe(true);
  });

  it("is false for a loss or a draw", () => {
    expect(shouldCelebrate(whiteWins, "black", on, true)).toBe(false);
    expect(shouldCelebrate({ winner: null, reason: "stalemate" }, "white", on, true)).toBe(false);
  });

  it("is false for a spectator", () => {
    expect(shouldCelebrate(whiteWins, "spectator", on, true)).toBe(false);
  });

  it("is false with motion off", () => {
    expect(shouldCelebrate(whiteWins, "white", off, true)).toBe(false);
  });

  it("is false without WebGL", () => {
    expect(shouldCelebrate(whiteWins, "white", on, false)).toBe(false);
  });
});
