import { afterEach, beforeEach, describe, expect, it, vi } from "vitest";
import { loadSettings, reducedMotion, resolvedTheme, saveSettings } from "./settings";

const KEY = "bce.settings";

beforeEach(() => {
  // The unit tests run in node : give them an in-memory localStorage
  const data = new Map<string, string>();
  vi.stubGlobal("localStorage", {
    getItem: (k: string) => data.get(k) ?? null,
    setItem: (k: string, v: string) => void data.set(k, v),
  });
});

afterEach(() => {
  vi.unstubAllGlobals();
});

describe("settings", () => {
  it("falls back to the defaults on corrupt JSON", () => {
    localStorage.setItem(KEY, "{not json");
    expect(loadSettings()).toEqual({
      level: "medium",
      color: "white",
      sound: true,
      motion: "auto",
      theme: "auto",
      time: "10+5",
    });
  });

  it("keeps a saved value", () => {
    saveSettings({ level: "hard" });
    expect(loadSettings().level).toBe("hard");
  });

  it("replaces an unknown level with the default and keeps the other fields", () => {
    localStorage.setItem(KEY, JSON.stringify({ level: "godlike", color: "black" }));
    expect(loadSettings()).toEqual({
      level: "medium",
      color: "black",
      sound: true,
      motion: "auto",
      theme: "auto",
      time: "10+5",
    });
  });

  it("reduces motion when motion is off", () => {
    expect(reducedMotion({ ...loadSettings(), motion: "off" })).toBe(true);
  });

  it("follows the media query when motion is auto", () => {
    vi.stubGlobal("window", { matchMedia: () => ({ matches: true }) });
    expect(reducedMotion(loadSettings())).toBe(true);
    vi.stubGlobal("window", { matchMedia: () => ({ matches: false }) });
    expect(reducedMotion(loadSettings())).toBe(false);
  });

  it("uses the chosen theme, or the system's with auto", () => {
    vi.stubGlobal("window", { matchMedia: () => ({ matches: true }) });
    expect(resolvedTheme({ ...loadSettings(), theme: "auto" })).toBe("dark");
    expect(resolvedTheme({ ...loadSettings(), theme: "light" })).toBe("light");
    vi.stubGlobal("window", { matchMedia: () => ({ matches: false }) });
    expect(resolvedTheme({ ...loadSettings(), theme: "auto" })).toBe("light");
    expect(resolvedTheme({ ...loadSettings(), theme: "dark" })).toBe("dark");
  });
});
