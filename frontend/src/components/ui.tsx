import clsx from "clsx";
import type { ButtonHTMLAttributes, HTMLAttributes } from "react";

type ButtonVariant = "primary" | "secondary" | "ghost" | "danger";
type ButtonSize = "sm" | "md" | "lg";

const VARIANTS: Record<ButtonVariant, string> = {
  primary: "bg-amber-400 text-stone-950 hover:bg-amber-300 shadow-sm shadow-amber-950/40",
  secondary: "bg-stone-800 text-stone-100 hover:bg-stone-700 ring-1 ring-inset ring-stone-700",
  ghost: "text-stone-300 hover:bg-stone-800/70 hover:text-stone-100",
  danger: "bg-red-500/10 text-red-300 ring-1 ring-inset ring-red-500/30 hover:bg-red-500/20",
};

const SIZES: Record<ButtonSize, string> = {
  sm: "h-8 px-3 text-sm gap-1.5",
  md: "h-10 px-4 text-sm gap-2",
  lg: "h-12 px-5 text-base gap-2",
};

export function Button({
  variant = "secondary",
  size = "md",
  className,
  type = "button",
  ...props
}: ButtonHTMLAttributes<HTMLButtonElement> & { variant?: ButtonVariant; size?: ButtonSize }) {
  return (
    <button
      type={type}
      className={clsx(
        "inline-flex items-center justify-center rounded-lg font-medium whitespace-nowrap transition-colors",
        "focus-visible:outline-2 focus-visible:outline-offset-2 focus-visible:outline-amber-400",
        "disabled:pointer-events-none disabled:opacity-40",
        VARIANTS[variant],
        SIZES[size],
        className,
      )}
      {...props}
    />
  );
}

export function Card({ className, ...props }: HTMLAttributes<HTMLDivElement>) {
  return (
    <div
      className={clsx(
        "rounded-2xl bg-stone-900/70 ring-1 ring-stone-800 backdrop-blur-sm shadow-xl shadow-black/20",
        className,
      )}
      {...props}
    />
  );
}

export function Input({ className, ...props }: React.InputHTMLAttributes<HTMLInputElement>) {
  return (
    <input
      className={clsx(
        "h-10 w-full rounded-lg bg-stone-950/60 px-3 text-sm text-stone-100 ring-1 ring-inset ring-stone-700",
        "placeholder:text-stone-500 focus:ring-2 focus:ring-amber-400 focus:outline-none",
        className,
      )}
      {...props}
    />
  );
}
