import { Flag, Handshake, Scale, X } from "lucide-react";
import { useEffect, useState } from "react";

import type { Color, RoomState } from "../protocol/messages";
import { useStore } from "../store";
import { Button } from "./ui";

/**
 * Actions of a player during the game : draw offers, claims and resignation.
 */
export function GameActions({ room, color }: { room: RoomState; color: Color }) {
  const resign = useStore((state) => state.resign);
  const offerDraw = useStore((state) => state.offerDraw);
  const acceptDraw = useStore((state) => state.acceptDraw);
  const declineDraw = useStore((state) => state.declineDraw);
  const claimDraw = useStore((state) => state.claimDraw);

  const [confirmResign, setConfirmResign] = useState(false);

  // The resignation confirmation expires
  useEffect(() => {
    if (!confirmResign) {
      return;
    }
    const timer = setTimeout(() => setConfirmResign(false), 4000);
    return () => clearTimeout(timer);
  }, [confirmResign]);

  const opponentOffers = room.drawOffer !== null && room.drawOffer !== color;
  // The engine refuses draw offers
  const againstEngine = room.players[color === "white" ? "black" : "white"]?.ai === true;
  const youOffer = room.drawOffer === color;
  const opponentName = room.players[color === "white" ? "black" : "white"]?.name ?? "Your opponent";

  return (
    <div className="space-y-3">
      {opponentOffers && (
        <div className="rounded-xl bg-amber-400/10 p-3 ring-1 ring-amber-400/30">
          <p className="mb-2 flex items-center gap-2 text-sm font-medium text-amber-200">
            <Handshake className="h-4 w-4" />
            {opponentName} offers a draw
          </p>
          <div className="grid grid-cols-2 gap-2">
            <Button size="sm" variant="primary" onClick={acceptDraw}>
              Accept
            </Button>
            <Button size="sm" onClick={declineDraw}>
              <X className="h-4 w-4" />
              Decline
            </Button>
          </div>
        </div>
      )}

      {room.canClaimDraw && (
        <Button variant="primary" className="w-full" onClick={claimDraw}>
          <Scale className="h-4 w-4" />
          Claim a draw
        </Button>
      )}

      <div className={againstEngine ? "grid grid-cols-1 gap-2" : "grid grid-cols-2 gap-2"}>
        {!againstEngine && (
          <Button onClick={offerDraw} disabled={youOffer || opponentOffers}>
            <Handshake className="h-4 w-4" />
            {youOffer ? "Draw offered" : "Offer a draw"}
          </Button>
        )}
        {confirmResign ? (
          <Button
            variant="danger"
            className="bg-red-500/80 text-white hover:bg-red-500"
            onClick={() => {
              setConfirmResign(false);
              resign();
            }}
          >
            <Flag className="h-4 w-4" />
            Confirm
          </Button>
        ) : (
          <Button variant="danger" onClick={() => setConfirmResign(true)}>
            <Flag className="h-4 w-4" />
            Resign
          </Button>
        )}
      </div>
    </div>
  );
}
