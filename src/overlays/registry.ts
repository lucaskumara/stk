import { countdownMeta } from "./countdown/meta";
import type { OverlayMeta } from "./types";

export const overlays: OverlayMeta[] = [countdownMeta];

export function getOverlay(slug: string): OverlayMeta | undefined {
  return overlays.find((o) => o.slug === slug);
}
