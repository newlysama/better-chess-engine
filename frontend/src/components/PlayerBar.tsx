import clsx from "clsx";

import type { Color, Player } from "../protocol/messages";

interface PlayerBarProps {
  color: Color;
  player: Player | null;
  isYou: boolean;
  isTurn: boolean;
  extra: readonly string[]; // Pieces this player has more than the opponent
  advantage: number; // Material advantage of this player, in pawns (only shown when positive)
}

const GLYPHS: Record<string, string> = { q: "♛", r: "♜", b: "♝", n: "♞", p: "♟" };

export function PlayerBar({ color, player, isYou, isTurn, extra, advantage }: PlayerBarProps) {
  return (
    <div
      className={clsx(
        "flex items-center gap-3 rounded-xl px-3 py-2 transition-colors",
        isTurn ? "bg-stone-800/80 ring-1 ring-amber-400/40" : "bg-stone-900/50 ring-1 ring-stone-800",
      )}
    >
      <div
        className={clsx(
          "flex h-9 w-9 shrink-0 items-center justify-center rounded-lg text-xl ring-1",
          color === "white"
            ? "bg-stone-100 text-stone-900 ring-stone-300"
            : "bg-stone-800 text-stone-100 ring-stone-600",
        )}
        aria-hidden
      >
        ♚
      </div>

      <div className="min-w-0 flex-1">
        <div className="flex items-center gap-2">
          <span className={clsx("truncate font-medium", !player && "text-stone-500 italic")}>
            {player ? player.name : "Waiting for a player…"}
          </span>
          {isYou && <span className="rounded bg-amber-400/15 px-1.5 text-xs font-medium text-amber-300">you</span>}
          {player?.ai && <span className="rounded bg-sky-400/15 px-1.5 text-xs font-medium text-sky-300">engine</span>}
          {player && !player.connected && (
            <span className="rounded bg-red-500/15 px-1.5 text-xs font-medium text-red-300">disconnected</span>
          )}
        </div>
        <div className="flex h-5 items-center gap-1 text-stone-400">
          <span
            className="truncate text-base leading-none tracking-tighter"
            aria-label={`Material: ${extra.join(", ")}`}
          >
            {extra.map((piece) => GLYPHS[piece]).join("")}
          </span>
          {advantage > 0 && <span className="text-xs font-medium text-stone-300">+{advantage}</span>}
        </div>
      </div>

      {isTurn && (
        <span className="flex items-center gap-1.5 text-xs font-medium text-amber-300">
          <span className="h-2 w-2 animate-pulse rounded-full bg-amber-400" />
          to move
        </span>
      )}
    </div>
  );
}
