import { reducedMotion, type Settings } from "../lib/settings";
import type { Role, RoomState } from "../protocol/messages";

/** The victory scene plays only for the winning player, with motion allowed and WebGL present. */
export function shouldCelebrate(result: RoomState["result"], me: Role, settings: Settings, hasWebGL: boolean): boolean {
  return result !== null && me !== "spectator" && result.winner === me && !reducedMotion(settings) && hasWebGL;
}
