import { useEffect, useRef } from "react";

import { useT } from "../i18n";
import { Piece } from "./Piece";

const CHOICES = ["queen", "rook", "bishop", "knight"] as const;
const LETTER = { queen: "q", rook: "r", bishop: "b", knight: "n" } as const;

/**
 * Choice of the promotion piece, over the board. Escape or a tap outside cancels: no move is sent.
 */
export function PromotionDialog({
  color,
  onChoose,
  onCancel,
}: {
  color: "w" | "b";
  onChoose: (letter: string) => void;
  onCancel: () => void;
}) {
  const t = useT();
  const first = useRef<HTMLButtonElement>(null);

  useEffect(() => first.current?.focus(), []);

  return (
    <div className="absolute inset-0 z-20 flex items-center justify-center bg-ink/45" onClick={onCancel}>
      <div
        role="dialog"
        aria-modal="true"
        aria-label={t("promotion.choose")}
        className="grid grid-cols-4 border-2 border-ink bg-ground"
        onClick={(event) => event.stopPropagation()}
        onKeyDown={(event) => {
          if (event.key === "Escape") {
            event.preventDefault();
            event.stopPropagation();
            onCancel();
          } else if (event.key === "Tab") {
            // Keep the focus inside the dialog
            const buttons = [...event.currentTarget.querySelectorAll("button")];
            const edge = event.shiftKey ? buttons[0] : buttons.at(-1);
            if (document.activeElement === edge) {
              event.preventDefault();
              (event.shiftKey ? buttons.at(-1) : buttons[0])?.focus();
            }
          }
        }}
      >
        {CHOICES.map((name, index) => (
          <button
            key={name}
            ref={index === 0 ? first : undefined}
            type="button"
            aria-label={t(`promotion.${name}`)}
            className="size-16 p-1.5 not-last:border-r-2 not-last:border-ink hover:bg-mark focus-visible:bg-mark focus-visible:outline-none sm:size-20"
            onClick={() => onChoose(LETTER[name])}
          >
            <Piece code={`${color}${LETTER[name].toUpperCase() as "Q" | "R" | "B" | "N"}`} />
          </button>
        ))}
      </div>
    </div>
  );
}
