/**
 * Victory burst: flat Bauhaus shapes fall over the blue end field, bounce once and leave.
 * Decorative only (aria-hidden, no pointer events). Lazy-load this module: it pulls in three.
 */
import { useEffect, useRef } from "react";
import { CircleGeometry, Mesh, MeshBasicMaterial, OrthographicCamera, Scene, WebGLRenderer } from "three";

const COUNT = 26;
const DURATION = 1.5; // seconds
const VIEW = 10; // view height in world units
const GRAVITY = 70;
const BOUNCE = 0.4; // share of the impact speed kept by the single bounce

export default function VictoryScene({ onDone }: { onDone: () => void }) {
  const hostRef = useRef<HTMLDivElement>(null);

  useEffect(() => {
    const host = hostRef.current;
    if (!host) return;

    const renderer = new WebGLRenderer({ antialias: true, alpha: true, powerPreference: "low-power" });
    renderer.setPixelRatio(Math.min(window.devicePixelRatio, 2));
    renderer.setClearColor(0x000000, 0);
    const w = window.innerWidth;
    const h = window.innerHeight;
    renderer.setSize(w, h, false);
    renderer.domElement.style.display = "block";
    renderer.domElement.style.width = "100%";
    renderer.domElement.style.height = "100%";
    host.appendChild(renderer.domElement);

    const half = (VIEW / 2) * (w / h);
    const camera = new OrthographicCamera(-half, half, VIEW / 2, -VIEW / 2, 0.1, 10);
    camera.position.z = 5;
    const scene = new Scene();

    // Regular polygons: 3 sides = triangle, 4 = square, 40 = circle
    const geometries = [new CircleGeometry(1, 3), new CircleGeometry(1, 4), new CircleGeometry(1, 40)];
    const materials = ["#d7261e", "#f2b705", "#121212", "#f6f4ef"].map((color) => new MeshBasicMaterial({ color }));
    const floor = -VIEW / 2 + 0.6;

    const pieces = Array.from({ length: COUNT }, (_, i) => {
      const mesh = new Mesh(geometries[i % 3], materials[i % 4]);
      mesh.scale.setScalar(0.22 + Math.random() * 0.22);
      mesh.position.set((Math.random() * 2 - 1) * half * 0.95, VIEW / 2 + 0.5 + Math.random() * 3, 0);
      scene.add(mesh);
      return { mesh, delay: Math.random() * 0.25, vy: 0, spin: (Math.random() * 2 - 1) * 6, bounced: false };
    });

    let raf = 0;
    let last = performance.now();
    const start = last;
    const frame = (now: number) => {
      // Cap the step: a hidden tab resumes with a long gap
      const dt = Math.min((now - last) / 1000, 0.05);
      last = now;
      const t = (now - start) / 1000;
      for (const p of pieces) {
        if (t < p.delay) continue;
        p.vy -= GRAVITY * dt;
        p.mesh.position.y += p.vy * dt;
        p.mesh.rotation.z += p.spin * dt;
        // One bounce only: after it the shape falls through the floor and out of view
        if (!p.bounced && p.mesh.position.y < floor) {
          p.mesh.position.y = floor;
          p.vy = -p.vy * BOUNCE;
          p.bounced = true;
        }
      }
      renderer.render(scene, camera);
      if (t < DURATION) raf = requestAnimationFrame(frame);
      else onDone();
    };
    raf = requestAnimationFrame(frame);

    return () => {
      cancelAnimationFrame(raf);
      geometries.forEach((g) => g.dispose());
      materials.forEach((m) => m.dispose());
      renderer.dispose();
      // Free the GL context now: browsers cap live contexts
      renderer.forceContextLoss();
      renderer.domElement.remove();
    };
    // Play once per mount: onDone is only read at the end
    // eslint-disable-next-line react-hooks/exhaustive-deps
  }, []);

  return <div ref={hostRef} aria-hidden="true" className="pointer-events-none fixed inset-0 z-10" />;
}
