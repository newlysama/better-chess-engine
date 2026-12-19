import clsx from "clsx";
import { lazy, Suspense, useState } from "react";

import { levelAfter, characterFor, type Character } from "../characters";
import { useT } from "../i18n";
import { loadSettings } from "../lib/settings";
import type { Color, EngineLevel, Role, RoomState } from "../protocol/messages";
import { useStore } from "../store";
import { shouldCelebrate } from "../three/celebrate";
import { supportsWebGL } from "../three/supportsWebGL";
import { Shape } from "./Shape";

const VictoryScene = lazy(() => import("../three/VictoryScene"));

const FOCUS_ON_BLUE = "focus-visible:outline-2 focus-visible:outline-offset-2 focus-visible:outline-ground";

/**
 * Result of a finished game: headline, detail and the character's last word.
 * The page paints the blue end field around it.
 */
export function EndResult({
  result,
  role,
  reaction,
}: {
  result: NonNullable<RoomState["result"]>;
  role: Role;
  reaction: string | null;
}) {
  const t = useT();
  const reason = t(`reason.${result.reason}`);
  const winnerTitle = result.winner ? t(result.winner === "white" ? "result.whiteWins" : "result.blackWins") : null;
  const won = role !== "spectator" && result.winner === role;
  // Decided once per mount; supportsWebGL() opens a real GL context, so only probe it on a win
  const [celebrate, setCelebrate] = useState(() =>
    shouldCelebrate(result, role, loadSettings(), won && supportsWebGL()),
  );

  let headline = winnerTitle ?? t("result.draw");
  if (role !== "spectator") {
    headline = t(result.winner === null ? "result.draw" : won ? "result.youWon" : "result.youLost");
  }
  const detail = role !== "spectator" && winnerTitle ? t("result.detail", { title: winnerTitle, reason }) : reason;

  return (
    <div className="flex flex-col gap-2 lg:gap-3">
      {celebrate && (
        <Suspense fallback={null}>
          <VictoryScene onDone={() => setCelebrate(false)} />
        </Suspense>
      )}
      <div className="flex items-center gap-3">
        {/* The yellow mark only on a win */}
        {won && <Shape kind="triangle" size={36} className="size-9 shrink-0 text-mark lg:size-12" />}
        <h1
          data-testid="result-headline"
          className="text-[40px] leading-[1.02] font-extrabold tracking-[-0.01em] text-balance lg:text-6xl"
        >
          {headline}
        </h1>
      </div>
      <p data-testid="result-detail" className="text-base lg:text-lg">
        {detail}
      </p>
      {reaction && (
        <p aria-live="polite" className="text-base lg:text-[17px]">
          {reaction}
        </p>
      )}
    </div>
  );
}

/**
 * Rematch (colours swapped), level up after a win or a draw against the engine, and leave.
 * A failed rematch shows the server's text here: the player stays on the end screen.
 */
export function EndActions({
  room,
  role,
  engine,
}: {
  room: RoomState;
  role: Role;
  engine: { color: Color; level: EngineLevel; character: Character } | null;
}) {
  const t = useT();
  const rematch = useStore((state) => state.rematch);
  const rematching = useStore((state) => state.rematching);
  const rematchError = useStore((state) => state.rematchError);
  const leaveRoom = useStore((state) => state.leaveRoom);

  const player = role !== "spectator";
  const nextLevel = engine && room.result?.winner !== engine.color ? levelAfter(engine.level) : null;

  const leave = (
    <button
      type="button"
      onClick={leaveRoom}
      className={clsx("h-12 px-5 font-medium ring-2 ring-ground ring-inset hover:bg-ground/10", FOCUS_ON_BLUE)}
    >
      {t("game.leave")}
    </button>
  );

  if (!player) {
    return <div className="flex justify-end">{leave}</div>;
  }

  return (
    <div className="flex flex-col gap-2 lg:gap-3">
      <button
        type="button"
        onClick={() => rematch()}
        disabled={rematching}
        aria-busy={rematching}
        className={clsx(
          "flex h-[58px] items-center justify-between bg-act px-5 text-left text-[19px] font-bold text-white hover:bg-[#c2221b] disabled:opacity-70 lg:h-16",
          FOCUS_ON_BLUE,
        )}
      >
        {engine ? t("end.rematchAgainst", { character: engine.character.name }) : t("end.rematch")}
        <svg width="14" height="18" viewBox="0 0 14 18" fill="currentColor" aria-hidden="true">
          <polygon points="0,0 14,9 0,18" />
        </svg>
      </button>
      <div className="flex gap-2 lg:gap-3">
        {nextLevel && (
          <button
            type="button"
            onClick={() => rematch({ levelUp: true })}
            disabled={rematching}
            className={clsx(
              "h-12 min-w-0 flex-1 truncate px-3 font-medium ring-2 ring-ground ring-inset hover:bg-ground/10 disabled:opacity-70",
              FOCUS_ON_BLUE,
            )}
          >
            {t("end.levelUp", { character: characterFor(nextLevel).name })}
          </button>
        )}
        <span className={clsx("flex", !nextLevel && "flex-1 justify-end")}>{leave}</span>
      </div>
      {rematchError && (
        <p role="alert" className="bg-ground px-3 py-2 text-[15px] font-medium text-ink">
          {rematchError}
        </p>
      )}
    </div>
  );
}
