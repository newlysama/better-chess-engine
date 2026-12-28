/**
 * Play settings kept across visits (localStorage).
 *
 * Each field is validated on its own : a bad or unknown value falls back to its
 * default without resetting the other fields.
 */
import { z } from "zod";
import { colorSchema, engineLevelSchema } from "../protocol/messages";

const KEY = "bce.settings";

const settingsSchema = z.object({
  level: engineLevelSchema.catch("medium"),
  color: z.union([colorSchema, z.literal("random")]).catch("white"),
  sound: z.boolean().catch(true),
  motion: z.enum(["auto", "off"]).catch("auto"),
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

export function reducedMotion(s: Settings): boolean {
  if (s.motion === "off") return true;
  return typeof window !== "undefined" && typeof window.matchMedia === "function"
    ? window.matchMedia("(prefers-reduced-motion: reduce)").matches
    : false;
}
