import { afterEach, beforeEach, describe, expect, it, vi } from "vitest";

import type { ConnectionHandlers } from "./lib/connection";
import type { ClientMessage, ClockState } from "./protocol/messages";

const toastError = vi.hoisted(() => vi.fn());
vi.mock("sonner", () => ({ toast: { error: toastError, info: vi.fn() } }));

// A fake connection : never open until the test says so, and records what it sends
const fake = vi.hoisted(() => ({
  handlers: null as ConnectionHandlers | null,
  open: false,
  sent: [] as ClientMessage[],
}));
vi.mock("./lib/connection", () => ({
  defaultServerUrl: () => "ws://test/ws",
  Connection: class {
    constructor(_url: string, handlers: ConnectionHandlers) {
      fake.handlers = handlers;
    }
    start() {
      fake.handlers?.onStatus("connecting");
    }
    send(message: ClientMessage) {
      if (fake.open) {
        fake.sent.push(message);
      }
      return fake.open;
    }
  },
}));

async function loadStore() {
  const { useStore } = await import("./store");
  useStore.getState().start();
  return useStore;
}

function connect() {
  fake.open = true;
  fake.handlers?.onStatus("open");
  fake.handlers?.onOpen();
  fake.handlers?.onMessage({ type: "welcome", token: "t", name: "alice" });
}

beforeEach(() => {
  // The unit tests run in node : give the store the browser globals it reads
  vi.resetModules();
  const storage = { getItem: () => null, setItem: () => undefined };
  vi.stubGlobal("localStorage", storage);
  vi.stubGlobal("sessionStorage", storage);
  vi.stubGlobal("window", {
    location: { pathname: "/", search: "" },
    history: { pushState: vi.fn(), replaceState: vi.fn() },
    addEventListener: vi.fn(),
  });
  vi.stubGlobal("document", { addEventListener: vi.fn(), visibilityState: "visible" });
  fake.handlers = null;
  fake.open = false;
  fake.sent = [];
  toastError.mockClear();
});

afterEach(() => {
  vi.unstubAllGlobals();
});

const roomActions = () => fake.sent.filter((m) => m.type === "create_room" || m.type === "join_room");

describe("store send queue", () => {
  it("queues a room action until welcome, then sends it once", async () => {
    const store = await loadStore();

    store.getState().createRoom("white", "easy");
    expect(toastError).not.toHaveBeenCalled();
    expect(store.getState().queue).toHaveLength(1);

    connect();
    expect(roomActions()).toEqual([{ type: "create_room", color: "white", opponent: "ai", level: "easy" }]);
    expect(store.getState().queue).toHaveLength(0);
  });

  it("keeps only the newest room action", async () => {
    const store = await loadStore();

    store.getState().createRoom("white", "easy");
    store.getState().createRoom("black", "hard");
    expect(store.getState().queue).toHaveLength(1);

    connect();
    expect(roomActions()).toEqual([{ type: "create_room", color: "black", opponent: "ai", level: "hard" }]);
  });

  it("sends a queued join to the route's room only once", async () => {
    const store = await loadStore();

    store.getState().navigate({ page: "game", code: "K7MQ2X", watch: false });
    expect(store.getState().pendingJoin).toEqual({ code: "K7MQ2X", as: "player" });

    // A reconnection clears pendingJoin, the queue keeps the join
    fake.handlers?.onStatus("closed");
    connect();
    expect(roomActions()).toEqual([{ type: "join_room", code: "K7MQ2X", as: "player" }]);
    expect(store.getState().pendingJoin).toEqual({ code: "K7MQ2X", as: "player" });
  });

  it("still warns and drops a move while disconnected", async () => {
    const store = await loadStore();

    store.getState().play("e2e4");
    expect(toastError).toHaveBeenCalledWith("Not connected to the server");
    expect(store.getState().queue).toHaveLength(0);
  });
});

