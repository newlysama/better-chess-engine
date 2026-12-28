import { afterEach, describe, expect, it, vi } from "vitest";
import { supportsWebGL } from "./supportsWebGL";

function stubCanvas(getContext: (kind: string) => unknown) {
  vi.stubGlobal("document", { createElement: () => ({ getContext }) });
}

/** A WebGL context that reports this renderer, or hides it (null). */
function context(renderer: string | null) {
  return {
    getExtension: () => (renderer === null ? null : { UNMASKED_RENDERER_WEBGL: 0x9246 }),
    getParameter: (name: number) => (name === 0x9246 ? renderer : null),
  };
}

describe("supportsWebGL", () => {
  afterEach(() => vi.unstubAllGlobals());

  it("is true with WebGL 2", () => {
    stubCanvas((kind) => (kind === "webgl2" ? context("ANGLE (Apple, ANGLE Metal Renderer: Apple M3)") : null));
    expect(supportsWebGL()).toBe(true);
  });

  it("falls back to WebGL 1", () => {
    stubCanvas((kind) => (kind === "webgl" ? context("ANGLE (Intel, Mesa Intel(R) UHD Graphics 620)") : null));
    expect(supportsWebGL()).toBe(true);
  });

  it("is true when the browser hides the renderer", () => {
    stubCanvas(() => context(null));
    expect(supportsWebGL()).toBe(true);
  });

  it.each([
    "ANGLE (Google, Vulkan 1.3.0 (SwiftShader Device (Subzero) (0x0000C0DE)), SwiftShader driver)",
    "llvmpipe (LLVM 17.0.6, 256 bits)",
    "ANGLE (Microsoft, Microsoft Basic Render Driver Direct3D11 vs_5_0 ps_5_0, D3D11)",
  ])("is false with the software renderer %s", (renderer) => {
    stubCanvas(() => context(renderer));
    expect(supportsWebGL()).toBe(false);
  });

  it("is false without any context", () => {
    stubCanvas(() => null);
    expect(supportsWebGL()).toBe(false);
  });

  it("is false when getContext throws", () => {
    stubCanvas(() => {
      throw new Error("blocked");
    });
    expect(supportsWebGL()).toBe(false);
  });

  it("is false without a DOM", () => {
    expect(supportsWebGL()).toBe(false);
  });
});
