import clsx from "clsx";
import { lazy, Suspense, useEffect, useState, type FormEvent } from "react";

import { characterFor, shapeColorClass } from "../characters";
import { Shape } from "../components/Shape";
import { Sheet } from "../components/Sheet";
import { useT } from "../i18n";
import { loadSettings, reducedMotion, saveSettings } from "../lib/settings";
import {
  normalizeRoomCode,
  timeControlSchema,
  type Color,
  type EngineLevel,
  type TimeControl,
} from "../protocol/messages";
import { useStore } from "../store";
import { supportsWebGL } from "../three/supportsWebGL";

const HomeScene = lazy(() => import("../three/HomeScene"));

type ColorChoice = Color | "random";

const LEVELS: EngineLevel[] = ["easy", "medium", "hard", "max"];
const COLORS: ColorChoice[] = ["white", "random", "black"];

const FOCUS = "focus-visible:outline-2 focus-visible:outline-offset-2 focus-visible:outline-ink";

export function HomePage() {
  const t = useT();
  const createRoom = useStore((state) => state.createRoom);
  const [level, setLevel] = useState<EngineLevel>(() => loadSettings().level);
  const [color, setColor] = useState<ColorChoice>(() => loadSettings().color);
  const [time, setTime] = useTime();
  const character = characterFor(level);
  const still = useStill();

  const pickLevel = (next: EngineLevel) => {
    setLevel(next);
    saveSettings({ level: next });
  };
  const pickColor = (next: ColorChoice) => {
    setColor(next);
    saveSettings({ color: next });
  };

  return (
    // The home fits the viewport: the board panel takes what the controls leave and shrinks on short screens
    <div className="flex min-h-0 flex-1 flex-col pt-1 pb-3 lg:pt-8 lg:pb-8">
      <ResumeBar />

      <div className="flex min-h-0 flex-1 flex-col gap-3.5 lg:grid lg:grid-cols-[minmax(0,1fr)_26rem] lg:grid-rows-[minmax(0,1fr)] lg:items-center lg:gap-12">
        <BoardPanel />

        <section aria-labelledby="home-opponent" className="flex flex-col gap-3.5 lg:gap-5">
          <h2 id="home-opponent" className="text-lg font-bold lg:text-2xl">
            {t("home.chooseOpponent")}
          </h2>

          <div role="radiogroup" aria-label={t("home.engineLevel")} className="grid grid-cols-4 gap-2">
            {LEVELS.map((value) => {
              const c = characterFor(value);
              const checked = value === level;
              return (
                <button
                  key={value}
                  type="button"
                  role="radio"
                  aria-checked={checked}
                  onClick={() => pickLevel(value)}
                  className={clsx(
                    "flex h-26 flex-col justify-between p-2.5 text-left ring-2 ring-ink ring-inset lg:h-32 lg:p-3",
                    !still && "transition-transform duration-100 active:scale-[0.96]",
                    checked ? "bg-ink text-ground" : "hover:bg-ink/5 active:bg-ink/10",
                    FOCUS,
                  )}
                >
                  <span className="flex items-start justify-between gap-1">
                    <Shape kind={c.shape} size={26} className={clsx("shrink-0", shapeColorClass(c, checked))} />
                    {/* Too narrow on a phone with four cards: read, not shown */}
                    <span className="text-[13px] max-sm:sr-only">{t(`level.${value}`)}</span>
                  </span>
                  <span>
                    <span translate="no" className="block text-base font-bold">
                      {c.name}
                    </span>
                    <span className="block text-[13px] leading-tight">{t(c.tagKey)}</span>
                  </span>
                </button>
              );
            })}
          </div>

          <ColorGroup label={t("home.engineColor")} value={color} onChange={pickColor} />
          <TimeGroup value={time} onChange={setTime} />

          <button
            type="button"
            onClick={() => createRoom(color, level, time)}
            className={clsx(
              "flex h-[58px] items-center justify-between bg-act px-5 text-left text-white hover:bg-[#c2221b] active:translate-y-px lg:h-16",
              FOCUS,
            )}
          >
            <span className="flex flex-col">
              <span className="text-[19px] leading-6 font-bold">{t("home.playEngine")}</span>{" "}
              <span className="text-sm leading-5">{t("home.against", { character: character.name })}</span>
            </span>
            <svg width="14" height="18" viewBox="0 0 14 18" fill="currentColor" aria-hidden="true">
              <polygon points="0,0 14,9 0,18" />
            </svg>
          </button>

          <div className="-my-1 flex justify-between text-[15px]">
            <Sheet label={t("home.inviteFriend")} triggerClassName={LINK + " font-bold"}>
              <InviteForm />
            </Sheet>
            <Sheet label={t("home.haveCode")} triggerClassName={LINK}>
              <CodeForm />
            </Sheet>
          </div>
        </section>
      </div>
    </div>
  );
}

