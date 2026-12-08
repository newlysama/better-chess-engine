import { useStore } from "../store";

export function Header() {
  const navigate = useStore((state) => state.navigate);
  const room = useStore((state) => state.room);
  const leaveRoom = useStore((state) => state.leaveRoom);
  const route = useStore((state) => state.route);

  const goHome = () => {
    // A running game stays open : the player can come back with the back button
    if (route.page === "game" && room?.phase !== "playing") {
      leaveRoom();
    } else {
      navigate({ page: "home" });
    }
  };

  return (
    <header className="mx-auto flex w-full max-w-6xl items-center justify-between px-4 py-4 sm:px-6">
      <button type="button" onClick={goHome} className="group flex items-center gap-2.5">
        <img src="/favicon.svg" alt="" className="h-8 w-8 transition-transform group-hover:rotate-12" />
        <span className="text-lg font-semibold tracking-tight">
          Better <span className="text-amber-400">Chess</span>
        </span>
      </button>
      <ConnectionDot />
    </header>
  );
}

function ConnectionDot() {
  const status = useStore((state) => state.status);
  const welcomed = useStore((state) => state.welcomed);
  const name = useStore((state) => state.name);

  const online = status === "open" && welcomed;
  return (
    <div className="flex items-center gap-2 text-sm text-stone-400">
      <span className="relative flex h-2.5 w-2.5">
        {online && <span className="absolute inline-flex h-full w-full animate-ping rounded-full bg-emerald-400/60" />}
        <span
          className={`relative inline-flex h-2.5 w-2.5 rounded-full ${online ? "bg-emerald-400" : "bg-stone-600"}`}
        />
      </span>
      <span className="max-w-40 truncate">{online ? name || "Anonymous" : "Offline"}</span>
    </div>
  );
}
