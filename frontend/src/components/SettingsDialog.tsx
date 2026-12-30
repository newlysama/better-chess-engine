import { Settings, X } from "lucide-react";
import { useRef, useState, type FormEvent, type ReactNode } from "react";

import { useLocale, useT, type Locale } from "../i18n";
import { loadSettings, saveSettings } from "../lib/settings";
import { useStore } from "../store";

const LANGUAGES: { value: Locale; label: string }[] = [
  { value: "en", label: "English" },
  { value: "fr", label: "Français" },
];
const THEMES = ["auto", "light", "dark"] as const;

const FOCUS = "focus-visible:outline-2 focus-visible:outline-offset-2 focus-visible:outline-ink";

/**
 * The gear button and its dialog: name, language, theme, sound and motion. A native modal <dialog> traps focus and closes
 * on Escape. Its content stays mounted while closed (the name field keeps its value for the page object).
 */
export function SettingsDialog() {
  const t = useT();
  const [locale, setLocale] = useLocale();
  const name = useStore((state) => state.name);
  const setName = useStore((state) => state.setName);
  const [settings, setSettings] = useState(loadSettings);
  const [draft, setDraft] = useState(name);
  const dialogRef = useRef<HTMLDialogElement>(null);

  const open = () => {
    setDraft(name); // Closing without Save drops the draft
    setSettings(loadSettings());
    dialogRef.current?.showModal();
  };
  const close = () => dialogRef.current?.close();
  const save = (event: FormEvent) => {
    event.preventDefault();
    setName(draft);
    close();
  };
  const changed = draft.trim() !== name;

  return (
    <>
      <button
        type="button"
        onClick={open}
        aria-label={t("settings.open")}
        className={`flex size-11 shrink-0 items-center justify-center ring-2 ring-ink ring-inset hover:bg-ink/5 ${FOCUS}`}
      >
        <Settings className="size-5" aria-hidden="true" />
      </button>
      <dialog
        ref={dialogRef}
        aria-labelledby="settings-title"
        // A click on the backdrop lands on the <dialog> itself
        onClick={(event) => event.target === event.currentTarget && close()}
        className="m-auto w-[min(100%-2rem,26rem)] bg-ground p-0 text-ink ring-2 ring-ink backdrop:bg-coal/50"
      >
        <div className="flex flex-col gap-6 p-5">
          <div className="flex items-center justify-between">
            <h2 id="settings-title" className="text-2xl font-bold">
              {t("settings.title")}
            </h2>
            <button
              type="button"
              onClick={close}
              aria-label={t("settings.close")}
              className={`flex size-11 items-center justify-center ring-2 ring-ink ring-inset hover:bg-ink/5 ${FOCUS}`}
            >
              <X className="size-5" aria-hidden="true" />
            </button>
          </div>

          <form onSubmit={save} className="flex flex-col gap-2">
            <label htmlFor="settings-name" className="font-medium">
              {t("settings.name")}
            </label>
            <div className="flex gap-2">
              <input
                id="settings-name"
                value={draft}
                maxLength={24}
                placeholder={t("player.anonymous")}
                autoComplete="nickname"
                onChange={(event) => setDraft(event.target.value)}
                className="h-11 min-w-0 flex-1 bg-ground px-3 text-base ring-2 ring-ink ring-inset placeholder:text-ink/60 focus:ring-act focus:outline-none"
              />
              <button
                type="submit"
                disabled={!changed || !draft.trim()}
                className={`h-11 bg-ink px-4 font-medium text-ground hover:bg-ink/85 disabled:opacity-40 ${FOCUS}`}
              >
                {t("settings.save")}
              </button>
            </div>
            <p className="text-sm">{t("settings.nameHint")}</p>
          </form>

          <Row label={t("settings.language")}>
            <div role="radiogroup" aria-label={t("settings.language")} className="flex ring-2 ring-ink">
              {LANGUAGES.map((lang) => (
                <button
                  key={lang.value}
                  type="button"
                  role="radio"
                  lang={lang.value}
                  aria-checked={locale === lang.value}
                  onClick={() => setLocale(lang.value)}
                  className={`h-11 flex-1 px-3 font-medium not-first:border-l-2 not-first:border-ink ${locale === lang.value ? "bg-ink text-ground" : "hover:bg-ink/5"} ${FOCUS}`}
                >
                  {lang.label}
                </button>
              ))}
            </div>
          </Row>

          <Row label={t("settings.theme")}>
            <div role="radiogroup" aria-label={t("settings.theme")} className="flex ring-2 ring-ink">
              {THEMES.map((theme) => (
                <button
                  key={theme}
                  type="button"
                  role="radio"
                  aria-checked={settings.theme === theme}
                  onClick={() => setSettings(saveSettings({ theme }))}
                  className={`h-11 flex-1 px-3 font-medium not-first:border-l-2 not-first:border-ink ${settings.theme === theme ? "bg-ink text-ground" : "hover:bg-ink/5"} ${FOCUS}`}
                >
                  {t(`settings.theme.${theme}`)}
                </button>
              ))}
            </div>
          </Row>

          <Row label={t("settings.sound")}>
            <Switch
              label={t("settings.sound")}
              on={settings.sound}
              onText={t("settings.on")}
              offText={t("settings.off")}
              onChange={(sound) => setSettings(saveSettings({ sound }))}
            />
          </Row>

          <Row label={t("settings.motion")}>
            <Switch
              label={t("settings.motion")}
              on={settings.motion === "auto"}
              onText={t("settings.on")}
              offText={t("settings.off")}
              onChange={(on) => setSettings(saveSettings({ motion: on ? "auto" : "off" }))}
            />
          </Row>

          <p className="border-t-2 border-ink pt-4 text-[13px]">{t("home.credit")}</p>
        </div>
      </dialog>
    </>
  );
}

function Row({ label, children }: { label: string; children: ReactNode }) {
  return (
    <div className="flex flex-col gap-2">
      <span aria-hidden="true" className="font-medium">
        {label}
      </span>
      {children}
    </div>
  );
}

function Switch({
  label,
  on,
  onText,
  offText,
  onChange,
}: {
  label: string;
  on: boolean;
  onText: string;
  offText: string;
  onChange: (on: boolean) => void;
}) {
  return (
    <button
      type="button"
      role="switch"
      aria-checked={on}
      aria-label={label}
      onClick={() => onChange(!on)}
      className={`flex h-11 items-center gap-3 self-start pr-4 font-medium ring-2 ring-ink hover:bg-ink/5 ${FOCUS}`}
    >
      {/* Track: the square knob sits right and fills ink when on (the text repeats the state) */}
      <span className="ml-1.5 flex h-6 w-11 items-center p-0.5 ring-2 ring-ink">
        <span className={`size-4 ${on ? "ml-auto bg-ink" : "ring-2 ring-ink ring-inset"}`} />
      </span>
      <span aria-hidden="true">{on ? onText : offText}</span>
    </button>
  );
}
