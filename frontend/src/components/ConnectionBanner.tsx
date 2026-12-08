import { LoaderCircle, MonitorSmartphone, WifiOff } from "lucide-react";

import { useStore } from "../store";
import { Button } from "./ui";

/**
 * Shown while the connection to the server is down, or when the session moved to another tab.
 */
export function ConnectionBanner() {
  const status = useStore((state) => state.status);
  const welcomed = useStore((state) => state.welcomed);
  const sessionTakenOver = useStore((state) => state.sessionTakenOver);
  const takeOver = useStore((state) => state.takeOver);

  if (sessionTakenOver) {
    return (
      <Banner icon={<MonitorSmartphone className="h-4 w-4" />}>
        This session is open in another tab or window.
        <Button size="sm" variant="primary" onClick={takeOver}>
          Use it here
        </Button>
      </Banner>
    );
  }

  if (status === "open" && welcomed) {
    return null;
  }

  return (
    <Banner
      icon={
        status === "connecting" ? <LoaderCircle className="h-4 w-4 animate-spin" /> : <WifiOff className="h-4 w-4" />
      }
    >
      {status === "connecting" ? "Connecting to the server…" : "Connection lost, reconnecting…"}
    </Banner>
  );
}

function Banner({ icon, children }: { icon: React.ReactNode; children: React.ReactNode }) {
  return (
    <div className="mx-auto mb-4 w-full max-w-6xl px-4 sm:px-6">
      <div className="flex flex-wrap items-center justify-center gap-3 rounded-xl bg-amber-400/10 px-4 py-2.5 text-sm text-amber-200 ring-1 ring-amber-400/20">
        {icon}
        {children}
      </div>
    </div>
  );
}
