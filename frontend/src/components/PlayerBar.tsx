import clsx from "clsx";
import { useEffect, useState } from "react";

import { Piece, type PieceCode } from "../board/Piece";
import { characterFor, shapeColorClass } from "../characters";
import { displayName, useT } from "../i18n";
import { clocksAt, formatClock, LOW_TIME } from "../lib/clock";
import type { Color, Player } from "../protocol/messages";
import { useStore } from "../store";
import { Shape } from "./Shape";

interface PlayerBarProps {
  color: Color;
  player: Player | null;
  isYou: boolean;
  isTurn: boolean;
  extra: readonly string[]; // Pieces this player has more than the opponent
  advantage: number; // Material advantage of this player, in pawns (only shown when positive)
  clock: boolean; // The game has a clock
}

/**
 * One side of the board: who plays it, with what colour, and the material it is up.
 * The side to move is filled with ink (the status line says it in words too).
 */
export function PlayerBar({ color, player, isYou, isTurn, extra, advantage, clock }: PlayerBarProps) {
  const t = useT();
  const character = player?.ai && player.level ? characterFor(player.level) : null;
  const name = character?.name ?? (player ? displayName(player.name, t) : undefined);

  return (
    <div
      className={clsx(
        "flex h-14 items-center gap-3 px-3 lg:h-22 lg:gap-4 lg:px-5",
        isTurn ? "bg-ink text-ground" : "ring-2 ring-ink ring-inset",
      )}
    >
      {character ? (
        <Shape
          kind={character.shape}
          size={24}
          className={clsx(
            "shrink-0 lg:size-10",
            shapeColorClass(character, isTurn),
            isTurn && "motion-safe:animate-[spin_2.4s_linear_infinite]",
          )}
        />
      ) : (
        // A square in the side's colour: outlined for white, filled for black
        <span
          aria-hidden="true"
          className={clsx(
            "size-6 shrink-0 ring-2 ring-current ring-inset lg:size-10",
            color === "white" ? "bg-paper" : "bg-coal", // The real colours, in both themes
          )}
        />
      )}

      <div className="min-w-0 flex-1">
        <div className="flex items-center gap-2">
          <b className={clsx("truncate text-[17px] lg:text-[22px]", !player && "font-normal italic")}>
            {player ? name : t("player.waiting")}
          </b>
          {isYou && <Badge>{t("player.you")}</Badge>}
          {player?.ai && <Badge>{t("player.engineBadge")}</Badge>}
          {player && !player.connected && (
            <span className="shrink-0 bg-mark px-2 text-[13px] text-coal">{t("player.disconnected")}</span>
          )}
        </div>
        {(player?.level || extra.length > 0 || advantage > 0) && (
          <div className="flex h-5 items-center gap-1.5 text-[13px] lg:text-[15px]">
            {player?.level && (
              <span className="truncate">{t("player.engine", { level: t(`level.${player.level}`) })}</span>
            )}
            {extra.length > 0 && (
              <span
                role="img"
                aria-label={t("player.material", { pieces: extra.join(", ") })}
                className="flex h-4 shrink-0 bg-sq-light pr-1 lg:h-5" // Light chip: black pieces stay visible on an ink bar
              >
                {extra.map((piece, index) => (
                  <span key={index} className="-mr-1 size-4 lg:size-5">
                    <Piece code={`${color === "white" ? "w" : "b"}${piece.toUpperCase()}` as PieceCode} />
                  </span>
                ))}
              </span>
            )}
            {advantage > 0 && <span className="ml-1 tabular-nums">+{advantage}</span>}
          </div>
        )}
      </div>

      <span className="shrink-0 text-[13px] lg:text-[15px]">{t(`color.${color}`)}</span>
      {clock && <ClockFace color={color} />}
    </div>
  );
}

/**
 * A player's time left, ticking while it is their turn (only this re-renders, not the board).
 */
function ClockFace({ color }: { color: Color }) {
  const room = useStore((state) => state.room);
  const receivedAt = useStore((state) => state.roomReceivedAt);
  const [now, setNow] = useState(() => performance.now());
  const running = room?.phase === "playing" && room.sideToMove === color;

  useEffect(() => {
    if (!running) return;
    const id = setInterval(() => setNow(performance.now()), 100);
    return () => clearInterval(id);
  }, [running]);

  // A state newer than the last tick: count from its arrival
  const time = room ? clocksAt(room, receivedAt, Math.max(now, receivedAt))?.[color] : undefined;
  if (time === undefined) return null;

  return (
    <span
      role="timer"
      data-testid={`clock-${color}`}
      className={clsx(
        "shrink-0 px-1.5 text-[19px] font-bold tabular-nums lg:text-[26px]",
        time < LOW_TIME && "bg-act text-white",
      )}
    >
      {formatClock(time)}
    </span>
  );
}

function Badge({ children }: { children: React.ReactNode }) {
  return <span className="shrink-0 px-1.5 text-[13px] leading-5 ring-1 ring-current">{children}</span>;
}
