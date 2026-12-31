/**
 * Application state : connection, session, current room and route.
 *
 * Every game action is sent to the server, and the room is only updated from the
 * server's answers : the server is the single source of truth.
 */
import { toast } from "sonner";
import { create } from "zustand";

import { levelAfter } from "./characters";
import { translate } from "./i18n";
import { Connection, defaultServerUrl, type ConnectionStatus } from "./lib/connection";
import { parseRoute, routeToPath, type Route } from "./lib/route";
import { loadName, loadToken, saveName, saveToken } from "./lib/storage";
import {
  GAME_ALREADY_STARTED,
  SESSION_TAKEN_OVER,
  type ClientMessage,
  type Color,
  type EngineLevel,
  type Role,
  type RoomState,
  type ServerMessage,
  type TimeControl,
} from "./protocol/messages";

interface AppState {
  status: ConnectionStatus;
  welcomed: boolean; // The session is open (welcome received)
  sessionTakenOver: boolean; // The session was resumed in another tab
  name: string;
  route: Route;
  role: Role | null;
  room: RoomState | null;
  roomReceivedAt: number; // When the room state arrived (performance.now()) : the running clock counts from it
  pendingJoin: { code: string; as: "player" | "spectator" } | null; // join_room sent or queued, not answered yet
  queue: ClientMessage[]; // Room action tapped before the session was open : sent after welcome (at most 1)
  errorCount: number; // Number of errors received : a pending move is cancelled by an error
  lastSetup: { color: Color | "random"; engine?: EngineLevel; time?: TimeControl } | null; // Last room created
  rematching: boolean; // A rematch create_room waits for its answer
  rematchError: string | null; // Server text of a failed rematch : the end screen shows it

  start: () => void;
  takeOver: () => void;
  retry: () => void;
  setName: (name: string) => void;
  navigate: (route: Route) => void;
  createRoom: (color: Color | "random", engine?: EngineLevel, time?: TimeControl) => void;
  rematch: (opts?: { levelUp?: boolean }) => void;
  joinRoom: (code: string, as: "player" | "spectator") => void;
  leaveRoom: () => void;
  play: (uci: string) => void;
  resign: () => void;
  offerDraw: () => void;
  acceptDraw: () => void;
  declineDraw: () => void;
  claimDraw: () => void;
}

let connection: Connection | null = null;

