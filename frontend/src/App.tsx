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
    <div className="flex min-h-dvh flex-col">
      <Header />
      <ConnectionBanner />
      <main className="mx-auto flex w-full max-w-6xl flex-1 flex-col px-4 pb-10 md:px-10">
        {route.page === "game" ? <GamePage code={route.code} /> : <HomePage />}
      </main>
      <Toaster theme="dark" position="top-center" richColors closeButton />
    </div>
  );
}
