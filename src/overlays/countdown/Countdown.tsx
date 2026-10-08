"use client";

import { useEffect, useState } from "react";
import type { OverlayConfig } from "../types";

function format(totalSeconds: number): string {
  const h = Math.floor(totalSeconds / 3600);
  const m = Math.floor((totalSeconds % 3600) / 60);
  const s = totalSeconds % 60;
  const pad = (n: number) => String(n).padStart(2, "0");
  return h > 0 ? `${h}:${pad(m)}:${pad(s)}` : `${pad(m)}:${pad(s)}`;
}

export default function Countdown({ config }: { config: OverlayConfig }) {
  const minutes = Number(config.minutes);
  const accent = String(config.accent);
  const text = String(config.text);
  const isCard = config.style === "card";

  const [remaining, setRemaining] = useState(minutes * 60);

  useEffect(() => {
    const end = Date.now() + minutes * 60_000;
    const tick = () => setRemaining(Math.max(0, Math.ceil((end - Date.now()) / 1000)));
    const id = setInterval(tick, 250);
    return () => clearInterval(id);
  }, [minutes]);

  const done = remaining === 0;

  return (
    <div className="flex h-screen w-screen items-center justify-center" style={{ color: text }}>
      <div
        className="flex flex-col items-center gap-2 px-14 py-8"
        style={
          isCard
            ? {
                background: "rgba(10, 10, 15, 0.82)",
                borderRadius: 24,
                borderTop: `6px solid ${accent}`,
                boxShadow: `0 0 48px ${accent}55`,
              }
            : { textShadow: "0 2px 12px rgba(0,0,0,0.8)" }
        }
      >
        <div className="text-2xl font-semibold uppercase tracking-[0.3em]" style={{ color: accent }}>
          {config.title}
        </div>
        <div className={`font-bold leading-none ${done ? "text-6xl" : "font-mono text-8xl tabular-nums"}`}>
          {done ? config.done : format(remaining)}
        </div>
      </div>
    </div>
  );
}
