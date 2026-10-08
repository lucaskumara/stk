export type FieldDef =
  | { key: string; label: string; type: "text"; default: string; maxLength?: number }
  | { key: string; label: string; type: "number"; default: number; min: number; max: number; step?: number }
  | { key: string; label: string; type: "color"; default: string }
  | { key: string; label: string; type: "select"; default: string; options: { value: string; label: string }[] };

export type OverlayConfig = Record<string, string | number>;

/** Serializable description of an overlay. Safe to pass to client components. */
export type OverlayMeta = {
  slug: string;
  name: string;
  description: string;
  category: "Timers" | "Alerts" | "Chat" | "Labels" | "Goals";
  /** Recommended OBS browser-source size, in pixels. */
  size: { width: number; height: number };
  fields: FieldDef[];
};
