import clsx from "clsx";
import {
  useLayoutEffect,
  useMemo,
  useRef,
  useState,
  type KeyboardEvent,
  type MouseEvent,
  type PointerEvent,
} from "react";

import { useT } from "../i18n";
import { groupLegalMoves, isPromotion } from "../lib/game";
import { loadSettings, reducedMotion } from "../lib/settings";
import type { Color } from "../protocol/messages";
import { Piece, type PieceCode } from "./Piece";
import { PromotionDialog } from "./PromotionDialog";
import { isArrowKey, moveFocus } from "./useBoardKeys";

interface BoardProps {
  fen: string;
  orientation: Color;
  legalMoves: readonly string[];
  lastMove?: { from: string; to: string } | null;
  check?: string | null;
  interactive: boolean; // Whether the user can move now (their turn, on the current position)
  onMove: (uci: string) => void;
}

const FILES = "abcdefgh";
const DRAG_THRESHOLD = 4; // px before a press becomes a drag
const GLIDE = { duration: 180, easing: "cubic-bezier(0.33, 1, 0.68, 1)" }; // power2.out

interface Drag {
  from: string;
  x: number; // Pointer, relative to the board
  y: number;
  size: number; // Square size, px
  over: string | null;
}

/**
 * The board: 64 square buttons. Moves by click, drag or keyboard (arrows + Enter), among the server's legal moves.
 */
