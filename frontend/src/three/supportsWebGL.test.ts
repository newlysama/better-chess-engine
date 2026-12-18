import { afterEach, describe, expect, it, vi } from "vitest";
import { supportsWebGL } from "./supportsWebGL";

function stubCanvas(getContext: (kind: string) => unknown) {
  vi.stubGlobal("document", { createElement: () => ({ getContext }) });
}

describe("supportsWebGL", () => {
  afterEach(() => vi.unstubAllGlobals());

  it("is true with WebGL 2", () => {
    stubCanvas((kind) => (kind === "webgl2" ? {} : null));
    expect(supportsWebGL()).toBe(true);
  });

  it("falls back to WebGL 1", () => {
    stubCanvas((kind) => (kind === "webgl" ? {} : null));
    expect(supportsWebGL()).toBe(true);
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
