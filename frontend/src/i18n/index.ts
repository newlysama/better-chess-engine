import { useCallback } from "react";
import { create } from "zustand";

import { en, type MessageKey } from "./en";
import { fr } from "./fr";

export type Locale = "en" | "fr";
export type { MessageKey };

const SERVER_ANONYMOUS = "Anonymous"; // The server's default name
const LOCALE_KEY = "bce.locale";
const DICTIONARIES: Record<Locale, Record<MessageKey, string>> = { en, fr };

/**
 * The stored choice wins; else French for a French browser; else English.
 */
export function detectLocale(nav: string | undefined, stored: string | null): Locale {
  if (stored === "en" || stored === "fr") {
    return stored;
  }
  return nav?.toLowerCase().startsWith("fr") ? "fr" : "en";
}

/**
 * Copy of a key, with its {placeholders} filled. An unknown placeholder stays visible.
 */
export function t(locale: Locale, key: MessageKey, vars?: Record<string, string | number>): string {
  const text = DICTIONARIES[locale][key];
  return vars ? text.replace(/\{(\w+)\}/g, (match, name: string) => String(vars[name] ?? match)) : text;
}

function readStored(): string | null {
  if (typeof window === "undefined") {
    return null; // Not a browser (unit tests)
  }
  try {
    return localStorage.getItem(LOCALE_KEY);
  } catch {
    return null; // Storage blocked or absent (private mode, tests)
  }
}

function applyLang(locale: Locale): void {
  // A partial document (unit tests) has no root element
  if (typeof document !== "undefined" && document.documentElement) {
    document.documentElement.lang = locale;
  }
}

const initial = detectLocale(typeof navigator === "undefined" ? undefined : navigator.language, readStored());
applyLang(initial);

const useLocaleStore = create<{ locale: Locale }>(() => ({ locale: initial }));

function setLocale(locale: Locale): void {
  try {
    localStorage.setItem(LOCALE_KEY, locale);
  } catch {
    // Storage blocked : the choice lasts for this visit only
  }
  applyLang(locale);
  useLocaleStore.setState({ locale });
}

export function useLocale(): [Locale, (locale: Locale) => void] {
  return [useLocaleStore((state) => state.locale), setLocale];
}

/**
 * Copy in the current locale, for code outside React (store toasts).
 */
export function translate(key: MessageKey, vars?: Record<string, string | number>): string {
  return t(useLocaleStore.getState().locale, key, vars);
}

/**
 * A player's name for display: the server's default name is translated.
 */
export function displayName(name: string, tr: (key: MessageKey) => string): string {
  return name === SERVER_ANONYMOUS ? tr("player.anonymous") : name;
}

export function useT(): (key: MessageKey, vars?: Record<string, string | number>) => string {
  const locale = useLocaleStore((state) => state.locale);
  return useCallback((key, vars) => t(locale, key, vars), [locale]);
}
