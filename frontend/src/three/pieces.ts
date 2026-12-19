/**
 * Staunton piece geometries for the home scene, one per piece type, shared by every piece.
 * Units: one board square = 1. Every piece stands on y = 0, centred on the y axis.
 */
import {
  BoxGeometry,
  type BufferGeometry,
  ExtrudeGeometry,
  LatheGeometry,
  Shape,
  SphereGeometry,
  Vector2,
} from "three";
import { mergeGeometries } from "three/addons/utils/BufferGeometryUtils.js";

export type PieceType = "p" | "r" | "n" | "b" | "q" | "k";

const SEGMENTS = 40;

/** Arc of the profile around (cx, cy), from angle a0 to a1 (radians, 0 = +x, π/2 = +y). */
function arc(cx: number, cy: number, r: number, a0: number, a1: number, n = 8): number[] {
  const out: number[] = [];
  for (let i = 0; i <= n; i++) {
    const a = a0 + ((a1 - a0) * i) / n;
    out.push(cx + r * Math.cos(a), cy + r * Math.sin(a));
  }
  return out;
}

function lathe(...pairs: number[]): BufferGeometry {
  const pts: Vector2[] = [];
  for (let i = 0; i < pairs.length; i += 2) pts.push(new Vector2(Math.max(0, pairs[i]!), pairs[i + 1]!));
  return new LatheGeometry(pts, SEGMENTS);
}

/** Weighted Staunton foot: flat disc, a rounded torus step, then a cove into the stem. */
function foot(r: number): number[] {
  return [0, 0, r, 0, r, 0.04, ...arc(r - 0.035, 0.075, 0.035, 0, Math.PI / 2, 4), r - 0.07, 0.11, r - 0.08, 0.125];
}

function merge(parts: BufferGeometry[]): BufferGeometry {
  // mergeGeometries needs every part indexed (or none): Lathe/Box/Sphere/Extrude differ, so drop indices
  const flat = parts.map((g) => (g.index ? g.toNonIndexed() : g));
  const merged = mergeGeometries(flat);
  parts.forEach((g) => g.dispose());
  flat.forEach((g) => g.dispose());
  return merged;
}

function pawn(): BufferGeometry {
  return lathe(
    ...foot(0.3),
    0.2,
    0.17,
    0.15,
    0.24,
    0.12,
    0.34,
    0.105,
    0.41,
    0.17,
    0.43,
    0.17,
    0.46,
    0.1,
    0.48,
    ...arc(0, 0.6, 0.135, -Math.PI / 2 + 0.75, Math.PI / 2, 10),
  );
}

function rook(): BufferGeometry {
  const body = lathe(
    ...foot(0.34),
    0.25,
    0.17,
    0.2,
    0.3,
    0.185,
    0.5,
    0.2,
    0.56,
    0.26,
    0.6,
    0.26,
    0.63,
    0.23,
    0.65,
    0.24,
    0.8,
    0.17,
    0.8,
    0.17,
    0.74,
    0,
    0.74,
  );
  // Six merlons around the rim: the notches read as a rook from any angle
  const merlons: BufferGeometry[] = [];
  for (let i = 0; i < 6; i++) {
    const m = new BoxGeometry(0.07, 0.09, 0.13);
    const a = (i / 6) * Math.PI * 2;
    m.translate(0.205, 0.845, 0);
    m.rotateY(a);
    merlons.push(m);
  }
  return merge([body, ...merlons]);
}

function bishop(): BufferGeometry {
  const body = lathe(
    ...foot(0.31),
    0.21,
    0.17,
    0.15,
    0.27,
    0.115,
    0.45,
    0.1,
    0.56,
    0.18,
    0.59,
    0.18,
    0.62,
    0.11,
    0.64,
    0.14,
    0.67,
    // mitre: an egg narrowing to a point
    0.17,
    0.74,
    0.165,
    0.82,
    0.13,
    0.9,
    0.07,
    0.97,
    0.03,
    1.0,
    0,
    1.0,
  );
  const finial = new SphereGeometry(0.05, 16, 12);
  finial.translate(0, 1.04, 0);
  return merge([body, finial]);
}

