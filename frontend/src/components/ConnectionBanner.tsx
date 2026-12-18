import { LoaderCircle, MonitorSmartphone, WifiOff } from "lucide-react";
import { useEffect, useState } from "react";

import { useStore } from "../store";
import { Button } from "./ui";

// A short connection (cold load) doesn't flash the banner : taps are queued meanwhile
const BANNER_DELAY_MS = 1500;

/**
 * Shown when the connection to the server has been down for a while, or when the session moved to another tab.
 */
export function ConnectionBanner() {
  const status = useStore((state) => state.status);
  const welcomed = useStore((state) => state.welcomed);
  const sessionTakenOver = useStore((state) => state.sessionTakenOver);
  const takeOver = useStore((state) => state.takeOver);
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

  if (connected || !late) {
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
