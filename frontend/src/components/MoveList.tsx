import clsx from "clsx";
import { ChevronFirst, ChevronLast, ChevronLeft, ChevronRight } from "lucide-react";
import { useEffect, useRef } from "react";

import { pairMoves, type PlayedMove } from "../lib/game";
import { Button } from "./ui";

interface MoveListProps {
  moves: readonly PlayedMove[];
  startFen: string;
  ply: number; // Displayed position : number of moves played (moves.length is the current position)
  onSelect: (ply: number) => void;
}

export function MoveList({ moves, startFen, ply, onSelect }: MoveListProps) {
  const listRef = useRef<HTMLDivElement>(null);
  const rows = pairMoves(
    moves.map((move, index) => ({ ...move, ply: index + 1 })),
    startFen,
  );

  // Keep the displayed move visible
  useEffect(() => {
    const active = listRef.current?.querySelector<HTMLElement>("[data-active=true]");
    if (active) {
      active.scrollIntoView({ block: "nearest" });
    } else if (listRef.current && ply === moves.length) {
      listRef.current.scrollTop = listRef.current.scrollHeight;
    }
  }, [ply, moves.length]);

  const last = moves.length;

  return (
    <div className="flex min-h-0 flex-col">
      <div
        ref={listRef}
        className="max-h-64 min-h-24 overflow-y-auto rounded-lg bg-stone-950/40 p-1 lg:max-h-none lg:flex-1"
      >
        {rows.length === 0 ? (
          <p className="px-3 py-6 text-center text-sm text-stone-500">No moves yet</p>
        ) : (
          <ol className="grid grid-cols-[2.5rem_1fr_1fr] font-mono text-sm">
            {rows.map((row) => (
              <li key={row.number} className="contents">
                <span className="py-1 pr-2 text-right text-stone-500">{row.number}.</span>
                <MoveCell move={row.white} ply={ply} onSelect={onSelect} />
                <MoveCell move={row.black} ply={ply} onSelect={onSelect} />
              </li>
            ))}
          </ol>
        )}
      </div>

      <div className="mt-2 grid grid-cols-4 gap-1">
        <Button variant="ghost" size="sm" aria-label="First move" disabled={ply === 0} onClick={() => onSelect(0)}>
          <ChevronFirst className="h-4 w-4" />
        </Button>
        <Button
          variant="ghost"
          size="sm"
          aria-label="Previous move"
          disabled={ply === 0}
          onClick={() => onSelect(ply - 1)}
        >
          <ChevronLeft className="h-4 w-4" />
        </Button>
        <Button
          variant="ghost"
          size="sm"
          aria-label="Next move"
          disabled={ply === last}
          onClick={() => onSelect(ply + 1)}
        >
          <ChevronRight className="h-4 w-4" />
        </Button>
        <Button variant="ghost" size="sm" aria-label="Last move" disabled={ply === last} onClick={() => onSelect(last)}>
          <ChevronLast className="h-4 w-4" />
        </Button>
      </div>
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
    return <span />;
  }
  const active = move.ply === ply;
  return (
    <button
      type="button"
      data-active={active}
      onClick={() => onSelect(move.ply)}
      className={clsx(
        "rounded px-2 py-1 text-left transition-colors",
        active ? "bg-amber-400/20 text-amber-200" : "text-stone-200 hover:bg-stone-800",
      )}
    >
      {move.san}
    </button>
  );
}
