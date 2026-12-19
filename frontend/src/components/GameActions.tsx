import clsx from "clsx";
import { ArrowUpDown } from "lucide-react";
import { useEffect, useState, type ButtonHTMLAttributes } from "react";

import { displayName, useT } from "../i18n";
import type { Color, RoomState } from "../protocol/messages";
import { useStore } from "../store";

const CONFIRM_MS = 3000;
const FOCUS = "focus-visible:outline-2 focus-visible:outline-offset-2 focus-visible:outline-ink";

/**
 * Outlined square button of the action row.
 */
export function RowButton({ className, ...props }: ButtonHTMLAttributes<HTMLButtonElement>) {
  return (
    <button
      type="button"
      className={clsx(
        "h-12 px-3 text-[15px] font-medium ring-2 ring-ink ring-inset hover:bg-ink/5 active:bg-ink/10 disabled:opacity-40 lg:h-13 lg:text-base",
        FOCUS,
        className,
      )}
      {...props}
    />
  );
}

export function FlipButton({ onFlip }: { onFlip: () => void }) {
  const t = useT();
  return (
    <RowButton aria-label={t("game.flip")} title={t("game.flip")} onClick={onFlip} className="w-12 shrink-0 lg:w-13">
      <ArrowUpDown className="mx-auto size-5" aria-hidden="true" />
    </RowButton>
  );
}

/**
 * Actions of a player during the game : draw offers, claims and resignation.
 */
export function GameActions({ room, color, onFlip }: { room: RoomState; color: Color; onFlip: () => void }) {
  const t = useT();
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
    const timer = setTimeout(() => setConfirmResign(false), CONFIRM_MS);
    return () => clearTimeout(timer);
  }, [confirmResign]);

  const opponent = room.players[color === "white" ? "black" : "white"];
  const opponentOffers = room.drawOffer !== null && room.drawOffer !== color;
  const youOffer = room.drawOffer === color;

  if (opponentOffers) {
    return (
      <div className="flex flex-col gap-2.5 bg-end p-3 text-ground" role="group" aria-labelledby="draw-offer">
        <p id="draw-offer" className="text-[17px] font-bold">
          {t("draw.offered", { name: opponent ? displayName(opponent.name, t) : t("player.opponent") })}
        </p>
        <div className="flex gap-2">
          <button
            type="button"
            onClick={acceptDraw}
            className="h-12 flex-1 bg-ground font-bold text-ink hover:bg-ground/90 focus-visible:outline-2 focus-visible:outline-offset-2 focus-visible:outline-ground"
          >
            {t("draw.accept")}
          </button>
          <button
            type="button"
            onClick={declineDraw}
            className="h-12 flex-1 font-medium ring-2 ring-ground ring-inset hover:bg-ground/10 focus-visible:outline-2 focus-visible:outline-offset-2 focus-visible:outline-ground"
          >
            {t("draw.decline")}
          </button>
        </div>
        <p className="text-sm">{t("draw.moveDeclines")}</p>
      </div>
    );
  }

  // Confirm shows at the other end of the row: a double tap on Resign lands on "Keep playing"
  if (confirmResign) {
    return (
      <div className="flex gap-2 lg:gap-3">
        <RowButton className="flex-1" onClick={() => setConfirmResign(false)}>
          {t("resign.cancel")}
        </RowButton>
        <button
          type="button"
          onClick={() => {
            setConfirmResign(false);
            resign();
          }}
          className={clsx("h-12 flex-1 bg-act font-bold text-white hover:bg-[#c2221b] lg:h-13", FOCUS)}
        >
          {t("resign.confirm")}
        </button>
      </div>
    );
  }

  return (
    <div className="flex gap-2 lg:gap-3">
      <RowButton className="flex-1" onClick={() => setConfirmResign(true)}>
        {t("resign.resign")}
      </RowButton>
      {room.canClaimDraw ? (
        <RowButton className="flex-1" onClick={claimDraw}>
          {t("draw.claim")}
        </RowButton>
      ) : (
        // The engine refuses draw offers
        !opponent?.ai && (
          <RowButton className="flex-1" onClick={offerDraw} disabled={youOffer}>
            {t(youOffer ? "draw.youOffered" : "draw.offer")}
          </RowButton>
        )
      )}
      <FlipButton onFlip={onFlip} />
    </div>
  );
}
