import { X } from "lucide-react";
import { useId, useRef, type ReactNode } from "react";

import { useT } from "../i18n";

const FOCUS = "focus-visible:outline-2 focus-visible:outline-offset-2 focus-visible:outline-ink";

/**
 * A text button that opens a native modal <dialog>: a bottom sheet on a phone, a centred dialog from md up.
 * The dialog traps focus, closes on Escape and on a backdrop click. Its content stays mounted while closed.
 */
export function Sheet({
  label,
  triggerClassName,
  children,
}: {
  label: string;
  triggerClassName?: string;
  children: ReactNode;
}) {
  const t = useT();
  const titleId = useId();
  const dialogRef = useRef<HTMLDialogElement>(null);
  const close = () => dialogRef.current?.close();

  return (
    <>
      <button
        type="button"
        onClick={() => dialogRef.current?.showModal()}
        className={`${triggerClassName ?? ""} ${FOCUS}`}
      >
        {label}
      </button>
      <dialog
        ref={dialogRef}
        aria-labelledby={titleId}
        // A click on the backdrop lands on the <dialog> itself
        onClick={(event) => event.target === event.currentTarget && close()}
        className="mx-0 mt-auto mb-0 w-full max-w-none bg-ground p-0 text-ink ring-2 ring-ink backdrop:bg-coal/50 md:m-auto md:w-[min(100%-2rem,26rem)]"
      >
        <div className="flex flex-col gap-5 p-5 pb-[max(1.25rem,env(safe-area-inset-bottom))]">
          <div className="flex items-center justify-between">
            <h2 id={titleId} className="text-2xl font-bold">
              {label}
            </h2>
            <button
              type="button"
              onClick={close}
              aria-label={t("settings.close")}
              className={`flex size-11 items-center justify-center ring-2 ring-ink ring-inset hover:bg-ink/5 ${FOCUS}`}
            >
              <X className="size-5" aria-hidden="true" />
            </button>
          </div>
          {children}
        </div>
      </dialog>
    </>
  );
}
