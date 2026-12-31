import { Chess } from "chess.js";
import clsx from "clsx";
import { Eye, X } from "lucide-react";
import { useCallback, useEffect, useMemo, useRef, useState } from "react";

import { Board } from "../board/Board";
import { characterFor, reactionKey, type ReactionEvent } from "../characters";
import { EndActions, EndResult } from "../components/EndScreen";
import { FlipButton, GameActions, RowButton } from "../components/GameActions";
import { CopyLinkButton, InvitePanel } from "../components/InvitePanel";
import { MoveList } from "../components/MoveList";
import { PlayerBar } from "../components/PlayerBar";
import { useT, type MessageKey } from "../i18n";
import { computeMaterial, findKing, replayGame, splitUci, type PlayedMove } from "../lib/game";
import { invitationLink } from "../lib/route";
import { play as playSound, soundFor } from "../lib/sound";
import type { Color, Role, RoomState } from "../protocol/messages";
import { useStore } from "../store";

export function GamePage({ code }: { code: string }) {
  const t = useT();
  const room = useStore((state) => state.room);
  const role = useStore((state) => state.role);

  if (!room || !role || room.code !== code) {
    return (
      <div className="flex flex-1 items-center justify-center gap-3 text-[17px]">
        <span aria-hidden="true" className="size-4 bg-end motion-safe:animate-[spin_2.4s_linear_infinite]" />
        {t("status.joining", { code })}
      </div>
    );
  }

  return <Game room={room} role={role} />;
}

/**
 * Game and end screen share one layout, so the page never scrolls:
 * - phone: top (opponent or result) / board / your bar / status / moves (fills the rest, scrolls) / actions;
 * - desktop (lg): board on the left, a panel on the right, as tall as the board.
 * The board is a square sized from the room left (container query units), never from the page.
 */
