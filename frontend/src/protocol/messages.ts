/**
 * Messages exchanged with the game server (see docs/server-protocol.md).
 *
 * Every message received from the server is validated here: the rest of the
 * application only handles typed, well-formed messages.
 */
import { z } from "zod";

export const colorSchema = z.enum(["white", "black"]);
export type Color = z.infer<typeof colorSchema>;

export const roleSchema = z.enum(["white", "black", "spectator"]);
export type Role = z.infer<typeof roleSchema>;

export const phaseSchema = z.enum(["waiting", "playing", "finished"]);
export type Phase = z.infer<typeof phaseSchema>;

export const endReasonSchema = z.enum([
  "checkmate",
  "stalemate",
  "insufficient_material",
  "fivefold_repetition",
  "seventy_five_moves",
  "threefold_repetition",
  "fifty_moves",
  "resignation",
  "agreement",
  "timeout",
]);
export type EndReason = z.infer<typeof endReasonSchema>;

export const engineLevelSchema = z.enum(["easy", "medium", "hard", "max"]);
export type EngineLevel = z.infer<typeof engineLevelSchema>;

// Offered time controls (minutes + seconds per move), "none" : no clock
export const timeControlSchema = z.enum(["none", "3+2", "5+3", "10+5", "15+10"]);
export type TimeControl = z.infer<typeof timeControlSchema>;

// Time left of each player (ms) when the state was sent : the running side's clock keeps going
export const clockSchema = z.object({
  white: z.number().nonnegative(),
  black: z.number().nonnegative(),
  increment: z.number().nonnegative(),
  control: timeControlSchema,
});
export type ClockState = z.infer<typeof clockSchema>;

export const playerSchema = z.object({
  name: z.string(),
  connected: z.boolean(),
  ai: z.boolean().optional(), // The engine holds this seat
  level: engineLevelSchema.optional(), // The engine's level
});
export type Player = z.infer<typeof playerSchema>;

export const roomStateSchema = z.object({
  code: z.string(),
  phase: phaseSchema,
  startFen: z.string(),
  fen: z.string(),
  moves: z.array(z.string()),
  sideToMove: colorSchema,
  check: z.boolean(),
  legalMoves: z.array(z.string()),
  players: z.object({
    white: playerSchema.nullable(),
    black: playerSchema.nullable(),
  }),
  spectators: z.number().int().nonnegative(),
  drawOffer: colorSchema.nullable(),
  canClaimDraw: z.boolean(),
  result: z
    .object({
      winner: colorSchema.nullable(),
      reason: endReasonSchema,
    })
    .nullable(),
  clock: clockSchema.nullish(), // No clock
});
export type RoomState = z.infer<typeof roomStateSchema>;

export const serverMessageSchema = z.discriminatedUnion("type", [
  z.object({ type: z.literal("welcome"), token: z.string(), name: z.string() }),
  z.object({ type: z.literal("room_joined"), code: z.string(), role: roleSchema }),
  z.object({ type: z.literal("room_left") }),
  z.object({ type: z.literal("state"), room: roomStateSchema }),
  z.object({ type: z.literal("error"), message: z.string() }),
]);
export type ServerMessage = z.infer<typeof serverMessageSchema>;

/**
 * Messages sent to the server.
 */
export type ClientMessage =
  | { type: "hello"; name?: string; token?: string }
  | {
      type: "create_room";
      color: Color | "random";
      opponent: "human" | "ai";
      level?: EngineLevel;
      time?: TimeControl;
    }
  | { type: "join_room"; code: string; as: "player" | "spectator" }
  | { type: "leave_room" }
  | { type: "move"; uci: string }
  | { type: "resign" }
  | { type: "offer_draw" }
  | { type: "accept_draw" }
  | { type: "decline_draw" }
  | { type: "claim_draw" };

/**
 * Parse a raw message received from the server.
 *
 * @returns the message, or null if it isn't a valid server message
 */
export function parseServerMessage(raw: string): ServerMessage | null {
  let json: unknown;
  try {
    json = JSON.parse(raw);
  } catch {
    return null;
  }

  const result = serverMessageSchema.safeParse(json);
  return result.success ? result.data : null;
}

/**
 * Error sent to a connection whose session was resumed somewhere else (another tab).
 */
export const SESSION_TAKEN_OVER = "Session resumed from another connection";

/**
 * Error sent when joining a running game as a player.
 */
export const GAME_ALREADY_STARTED = "The game has already started, join as a spectator";

/**
 * Invitation codes : 6 characters, without the ambiguous ones (0/O, 1/I/L).
 */
export const ROOM_CODE_PATTERN = /^[ABCDEFGHJKMNPQRSTUVWXYZ23456789]{6}$/;

/**
 * Normalize a code typed by a user, or return null if it can't be a valid code.
 */
export function normalizeRoomCode(input: string): string | null {
  const code = input.trim().toUpperCase();
  return ROOM_CODE_PATTERN.test(code) ? code : null;
}