const LINK = "h-11 underline-offset-4 hover:text-act hover:underline";
const POSTER = { src: "/home-board.webp", width: 358, height: 356 };

/** The site's motion setting, kept current: the settings dialog applies it without a reload. */
function useStill() {
  const [still, setStill] = useState(() => reducedMotion(loadSettings()));
  useEffect(() => {
    const update = () => setStill(reducedMotion(loadSettings()));
    window.addEventListener("settings-change", update);
    return () => window.removeEventListener("settings-change", update);
  }, []);
  return still;
}

/**
 * The home board: a still poster first (the LCP image), then the Three.js scene once the page is idle.
 * No scene at all without WebGL on a real GPU, on a weak device, or with reduced motion: the poster stays.
 */
function BoardPanel() {
  const still = useStill();
  const [capable, setCapable] = useState<boolean | null>(null);
  const [ready, setReady] = useState(false);
  const scene = capable === true && !still;
  // Motion turned off: the scene unmounts, so the poster must show again
  if (!scene && ready) setReady(false);

  useEffect(() => {
    if (still || capable !== null) return;
    // supportsWebGL() opens a real GL context: test it last
    const decide = () => setCapable((navigator.hardwareConcurrency ?? 4) >= 4 && supportsWebGL());
    if ("requestIdleCallback" in window) {
      const id = requestIdleCallback(decide, { timeout: 2000 });
      return () => cancelIdleCallback(id);
    }
    const id = setTimeout(decide, 200);
    return () => clearTimeout(id);
  }, [still, capable]);

  return (
    <div
      data-testid="home-board"
      aria-hidden="true"
      className="relative max-h-80 min-h-24 flex-1 lg:h-full lg:max-h-none"
    >
      {/* Hard cut, no crossfade: the poster and the live frame are framed differently, a fade shows two boards */}
      <img
        {...POSTER}
        alt=""
        fetchPriority="high"
        decoding="async"
        className={clsx("absolute inset-0 size-full object-contain", ready && "invisible")}
      />
      {scene && (
        // The poster is the visual fallback: it stays until the first frame is drawn, then both swap in one commit
        <Suspense fallback={null}>
          <HomeScene onReady={() => setReady(true)} className={clsx("absolute inset-0", !ready && "opacity-0")} />
        </Suspense>
      )}
    </div>
  );
}

function ColorGroup({
  label,
  labelledBy,
  value,
  onChange,
}: {
  label?: string;
  labelledBy?: string;
  value: ColorChoice;
  onChange: (value: ColorChoice) => void;
}) {
  const t = useT();
  return (
    <div role="radiogroup" aria-label={label} aria-labelledby={labelledBy} className="flex ring-2 ring-ink">
      {COLORS.map((choice) => (
        <button
          key={choice}
          type="button"
          role="radio"
          aria-checked={choice === value}
          onClick={() => onChange(choice)}
          className={clsx(
            "h-11 flex-1 text-[15px] font-medium not-first:border-l-2 not-first:border-ink",
            choice === value ? "bg-ink text-ground" : "hover:bg-ink/5 active:bg-ink/10",
            FOCUS,
          )}
        >
          {t(`color.${choice}`)}
        </button>
      ))}
    </div>
  );
}

/** The time control setting, shared by the engine and friend games. */
function useTime(): [TimeControl, (time: TimeControl) => void] {
  const [time, setTime] = useState<TimeControl>(() => loadSettings().time);
  return [
    time,
    (next) => {
      setTime(next);
      saveSettings({ time: next });
    },
  ];
}