function Game({ room, role }: { room: RoomState; role: Role }) {
  const t = useT();
  const play = useStore((state) => state.play);
  const leaveRoom = useStore((state) => state.leaveRoom);
  const errorCount = useStore((state) => state.errorCount);
  const connection = useStore((state) => state.status);

  const myColor: Color | null = role === "spectator" ? null : role;
  const [flipped, setFlipped] = useState(false);
  const orientation: Color =
    (myColor ?? "white") === "white" ? (flipped ? "black" : "white") : flipped ? "white" : "black";

  const played = useMemo(() => replayGame(room.startFen, room.moves), [room.startFen, room.moves]);

  // Browsed position : null follows the game
  const [browsed, setBrowsed] = useState<{ moves: number; ply: number } | null>(null);
  const ply = browsed && browsed.moves === played.length ? browsed.ply : played.length;
  const live = ply === played.length;

  const select = useCallback(
    (target: number) => {
      const clamped = Math.max(0, Math.min(played.length, target));
      setBrowsed(clamped === played.length ? null : { moves: played.length, ply: clamped });
    },
    [played.length],
  );

  // Move shown right away, until the server's answer
  const [optimistic, setOptimistic] = useState<{ baseFen: string; errors: number; fen: string; uci: string } | null>(
    null,
  );
  const pending = optimistic && optimistic.baseFen === room.fen && optimistic.errors === errorCount ? optimistic : null;

  const onMove = (uci: string) => {
    const { from, to, promotion } = splitUci(uci);
    try {
      const chess = new Chess(room.fen);
      chess.move({ from, to, promotion });
      setOptimistic({ baseFen: room.fen, errors: errorCount, fen: chess.fen(), uci });
    } catch {
      // Display only : the server decides
    }
    play(uci);
  };

  // A sound for each new server state
  const previous = useRef(room);
  useEffect(() => {
    const kind = soundFor(previous.current, room);
    previous.current = room;
    if (kind) playSound(kind);
  }, [room]);

  // Keyboard : browse the moves
  useEffect(() => {
    const onKey = (event: KeyboardEvent) => {
      // Inside the board, arrows move the square focus
      if (event.target instanceof HTMLInputElement || (event.target as Element).closest?.("[data-board]")) {
        return;
      }
      const actions: Record<string, () => void> = {
        ArrowLeft: () => select(ply - 1),
        ArrowRight: () => select(ply + 1),
        ArrowUp: () => select(0),
        ArrowDown: () => select(played.length),
        Home: () => select(0),
        End: () => select(played.length),
      };
      const action = actions[event.key];
      if (action) {
        event.preventDefault();
        action();
      }
    };
    window.addEventListener("keydown", onKey);
    return () => window.removeEventListener("keydown", onKey);
  }, [select, ply, played.length]);

  let fen = ply === 0 ? room.startFen : played[ply - 1]!.fen;
  let lastMove = ply === 0 ? null : { from: played[ply - 1]!.from, to: played[ply - 1]!.to };
  if (live && pending) {
    fen = pending.fen;
    lastMove = { from: splitUci(pending.uci).from, to: splitUci(pending.uci).to };
  }

  const inCheck = live ? room.check && !pending : new Chess(fen).inCheck();
  const sideToMove: Color = fen.split(" ")[1] === "b" ? "black" : "white";
  const checkSquare = inCheck ? findKing(fen, sideToMove) : null;

  const movable =
    live &&
    !pending &&
    room.phase === "playing" &&
    myColor !== null &&
    room.sideToMove === myColor &&
    connection === "open";

  const material = computeMaterial(fen);
  const bottom = orientation;
  const top: Color = orientation === "white" ? "black" : "white";

  // The engine, if it holds a seat: its character speaks
  const engineColor: Color | null = room.players.white?.ai ? "white" : room.players.black?.ai ? "black" : null;
  const engineLevel = engineColor ? room.players[engineColor]?.level : undefined;
  const engine =
    engineColor && engineLevel
      ? { color: engineColor, level: engineLevel, character: characterFor(engineLevel) }
      : null;
  const reactionLine = engine ? reaction(room, played, engine.color) : null;
  const reactionText =
    engine && reactionLine
      ? t("game.reaction", {
          character: engine.character.name,
          line: t(reactionKey(reactionLine.event, engine.character.id, reactionLine.seed)),
        })
      : null;

  const status = statusKey(room, myColor, pending !== null);
  const statusText = t(status);

  // Tab title follows the status
  useEffect(() => {
    document.title = t("game.title", { status: statusText });
    return () => {
      document.title = t("app.name");
    };
  }, [t, statusText]);

  // A player waiting for the opponent: the invite screen replaces the board
  if (room.phase === "waiting" && myColor !== null) {
    return <InvitePanel code={room.code} color={myColor} status={statusText} />;
  }

  const result = room.phase === "finished" ? room.result : null;

  const bar = (color: Color) => (
    <PlayerBar
      color={color}
      player={room.players[color]}
      isYou={color === myColor}
      isTurn={room.phase === "playing" && room.sideToMove === color}
      extra={material.extra[color]}
      advantage={color === "white" ? material.advantage : -material.advantage}
      clock={room.clock != null}
    />
  );

  let actions;
  if (result) {
    actions = <EndActions room={room} role={role} engine={engine} />;
  } else if (room.phase === "playing" && myColor !== null) {
    actions = <GameActions room={room} color={myColor} onFlip={() => setFlipped(!flipped)} />;
  } else {
    actions = (
      <div className="flex flex-col gap-2 lg:gap-3">
        {role === "spectator" && (
          <CopyLinkButton
            link={invitationLink(room.code, true)}
            label={t("game.copySpectatorLink")}
            className="h-12 text-[15px] font-medium ring-2 ring-ink ring-inset hover:bg-ink/5 active:bg-ink/10 lg:h-13 lg:text-base"
          />
        )}
        <div className="flex gap-2 lg:gap-3">
          <RowButton className="flex-1" title={t("game.leaveTitle")} onClick={leaveRoom}>
            {t("game.leave")}
          </RowButton>
          <FlipButton onFlip={() => setFlipped(!flipped)} />
        </div>
      </div>
    );
  }

  return (
    <div
      className={clsx(
        // The root is the size container of the desktop layout; padding bleeds the end field to the edges
        "-mx-4 flex min-h-0 flex-1 flex-col gap-2 px-4 pb-3 [container-type:size] md:-mx-10 md:px-10",
        "lg:grid lg:grid-cols-[auto_minmax(0,1fr)] lg:grid-rows-[auto_auto_minmax(0,1fr)_auto_auto] lg:gap-x-12 lg:gap-y-5 lg:py-10",
        // The end field bleeds to both screen edges (shadow), clipped to its own height
        result
          ? "bg-end pt-4 text-paper shadow-[0_0_0_100vmax_var(--color-end)] [clip-path:inset(0_-100vmax)] [--below:5rem]"
          : "pt-1 [--below:9rem]",
      )}
    >
      <div className="flex flex-col gap-2 lg:col-start-2 lg:row-start-1 lg:gap-4">
        {result ? (
          <EndResult result={result} role={role} reaction={reactionText} />
        ) : (
          <>
            {role === "spectator" && <p className="text-lg font-bold lg:text-2xl">{t("game.watching")}</p>}
            {bar(top)}
            {reactionText && (
              <p aria-live="polite" className="min-h-10 text-[15px] leading-5 lg:min-h-0 lg:text-[17px] lg:leading-6">
                {reactionText}
              </p>
            )}
          </>
        )}
      </div>

      {/* Phone: the board's own size container (what is left once the top and the actions are placed) */}
      <div className="flex min-h-0 flex-1 flex-col gap-2 max-lg:[container-type:size] lg:contents">
        <div
          className={clsx(
            "w-[min(100cqw,100cqh-var(--below))] shrink-0 self-center",
            "lg:col-start-1 lg:row-span-5 lg:row-start-1 lg:w-[min(744px,100cqh,100cqw-21rem)] lg:self-start",
            result && "ring-2 ring-ground",
            // Offline: the board stays readable but shows it takes no move
            connection !== "open" && "opacity-55",
          )}
        >
          <Board
            fen={fen}
            orientation={orientation}
            interactive={movable}
            legalMoves={room.legalMoves}
            lastMove={lastMove}
            check={checkSquare}
            onMove={onMove}
          />
        </div>

        {!result && <div className="lg:col-start-2 lg:row-start-4">{bar(bottom)}</div>}

        <div className="flex min-h-6 flex-wrap items-center gap-x-3 gap-y-1 text-[15px] lg:col-start-2 lg:row-start-2 lg:text-base">
          <span data-testid="status" className={clsx("font-medium", result && "sr-only")}>
            {statusText}
          </span>
          {!live && (
            <button
              type="button"
              title={t("game.backToLive")}
              onClick={() => select(played.length)}
              className="flex items-center gap-1 bg-mark px-2 text-[13px] text-coal focus-visible:outline-2 focus-visible:outline-offset-2 focus-visible:outline-current"
            >
              {t("status.browsing")}
              <X aria-hidden="true" className="size-3.5" />
            </button>
          )}
          <span className="ml-auto flex items-center gap-3 text-[13px] lg:text-[15px]">
            {/* A title alone is not read by most screen readers; kept outside so the count's own text stays the number */}
            <span className="sr-only">{t("game.spectators")}</span>
            <span className="flex items-center gap-1" title={t("game.spectators")}>
              <Eye aria-hidden="true" className="size-4" />
              {room.spectators}
            </span>
            <span className="flex gap-1">
              <span>{t("game.code")}</span>
              <span data-testid="room-code" translate="no" className="font-bold tracking-[0.12em] tabular-nums">
                {room.code}
              </span>
            </span>
          </span>
        </div>

        <div className="flex min-h-10 flex-1 flex-col gap-2 lg:col-start-2 lg:row-start-3 lg:min-h-0">
          <MoveList moves={played} startFen={room.startFen} ply={ply} onSelect={select} className="flex-1" />
          <p className="hidden text-sm lg:block">{t("game.reviewHint")}</p>
        </div>
      </div>

      <div className="lg:col-start-2 lg:row-start-5">{actions}</div>
    </div>
  );
}

