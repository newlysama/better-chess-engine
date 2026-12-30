/**
 * Home 3D scene: a Bauhaus chess set on a table, with the four engine characters beside it.
 * Decorative only (aria-hidden). Lazy-load this module: it pulls in three.
 */
import { useEffect, useRef } from "react";
import {
  ACESFilmicToneMapping,
  BoxGeometry,
  ConeGeometry,
  DataTexture,
  DirectionalLight,
  Group,
  HemisphereLight,
  type Material,
  Mesh,
  MeshStandardMaterial,
  NearestFilter,
  OctahedronGeometry,
  PCFShadowMap,
  PerspectiveCamera,
  PlaneGeometry,
  Scene,
  ShadowMaterial,
  SphereGeometry,
  SRGBColorSpace,
  Vector3,
  WebGLRenderer,
} from "three";
import { loadSettings, reducedMotion } from "../lib/settings";
import { buildPieceGeometries, parsePlacement } from "./pieces";

const FEN = "r1bqkbnr/pppp1ppp/2n5/4p3/2B1P3/5N2/PPPP1PPP/RNBQK2R";
const SLAB = 0.42; // board thickness
const FRAME = 0.28; // ink rim around the squares
const FOV = 26;
const BASE_YAW = (-16 * Math.PI) / 180; // 3/4 view, white at the front
const SWING = (10 * Math.PI) / 180;
const PERIOD = 40; // seconds per full oscillation
const DISTANCE = 30;
const FILL = 0.94; // share of the panel the scene spans

function boardTexture(): DataTexture {
  // sRGB bytes of the board tokens; DataTexture row 0 is v = 0 = rank 1, and a1 is dark
  const light = [0xec, 0xeb, 0xe5];
  const dark = [0xb9, 0xb6, 0xad];
  const data = new Uint8Array(8 * 8 * 4);
  for (let rank = 0; rank < 8; rank++)
    for (let file = 0; file < 8; file++)
      data.set([...((file + rank) % 2 === 0 ? dark : light), 255], (rank * 8 + file) * 4);
  const t = new DataTexture(data, 8, 8);
  t.magFilter = NearestFilter;
  t.minFilter = NearestFilter;
  t.colorSpace = SRGBColorSpace;
  t.needsUpdate = true;
  return t;
}

function buildScene() {
  const scene = new Scene();
  const world = new Group();
  scene.add(world);

  const ink = new MeshStandardMaterial({ color: "#121212", roughness: 0.62 });
  const ivory = new MeshStandardMaterial({ color: "#f3f0e8", roughness: 0.58 });
  const blackPiece = new MeshStandardMaterial({ color: "#2a2a2a", roughness: 0.4 });
  const texture = boardTexture();
  const squares = new MeshStandardMaterial({ map: texture, roughness: 0.82 });
  const yellow = new MeshStandardMaterial({ color: "#f2b705", roughness: 0.55 });
  const red = new MeshStandardMaterial({ color: "#d7261e", roughness: 0.55 });
  const blue = new MeshStandardMaterial({ color: "#1f4e9e", roughness: 0.5 });
  const shadowMat = new ShadowMaterial({ opacity: 0.22 });

  const slab = new Mesh(new BoxGeometry(8 + FRAME * 2, SLAB, 8 + FRAME * 2), ink);
  slab.position.y = SLAB / 2;
  slab.castShadow = true;
  slab.receiveShadow = true;
  world.add(slab);

  const top = new Mesh(new PlaneGeometry(8, 8), squares);
  top.rotation.x = -Math.PI / 2;
  top.position.y = SLAB + 0.002;
  top.receiveShadow = true;
  world.add(top);

  const table = new Mesh(new PlaneGeometry(40, 40), shadowMat);
  table.rotation.x = -Math.PI / 2;
  table.receiveShadow = true;
  world.add(table);

  const geos = buildPieceGeometries();
  for (const [type, white, file, rank] of parsePlacement(FEN)) {
    const m = new Mesh(geos[type], white ? ivory : blackPiece);
    m.position.set(file - 3.5, SLAB, 3.5 - rank);
    // Knights look across the board in profile; others get a tiny turn so the set feels placed by hand
    m.rotation.y = type === "n" ? (white ? -Math.PI * 0.8 : -Math.PI * 0.15) : ((file * 7 + rank * 3) % 5) * 0.12;
    m.castShadow = true;
    m.receiveShadow = true;
    world.add(m);
  }

  // The four engine characters wait in a row in front of the board, easy to max
  const pepin = new Mesh(new ConeGeometry(0.5, 1.15, 48), yellow);
  pepin.position.set(-2.85, 0.575, 5.6);
  const gambit = new Mesh(new BoxGeometry(0.8, 0.8, 0.8), red);
  gambit.position.set(-0.95, 0.4, 5.6);
  gambit.rotation.y = 0.35;
  const zug = new Mesh(new SphereGeometry(0.44, 48, 32), blue);
  zug.position.set(0.95, 0.44, 5.6);
  const kaissa = new Mesh(new OctahedronGeometry(0.45), blackPiece);
  kaissa.scale.y = 1.6; // A tall diamond: a plain octahedron reads as a cube from the camera
  kaissa.position.set(2.85, 0.72, 5.6);
  kaissa.rotation.y = 0.35;
  for (const c of [pepin, gambit, zug, kaissa]) {
    c.castShadow = true;
    c.receiveShadow = true;
    world.add(c);
  }

  scene.add(new HemisphereLight("#fffdf8", "#cfc9bc", 0.8));
  const key = new DirectionalLight("#fff6e8", 2.6);
  key.position.set(-8, 11, 4);
  key.castShadow = true;
  key.shadow.mapSize.set(2048, 2048);
  key.shadow.radius = 6;
  key.shadow.bias = -0.0004;
  key.shadow.normalBias = 0.02;
  const sc = key.shadow.camera;
  sc.left = -8;
  sc.right = 8;
  sc.top = 8;
  sc.bottom = -8;
  sc.near = 1;
  sc.far = 30;
  scene.add(key);
  const fill = new DirectionalLight("#e8eeff", 0.9);
  fill.position.set(7, 4, -6);
  scene.add(fill);

  return { scene, world, materials: [ink, ivory, blackPiece, squares, yellow, red, blue, shadowMat], texture };
}

