import { Trophy } from "lucide-react";

import { describeResult } from "../lib/game";
import type { Role, RoomState } from "../protocol/messages";

export function ResultCard({ result, role }: { result: NonNullable<RoomState["result"]>; role: Role }) {
  const { title, detail } = describeResult(result.winner, result.reason);

  let headline = title;
  if (role !== "spectator") {
    headline = result.winner === null ? "Draw" : result.winner === role ? "You won!" : "You lost";
  }

  return (
    <div className="rounded-xl bg-gradient-to-br from-amber-400/15 to-transparent p-4 text-center ring-1 ring-amber-400/30">
      <Trophy className="mx-auto mb-1 h-6 w-6 text-amber-400" />
      <div className="text-xl font-semibold" data-testid="result-headline">
        {headline}
      </div>
      <div className="text-sm text-stone-400" data-testid="result-detail">
        {role !== "spectator" && result.winner !== null ? `${title} · ${detail}` : detail}
      </div>
    </div>
  );
}
