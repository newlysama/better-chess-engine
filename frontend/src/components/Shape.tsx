import type { ShapeKind } from "../characters";

/**
 * Bauhaus primitive (decorative). Colour comes from `currentColor`: set it with a text-* class.
 */
export function Shape({ kind, size, className }: { kind: ShapeKind; size: number; className?: string }) {
  return (
    <svg width={size} height={size} viewBox="0 0 100 100" fill="currentColor" aria-hidden="true" className={className}>
      {kind === "triangle" && <polygon points="50,6 96,94 4,94" />}
      {kind === "square" && <rect x="6" y="6" width="88" height="88" />}
      {kind === "circle" && <circle cx="50" cy="50" r="46" />}
      {kind === "diamond" && <polygon points="50,4 96,50 50,96 4,50" />}
    </svg>
  );
}