/** `onReady` fires once the first frame with compiled shaders is on screen (the page swaps its poster for it then). */
export default function HomeScene({ className, onReady }: { className?: string; onReady?: () => void }) {
  const hostRef = useRef<HTMLDivElement>(null);

  useEffect(() => {
    const host = hostRef.current;
    if (!host) return;
    const still = reducedMotion(loadSettings());

    const renderer = new WebGLRenderer({
      antialias: true,
      alpha: true,
      powerPreference: "low-power",
      // The still frame is drawn once: keep its buffer so a later composite cannot show it cleared
      preserveDrawingBuffer: still,
    });
    renderer.setPixelRatio(Math.min(window.devicePixelRatio, 2));
    renderer.setClearColor(0x000000, 0);
    renderer.toneMapping = ACESFilmicToneMapping;
    renderer.toneMappingExposure = 1.05;
    renderer.outputColorSpace = SRGBColorSpace;
    renderer.shadowMap.enabled = true;
    renderer.shadowMap.type = PCFShadowMap;
    renderer.domElement.style.display = "block";
    renderer.domElement.style.width = "100%";
    renderer.domElement.style.height = "100%";
    host.appendChild(renderer.domElement);

    const { scene, world, materials, texture } = buildScene();
    const camera = new PerspectiveCamera(FOV, 1, 0.5, 100);

    // Frame the scene: project its bounds at both ends of the swing, then zoom and centre on them
    const bounds: Vector3[] = [];
    for (const yaw of [BASE_YAW - SWING, BASE_YAW, BASE_YAW + SWING]) {
      world.rotation.y = yaw;
      world.updateMatrixWorld(true);
      world.traverse((o) => {
        if (!(o instanceof Mesh) || o.material instanceof ShadowMaterial) return;
        o.geometry.computeBoundingBox();
        const { min, max } = o.geometry.boundingBox!;
        for (const x of [min.x, max.x])
          for (const y of [min.y, max.y])
            for (const z of [min.z, max.z]) bounds.push(new Vector3(x, y, z).applyMatrix4(o.matrixWorld));
      });
    }
    const fit = (w: number, h: number) => {
      camera.aspect = w / h;
      camera.zoom = 1;
      camera.clearViewOffset();
      // Square panels look down more steeply so the board fills them; wide panels keep a low 3/4 view
      const t = Math.min(1, Math.max(0, (camera.aspect - 0.9) / 0.5));
      const elevation = ((44 - 10 * t) * Math.PI) / 180;
      camera.position.set(0, Math.sin(elevation) * DISTANCE, Math.cos(elevation) * DISTANCE);
      camera.lookAt(0, 0, 0);
      camera.updateProjectionMatrix();
      camera.updateMatrixWorld();
      let minX = Infinity,
        maxX = -Infinity,
        minY = Infinity,
        maxY = -Infinity;
      for (const b of bounds) {
        const p = b.clone().project(camera);
        minX = Math.min(minX, p.x);
        maxX = Math.max(maxX, p.x);
        minY = Math.min(minY, p.y);
        maxY = Math.max(maxY, p.y);
      }
      camera.zoom = FILL / Math.max((maxX - minX) / 2, (maxY - minY) / 2);
      camera.setViewOffset(
        w,
        h,
        ((minX + maxX) / 2) * camera.zoom * (w / 2),
        -((minY + maxY) / 2) * camera.zoom * (h / 2),
        w,
        h,
      );
      camera.updateProjectionMatrix();
      renderer.setSize(w, h, false);
    };

    let pointerX = 0;
    let pointerY = 0;
    let px = 0;
    let py = 0;
    const pose = (t: number) => {
      px += (pointerX - px) * 0.05;
      py += (pointerY - py) * 0.05;
      world.rotation.y = BASE_YAW + Math.sin((t / PERIOD) * Math.PI * 2) * SWING + px * 0.08;
      world.rotation.x = py * 0.03;
    };

    let raf = 0;
    let visible = true;
    const start = performance.now();
    const frame = () => {
      pose((performance.now() - start) / 1000);
      renderer.render(scene, camera);
      raf = requestAnimationFrame(frame);
    };
    const play = () => {
      if (still || raf || !visible || document.hidden) return;
      raf = requestAnimationFrame(frame);
    };
    const stop = () => {
      cancelAnimationFrame(raf);
      raf = 0;
    };
    const renderOnce = () => {
      pose((performance.now() - start) / 1000);
      renderer.render(scene, camera);
    };

    const resize = new ResizeObserver(([entry]) => {
      const w = Math.round(entry?.contentRect.width ?? 0);
      const h = Math.round(entry?.contentRect.height ?? 0);
      if (w < 2 || h < 2) return;
      fit(w, h);
      renderOnce();
    });
    resize.observe(host);

    const io = new IntersectionObserver(([entry]) => {
      visible = entry?.isIntersecting ?? true;
      if (visible) play();
      else stop();
    });
    io.observe(host);

    const onVisibility = () => (document.hidden ? stop() : play());
    document.addEventListener("visibilitychange", onVisibility);

    // Light parallax for a fine pointer (desktop) only
    const finePointer = window.matchMedia("(pointer: fine)").matches;
    const onPointer = (e: PointerEvent) => {
      pointerX = (e.clientX / window.innerWidth) * 2 - 1;
      pointerY = (e.clientY / window.innerHeight) * 2 - 1;
    };
    if (finePointer && !still) window.addEventListener("pointermove", onPointer, { passive: true });

    // Shaders compile in parallel: a frame drawn before they are ready comes out empty, so redraw once they are
    let disposed = false;
    renderer
      .compileAsync(scene, camera)
      .then(() => {
        if (disposed) return;
        renderOnce();
        onReady?.();
      })
      .catch(() => {});
    play();

    return () => {
      disposed = true;
      stop();
      resize.disconnect();
      io.disconnect();
      document.removeEventListener("visibilitychange", onVisibility);
      window.removeEventListener("pointermove", onPointer);
      const geometries = new Set<{ dispose(): void }>();
      scene.traverse((o) => {
        if (o instanceof Mesh) geometries.add(o.geometry);
      });
      geometries.forEach((g) => g.dispose());
      materials.forEach((m: Material) => m.dispose());
      texture.dispose();
      renderer.dispose();
      // Free the GL context now: browsers cap live contexts, and the home page can remount often
      renderer.forceContextLoss();
      renderer.domElement.remove();
    };
    // Mount once: onReady is only read after the first compiled frame
    // eslint-disable-next-line react-hooks/exhaustive-deps
  }, []);

  return <div ref={hostRef} className={className} style={{ width: "100%", height: "100%" }} aria-hidden="true" />;
}
