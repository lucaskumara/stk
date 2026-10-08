"use client";

import { useEffect, useState } from "react";
import { overlayComponents } from "@/overlays/components";
import type { OverlayConfig } from "@/overlays/types";

const POLL_MS = 3000;

/** Renders a saved overlay and picks up edits from the dashboard by polling. */
export default function LiveOverlay({
  id,
  type,
  initialConfig,
  updatedAt,
}: {
  id: string;
  type: string;
  initialConfig: OverlayConfig;
  updatedAt: string;
}) {
  const [state, setState] = useState({ config: initialConfig, updatedAt });

  useEffect(() => {
    let cancelled = false;
    const poll = async () => {
      try {
        const res = await fetch(`/api/overlays/${id}`, { cache: "no-store" });
        if (!res.ok) return;
        const data: { config: OverlayConfig; updatedAt: string } = await res.json();
        if (!cancelled) {
          setState((prev) =>
            prev.updatedAt === data.updatedAt ? prev : { config: data.config, updatedAt: data.updatedAt },
          );
        }
      } catch {
        // Keep showing the last config if the server is briefly unreachable.
      }
    };
    const timer = setInterval(poll, POLL_MS);
    return () => {
      cancelled = true;
      clearInterval(timer);
    };
  }, [id]);

  const Component = overlayComponents[type];
  return Component ? <Component config={state.config} /> : null;
}
