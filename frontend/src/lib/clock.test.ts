import { describe, expect, it } from "vitest";

import type { RoomState } from "../protocol/messages";
import { clocksAt, formatClock } from "./clock";

describe("formatClock", () => {
  it("shows minutes and seconds, tenths under 10 s", () => {
    expect(formatClock(600_000)).toBe("10:00");
    expect(formatClock(65_900)).toBe("1:05");
    expect(formatClock(10_000)).toBe("0:10");
    expect(formatClock(9_970)).toBe("0:09.9");
    expect(formatClock(400)).toBe("0:00.4");
    expect(formatClock(-50)).toBe("0:00.0");
  });
});

describe("clocksAt", () => {
  const room = (patch: Partial<RoomState>) =>
    ({
      phase: "playing",
      sideToMove: "black",
      clock: { white: 60_000, black: 30_000, increment: 2_000, control: "3+2" },
      ...patch,
    }) as RoomState;

  it("runs the side to move's clock only", () => {
    expect(clocksAt(room({}), 1_000, 6_000)).toEqual({ white: 60_000, black: 25_000 });
    expect(clocksAt(room({}), 0, 99_000)).toEqual({ white: 60_000, black: 0 });
  });

  it("stops once the game is over, and is absent without a clock", () => {
    expect(clocksAt(room({ phase: "finished" }), 0, 99_000)).toEqual({ white: 60_000, black: 30_000 });
    expect(clocksAt(room({ clock: null }), 0, 0)).toBeNull();
  });
});