function statusKey(room: RoomState, myColor: Color | null, pending: boolean): MessageKey {
  if (room.phase === "waiting") {
    return myColor ? "status.waitingOpponent" : "status.waitingPlayers";
  }
  if (room.phase === "finished") {
    return "status.gameOver";
  }
  if (pending) {
    return "status.sending";
  }
  if (room.players[room.sideToMove]?.ai) {
    return "status.engineThinking";
  }
  if (myColor) {
    return room.sideToMove === myColor ? "status.yourTurn" : "status.opponentTurn";
  }
  return room.sideToMove === "white" ? "status.whiteToMove" : "status.blackToMove";
}

/**
 * What the engine's character says now: the result at the end; else its latest check or capture; else hello.
 * Derived from the game alone, so a reload says the same line.
 */
function reaction(
  room: RoomState,
  played: readonly PlayedMove[],
  engineColor: Color,
): { event: ReactionEvent; seed: number } {
  if (room.result) {
    const { winner } = room.result;
    return {
      event: winner === null ? "draw" : winner === engineColor ? "engineWins" : "playerWins",
      seed: played.length,
    };
  }
  const whiteStarts = room.startFen.split(" ")[1] !== "b";
  for (let index = played.length - 1; index >= 0; index--) {
    const mover: Color = (index % 2 === 0) === whiteStarts ? "white" : "black";
    const san = played[index]!.san;
    if (mover === engineColor && /[+#]/.test(san)) {
      return { event: "check", seed: index };
    }
    if (mover === engineColor && san.includes("x")) {
      return { event: "capture", seed: index };
    }
  }
  return { event: "start", seed: 0 };
}
