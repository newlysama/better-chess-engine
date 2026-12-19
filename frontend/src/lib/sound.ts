/**
 * Short synthesized blips for game events: no audio files to download.
 */
import type { RoomState } from "../protocol/messages";
import { loadSettings } from "./settings";

export type SoundKind = "move" | "capture" | "check" | "end";

const pieceCount = (fen: string) => (fen.split(" ")[0] ?? "").replace(/[^a-z]/gi, "").length;

export function soundFor(prev: RoomState, next: RoomState): SoundKind | null {
  if (prev.phase !== "finished" && next.phase === "finished") return "end";
  // Only a new move makes a sound, not a resync of the same position
  if (next.moves.length !== prev.moves.length + 1) return null;
  if (next.check) return "check";
  return pieceCount(next.fen) < pieceCount(prev.fen) ? "capture" : "move";
}

// [frequency Hz, duration s] per note
const NOTES: Record<SoundKind, [number, number][]> = {
  move: [[520, 0.05]],
  capture: [[330, 0.08]],
  check: [
    [880, 0.05],
    [660, 0.05],
  ],
  end: [
    [440, 0.055],
    [330, 0.055],
  ],
};

let context: AudioContext | null = null;

export function play(kind: SoundKind): void {
  if (!loadSettings().sound || typeof AudioContext === "undefined") return;
  try {
    // Created on first use: browsers only allow audio after a user gesture
    context ??= new AudioContext();
    if (context.state === "suspended") void context.resume();
    let at = context.currentTime;
    for (const [frequency, duration] of NOTES[kind]) {
      const oscillator = context.createOscillator();
      const gain = context.createGain();
      oscillator.frequency.value = frequency;
      gain.gain.setValueAtTime(0.15, at);
      gain.gain.exponentialRampToValueAtTime(0.001, at + duration);
      oscillator.connect(gain).connect(context.destination);
      oscillator.start(at);
      oscillator.stop(at + duration);
      at += duration;
    }
  } catch {
    // Sound is a nicety: never break the game for it
  }
}
