import type { Badge } from './messages.ts';

/** A badge drawn here, for platforms that send no image. `shapes` is SVG on a square canvas. */
export function drawnBadge(label: string, shapes: string, canvasSize: number): Badge {
  const svg = `<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 ${canvasSize} ${canvasSize}" width="64" height="64">${shapes}</svg>`;
  return { label, url: `data:image/svg+xml,${encodeURIComponent(svg)}` };
}
