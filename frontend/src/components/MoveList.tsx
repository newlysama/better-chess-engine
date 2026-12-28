import clsx from "clsx";
import { useEffect, useRef } from "react";

import { useT } from "../i18n";
import { pairMoves, type PlayedMove } from "../lib/game";

interface MoveListProps {
  moves: readonly PlayedMove[];
  startFen: string;
  ply: number; // Displayed position : number of moves played (moves.length is the current position)
  onSelect: (ply: number) => void;
  className?: string;
}

/**
 * The game's moves, in English SAN. Its own box scrolls: the page never does.
 * Phone: moves flow inline ("1. e4 e5 2. Nf3"); desktop: a three-column grid.
 */
export function MoveList({ moves, startFen, ply, onSelect, className }: MoveListProps) {
  const t = useT();
  const listRef = useRef<HTMLDivElement>(null);
  const rows = pairMoves(
    moves.map((move, index) => ({ ...move, ply: index + 1 })),
    startFen,
  );

  // Keep the displayed move visible, inside the box only
  useEffect(() => {
    const box = listRef.current;
    const active = box?.querySelector<HTMLElement>("[data-active=true]");
    if (box && active) {
      const top = active.offsetTop - box.offsetTop;
      if (top < box.scrollTop || top + active.offsetHeight > box.scrollTop + box.clientHeight) {
        box.scrollTop = top - box.clientHeight / 2;
      }
    }
  }, [ply, moves.length]);

  return (
    <div ref={listRef} className={clsx("relative min-h-0 overflow-y-auto overscroll-contain", className)}>
      {rows.length === 0 ? (
        <p className="py-1 text-[15px] opacity-80">{t("game.noMoves")}</p>
      ) : (
        <ol className="flex flex-wrap gap-x-3 gap-y-0.5 text-[15px] lg:grid lg:grid-cols-[3rem_minmax(0,1fr)_minmax(0,1fr)] lg:gap-0 lg:text-[17px]">
          {rows.map((row) => (
            <li key={row.number} className="flex items-baseline gap-1 lg:contents">
              <span className="tabular-nums lg:border-t-2 lg:border-current lg:py-2">{row.number}.</span>
              <MoveCell move={row.white} ply={ply} onSelect={onSelect} />
              <MoveCell move={row.black} ply={ply} onSelect={onSelect} />
            </li>
          ))}
        </ol>
      )}
    </div>
  );
}

function MoveCell({
  move,
  ply,
  onSelect,
}: {
  move?: PlayedMove & { ply: number };
  ply: number;
  onSelect: (ply: number) => void;
}) {
  if (!move) {
    return <span className="hidden lg:block lg:border-t-2 lg:border-current" />;
  }
  const active = move.ply === ply;
  return (
    <span className="lg:border-t-2 lg:border-current lg:py-1">
      <button
        type="button"
        data-active={active}
        aria-current={active ? "step" : undefined}
        onClick={() => onSelect(move.ply)}
        className={clsx(
          "px-0.5 underline-offset-4 hover:underline focus-visible:outline-2 focus-visible:outline-current",
          active && "border-b-3 border-mark font-bold",
        )}
      >
        {move.san}
      </button>
    </span>
  );
}
