import type { Color } from "../protocol/messages";

export type ArrowKey = "ArrowUp" | "ArrowDown" | "ArrowLeft" | "ArrowRight";

const FILES = "abcdefgh";

/**
 * Next square of the roving focus. Arrows follow the screen, so they flip for black; edges hold.
 */
export function moveFocus(square: string, key: ArrowKey, orientation: Color): string {
  const sign = orientation === "white" ? 1 : -1;
  const [df, dr] = { ArrowUp: [0, 1], ArrowDown: [0, -1], ArrowLeft: [-1, 0], ArrowRight: [1, 0] }[key];
  const clamp = (value: number) => Math.max(0, Math.min(7, value));
  const file = clamp(FILES.indexOf(square[0]!) + df! * sign);
  const rank = clamp(Number(square[1]) - 1 + dr! * sign);
  return `${FILES[file]}${rank + 1}`;
}

export function isArrowKey(key: string): key is ArrowKey {
  return key === "ArrowUp" || key === "ArrowDown" || key === "ArrowLeft" || key === "ArrowRight";
}