// A finished game: I play `role`, the other seat holds `opponent`
function finishGame(
  role: "white" | "black",
  opponent: { name: string; ai?: boolean; level?: "easy" | "medium" | "hard" },
  clock: ClockState | null = null,
) {
  const me = { name: "alice", connected: true };
  const other = { connected: true, ...opponent };
  fake.handlers?.onMessage({ type: "room_joined", code: "OLD123", role });
  fake.handlers?.onMessage({
    type: "state",
    room: {
      code: "OLD123",
      phase: "finished",
      startFen: "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",
      fen: "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",
      moves: [],
      sideToMove: "white",
      check: false,
      legalMoves: [],
      players: role === "white" ? { white: me, black: other } : { white: other, black: me },
      spectators: 0,
      drawOffer: null,
      canClaimDraw: false,
      result: { winner: role === "white" ? "black" : "white", reason: "resignation" },
      clock,
    },
  });
}

const lastCreate = () =>
  roomActions()
    .filter((m) => m.type === "create_room")
    .at(-1);

describe("store reconnection", () => {
  it("rejoins the game shown, and leaves it if it was removed meanwhile", async () => {
    const store = await loadStore();
    connect();
    finishGame("white", { name: "Engine (Medium)", ai: true, level: "medium" });
    fake.sent = [];

    // Away long enough for the server to remove the room, then back
    fake.handlers?.onStatus("connecting");
    connect();
    expect(roomActions()).toEqual([{ type: "join_room", code: "OLD123", as: "player" }]);

    fake.handlers?.onMessage({ type: "error", message: "Room not found: OLD123" });
    expect(store.getState().room).toBeNull();
    expect(store.getState().role).toBeNull();
    expect(store.getState().route.page).toBe("home");
    expect(toastError).toHaveBeenCalledWith("Room not found: OLD123");
  });
});

describe("store rematch", () => {
  it("swaps colours against the engine, same level", async () => {
    const store = await loadStore();
    connect();
    store.getState().createRoom("random", "easy");
    expect(store.getState().lastSetup).toEqual({ color: "random", engine: "easy" });
    finishGame("white", { name: "Engine (Easy)", ai: true, level: "easy" });

    store.getState().rematch();
    expect(lastCreate()).toEqual({ type: "create_room", color: "black", opponent: "ai", level: "easy", time: "none" });
  });

  it("levels up against the engine", async () => {
    const store = await loadStore();
    connect();
    finishGame("white", { name: "Engine (Easy)", ai: true, level: "easy" });

    store.getState().rematch({ levelUp: true });
    expect(lastCreate()).toEqual({
      type: "create_room",
      color: "black",
      opponent: "ai",
      level: "medium",
      time: "none",
    });
  });

  it("swaps colours against a friend", async () => {
    const store = await loadStore();
    connect();
    finishGame("white", { name: "bob" });

    store.getState().rematch();
    expect(lastCreate()).toEqual({ type: "create_room", color: "black", opponent: "human", time: "none" });
  });

  it("keeps the time control of the game played", async () => {
    const store = await loadStore();
    connect();
    finishGame("white", { name: "bob" }, { white: 0, black: 61_000, increment: 2_000, control: "3+2" });

    store.getState().rematch();
    expect(lastCreate()).toEqual({ type: "create_room", color: "black", opponent: "human", time: "3+2" });
  });

  it("keeps a rematch error on the end screen instead of a toast", async () => {
    const store = await loadStore();
    connect();
    finishGame("black", { name: "Engine (Hard)", ai: true, level: "hard" });

    store.getState().rematch();
    expect(lastCreate()).toEqual({ type: "create_room", color: "white", opponent: "ai", level: "hard", time: "none" });
    fake.handlers?.onMessage({ type: "error", message: "The server is busy" });
    expect(store.getState().rematchError).toBe("The server is busy");
    expect(store.getState().room?.code).toBe("OLD123");
    expect(toastError).not.toHaveBeenCalled();
  });
});
