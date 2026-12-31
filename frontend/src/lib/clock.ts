/**
 * Game clocks : the time left of each player, as shown on their bar.
 */
import type { Color, RoomState } from "../protocol/messages";

/** Below it, the clock shows tenths and turns red. */
export const LOW_TIME = 20_000;

/**
 * Time left as m:ss, with tenths under 10 s (0:09.4).
 */
export function formatClock(ms: number): string {
  const left = Math.max(0, ms);
  if (left < 10_000) {
    return `0:${(Math.floor(left / 100) / 10).toFixed(1).padStart(4, "0")}`;
  }
  const seconds = Math.floor(left / 1000);
  return `${Math.floor(seconds / 60)}:${String(seconds % 60).padStart(2, "0")}`;
}

/**
 * Each player's time left at `now`: the side to move's clock runs from when the state arrived.
 *
 * @returns the times (ms), or null without a clock
 */
export function clocksAt(room: RoomState, receivedAt: number, now: number): Record<Color, number> | null {
  if (!room.clock) {
    return null;
  }
  const times = { white: room.clock.white, black: room.clock.black };
  if (room.phase === "playing") {
    times[room.sideToMove] = Math.max(0, times[room.sideToMove] - (now - receivedAt));
  }
  return times;
}
