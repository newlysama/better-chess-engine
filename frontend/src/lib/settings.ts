/**
 * Play settings kept across visits (localStorage).
 *
 * Each field is validated on its own : a bad or unknown value falls back to its
 * default without resetting the other fields.
 */
import { z } from "zod";
import { colorSchema, engineLevelSchema, timeControlSchema } from "../protocol/messages";

const KEY = "bce.settings";

const settingsSchema = z.object({
  level: engineLevelSchema.catch("medium"),
  color: z.union([colorSchema, z.literal("random")]).catch("white"),
  sound: z.boolean().catch(true),
  motion: z.enum(["auto", "off"]).catch("auto"),
  theme: z.enum(["auto", "light", "dark"]).catch("auto"),
  time: timeControlSchema.catch("10+5"),
});

export type Settings = z.infer<typeof settingsSchema>;

export function loadSettings(): Settings {
  let raw: unknown = {};
  try {
    raw = JSON.parse(localStorage.getItem(KEY) ?? "{}");
  } catch {
    // Corrupt JSON or storage disabled : use the defaults
  }
  const parsed = settingsSchema.safeParse(raw);
  return parsed.success ? parsed.data : settingsSchema.parse({});
}

export function saveSettings(patch: Partial<Settings>): Settings {
  const next = { ...loadSettings(), ...patch };
  try {
    localStorage.setItem(KEY, JSON.stringify(next));
  } catch {
    // Storage disabled (private browsing...) : the settings just won't survive a reload
  }
  // Open screens (the home scene, tile press) re-read the settings without a reload
  if (typeof window !== "undefined") window.dispatchEvent(new Event("settings-change"));
  return next;
}

/** The theme to show: the setting, or the system's with "auto". */
export function resolvedTheme(s: Settings): "light" | "dark" {
  if (s.theme !== "auto") return s.theme;
  return typeof window !== "undefined" &&
    typeof window.matchMedia === "function" &&
    window.matchMedia("(prefers-color-scheme: dark)").matches
    ? "dark"
    : "light";
}

/** Apply the theme to the page now, and again whenever the settings or the system's theme change. */
export function followTheme(): void {
  const apply = () => {
    document.documentElement.dataset.theme = resolvedTheme(loadSettings());
  };
  apply();
  window.addEventListener("settings-change", apply);
  window.matchMedia?.("(prefers-color-scheme: dark)").addEventListener("change", apply);
}

export function reducedMotion(s: Settings): boolean {
  if (s.motion === "off") return true;
  return typeof window !== "undefined" && typeof window.matchMedia === "function"
    ? window.matchMedia("(prefers-reduced-motion: reduce)").matches
    : false;
}
