import type { MessageKey } from "./i18n/en";
import type { EngineLevel } from "./protocol/messages";

export type CharacterId = "pepin" | "gambit" | "zug" | "kaissa";
export type ShapeKind = "triangle" | "square" | "circle" | "diamond";
export type ReactionEvent = "start" | "capture" | "check" | "engineWins" | "playerWins" | "draw";

export const REACTION_EVENTS: readonly ReactionEvent[] = [
  "start",
  "capture",
  "check",
  "engineWins",
  "playerWins",
  "draw",
];

export interface Character {
  id: CharacterId;
  name: string; // Proper noun: same in every language
  shape: ShapeKind;
  color: "mark" | "act" | "end" | "ink"; // Theme token in index.css
  tagKey: MessageKey;
}

const CHARACTERS: Record<EngineLevel, Character> = {
  easy: { id: "pepin", name: "Pépin", shape: "triangle", color: "mark", tagKey: "character.pepin.tag" },
  medium: { id: "gambit", name: "Gambit", shape: "square", color: "act", tagKey: "character.gambit.tag" },
  hard: { id: "zug", name: "Zug", shape: "circle", color: "end", tagKey: "character.zug.tag" },
  max: { id: "kaissa", name: "Kaïssa", shape: "diamond", color: "ink", tagKey: "character.kaissa.tag" },
};

const SHAPE_COLOR = { mark: "text-mark", act: "text-act", end: "text-end", ink: "text-ink" } as const;

/** The text-* class of a character's shape; an ink shape turns to ground on an ink background. */
export function shapeColorClass(character: Character, onInk: boolean): string {
  return character.color === "ink" && onInk ? "text-ground" : SHAPE_COLOR[character.color];
}

const NEXT_LEVEL: Record<EngineLevel, EngineLevel | null> = { easy: "medium", medium: "hard", hard: "max", max: null };

export function characterFor(level: EngineLevel): Character {
  return CHARACTERS[level];
}

export function levelAfter(level: EngineLevel): EngineLevel | null {
  return NEXT_LEVEL[level];
}

/**
 * One of the two lines for this event, chosen by `seed` (the move count), so a re-render keeps the same line.
 * The template literal type makes tsc reject a key missing from the dictionary.
 */
export function reactionKey(event: ReactionEvent, id: CharacterId, seed: number): MessageKey {
  const n = seed % 2 === 0 ? 1 : 2;
  return `reaction.${id}.${event}.${n}`;
}
