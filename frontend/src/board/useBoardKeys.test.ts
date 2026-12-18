import { describe, expect, it } from "vitest";

import { moveFocus } from "./useBoardKeys";

describe("moveFocus", () => {
  it("follows the screen direction for white", () => {
    expect(moveFocus("e2", "ArrowUp", "white")).toBe("e3");
    expect(moveFocus("e2", "ArrowRight", "white")).toBe("f2");
  });

  it("flips the directions for black", () => {
    expect(moveFocus("e2", "ArrowUp", "black")).toBe("e1");
    expect(moveFocus("h8", "ArrowRight", "black")).toBe("g8");
  });

  it("stays on the edge", () => {
    expect(moveFocus("a1", "ArrowLeft", "white")).toBe("a1");
    expect(moveFocus("a1", "ArrowDown", "white")).toBe("a1");
    expect(moveFocus("a1", "ArrowRight", "black")).toBe("a1");
  });
});
