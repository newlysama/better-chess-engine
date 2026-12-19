import { describe, expect, it } from "vitest";

import { en } from "./en";
import { fr } from "./fr";
import { detectLocale, t } from "./index";

// Frozen EN copy of the plan's Global Constraints (e2e reads it). Templates keep their placeholder.
// "Room not found: ZZZZZZ" is server text and is not in the dictionary.
const FROZEN = [
  "Waiting for your opponent",
  "Your opponent's turn",
  "Your turn",
  "White to move",
  "Game over",
  "The engine is thinking…",
  "Offer a draw",
  "Draw offered",
  "Decline",
  "Accept",
  "Resign",
  "Confirm",
  "Leave",
  "Create a game",
  "Use it here",
  "Draw",
  "By agreement",
  "You lost",
  "You won!",
  "White wins",
  "Checkmate",
  "Resignation",
  "{name} offers a draw",
  "Engine ({level})",
  "engine",
  "Send this code to your opponent",
  "Waiting for a player…",
  "Browsing history",
  "disconnected",
  "This game has already started : you are watching it",
  "This session is open in another tab or window.",
  "Your name",
  "Save",
  "Invitation code",
  "Play",
  "Watch",
  "Your color",
  "Engine level",
  "Your color against the engine",
  "Play the engine",
  "Choose the promotion piece",
  "Promote to queen",
  "Promote to rook",
  "Promote to bishop",
  "Promote to knight",
];

describe("detectLocale", () => {
  it("follows the browser language", () => {
    expect(detectLocale("fr-FR", null)).toBe("fr");
    expect(detectLocale("en-US", null)).toBe("en");
    expect(detectLocale("de-DE", null)).toBe("en");
    expect(detectLocale(undefined, null)).toBe("en");
  });

  it("prefers the stored choice", () => {
    expect(detectLocale("fr-FR", "en")).toBe("en");
    expect(detectLocale("en-US", "fr")).toBe("fr");
  });

  it("ignores an invalid stored value", () => {
    expect(detectLocale("fr-FR", "de")).toBe("fr");
  });
});

describe("t", () => {
  it("fills the placeholders", () => {
    expect(t("en", "draw.offered", { name: "alice" })).toBe("alice offers a draw");
    expect(t("en", "player.engine", { level: t("en", "level.easy") })).toBe("Engine (Easy)");
  });

  it("translates", () => {
    expect(t("fr", "home.playEngine")).toBe("Jouer contre le moteur");
  });

  it("keeps an unknown placeholder visible", () => {
    expect(t("en", "draw.offered")).toBe("{name} offers a draw");
  });
});

describe("dictionaries", () => {
  it("contain every frozen EN string", () => {
    const values = new Set<string>(Object.values(en));
    expect(FROZEN.filter((text) => !values.has(text))).toEqual([]);
  });

  it("have the same keys in FR and EN", () => {
    expect(Object.keys(fr).sort()).toEqual(Object.keys(en).sort());
  });

  it("have no empty FR value and the same placeholders", () => {
    const placeholders = (text: string) => [...text.matchAll(/\{(\w+)\}/g)].map((match) => match[1]).sort();
    for (const key of Object.keys(en) as (keyof typeof en)[]) {
      expect(fr[key], key).not.toBe("");
      expect(placeholders(fr[key]), key).toEqual(placeholders(en[key]));
    }
  });
});