function TimeGroup({ value, onChange }: { value: TimeControl; onChange: (value: TimeControl) => void }) {
  const t = useT();
  return (
    <div role="radiogroup" aria-label={t("home.timeControl")} className="flex ring-2 ring-ink">
      {timeControlSchema.options.map((choice) => (
        <button
          key={choice}
          type="button"
          role="radio"
          aria-checked={choice === value}
          aria-label={choice === "none" ? t("time.none") : undefined}
          onClick={() => onChange(choice)}
          className={clsx(
            "h-11 flex-1 text-[15px] font-medium tabular-nums not-first:border-l-2 not-first:border-ink",
            choice === value ? "bg-ink text-ground" : "hover:bg-ink/5 active:bg-ink/10",
            FOCUS,
          )}
        >
          {choice === "none" ? "∞" : choice}
        </button>
      ))}
    </div>
  );
}

function ResumeBar() {
  const t = useT();
  const room = useStore((state) => state.room);
  const role = useStore((state) => state.role);
  const navigate = useStore((state) => state.navigate);
  if (!room || !role) {
    return null;
  }
  return (
    <div className="mb-3.5 flex flex-wrap items-center justify-between gap-3 bg-ink px-4 py-3 text-ground">
      <div className="text-[15px]">
        <div className="font-bold">{t(room.phase === "playing" ? "home.gameInProgress" : "home.inRoom")}</div>
        <div>
          {role === "spectator"
            ? t("home.roomSpectator", { code: room.code })
            : t("home.roomPlaying", { code: room.code, color: t(`color.${role}`) })}
        </div>
      </div>
      <button
        type="button"
        onClick={() => navigate({ page: "game", code: room.code, watch: role === "spectator" })}
        className="h-11 bg-act px-4 font-bold text-white hover:bg-[#c2221b] focus-visible:outline-2 focus-visible:outline-offset-2 focus-visible:outline-ground"
      >
        {t("home.backToGame")}
      </button>
    </div>
  );
}

function InviteForm() {
  const t = useT();
  const createRoom = useStore((state) => state.createRoom);
  const [color, setColor] = useState<ColorChoice>("random");
  const [time, setTime] = useTime();

  return (
    <div className="flex flex-col gap-3.5">
      <span id="home-invite-color" className="text-[15px]">
        {t("home.yourColor")}
      </span>
      <ColorGroup labelledBy="home-invite-color" value={color} onChange={setColor} />
      <TimeGroup value={time} onChange={setTime} />
      <button
        type="button"
        onClick={() => createRoom(color, undefined, time)}
        className={clsx("h-[52px] bg-ink text-base font-bold text-ground hover:bg-ink/85", FOCUS)}
      >
        {t("home.createGame")}
      </button>
    </div>
  );
}

function CodeForm() {
  const t = useT();
  const joinRoom = useStore((state) => state.joinRoom);
  const pendingJoin = useStore((state) => state.pendingJoin);
  const [input, setInput] = useState("");
  const code = normalizeRoomCode(input);
  const disabled = !code || pendingJoin !== null;

  // The sheet closes on join: an error toast can't show above a modal dialog (top layer)
  const join = (event: { currentTarget: HTMLElement }, as: "player" | "spectator") => {
    if (code) {
      event.currentTarget.closest("dialog")?.close();
      joinRoom(code, as);
    }
  };
  const submit = (event: FormEvent<HTMLFormElement>) => {
    event.preventDefault();
    join(event, "player");
  };

  return (
    <form onSubmit={submit} className="flex flex-col gap-3.5">
      <label htmlFor="home-code-input" className="text-[15px]">
        {t("home.invitationCode")}
      </label>
      <input
        id="home-code-input"
        value={input}
        onChange={(event) => setInput(event.target.value.toUpperCase())}
        placeholder="K7MQ2X"
        maxLength={6}
        autoComplete="off"
        spellCheck={false}
        className="h-14 w-full bg-ground px-3 text-center text-2xl font-bold tracking-[0.35em] uppercase tabular-nums ring-2 ring-ink ring-inset placeholder:text-ink/60 focus:ring-act focus:outline-none"
      />
      <div className="grid grid-cols-2 gap-2">
        <button
          type="submit"
          disabled={disabled}
          className={clsx("h-[52px] bg-ink font-bold text-ground hover:bg-ink/85 disabled:opacity-40", FOCUS)}
        >
          {t("home.play")}
        </button>
        <button
          type="button"
          disabled={disabled}
          onClick={(event) => join(event, "spectator")}
          className={clsx("h-[52px] font-bold ring-2 ring-ink ring-inset hover:bg-ink/5 disabled:opacity-40", FOCUS)}
        >
          {t("home.watch")}
        </button>
      </div>
    </form>
  );
}
