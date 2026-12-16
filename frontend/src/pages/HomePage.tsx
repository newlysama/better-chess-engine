import clsx from "clsx";
import { Bot, Eye, Play, Swords, UserRound } from "lucide-react";
import { useState, type FormEvent } from "react";

import { Button, Card, Input } from "../components/ui";
import { normalizeRoomCode, type Color, type EngineLevel } from "../protocol/messages";
import { useStore } from "../store";

const LEVEL_CHOICES: { value: EngineLevel; label: string }[] = [
  { value: "easy", label: "Easy" },
  { value: "medium", label: "Medium" },
  { value: "hard", label: "Hard" },
];

const COLOR_CHOICES: { value: Color | "random"; label: string }[] = [
  { value: "white", label: "White" },
  { value: "random", label: "Random" },
  { value: "black", label: "Black" },
];

export function HomePage() {
  const room = useStore((state) => state.room);
  const role = useStore((state) => state.role);
  const navigate = useStore((state) => state.navigate);

  return (
    <div className="flex flex-1 flex-col items-center justify-center gap-10 py-6">
      <div className="max-w-xl text-center">
        <h1 className="text-4xl font-semibold tracking-tight text-balance sm:text-5xl">
          Play chess with a friend, <span className="text-amber-400">right now</span>.
        </h1>
        <p className="mt-4 text-stone-400 text-pretty">
          Create a game, send the invitation code, and play. Or take on the engine. No account needed. Anyone with the
          code can watch.
        </p>
      </div>

      {room && role && (
        <Card className="flex w-full max-w-3xl flex-wrap items-center justify-between gap-3 px-5 py-4">
          <div className="text-sm">
            <div className="font-medium">
              {room.phase === "playing" ? "You have a game in progress" : "You are in a game room"}
            </div>
            <div className="text-stone-400">
              Room <span className="font-mono text-amber-300">{room.code}</span>
              {role === "spectator" ? ", as a spectator" : `, playing ${role}`}
            </div>
          </div>
          <Button
            variant="primary"
            onClick={() => navigate({ page: "game", code: room.code, watch: role === "spectator" })}
          >
            <Play className="h-4 w-4" />
            Back to the game
          </Button>
        </Card>
      )}

      <div className="grid w-full max-w-3xl gap-5 md:grid-cols-2">
        <NameCard />
        <CreateCard />
        <JoinCard />
        <AiCard />
      </div>
    </div>
  );
}

function CardTitle({ icon, title, subtitle }: { icon: React.ReactNode; title: string; subtitle: string }) {
  return (
    <div className="mb-4 flex items-start gap-3">
      <div className="flex h-9 w-9 shrink-0 items-center justify-center rounded-lg bg-amber-400/10 text-amber-400 ring-1 ring-amber-400/20">
        {icon}
      </div>
      <div>
        <h2 className="font-semibold">{title}</h2>
        <p className="text-sm text-stone-400">{subtitle}</p>
      </div>
    </div>
  );
}

function NameCard() {
  const name = useStore((state) => state.name);
  const setName = useStore((state) => state.setName);
  const [draft, setDraft] = useState(name);

  const save = (event: FormEvent) => {
    event.preventDefault();
    setName(draft);
  };

  const changed = draft.trim() !== name;

  return (
    <Card className="p-5">
      <CardTitle icon={<UserRound className="h-5 w-5" />} title="Your name" subtitle="Shown to your opponent." />
      <form onSubmit={save} className="flex gap-2">
        <Input
          value={draft}
          maxLength={24}
          placeholder="Anonymous"
          aria-label="Your name"
          onChange={(event) => setDraft(event.target.value)}
          onBlur={() => changed && draft.trim() && setName(draft)}
        />
        <Button type="submit" disabled={!changed || !draft.trim()}>
          Save
        </Button>
      </form>
    </Card>
  );
}

function CreateCard() {
  const createRoom = useStore((state) => state.createRoom);
  const welcomed = useStore((state) => state.welcomed);
  const [color, setColor] = useState<Color | "random">("random");

  return (
    <Card className="p-5">
      <CardTitle icon={<Swords className="h-5 w-5" />} title="New game" subtitle="Get an invitation code to share." />
      <ChoiceGroup label="Your color" value={color} onChange={setColor} choices={COLOR_CHOICES} swatches />
      <Button variant="primary" size="lg" className="w-full" disabled={!welcomed} onClick={() => createRoom(color)}>
        Create a game
      </Button>
    </Card>
  );
}

