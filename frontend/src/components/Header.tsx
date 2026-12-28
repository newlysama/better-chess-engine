import { displayName, useT } from "../i18n";
import { useStore } from "../store";
import { SettingsDialog } from "./SettingsDialog";

export function Header() {
  const t = useT();
  const navigate = useStore((state) => state.navigate);
  const room = useStore((state) => state.room);
  const leaveRoom = useStore((state) => state.leaveRoom);
  const route = useStore((state) => state.route);
  const name = useStore((state) => state.name);

  const goHome = () => {
    // A running game stays open : the player can come back with the back button
    if (route.page === "game" && room?.phase !== "playing") {
      leaveRoom();
    } else {
      navigate({ page: "home" });
    }
  };

  return (
    <header className="md:border-b-2 md:border-ink">
      <div
        className={`mx-auto flex w-full ${route.page === "game" ? "max-w-7xl" : "max-w-6xl"} items-center gap-4 px-4 pt-5 pb-3 md:h-18 md:px-10 md:py-0`}
      >
        <button
          type="button"
          onClick={goHome}
          className="flex items-center gap-2 text-2xl font-extrabold tracking-[-0.01em] focus-visible:outline-2 focus-visible:outline-offset-4 focus-visible:outline-ink"
        >
          <span aria-hidden="true" className="size-4 bg-act" />
          <span aria-hidden="true" className="size-4 rounded-full bg-end" />
          <span translate="no">{t("app.name")}</span>
        </button>
        <span className="ml-auto max-w-32 truncate text-[15px] md:max-w-60">
          {name ? displayName(name, t) : t("player.anonymous")}
        </span>
        <SettingsDialog />
      </div>
    </header>
  );
}
