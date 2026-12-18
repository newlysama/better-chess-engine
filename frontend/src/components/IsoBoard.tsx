import { Piece, type PieceCode } from "../board/Piece";

const BACK = ["R", "N", "B", "Q", "K", "B", "N", "R"] as const;

function pieceAt(rank: number, file: number): PieceCode | null {
  if (rank === 0) return `b${BACK[file]!}`;
  if (rank === 1) return "bP";
  if (rank === 6) return "wP";
  if (rank === 7) return `w${BACK[file]!}`;
  return null;
}

const CELLS = Array.from({ length: 64 }, (_, i) => ({
  dark: (Math.floor(i / 8) + (i % 8)) % 2 === 1,
  piece: pieceAt(Math.floor(i / 8), i % 8),
}));

/**
 * Static isometric board in the start position (decorative). Pure CSS 3D: no animation, so nothing to switch off
 * for reduced motion. Task 12 swaps it for the Three.js scene and keeps this as the fallback.
 */
export function IsoBoard({ className }: { className?: string }) {
  return (
    <div
      aria-hidden="true"
      className={`flex items-center justify-center overflow-hidden bg-sq-light perspective-[900px] ${className ?? ""}`}
    >
      <div className="relative -translate-x-2 size-[224px] transform-3d [transform:rotateX(55deg)_rotateZ(-45deg)] lg:size-[400px] lg:-translate-x-3">
        {/* The slab: an ink plane under the squares gives the board its thickness */}
        <div className="absolute inset-0 translate-x-3.5 translate-y-3.5 bg-ink lg:translate-x-6 lg:translate-y-6" />
        <div className="absolute inset-0 grid grid-cols-8 transform-3d">
          {CELLS.map((cell, i) => (
            <div
              key={i}
              className={`flex items-center justify-center transform-3d ${cell.dark ? "bg-sq-dark" : "bg-sq-light"}`}
            >
              {cell.piece && (
                <Piece
                  code={cell.piece}
                  className="size-[90%]! origin-[50%_85%] [transform:rotateZ(45deg)_rotateX(-55deg)]"
                />
              )}
            </div>
          ))}
        </div>
      </div>
    </div>
  );
}