export const useStore = create<AppState>()((set, get) => {
  /**
   * Send a message. While the session isn't open, a room action waits in the queue
   * (a newer one replaces it); any other message needs a live room, so the user is warned.
   */
  const send = (message: ClientMessage): boolean => {
    if (get().welcomed && connection?.send(message)) {
      return true;
    }
    if (message.type === "create_room" || message.type === "join_room") {
      set({ queue: [message] });
      return true;
    }
    toast.error(translate("connection.notConnected"));
    return false;
  };

  /**
   * Change the route, keeping the address bar in sync.
   */
  const setRoute = (route: Route, replace = false): void => {
    const path = routeToPath(route);
    if (path !== window.location.pathname + window.location.search) {
      if (replace) {
        window.history.replaceState(null, "", path);
      } else {
        window.history.pushState(null, "", path);
      }
    }
    set({ route });
  };

  /**
   * Join the room of the current route, if it isn't the current room already (`rejoin`: even if it is).
   */
  const joinRouteRoom = (rejoin = false): void => {
    const { route, room, pendingJoin } = get();
    if (route.page !== "game" || (!rejoin && room?.code === route.code) || pendingJoin?.code === route.code) {
      return;
    }
    const as = route.watch ? "spectator" : "player";
    set({ pendingJoin: { code: route.code, as } });
    send({ type: "join_room", code: route.code, as });
  };

  const onMessage = (message: ServerMessage): void => {
    switch (message.type) {
      case "welcome": {
        saveToken(message.token);
        set({ welcomed: true, name: message.name });
        // Flush the queued room action first : a queued join marks pendingJoin, so joinRouteRoom won't send it again
        const { queue } = get();
        set({ queue: [] });
        for (const queued of queue) {
          if (queued.type === "join_room") {
            set({ pendingJoin: { code: queued.code, as: queued.as } });
          }
          send(queued);
        }
        // If the session was in a room, room_joined follows : joining the same room again is harmless. Ask
        // anyway : the room shown may have been removed while away (inactivity), the answer says so
        joinRouteRoom(true);
        break;
      }

      case "room_joined":
        set({ role: message.role, pendingJoin: null, rematching: false, rematchError: null });
        // The room's state comes right after
        setRoute({ page: "game", code: message.code, watch: message.role === "spectator" }, true);
        break;

      case "room_left":
        set({ role: null, room: null });
        if (get().route.page === "game") {
          setRoute({ page: "home" });
        }
        break;

      case "state":
        if (get().role !== null) {
          set({ room: message.room, roomReceivedAt: performance.now() });
        }
        break;

      case "error": {
        const { pendingJoin } = get();
        set({ errorCount: get().errorCount + 1 });

        if (message.message === SESSION_TAKEN_OVER) {
          set({ sessionTakenOver: true, welcomed: false });
          connection?.stop();
          return;
        }

        // A failed rematch (engine capacity...) : the end screen shows it, the player stays there
        if (get().rematching) {
          set({ rematching: false, rematchError: message.message });
          return;
        }

        // An invitation link to a running game : watch it instead
        if (pendingJoin?.as === "player" && message.message === GAME_ALREADY_STARTED) {
          set({ pendingJoin: { code: pendingJoin.code, as: "spectator" } });
          connection?.send({ type: "join_room", code: pendingJoin.code, as: "spectator" });
          toast.info(translate("toast.watching"));
          return;
        }

        if (pendingJoin) {
          set({ pendingJoin: null });
          const { route, room } = get();
          // Joining failed : no game to show, or the one shown is gone (removed while away)
          if (route.page === "game" && (room === null || room.code === pendingJoin.code)) {
            set({ room: null, role: null });
            setRoute({ page: "home" }, true);
          }
        }

        // Known server text is translated; any other shows as sent
        const notFound = /^Room not found: (\w+)$/.exec(message.message);
        toast.error(notFound ? translate("error.roomNotFound", { code: notFound[1]! }) : message.message);
        break;
      }
    }
  };

  const openConnection = (): void => {
    connection = new Connection(defaultServerUrl(), {
      onOpen: () => {
        const token = loadToken();
        const name = get().name.trim();
        connection?.send({ type: "hello", ...(token ? { token } : {}), ...(name ? { name } : {}) });
      },
      onMessage,
      onStatus: (status) => {
        set(status === "open" ? { status } : { status, welcomed: false, pendingJoin: null, rematching: false });
      },
    });
    connection.start();
  };

  return {
    status: "closed",
    welcomed: false,
    sessionTakenOver: false,
    name: loadName(),
    route: parseRoute(window.location.pathname, window.location.search),
    role: null,
    room: null,
    roomReceivedAt: 0,
    pendingJoin: null,
    queue: [],
    errorCount: 0,
    lastSetup: null,
    rematching: false,
    rematchError: null,

    start: () => {
      if (connection) {
        return;
      }

      window.addEventListener("popstate", () => {
        const route = parseRoute(window.location.pathname, window.location.search);
        set({ route });
        if (route.page === "game") {
          joinRouteRoom();
        }
      });

      // Reconnect right away when the page comes back (mobile tabs are often suspended)
      document.addEventListener("visibilitychange", () => {
        if (document.visibilityState === "visible") {
          connection?.retryNow();
        }
      });

      openConnection();
    },

    takeOver: () => {
      set({ sessionTakenOver: false });
      connection?.start();
    },

    retry: () => {
      connection?.retryNow();
    },

    setName: (name) => {
      const trimmed = name.trim().slice(0, 24);
      saveName(trimmed);
      set({ name: trimmed });
      // Update the session's name on the server
      if (get().welcomed && trimmed) {
        connection?.send({ type: "hello", token: loadToken() ?? undefined, name: trimmed });
      }
    },

    navigate: (route) => {
      setRoute(route);
      if (route.page === "game") {
        joinRouteRoom();
      }
    },

    createRoom: (color, engine, time) => {
      set({ lastSetup: { color, engine, time } });
      send(
        engine
          ? { type: "create_room", color, opponent: "ai", level: engine, time }
          : { type: "create_room", color, opponent: "human", time },
      );
    },

    rematch: ({ levelUp = false } = {}) => {
      const { room, role, lastSetup } = get();
      if (!room || role === null || role === "spectator") {
        return;
      }
      // Swap the colour actually played; the opponent's seat tells engine or friend
      const color: Color = role === "white" ? "black" : "white";
      const opponent = room.players[color];
      // Same time control as the game just played
      const time = room.clock?.control ?? "none";
      set({ rematching: true, rematchError: null });
      if (opponent?.ai) {
        const level = opponent.level ?? lastSetup?.engine ?? "medium";
        get().createRoom(color, levelUp ? (levelAfter(level) ?? level) : level, time);
      } else {
        get().createRoom(color, undefined, time);
      }
    },

    joinRoom: (code, as) => {
      if (send({ type: "join_room", code, as })) {
        set({ pendingJoin: { code, as } });
      }
    },

    leaveRoom: () => {
      if (get().room) {
        send({ type: "leave_room" });
      } else {
        setRoute({ page: "home" });
      }
    },

    play: (uci) => {
      send({ type: "move", uci });
    },
    resign: () => {
      send({ type: "resign" });
    },
    offerDraw: () => {
      send({ type: "offer_draw" });
    },
    acceptDraw: () => {
      send({ type: "accept_draw" });
    },
    declineDraw: () => {
      send({ type: "decline_draw" });
    },
    claimDraw: () => {
      send({ type: "claim_draw" });
    },
  };
});
