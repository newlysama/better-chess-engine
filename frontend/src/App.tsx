import clsx from "clsx";
import { useEffect } from "react";
import { Toaster } from "sonner";

import { ConnectionBanner } from "./components/ConnectionBanner";
import { Header } from "./components/Header";
import { GamePage } from "./pages/GamePage";
import { HomePage } from "./pages/HomePage";
import { useStore } from "./store";

export default function App() {
  const route = useStore((state) => state.route);
  const start = useStore((state) => state.start);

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
        {route.page === "game" ? <GamePage code={route.code} /> : <HomePage />}
      </main>
      <Toaster theme="dark" position="top-center" richColors closeButton />
    </div>
  );
}
