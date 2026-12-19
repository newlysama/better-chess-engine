import clsx from "clsx";
import { useEffect, useState } from "react";

import { useT } from "../i18n";
import { invitationLink } from "../lib/route";
import type { Color } from "../protocol/messages";
import { useStore } from "../store";

const FOCUS = "focus-visible:outline-2 focus-visible:outline-offset-2 focus-visible:outline-ink";

// Tile colours cycle red / blue / yellow / ink; ink text on yellow only (contrast >= 4.5:1 on each)
const TILES = ["bg-act text-ground", "bg-end text-ground", "bg-mark text-ink", "bg-ink text-ground"];

/**
 * The invite screen, while a player waits for the opponent: the code as coloured tiles, share, copy, QR code.
 * It replaces the board, so it fits the viewport with no page scroll.
 */
export function InvitePanel({ code, color, status }: { code: string; color: Color; status: string }) {
  const t = useT();
  const leaveRoom = useStore((state) => state.leaveRoom);
  const link = invitationLink(code, false);
  const canShare = typeof navigator.share === "function";

  const share = () => {
    // A dismissed share sheet rejects: nothing to report
    navigator.share({ text: t("invite.shareText", { link }) }).catch(() => {});
  };

  return (
    <div className="flex min-h-0 flex-1 flex-col gap-4 pt-1 pb-4 short:gap-3 lg:grid lg:grid-cols-[minmax(0,40rem)_minmax(0,24rem)] lg:content-center lg:justify-center lg:gap-x-16 lg:py-10">
      <span data-testid="status" className="sr-only">
        {status}
      </span>

      <div className="flex flex-col gap-3 short:gap-2">
        <button
          type="button"
          onClick={leaveRoom}
          className={clsx(
            "-ml-1 h-11 self-start px-1 text-[15px] underline decoration-2 underline-offset-4 hover:decoration-act",
            FOCUS,
          )}
        >
          {t("invite.cancel")}
        </button>
        <p className="text-[15px] lg:text-[17px]">{t("invite.sendCode")}</p>
        {/* Text content is the code itself: tiles are spans, selected as a whole */}
        <div data-testid="room-code" translate="no" className="grid grid-cols-3 gap-1 select-all">
          {[...code].map((char, index) => (
            <span
              key={index}
              className={clsx(
                "flex h-24 items-center justify-center text-[56px] leading-none font-extrabold short:h-16 short:text-[40px] lg:aspect-square lg:h-auto lg:text-[9rem]",
                TILES[index % TILES.length],
              )}
            >
              {char}
            </span>
          ))}
        </div>
      </div>

      <div className="flex min-h-0 flex-1 flex-col gap-3 lg:justify-end lg:gap-4">
        <p className="text-[15px] leading-5 lg:text-[17px] lg:leading-6">
          {t("invite.firstOpens")} {t(color === "white" ? "invite.youPlayWhite" : "invite.youPlayBlack")}
        </p>

        {canShare && (
          <button
            type="button"
            onClick={share}
            className={clsx(
              "flex w-full items-center justify-center text-center h-14 bg-act text-[19px] font-bold text-ground hover:bg-[#c2221b] short:h-12",
              FOCUS,
            )}
          >
            {t("invite.share")}
          </button>
        )}
        <CopyLinkButton
          link={link}
          label={t("invite.copyLink")}
          className={
            canShare
              ? "h-12 text-base font-medium ring-2 ring-ink ring-inset hover:bg-ink/5 active:bg-ink/10"
              : "h-14 bg-act text-[19px] font-bold text-ground hover:bg-[#c2221b] short:h-12"
          }
        />

        <div className="flex items-center gap-4">
          <QrCode link={link} label={t("invite.qr")} />
          <p className="text-[15px] leading-5">{t("invite.scan")}</p>
        </div>

        <p className="mt-auto flex items-center gap-2.5 text-[15px] lg:mt-4">
          <span aria-hidden="true" className="size-4 shrink-0 bg-end motion-safe:animate-[spin_2.4s_linear_infinite]" />
          {t("player.waiting")}
        </p>
      </div>
    </div>
  );
}

/**
 * Full-width button that copies a link, with its feedback: "Copied" in place, or an alert when the copy fails.
 */
export function CopyLinkButton({ link, label, className }: { link: string; label: string; className: string }) {
  const t = useT();
  const [copy, setCopy] = useState<"idle" | "copied" | "failed">("idle");

  const copyLink = async () => {
    try {
      await navigator.clipboard.writeText(link);
      setCopy("copied");
      setTimeout(() => setCopy((current) => (current === "copied" ? "idle" : current)), 2000);
    } catch {
      // Insecure context or denied permission: say so, the code stays selectable
      setCopy("failed");
    }
  };

  return (
    <>
      <button
        type="button"
        onClick={copyLink}
        className={clsx("flex w-full items-center justify-center text-center", className, FOCUS)}
      >
        {copy === "copied" ? t("invite.copied") : label}
      </button>
      <p role="status" className="sr-only">
        {copy === "copied" ? t("invite.copied") : ""}
      </p>
      {copy === "failed" && (
        <p role="alert" className="text-[15px] leading-5 font-medium text-act">
          {t("invite.copyFailed")}
        </p>
      )}
    </>
  );
}

/**
 * QR code of the link, drawn as one SVG path (ink on ground). The encoder loads lazily, out of the main chunk.
 */
function QrCode({ link, label }: { link: string; label: string }) {
  const [qr, setQr] = useState<{ size: number; path: string } | null>(null);

  useEffect(() => {
    let live = true;
    void import("qrcode-generator").then(({ default: qrcode }) => {
      const code = qrcode(0, "M");
      code.addData(link);
      code.make();
      const size = code.getModuleCount();
      let path = "";
      for (let row = 0; row < size; row++) {
        for (let col = 0; col < size; col++) {
          if (code.isDark(row, col)) {
            path += `M${col} ${row}h1v1h-1z`;
          }
        }
      }
      if (live) {
        setQr({ size, path });
      }
    });
    return () => {
      live = false;
    };
  }, [link]);

  return (
    <div role="img" aria-label={label} className="size-30 shrink-0 bg-ground short:size-22 lg:size-36">
      {qr && (
        // 2-module margin: with the gaps around it, the quiet zone reaches the 4 modules of the spec
        <svg
          viewBox={`-2 -2 ${qr.size + 4} ${qr.size + 4}`}
          shapeRendering="crispEdges"
          className="size-full"
          aria-hidden="true"
        >
          <path d={qr.path} className="fill-ink" />
        </svg>
      )}
    </div>
  );
}
