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
    // The game screen fits the viewport: its move list scrolls inside, the page never does
    <div className={clsx("flex flex-col", route.page === "game" ? "h-dvh" : "min-h-dvh")}>
      <Header />
      <ConnectionBanner />
      <main
        className={clsx(
          "mx-auto flex w-full flex-1 flex-col px-4 md:px-10",
          route.page === "game" ? "min-h-0 max-w-7xl" : "max-w-6xl pb-10",
        )}
      >
        {route.page === "game" ? <GamePage code={route.code} /> : <HomePage />}
      </main>
      <Toaster theme="dark" position="top-center" richColors closeButton />
    </div>
  );
}
