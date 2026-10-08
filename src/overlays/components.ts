import type { ComponentType } from "react";
import Countdown from "./countdown/Countdown";
import type { OverlayConfig } from "./types";

/** Render components, keyed by overlay slug. Only imported by the overlay render route. */
export const overlayComponents: Record<string, ComponentType<{ config: OverlayConfig }>> = {
  countdown: Countdown,
};
