import type { OverlayMeta } from "../types";

export const countdownMeta: OverlayMeta = {
  slug: "countdown",
  name: "Starting Soon Countdown",
  description: "A clean countdown timer for your starting-soon or BRB scene. Starts when the source loads and switches to a message at zero.",
  category: "Timers",
  size: { width: 800, height: 260 },
  fields: [
    { key: "title", label: "Title", type: "text", default: "Starting Soon", maxLength: 40 },
    { key: "minutes", label: "Minutes", type: "number", default: 5, min: 1, max: 180 },
    { key: "done", label: "Message at zero", type: "text", default: "We're live!", maxLength: 40 },
    { key: "accent", label: "Accent color", type: "color", default: "#8b5cf6" },
    { key: "text", label: "Text color", type: "color", default: "#ffffff" },
    {
      key: "style",
      label: "Style",
      type: "select",
      default: "card",
      options: [
        { value: "card", label: "Card" },
        { value: "minimal", label: "Minimal" },
      ],
    },
  ],
};
