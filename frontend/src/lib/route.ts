/**
 * Minimal routing : "/" (home) and "/game/<code>" (a game, "?watch" to spectate).
 */
import { normalizeRoomCode } from "../protocol/messages";

export type Route = { page: "home" } | { page: "game"; code: string; watch: boolean };

export function parseRoute(pathname: string, search: string): Route {
  const match = /^\/game\/([^/]+)\/?$/.exec(pathname);
  const code = match ? normalizeRoomCode(decodeURIComponent(match[1]!)) : null;
  if (code) {
    return { page: "game", code, watch: new URLSearchParams(search).has("watch") };
  }
  return { page: "home" };
}

export function routeToPath(route: Route): string {
  if (route.page === "home") {
    return "/";
  }
  return `/game/${route.code}${route.watch ? "?watch" : ""}`;
}

/**
 * Link to share to invite someone to a game (as a player or a spectator).
 */
export function invitationLink(code: string, watch: boolean): string {
  return `${window.location.origin}${routeToPath({ page: "game", code, watch })}`;
}
