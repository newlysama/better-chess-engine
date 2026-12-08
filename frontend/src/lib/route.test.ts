import { describe, expect, it } from "vitest";

import { parseRoute, routeToPath } from "./route";

describe("routes", () => {
  it("parses the home and game routes", () => {
    expect(parseRoute("/", "")).toEqual({ page: "home" });
    expect(parseRoute("/game/k7mq2x", "")).toEqual({ page: "game", code: "K7MQ2X", watch: false });
    expect(parseRoute("/game/K7MQ2X/", "?watch")).toEqual({ page: "game", code: "K7MQ2X", watch: true });
  });

  it("falls back to the home page for unknown paths and invalid codes", () => {
    expect(parseRoute("/game/nope", "")).toEqual({ page: "home" });
    expect(parseRoute("/something", "")).toEqual({ page: "home" });
  });

  it("builds the paths back", () => {
    expect(routeToPath({ page: "home" })).toBe("/");
    expect(routeToPath({ page: "game", code: "K7MQ2X", watch: true })).toBe("/game/K7MQ2X?watch");
  });
});
