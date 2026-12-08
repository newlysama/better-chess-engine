import { Check, Copy, Eye, Link2 } from "lucide-react";
import { useState } from "react";

import { invitationLink } from "../lib/route";
import { Button } from "./ui";

/**
 * Shown while waiting for the opponent : the code and the links to share.
 */
export function InvitePanel({ code }: { code: string }) {
  return (
    <div className="space-y-4">
      <div>
        <p className="text-sm text-stone-400">Send this code to your opponent</p>
        <div className="mt-2 flex items-center gap-2">
          <span className="flex-1 rounded-lg bg-stone-950/60 py-2.5 text-center font-mono text-3xl font-semibold tracking-[0.3em] text-amber-300 ring-1 ring-stone-800">
            {code}
          </span>
          <CopyButton text={code} label="Copy the code" icon={<Copy className="h-4 w-4" />} iconOnly />
        </div>
      </div>
      <div className="grid gap-2">
        <CopyButton
          text={invitationLink(code, false)}
          label="Copy the invitation link"
          icon={<Link2 className="h-4 w-4" />}
        />
        <CopyButton
          text={invitationLink(code, true)}
          label="Copy the spectator link"
          icon={<Eye className="h-4 w-4" />}
        />
      </div>
      <p className="flex items-center gap-2 text-sm text-stone-400">
        <span className="h-2 w-2 animate-pulse rounded-full bg-amber-400" />
        The game starts as soon as your opponent joins.
      </p>
    </div>
  );
}

function CopyButton({
  text,
  label,
  icon,
  iconOnly = false,
}: {
  text: string;
  label: string;
  icon: React.ReactNode;
  iconOnly?: boolean;
}) {
  const [copied, setCopied] = useState(false);

  const copy = async () => {
    try {
      await navigator.clipboard.writeText(text);
      setCopied(true);
      setTimeout(() => setCopied(false), 1500);
    } catch {
      // Clipboard unavailable (insecure context) : the code stays visible
    }
  };

  const content = copied ? <Check className="h-4 w-4 text-emerald-400" /> : icon;
  return (
    <Button
      size={iconOnly ? "lg" : "md"}
      aria-label={label}
      title={label}
      onClick={copy}
      className={iconOnly ? "w-12 px-0" : "justify-start"}
    >
      {content}
      {!iconOnly && (copied ? "Copied" : label)}
    </Button>
  );
}
