import clsx from "clsx";
import { useEffect } from "react";
import { Toaster } from "sonner";

import { ConnectionBanner, SessionTakenOver } from "./components/ConnectionBanner";
import { Header } from "./components/Header";
import { GamePage } from "./pages/GamePage";
import { HomePage } from "./pages/HomePage";
import { useT } from "./i18n";
import { useStore } from "./store";

export default function App() {
  const t = useT();
  const route = useStore((state) => state.route);
  const start = useStore((state) => state.start);
  const sessionTakenOver = useStore((state) => state.sessionTakenOver);

  useEffect(() => {
    start();
  }, [start]);

  return (
    // Every screen fits the viewport: long content (the move list) scrolls inside, the page never does
    <div className="flex h-dvh flex-col">
      <Header />
      <ConnectionBanner />
      <main
        className={clsx(
          "mx-auto flex min-h-0 w-full flex-1 flex-col px-4 md:px-10",
          route.page === "game" ? "max-w-7xl" : "max-w-6xl",
        )}
      >
        {sessionTakenOver ? (
          <SessionTakenOver />
        ) : route.page === "game" ? (
          <GamePage code={route.code} />
        ) : (
          <HomePage />
        )}
      </main>
      <Toaster
        theme="light"
        position="top-center"
        containerAriaLabel={t("toast.region")}
        toastOptions={{
          closeButtonAriaLabel: t("toast.close"),
          // Square ink-on-ground toasts, like the rest of the app
          classNames: {
            toast:
              "rounded-none! bg-ground! text-ink! text-[15px]! font-sans! ring-2! ring-ink! border-0! shadow-[0_6px_16px_rgb(18_18_18/0.16)]!",
            closeButton: "rounded-none! bg-ground! text-ink! border-ink!",
          },
        }}
        closeButton
      />
    </div>
  );
}