function queen(): BufferGeometry {
  const body = lathe(
    ...foot(0.35),
    0.24,
    0.17,
    0.17,
    0.3,
    0.125,
    0.55,
    0.11,
    0.74,
    0.2,
    0.77,
    0.2,
    0.8,
    0.12,
    0.82,
    0.15,
    0.86,
    // crown flares into a cup
    0.2,
    0.97,
    0.25,
    1.06,
    0.2,
    1.07,
    0.12,
    1.08,
    ...arc(0, 1.08, 0.12, 0, Math.PI / 2, 6),
  );
  const parts: BufferGeometry[] = [body];
  for (let i = 0; i < 8; i++) {
    const s = new SphereGeometry(0.04, 10, 8);
    s.translate(0.24, 1.09, 0);
    s.rotateY((i / 8) * Math.PI * 2);
    parts.push(s);
  }
  const ball = new SphereGeometry(0.065, 16, 12);
  ball.translate(0, 1.23, 0);
  parts.push(ball);
  return merge(parts);
}

function king(): BufferGeometry {
  const body = lathe(
    ...foot(0.36),
    0.25,
    0.17,
    0.18,
    0.3,
    0.13,
    0.58,
    0.115,
    0.8,
    0.21,
    0.83,
    0.21,
    0.86,
    0.125,
    0.88,
    0.16,
    0.92,
    0.23,
    1.08,
    0.23,
    1.11,
    0.16,
    1.13,
    0.12,
    1.17,
    0.06,
    1.2,
    0,
    1.2,
  );
  const upright = new BoxGeometry(0.075, 0.26, 0.075);
  upright.translate(0, 1.32, 0);
  const arm = new BoxGeometry(0.2, 0.07, 0.075);
  arm.translate(0, 1.36, 0);
  return merge([body, upright, arm]);
}

function knight(): BufferGeometry {
  const base = lathe(...foot(0.33), 0.25, 0.17, 0.22, 0.24, 0.24, 0.27, 0.2, 0.3, 0, 0.3);
  // Head silhouette traced from the cburnett 2D knight (src/board/pieces/wN.svg, 45×45 units), mirrored to face +x
  const k = 0.024;
  const x = (X: number) => (26.5 - X) * k;
  const y = (Y: number) => 0.3 + (39 - Y) * k;
  const s = new Shape();
  s.moveTo(x(15), y(39));
  s.bezierCurveTo(x(15), y(30), x(25), y(32.5), x(23), y(18)); // chest up to the throat
  s.bezierCurveTo(x(23.4), y(20.9), x(17.5), y(25.4), x(16), y(27)); // under the jaw
  s.bezierCurveTo(x(13), y(29), x(13.2), y(31.3), x(11), y(31)); // chin
  s.quadraticCurveTo(x(7), y(31), x(7), y(27)); // muzzle
  s.quadraticCurveTo(x(8), y(22), x(13), y(15)); // bridge of the nose
  s.quadraticCurveTo(x(14.9), y(13.1), x(15), y(11.5)); // forehead
  s.lineTo(x(14.5), y(7.5)); // ear tip
  s.lineTo(x(18.5), y(10.5));
  s.lineTo(x(21.5), y(7.5)); // second ear
  s.lineTo(x(23), y(10.5));
  s.bezierCurveTo(x(33), y(11), x(38.5), y(18), x(38), y(39)); // mane down the back
  s.closePath();
  // Depth about a third of the head's width, bevel included: thin enough that the profile reads
  const depth = 0.15;
  const head = new ExtrudeGeometry(s, {
    depth,
    bevelEnabled: true,
    bevelThickness: 0.04,
    bevelSize: 0.025,
    bevelSegments: 3,
    curveSegments: 10,
  });
  head.translate(0, 0, -depth / 2);
  head.deleteAttribute("uv");
  base.deleteAttribute("uv");
  return merge([base, head]);
}

const BUILDERS: Record<PieceType, () => BufferGeometry> = { p: pawn, r: rook, n: knight, b: bishop, q: queen, k: king };

export function buildPieceGeometries(): Record<PieceType, BufferGeometry> {
  const out = {} as Record<PieceType, BufferGeometry>;
  for (const t of Object.keys(BUILDERS) as PieceType[]) {
    const g = BUILDERS[t]();
    // Keep only position + normal: parts disagree on uv, and the matte materials need none
    if (g.getAttribute("uv")) g.deleteAttribute("uv");
    out[t] = g;
  }
  return out;
}

/** Pieces of a FEN placement field, as [type, isWhite, file 0-7, rank 0-7]. */
export function parsePlacement(fen: string): Array<[PieceType, boolean, number, number]> {
  const out: Array<[PieceType, boolean, number, number]> = [];
  const rows = fen.split(" ")[0]!.split("/");
  rows.forEach((row, i) => {
    let file = 0;
    for (const ch of row) {
      if (/\d/.test(ch)) file += Number(ch);
      else {
        out.push([ch.toLowerCase() as PieceType, ch === ch.toUpperCase(), file, 7 - i]);
        file += 1;
      }
    }
  });
  return out;
}
