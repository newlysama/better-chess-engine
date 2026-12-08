/**
 * Display helpers for a game.
 *
 * The server is authoritative : it validates the moves and sends the legal ones.
 * chess.js is only used to display the game : moves in algebraic notation,
 * position after each move (to browse the history), material balance.
 */
import { Chess, type Square } from "chess.js";

import type { Color } from "../protocol/messages";

/**
 * A played move, ready to be displayed.
 */
export interface PlayedMove {
  uci: string;
  san: string; // Algebraic notation (Nf3, exd5, O-O, e8=Q#...), the UCI notation if it can't be computed
  from: string;
  to: string;
  fen: string; // Position after the move
}

/**
 * Material balance : the pieces each side has more than the other, and the difference in pawns.
 */
export interface Material {
  extra: Record<Color, string[]>; // Pieces (q, r, b, n, p) each color has more than the other, by decreasing value
  advantage: number; // White's material minus black's, in pawns
}

const PIECE_VALUES: Record<string, number> = { p: 1, n: 3, b: 3, r: 5, q: 9, k: 0 };

/**
 * Split a UCI move into its squares and promotion piece.
 */
export function splitUci(uci: string): { from: string; to: string; promotion?: string } {
  return {
    from: uci.slice(0, 2),
    to: uci.slice(2, 4),
    promotion: uci.length > 4 ? uci.slice(4, 5) : undefined,
  };
}

/**
 * Replay a game to get every move with its notation and resulting position.
 *
 * If a move can't be replayed (it shouldn't happen, the server only accepts legal moves),
 * it and the following ones keep their UCI notation and the last known position.
 */
export function replayGame(startFen: string, moves: readonly string[]): PlayedMove[] {
  let chess: Chess | null;
  try {
    chess = new Chess(startFen);
  } catch {
    chess = null;
  }

  let fen = startFen;
  return moves.map((uci) => {
    const { from, to, promotion } = splitUci(uci);
    let san = uci;

    if (chess) {
      try {
        san = chess.move({ from, to, promotion }).san;
        fen = chess.fen();
      } catch {
        chess = null;
      }
    }

    return { uci, san, from, to, fen };
  });
}

/**
 * Compute the material balance of a position.
 * Comparing the pieces on the board (rather than counting the captures) keeps promotions right.
 */
export function computeMaterial(fen: string): Material {
  const board = fen.split(" ")[0] ?? "";
  const count: Record<Color, Record<string, number>> = {
    white: { q: 0, r: 0, b: 0, n: 0, p: 0 },
    black: { q: 0, r: 0, b: 0, n: 0, p: 0 },
  };

  for (const char of board) {
    const piece = char.toLowerCase();
    if (piece in count.white) {
      count[char === piece ? "black" : "white"][piece]! += 1;
    }
  }

  const extra: Record<Color, string[]> = { white: [], black: [] };
  let advantage = 0;

  for (const piece of ["q", "r", "b", "n", "p"]) {
    const difference = count.white[piece]! - count.black[piece]!;
    if (difference > 0) {
      extra.white.push(...Array<string>(difference).fill(piece));
    } else if (difference < 0) {
      extra.black.push(...Array<string>(-difference).fill(piece));
    }
    advantage += difference * PIECE_VALUES[piece]!;
  }

  return { extra, advantage };
}

/**
 * Get the square of the king of the given color, if any.
 */
export function findKing(fen: string, color: Color): string | null {
  try {
    const chess = new Chess(fen, { skipValidation: true });
    const square = chess.findPiece({ type: "k", color: color === "white" ? "w" : "b" })[0];
    return square ?? null;
  } catch {
    return null;
  }
}

/**
 * Group the legal moves by starting square : square -> target squares.
 * The 4 promotions of a pawn give a single target square.
 */
export function groupLegalMoves(legalMoves: readonly string[]): Map<string, Set<string>> {
  const moves = new Map<string, Set<string>>();
  for (const uci of legalMoves) {
    const { from, to } = splitUci(uci);
    let targets = moves.get(from);
    if (!targets) {
      targets = new Set();
      moves.set(from, targets);
    }
    targets.add(to);
  }
  return moves;
}

/**
 * Whether moving from -> to is a promotion among the legal moves.
 */
export function isPromotion(legalMoves: readonly string[], from: string, to: string): boolean {
  return legalMoves.includes(`${from}${to}q`);
}

/**
 * Get the color of the piece on a square of a FEN position, if any.
 */
export function pieceColorAt(fen: string, square: string): Color | null {
  try {
    const piece = new Chess(fen, { skipValidation: true }).get(square as Square);
    if (!piece) {
      return null;
    }
    return piece.color === "w" ? "white" : "black";
  } catch {
    return null;
  }
}

/**
 * Human readable end of game.
 */
export function describeResult(winner: Color | null, reason: string): { title: string; detail: string } {
  const reasons: Record<string, string> = {
    checkmate: "Checkmate",
    resignation: "Resignation",
    stalemate: "Stalemate",
    insufficient_material: "Insufficient material",
    fivefold_repetition: "Fivefold repetition",
    seventy_five_moves: "75-move rule",
    threefold_repetition: "Threefold repetition",
    fifty_moves: "50-move rule",
    agreement: "By agreement",
  };

  if (winner) {
    return { title: `${winner === "white" ? "White" : "Black"} wins`, detail: reasons[reason] ?? reason };
  }
  return { title: "Draw", detail: reasons[reason] ?? reason };
}

/**
 * Pair the moves by full move : [[white, black], ...], starting with black if the start position says so.
 */
export function pairMoves<T>(moves: readonly T[], startFen: string): { number: number; white?: T; black?: T }[] {
  const fields = startFen.split(" ");
  const blackStarts = fields[1] === "b";
  let number = Number.parseInt(fields[5] ?? "1", 10) || 1;

  const rows: { number: number; white?: T; black?: T }[] = [];
  let index = 0;

  if (blackStarts && moves.length > 0) {
    rows.push({ number, black: moves[0] });
    index = 1;
    number += 1;
  }

  for (; index < moves.length; index += 2) {
    rows.push({ number, white: moves[index], black: moves[index + 1] });
    number += 1;
  }

  return rows;
}
