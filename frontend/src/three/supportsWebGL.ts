// CPU renderers: one frame of the 3D scene can block the page for seconds
const SOFTWARE_RENDERER = /swiftshader|llvmpipe|softpipe|microsoft basic render/i;

/** True when the browser can create a WebGL context drawn by a real GPU (the 3D scenes need one). */
export function supportsWebGL(): boolean {
  try {
    const canvas = document.createElement("canvas");
    const gl = canvas.getContext("webgl2") ?? canvas.getContext("webgl");
    if (!gl) return false;
    const info = gl.getExtension("WEBGL_debug_renderer_info");
    // An unknown renderer (the browser hides it) counts as a GPU
    return !info || !SOFTWARE_RENDERER.test(String(gl.getParameter(info.UNMASKED_RENDERER_WEBGL)));
  } catch {
    // No DOM, or the browser blocks WebGL (policy, lost GPU)
    return false;
  }
}
