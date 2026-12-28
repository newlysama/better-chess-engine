import clsx from "clsx";
import { useEffect, useState } from "react";

import { useT } from "../i18n";
import { useStore } from "../store";

// A short connection (cold load) doesn't flash the banner : taps are queued meanwhile
const BANNER_DELAY_MS = 1500;

const FOCUS = "focus-visible:outline-2 focus-visible:outline-offset-2";

/**
 * Ink bar under the header, shown when the connection to the server has been down for a while.
 */
export function ConnectionBanner() {
  const t = useT();
  const status = useStore((state) => state.status);
  const welcomed = useStore((state) => state.welcomed);
  const sessionTakenOver = useStore((state) => state.sessionTakenOver);
  const inRoom = useStore((state) => state.room !== null);
  const retry = useStore((state) => state.retry);
  const connected = status === "open" && welcomed;
  const [late, setLate] = useState(false);

  useEffect(() => {
    if (connected) {
      return;
    }
    const timer = setTimeout(() => setLate(true), BANNER_DELAY_MS);
    return () => {
      clearTimeout(timer);
      setLate(false);
    };
  }, [connected]);

  // The taken over screen says it already
  if (connected || !late || sessionTakenOver) {
    return null;
  }

  const connecting = status === "connecting";

  return (
    <div role="status" className="bg-ink text-ground">
      <div className="mx-auto flex w-full max-w-7xl flex-wrap items-center gap-x-4 gap-y-2 px-4 py-3 md:px-10">
        <p className="flex min-w-0 flex-1 items-center gap-2.5 text-base">
          <span
            aria-hidden="true"
            className={clsx("size-3 shrink-0 bg-mark", connecting && "motion-safe:animate-[spin_2.4s_linear_infinite]")}
          />
          {t(connecting ? "connection.connecting" : "connection.lost")}
        </p>
        {!connecting && (
          <button
            type="button"
            onClick={retry}
            className={clsx(
              "h-10 px-3 text-[15px] font-medium ring-2 ring-ground ring-inset hover:bg-ground/10",
              FOCUS,
              "focus-visible:outline-ground",
            )}
          >
            {t("connection.retry")}
          </button>
        )}
        {inRoom && <p className="basis-full text-[13px] leading-5 lg:text-[15px]">{t("connection.kept")}</p>}
      </div>
    </div>
  );
}

/**
 * Replaces the page when the session was resumed in another tab: this one is stopped until "Use it here".
 */
export function SessionTakenOver() {
  const t = useT();
  const takeOver = useStore((state) => state.takeOver);

  return (
    <div className="flex flex-1 flex-col justify-center gap-5 py-8 lg:max-w-md lg:self-center">
      <span aria-hidden="true" className="flex gap-2">
        <span className="size-6 bg-act" />
        <span className="size-6 rounded-full bg-end" />
      </span>
      <p className="text-[22px] leading-7 font-bold text-balance lg:text-[28px] lg:leading-9">
        {t("connection.takenOver")}
      </p>
      <button
        type="button"
        onClick={takeOver}
        className={clsx(
          "h-[52px] bg-act text-base font-bold text-white hover:bg-[#c2221b]",
          FOCUS,
          "focus-visible:outline-ink",
        )}
      >
        {t("connection.useHere")}
      </button>
    </div>
  );
}
