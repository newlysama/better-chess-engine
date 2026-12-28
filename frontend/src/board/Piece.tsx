import clsx from "clsx";

// URL assets, never inlined: the 12 SVGs stay out of the JS chunk and load once, cached
const URLS = import.meta.glob<string>("./pieces/*.svg", { query: "?no-inline", import: "default", eager: true });

/** Piece code: colour then type, as in the file names ("wP", "bK"). */
export type PieceCode = `${"w" | "b"}${"P" | "N" | "B" | "R" | "Q" | "K"}`;

/**
 * One piece. Decorative: the square button carries its name.
 */
export function Piece({ code, className }: { code: PieceCode; className?: string }) {
  return (
    <img
      src={URLS[`./pieces/${code}.svg`]}
      alt=""
      draggable={false}
      data-piece={code}
      className={clsx("pointer-events-none size-full select-none", className)}
    />
  );
}