export function Board({ fen, orientation, legalMoves, lastMove, check, interactive, onMove }: BoardProps) {
  const t = useT();
  const grid = useRef<HTMLDivElement>(null);
  const press = useRef<{ from: string; x: number; y: number } | null>(null);
  const dragged = useRef(false); // Swallows the click that follows a drop
  const dropped = useRef<string | null>(null); // Move placed by hand: it is already there, no glide
  const shown = useRef({ fen, orientation });

  // Selection and promotion belong to a position: they are forgotten as soon as the position changes
  const [selection, setSelection] = useState<{ fen: string; square: string } | null>(null);
  const [promotion, setPromotion] = useState<{ fen: string; from: string; to: string } | null>(null);
  const [focusSquare, setFocusSquare] = useState(orientation === "white" ? "e2" : "e7");
  const [drag, setDrag] = useState<Drag | null>(null);

  const selected = interactive && selection?.fen === fen ? selection.square : null;
  const pendingPromotion = interactive && promotion?.fen === fen ? promotion : null;

  const moves = useMemo(
    () => (interactive ? groupLegalMoves(legalMoves) : new Map<string, Set<string>>()),
    [interactive, legalMoves],
  );
  const pieces = useMemo(() => piecesFromFen(fen), [fen]);
  const from = lastMove?.from;
  const to = lastMove?.to;
  useLayoutEffect(() => {
    const before = shown.current;
    shown.current = { fen, orientation };
    if (before.fen === fen) {
      return;
    }
    const byHand = dropped.current === `${from}${to}`;
    dropped.current = null;
    if (before.orientation !== orientation || !from || !to || byHand) {
      return;
    }
    const old = piecesFromFen(before.fen);
    const now = piecesFromFen(fen);
    const moved = now.get(to);
    // Only a one-move step forward (castling, en passant, promotion included): a history jump or a step back snaps
    const changed = [...new Set([...old.keys(), ...now.keys()])].filter((sq) => old.get(sq) !== now.get(sq));
    if (!moved || now.has(from) || old.get(from)?.[0] !== moved[0] || changed.length > 4) {
      return;
    }
    if (reducedMotion(loadSettings())) {
      return;
    }
    const start = grid.current?.querySelector(`[data-square="${from}"]`)?.getBoundingClientRect();
    const end = grid.current?.querySelector(`[data-square="${to}"]`);
    const piece = end?.querySelector<HTMLElement>("[data-piece]");
    if (!start || !end || !piece) {
      return;
    }
    const rect = end.getBoundingClientRect();
    const offset = `translate(${start.left - rect.left}px, ${start.top - rect.top}px)`;
    // z-index keeps the piece above the squares it crosses; both reset when the animation ends
    piece.animate(
      [
        { transform: offset, zIndex: 20 },
        { transform: "none", zIndex: 20 },
      ],
      GLIDE,
    );
  }, [fen, orientation, from, to]);

  const targets = selected ? (moves.get(selected) ?? new Set<string>()) : new Set<string>();

  const tryMove = (from: string, to: string): boolean => {
    if (!moves.get(from)?.has(to)) {
      return false;
    }
    setSelection(null);
    if (isPromotion(legalMoves, from, to)) {
      setPromotion({ fen, from, to });
    } else {
      onMove(`${from}${to}`);
    }
    return true;
  };

  const onSquareClick = (square: string, event: MouseEvent) => {
    if (dragged.current && event.detail > 0) {
      dragged.current = false;
      return;
    }
    if (selected && tryMove(selected, square)) {
      return;
    }
    setSelection(selected !== square && moves.has(square) ? { fen, square } : null);
  };

  const squareAt = (clientX: number, clientY: number): string | null => {
    const rect = grid.current?.getBoundingClientRect();
    if (!rect) {
      return null;
    }
    const col = Math.floor(((clientX - rect.left) / rect.width) * 8);
    const row = Math.floor(((clientY - rect.top) / rect.height) * 8);
    return col < 0 || col > 7 || row < 0 || row > 7 ? null : squareName(row, col, orientation);
  };

  const onPointerDown = (square: string, event: PointerEvent) => {
    dragged.current = false;
    press.current =
      event.button === 0 && moves.has(square) ? { from: square, x: event.clientX, y: event.clientY } : null;
  };

  const onPointerMove = (event: PointerEvent) => {
    const start = press.current;
    const rect = grid.current?.getBoundingClientRect();
    if (!start || !rect) {
      return;
    }
    if (!drag && Math.hypot(event.clientX - start.x, event.clientY - start.y) < DRAG_THRESHOLD) {
      return;
    }
    if (!drag) {
      // Capture only once dragging: a plain click keeps its normal target
      grid.current?.setPointerCapture(event.pointerId);
      setSelection({ fen, square: start.from });
    }
    setDrag({
      from: start.from,
      x: event.clientX - rect.left,
      y: event.clientY - rect.top,
      size: rect.width / 8,
      over: squareAt(event.clientX, event.clientY),
    });
  };

  const onPointerUp = (event: PointerEvent) => {
    if (drag) {
      const target = squareAt(event.clientX, event.clientY);
      if (target && target !== drag.from && tryMove(drag.from, target)) {
        dropped.current = `${drag.from}${target}`;
      }
      dragged.current = true;
    }
    press.current = null;
    setDrag(null);
  };

  const onKeyDown = (event: KeyboardEvent) => {
    const square = (event.target as HTMLElement).closest<HTMLElement>("[data-square]")?.dataset.square;
    if (!square) {
      return;
    }
    if (isArrowKey(event.key)) {
      // Arrows move the focus here; the page's history keys only act outside the board
      event.preventDefault();
      event.stopPropagation();
      const next = moveFocus(square, event.key, orientation);
      setFocusSquare(next);
      grid.current?.querySelector<HTMLElement>(`[data-square="${next}"]`)?.focus();
    } else if (event.key === "Escape" && selected) {
      event.stopPropagation();
      setSelection(null);
    }
  };

  const closePromotion = () => {
    setPromotion(null);
    grid.current?.querySelector<HTMLElement>(`[data-square="${focusSquare}"]`)?.focus();
  };

  const squares = [];
  const coords = [];
  for (let row = 0; row < 8; row++) {
    for (let col = 0; col < 8; col++) {
      const square = squareName(row, col, orientation);
      const piece = pieces.get(square);
      const dark = (FILES.indexOf(square[0]!) + Number(square[1])) % 2 === 1;
      const isLast = lastMove?.from === square || lastMove?.to === square;
      const isTarget = targets.has(square);
      squares.push(
        <button
          key={square}
          type="button"
          data-square={square}
          tabIndex={square === focusSquare ? 0 : -1}
          aria-label={
            piece ? t("board.square", { square, piece: t(`piece.${piece.toLowerCase()}` as "piece.wp") }) : square
          }
          className={clsx(
            "relative aspect-square focus-visible:z-10 focus-visible:outline-3 focus-visible:-outline-offset-3 focus-visible:outline-end",
            dark ? "bg-sq-dark" : "bg-sq-light",
            moves.has(square) && "cursor-grab touch-none",
            isTarget && "cursor-pointer",
          )}
          onClick={(event) => onSquareClick(square, event)}
          onFocus={() => setFocusSquare(square)}
          onMouseDown={(event) => event.preventDefault()} // A click does not take the focus: page keys keep working
          onPointerDown={(event) => onPointerDown(square, event)}
        >
          {isLast && <span className="absolute inset-0 bg-mark/55 ring-2 ring-coal ring-inset" />}
          {square === selected && <span className="absolute inset-0 bg-mark" />}
          {drag?.over === square && isTarget && <span className="absolute inset-0 bg-coal/15" />}
          {square === check && <span className="absolute inset-0 ring-4 ring-act ring-inset" />}
          {piece && <Piece code={piece} className={clsx("relative", drag?.from === square && "opacity-30")} />}
          {isTarget &&
            (piece ? (
              <span className="absolute inset-[4%] rounded-full border-[0.3rem] border-coal/55" />
            ) : (
              <span className="absolute inset-[37%] rounded-full bg-coal/55" />
            ))}
        </button>,
      );
      coords.push(
        <span key={square} className="relative">
          {col === 0 && <span className="absolute top-0.5 left-1">{square[1]}</span>}
          {row === 7 && <span className="absolute right-1 bottom-0.5">{square[0]}</span>}
        </span>,
      );
    }
  }

  const dragPiece = drag && pieces.get(drag.from);

  return (
    <div className="relative w-full border-2 border-ink" data-board>
      <div
        ref={grid}
        role="group"
        aria-label={t("board.label")}
        className="grid grid-cols-8 select-none"
        onKeyDown={onKeyDown}
        onPointerMove={onPointerMove}
        onPointerUp={onPointerUp}
        onPointerCancel={() => {
          press.current = null;
          setDrag(null);
        }}
      >
        {squares}
      </div>
      {/* Coordinates sit outside the square buttons: a visible "8" inside "a8, Black rook" breaks label-in-name */}
      <div
        aria-hidden
        className="pointer-events-none absolute inset-0 grid grid-cols-8 grid-rows-8 text-[0.625rem] leading-none font-semibold text-coal"
      >
        {coords}
      </div>

      {drag && dragPiece && (
        <div
          className="pointer-events-none absolute z-30"
          style={{ left: drag.x - drag.size / 2, top: drag.y - drag.size / 2, width: drag.size, height: drag.size }}
        >
          <Piece code={dragPiece} className="scale-110" />
        </div>
      )}

      {pendingPromotion && (
        <PromotionDialog
          color={fen.split(" ")[1] === "b" ? "b" : "w"}
          onCancel={closePromotion}
          onChoose={(letter) => {
            setPromotion(null);
            onMove(`${pendingPromotion.from}${pendingPromotion.to}${letter}`);
          }}
        />
      )}
    </div>
  );
}

/**
 * Square at a screen row and column (0 = top left).
 */
function squareName(row: number, col: number, orientation: Color): string {
  return orientation === "white" ? `${FILES[col]}${8 - row}` : `${FILES[7 - col]}${row + 1}`;
}

/**
 * Pieces of a FEN position, by square.
 */
function piecesFromFen(fen: string): Map<string, PieceCode> {
  const pieces = new Map<string, PieceCode>();
  const ranks = (fen.split(" ")[0] ?? "").split("/");
  ranks.forEach((rank, index) => {
    let file = 0;
    for (const char of rank) {
      if (/\d/.test(char)) {
        file += Number(char);
      } else {
        const color = char === char.toUpperCase() ? "w" : "b";
        pieces.set(`${FILES[file]}${8 - index}`, `${color}${char.toUpperCase()}` as PieceCode);
        file += 1;
      }
    }
  });
  return pieces;
}
