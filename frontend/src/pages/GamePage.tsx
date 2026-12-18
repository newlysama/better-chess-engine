import { Chess } from "chess.js";
import { ArrowLeftRight, Eye, LoaderCircle, LogOut } from "lucide-react";
import { useCallback, useEffect, useMemo, useState } from "react";

import { Board } from "../board/Board";
import { GameActions } from "../components/GameActions";
import { InvitePanel } from "../components/InvitePanel";
import { MoveList } from "../components/MoveList";
import { PlayerBar } from "../components/PlayerBar";
import { ResultCard } from "../components/ResultCard";
import { Button, Card } from "../components/ui";
import { computeMaterial, findKing, replayGame, splitUci } from "../lib/game";
import type { Color, Role, RoomState } from "../protocol/messages";
import { useStore } from "../store";

export function GamePage({ code }: { code: string }) {
  const room = useStore((state) => state.room);
  const role = useStore((state) => state.role);

  if (!room || !role || room.code !== code) {
    return (
      <div className="flex flex-1 flex-col items-center justify-center gap-3 text-stone-400">
        <LoaderCircle className="h-6 w-6 animate-spin" />
        Joining the game <span className="font-mono text-amber-300">{code}</span>…
      </div>
    );
  }

  return <Game room={room} role={role} />;
}

function Game({ room, role }: { room: RoomState; role: Role }) {
  const play = useStore((state) => state.play);
  const leaveRoom = useStore((state) => state.leaveRoom);
  const errorCount = useStore((state) => state.errorCount);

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

  const movable = live && !pending && room.phase === "playing" && myColor !== null && room.sideToMove === myColor;

  const material = computeMaterial(fen);
  const bottom = orientation;
  const top: Color = orientation === "white" ? "black" : "white";

  const bar = (color: Color) => (
    <PlayerBar
      color={color}
      player={room.players[color]}
      isYou={color === myColor}
      isTurn={room.phase === "playing" && room.sideToMove === color}
      extra={material.extra[color]}
      advantage={color === "white" ? material.advantage : -material.advantage}
    />
  );

  return (
    <div className="grid flex-1 items-start gap-5 lg:grid-cols-[minmax(0,1fr)_22rem]">
      <div className="mx-auto flex w-full max-w-[min(100%,calc(100dvh-15rem))] flex-col gap-2 lg:max-w-[min(100%,calc(100dvh-16rem))]">
        {bar(top)}
        <Board
          fen={fen}
          orientation={orientation}
          interactive={movable}
          legalMoves={room.legalMoves}
          lastMove={lastMove}
          check={checkSquare}
          onMove={onMove}
        />
        {bar(bottom)}
      </div>

      <Card className="flex flex-col gap-4 p-4 lg:sticky lg:top-4 lg:max-h-[calc(100dvh-7rem)]">
        <div className="flex items-center justify-between gap-2">
          <div>
            <div className="text-xs tracking-wide text-stone-500 uppercase">Game</div>
            <div className="font-mono text-lg font-semibold text-amber-300" data-testid="room-code">
              {room.code}
            </div>
          </div>
          <div className="flex items-center gap-1">
            <span className="mr-2 flex items-center gap-1 text-sm text-stone-400" title="Spectators">
              <Eye className="h-4 w-4" />
              {room.spectators}
            </span>
            <Button
              variant="ghost"
              size="sm"
              aria-label="Flip the board"
              title="Flip the board"
              onClick={() => setFlipped(!flipped)}
            >
              <ArrowLeftRight className="h-4 w-4" />
            </Button>
            {room.phase !== "playing" || role === "spectator" ? (
              <Button variant="ghost" size="sm" onClick={leaveRoom} title="Leave the game">
                <LogOut className="h-4 w-4" />
                Leave
              </Button>
            ) : null}
          </div>
        </div>

        <StatusLine room={room} myColor={myColor} pending={pending !== null} live={live} />

        {room.phase === "waiting" && myColor !== null && <InvitePanel code={room.code} />}
        {room.result && <ResultCard result={room.result} role={role} />}

        {room.phase !== "waiting" && <MoveList moves={played} startFen={room.startFen} ply={ply} onSelect={select} />}

        {room.phase === "playing" && myColor !== null && <GameActions room={room} color={myColor} />}
      </Card>
    </div>
  );
}

function StatusLine({
  room,
  myColor,
  pending,
  live,
}: {
  room: RoomState;
  myColor: Color | null;
  pending: boolean;
  live: boolean;
}) {
  let text: string;
  if (room.phase === "waiting") {
    text = myColor ? "Waiting for your opponent" : "Waiting for the players";
  } else if (room.phase === "finished") {
    text = "Game over";
  } else if (pending) {
    text = "Sending your move…";
  } else if (room.players[room.sideToMove]?.ai) {
    text = "The engine is thinking…";
  } else if (myColor) {
    text = room.sideToMove === myColor ? "Your turn" : "Your opponent's turn";
  } else {
    text = `${room.sideToMove === "white" ? "White" : "Black"} to move`;
  }

  return (
    <div className="flex items-center justify-between rounded-lg bg-stone-950/40 px-3 py-2 text-sm">
      <span className="font-medium" data-testid="status">
        {text}
      </span>
      {!live && <span className="text-xs text-amber-300">Browsing history</span>}
    </div>
  );
}
