import { useMemo, useState, type CSSProperties } from "react";
import { Chessboard, defaultPieces } from "react-chessboard";

import { groupLegalMoves, isPromotion } from "../lib/game";
import type { Color } from "../protocol/messages";

interface ChessBoardProps {
  fen: string;
  orientation: Color;
  movable: boolean; // Whether the user can move now (their turn, on the current position)
  legalMoves: readonly string[];
  lastMove: { from: string; to: string } | null;
  checkSquare: string | null;
  onMove: (uci: string) => void;
}

const PROMOTION_PIECES = ["q", "n", "r", "b"] as const;

const LAST_MOVE_STYLE: CSSProperties = { backgroundColor: "rgb(245 194 107 / 0.45)" };
const SELECTED_STYLE: CSSProperties = { backgroundColor: "rgb(245 194 107 / 0.6)" };
const CHECK_STYLE: CSSProperties = {
  background: "radial-gradient(circle, rgb(239 68 68 / 0.9) 0%, rgb(239 68 68 / 0.5) 35%, transparent 75%)",
};
const TARGET_STYLE: CSSProperties = {
  background: "radial-gradient(circle, rgb(28 25 23 / 0.35) 22%, transparent 24%)",
  cursor: "pointer",
};
const CAPTURE_STYLE: CSSProperties = {
  background: "radial-gradient(circle, transparent 72%, rgb(28 25 23 / 0.35) 74%)",
  cursor: "pointer",
};

/**
 * The board : moves by click or drag and drop, among the legal moves sent by the server.
 */
export function ChessBoard({ fen, orientation, movable, legalMoves, lastMove, checkSquare, onMove }: ChessBoardProps) {
  // The selection belongs to a position : it is forgotten as soon as the position changes
  const [selection, setSelection] = useState<{ fen: string; square: string } | null>(null);
  const [promotion, setPromotion] = useState<{ fen: string; from: string; to: string } | null>(null);

  const selected = movable && selection?.fen === fen ? selection.square : null;
  const pendingPromotion = movable && promotion?.fen === fen ? promotion : null;

  const moves = useMemo(
    () => (movable ? groupLegalMoves(legalMoves) : new Map<string, Set<string>>()),
    [movable, legalMoves],
  );
  const occupied = useMemo(() => occupiedSquares(fen), [fen]);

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

  const onSquareClick = ({ square }: { square: string }) => {
    if (pendingPromotion) {
      setPromotion(null);
      return;
    }
    if (selected && tryMove(selected, square)) {
      return;
    }
    if (selected !== square && moves.has(square)) {
      setSelection({ fen, square });
    } else {
      setSelection(null);
    }
  };

  const squareStyles: Record<string, CSSProperties> = {};
  if (lastMove) {
    squareStyles[lastMove.from] = LAST_MOVE_STYLE;
    squareStyles[lastMove.to] = LAST_MOVE_STYLE;
  }
  if (checkSquare) {
    squareStyles[checkSquare] = CHECK_STYLE;
  }
  if (selected) {
    squareStyles[selected] = SELECTED_STYLE;
    for (const target of moves.get(selected) ?? []) {
      squareStyles[target] = { ...squareStyles[target], ...(occupied.has(target) ? CAPTURE_STYLE : TARGET_STYLE) };
    }
  }

  const promotionColor = fen.split(" ")[1] === "b" ? "b" : "w";

  return (
    <div className="relative aspect-square w-full overflow-hidden rounded-xl shadow-2xl shadow-black/50 ring-1 ring-black/40">
      <Chessboard
        options={{
          position: fen,
          boardOrientation: orientation,
          squareStyles,
          lightSquareStyle: { backgroundColor: "var(--color-board-light)" },
          darkSquareStyle: { backgroundColor: "var(--color-board-dark)" },
          lightSquareNotationStyle: { color: "var(--color-board-dark)", fontWeight: 600 },
          darkSquareNotationStyle: { color: "var(--color-board-light)", fontWeight: 600 },
          dropSquareStyle: { boxShadow: "inset 0 0 0 4px rgb(245 194 107 / 0.9)" },
          animationDurationInMs: 180,
          allowDragging: movable,
          allowDrawingArrows: true,
          canDragPiece: ({ square }) => square !== null && moves.has(square),
          onPieceDrag: ({ square }) => {
            if (square && moves.has(square)) {
              setSelection({ fen, square });
            }
          },
          onPieceDrop: ({ sourceSquare, targetSquare }) => targetSquare !== null && tryMove(sourceSquare, targetSquare),
          onSquareClick,
        }}
      />

      {pendingPromotion && (
        <div
          className="absolute inset-0 z-10 flex items-center justify-center bg-stone-950/60 backdrop-blur-[2px]"
          onClick={() => setPromotion(null)}
        >
          <div
            className="flex gap-2 rounded-2xl bg-stone-900 p-3 shadow-2xl ring-1 ring-stone-700"
            onClick={(event) => event.stopPropagation()}
            role="dialog"
            aria-label="Choose the promotion piece"
          >
            {PROMOTION_PIECES.map((piece) => {
              const render = defaultPieces[`${promotionColor}${piece.toUpperCase()}`];
              return (
                <button
                  key={piece}
                  type="button"
                  aria-label={`Promote to ${PIECE_NAMES[piece]}`}
                  className="h-16 w-16 rounded-xl bg-stone-800 p-1.5 transition hover:scale-105 hover:bg-amber-400/20 sm:h-20 sm:w-20"
                  onClick={() => {
                    setPromotion(null);
                    onMove(`${pendingPromotion.from}${pendingPromotion.to}${piece}`);
                  }}
                >
                  {render?.()}
                </button>
              );
            })}
          </div>
        </div>
      )}
    </div>
  );
}

const PIECE_NAMES: Record<string, string> = { q: "queen", n: "knight", r: "rook", b: "bishop" };

/**
 * Squares holding a piece in a FEN position.
 */
function occupiedSquares(fen: string): Set<string> {
  const squares = new Set<string>();
  const ranks = (fen.split(" ")[0] ?? "").split("/");
  ranks.forEach((rank, index) => {
    let file = 0;
    for (const char of rank) {
      if (/\d/.test(char)) {
        file += Number(char);
      } else {
        squares.add(`${"abcdefgh"[file]}${8 - index}`);
        file += 1;
      }
    }
  });
  return squares;
}
