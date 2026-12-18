/** True when the browser can create a WebGL context (the home 3D scene needs one). */
export function supportsWebGL(): boolean {
  try {
    const canvas = document.createElement("canvas");
    return Boolean(canvas.getContext("webgl2") ?? canvas.getContext("webgl"));
  } catch {
    // No DOM, or the browser blocks WebGL (policy, lost GPU)
    return false;
  }
}
