import clsx from "clsx";
import { useState, type FormEvent } from "react";

import { characterFor } from "../characters";
import { IsoBoard } from "../components/IsoBoard";
import { Shape } from "../components/Shape";
import { useT } from "../i18n";
import { loadSettings, saveSettings } from "../lib/settings";
import { normalizeRoomCode, type Color, type EngineLevel } from "../protocol/messages";
import { useStore } from "../store";

type ColorChoice = Color | "random";

const LEVELS: EngineLevel[] = ["easy", "medium", "hard"];
const COLORS: ColorChoice[] = ["white", "random", "black"];
const SHAPE_COLOR = { mark: "text-mark", act: "text-act", end: "text-end" } as const;

const FOCUS = "focus-visible:outline-2 focus-visible:outline-offset-2 focus-visible:outline-ink";

export function HomePage() {
  const t = useT();
  const createRoom = useStore((state) => state.createRoom);
  const [level, setLevel] = useState<EngineLevel>(() => loadSettings().level);
  const [color, setColor] = useState<ColorChoice>(() => loadSettings().color);
  const character = characterFor(level);

  const pickLevel = (next: EngineLevel) => {
    setLevel(next);
    saveSettings({ level: next });
  };
  const pickColor = (next: ColorChoice) => {
    setColor(next);
    saveSettings({ color: next });
  };

  return (
    <div className="flex flex-col pt-1 lg:pt-10">
      <ResumeBar />

      <div className="flex flex-col gap-3.5 lg:grid lg:grid-cols-[minmax(0,1fr)_26rem] lg:items-center lg:gap-12">
        <IsoBoard className="h-[330px] lg:h-[600px]" />

        <section aria-labelledby="home-opponent" className="flex flex-col gap-3.5 lg:gap-5">
          <h2 id="home-opponent" className="text-lg font-bold lg:text-2xl">
            {t("home.chooseOpponent")}
          </h2>

          <div role="radiogroup" aria-label={t("home.engineLevel")} className="grid grid-cols-3 gap-2">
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
                    checked ? "bg-ink text-ground" : "hover:bg-ink/5 active:bg-ink/10",
                    FOCUS,
                  )}
                >
                  <span className="flex items-start justify-between gap-1">
                    <Shape kind={c.shape} size={26} className={SHAPE_COLOR[c.color]} />
                    <span className="text-[13px]">{t(`level.${value}`)}</span>
                  </span>
                  <span>
                    <span className="block text-base font-bold">{c.name}</span>
                    <span className="block text-[13px] leading-tight">{t(c.tagKey)}</span>
                  </span>
                </button>
              );
            })}
          </div>

          <ColorGroup label={t("home.engineColor")} value={color} onChange={pickColor} />

          <button
            type="button"
            onClick={() => createRoom(color, level)}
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

          <div className="flex justify-between text-[15px]">
            <a href="#home-invite" className="font-bold underline-offset-4 hover:text-act hover:underline">
              {t("home.inviteFriend")}
            </a>
            <a href="#home-code" className="underline-offset-4 hover:text-act hover:underline">
              {t("home.haveCode")}
            </a>
          </div>
        </section>
      </div>

      <div className="mt-12 grid gap-10 border-t-2 border-ink pt-8 md:grid-cols-2 md:gap-12">
        <InviteSection />
        <CodeSection />
      </div>

      <p className="mt-12 text-[13px]">{t("home.credit")}</p>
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

function InviteSection() {
  const t = useT();
  const createRoom = useStore((state) => state.createRoom);
  const [color, setColor] = useState<ColorChoice>("random");

  return (
    <section id="home-invite" aria-labelledby="home-invite-title" className="flex scroll-mt-4 flex-col gap-3.5">
      <h2 id="home-invite-title" className="text-lg font-bold lg:text-2xl">
        {t("home.inviteFriend")}
      </h2>
      <span id="home-invite-color" className="text-[15px]">
        {t("home.yourColor")}
      </span>
      <ColorGroup labelledBy="home-invite-color" value={color} onChange={setColor} />
      <button
        type="button"
        onClick={() => createRoom(color)}
        className={clsx("h-[52px] bg-ink text-base font-bold text-ground hover:bg-ink/85", FOCUS)}
      >
        {t("home.createGame")}
      </button>
    </section>
  );
}

function CodeSection() {
  const t = useT();
  const joinRoom = useStore((state) => state.joinRoom);
  const pendingJoin = useStore((state) => state.pendingJoin);
  const [input, setInput] = useState("");
  const code = normalizeRoomCode(input);
  const disabled = !code || pendingJoin !== null;

  const submit = (event: FormEvent) => {
    event.preventDefault();
    if (code) {
      joinRoom(code, "player");
    }
  };

  return (
    <section id="home-code" aria-labelledby="home-code-title" className="flex scroll-mt-4 flex-col gap-3.5">
      <h2 id="home-code-title" className="text-lg font-bold lg:text-2xl">
        {t("home.haveCode")}
      </h2>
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
            onClick={() => code && joinRoom(code, "spectator")}
            className={clsx("h-[52px] font-bold ring-2 ring-ink ring-inset hover:bg-ink/5 disabled:opacity-40", FOCUS)}
          >
            {t("home.watch")}
          </button>
        </div>
      </form>
    </section>
  );
}