/**
 * A group of exclusive choices (radio buttons styled as a segmented control).
 */
function ChoiceGroup<T extends string>({
  label,
  value,
  onChange,
  choices,
  swatches = false,
}: {
  label: string;
  value: T;
  onChange: (value: T) => void;
  choices: { value: T; label: string }[];
  swatches?: boolean;
}) {
  return (
    <div
      className="mb-3 grid grid-cols-3 gap-1 rounded-lg bg-stone-950/60 p-1 ring-1 ring-stone-800"
      role="radiogroup"
      aria-label={label}
    >
      {choices.map((choice) => (
        <button
          key={choice.value}
          type="button"
          role="radio"
          aria-checked={value === choice.value}
          onClick={() => onChange(choice.value)}
          className={clsx(
            "flex items-center justify-center gap-2 rounded-md py-1.5 text-sm transition-colors",
            value === choice.value ? "bg-stone-700 text-stone-50" : "text-stone-400 hover:text-stone-200",
          )}
        >
          {swatches && <ColorSwatch color={choice.value as Color | "random"} />}
          {choice.label}
        </button>
      ))}
    </div>
  );
}

function ColorSwatch({ color }: { color: Color | "random" }) {
  if (color === "random") {
    return (
      <span className="h-3 w-3 rounded-full bg-[linear-gradient(90deg,var(--color-stone-100)_50%,var(--color-stone-800)_50%)] ring-1 ring-stone-500" />
    );
  }
  return (
    <span
      className={clsx(
        "h-3 w-3 rounded-full ring-1 ring-stone-500",
        color === "white" ? "bg-stone-100" : "bg-stone-800",
      )}
    />
  );
}

function JoinCard() {
  const joinRoom = useStore((state) => state.joinRoom);
  const welcomed = useStore((state) => state.welcomed);
  const pendingJoin = useStore((state) => state.pendingJoin);
  const [input, setInput] = useState("");

  const code = normalizeRoomCode(input);

  const submit = (event: FormEvent) => {
    event.preventDefault();
    if (code) {
      joinRoom(code, "player");
    }
  };

  return (
    <Card className="p-5">
      <CardTitle icon={<Play className="h-5 w-5" />} title="Join a game" subtitle="Enter the code you received." />
      <form onSubmit={submit} className="space-y-3">
        <Input
          value={input}
          onChange={(event) => setInput(event.target.value.toUpperCase())}
          placeholder="K7MQ2X"
          maxLength={6}
          autoComplete="off"
          spellCheck={false}
          aria-label="Invitation code"
          className="h-12 text-center font-mono text-xl tracking-[0.4em] uppercase"
        />
        <div className="grid grid-cols-2 gap-2">
          <Button type="submit" variant="primary" disabled={!code || !welcomed || pendingJoin !== null}>
            <Play className="h-4 w-4" />
            Play
          </Button>
          <Button
            disabled={!code || !welcomed || pendingJoin !== null}
            onClick={() => code && joinRoom(code, "spectator")}
          >
            <Eye className="h-4 w-4" />
            Watch
          </Button>
        </div>
      </form>
    </Card>
  );
}

function AiCard() {
  const createRoom = useStore((state) => state.createRoom);
  const welcomed = useStore((state) => state.welcomed);
  const [color, setColor] = useState<Color | "random">("white");
  const [level, setLevel] = useState<EngineLevel>("medium");

  return (
    <Card className="p-5">
      <CardTitle icon={<Bot className="h-5 w-5" />} title="Play the engine" subtitle="A game against the computer." />
      <ChoiceGroup label="Engine level" value={level} onChange={setLevel} choices={LEVEL_CHOICES} />
      <ChoiceGroup
        label="Your color against the engine"
        value={color}
        onChange={setColor}
        choices={COLOR_CHOICES}
        swatches
      />
      <Button size="lg" className="w-full" disabled={!welcomed} onClick={() => createRoom(color, level)}>
        Play the engine
      </Button>
    </Card>
  );
}
