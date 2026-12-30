import { describe, expect, it } from "vitest";

import {
  characterFor,
  levelAfter,
  reactionKey,
  REACTION_EVENTS,
  shapeColorClass,
  type CharacterId,
} from "./characters";
import { en } from "./i18n/en";
import { fr } from "./i18n/fr";

const IDS: CharacterId[] = ["pepin", "gambit", "zug", "kaissa"];

describe("characters", () => {
  it("maps levels to characters", () => {
    expect(characterFor("easy").name).toBe("Pépin");
    expect(characterFor("medium").name).toBe("Gambit");
    expect(characterFor("hard").shape).toBe("circle");
    expect(characterFor("max").name).toBe("Kaïssa");
  });

  it("steps up one level, then stops", () => {
    expect(levelAfter("easy")).toBe("medium");
    expect(levelAfter("medium")).toBe("hard");
    expect(levelAfter("hard")).toBe("max");
    expect(levelAfter("max")).toBeNull();
  });

  it("keeps the ink shape visible on an ink background", () => {
    expect(shapeColorClass(characterFor("max"), false)).toBe("text-ink");
    expect(shapeColorClass(characterFor("max"), true)).toBe("text-ground");
    expect(shapeColorClass(characterFor("hard"), true)).toBe("text-end");
  });

  it("varies the reaction with the seed", () => {
    expect(reactionKey("check", "gambit", 0)).not.toBe(reactionKey("check", "gambit", 1));
  });

  it("has every tagline and reaction in en and fr", () => {
    for (const level of ["easy", "medium", "hard", "max"] as const) {
      const key = characterFor(level).tagKey;
      expect(en[key]).toBeTruthy();
      expect(fr[key]).toBeTruthy();
    }
    for (const id of IDS) {
      for (const event of REACTION_EVENTS) {
        const keys = new Set([0, 1, 2, 3, 4, 5].map((seed) => reactionKey(event, id, seed)));
        expect(keys.size).toBeGreaterThanOrEqual(2);
        for (const key of keys) {
          expect(en[key], key).toBeTruthy();
          expect(fr[key], key).toBeTruthy();
          expect(en[key].length, key).toBeLessThanOrEqual(60);
          expect(fr[key].length, key).toBeLessThanOrEqual(60);
        }
      }
    }
  });
});
