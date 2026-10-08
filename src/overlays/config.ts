import type { FieldDef, OverlayConfig, OverlayMeta } from "./types";

type RawParams = Record<string, string | string[] | undefined> | URLSearchParams;

const HEX_COLOR = /^#[0-9a-fA-F]{6}$/;

function read(params: RawParams, key: string): string | undefined {
  if (params instanceof URLSearchParams) return params.get(key) ?? undefined;
  const value = params[key];
  return Array.isArray(value) ? value[0] : value;
}

function parseField(field: FieldDef, raw: string | undefined): string | number {
  if (raw === undefined) return field.default;
  switch (field.type) {
    case "text":
      return raw.slice(0, field.maxLength ?? 120);
    case "number": {
      const n = Number(raw);
      if (!Number.isFinite(n)) return field.default;
      return Math.min(field.max, Math.max(field.min, n));
    }
    case "color": {
      const hex = raw.startsWith("#") ? raw : `#${raw}`;
      return HEX_COLOR.test(hex) ? hex.toLowerCase() : field.default;
    }
    case "select":
      return field.options.some((o) => o.value === raw) ? raw : field.default;
  }
}

/** Reads an overlay's config from URL query params, falling back to defaults for missing or invalid values. */
export function parseConfig(meta: OverlayMeta, params: RawParams): OverlayConfig {
  return Object.fromEntries(meta.fields.map((f) => [f.key, parseField(f, read(params, f.key))]));
}

export function defaultConfig(meta: OverlayMeta): OverlayConfig {
  return Object.fromEntries(meta.fields.map((f) => [f.key, f.default]));
}

/** Builds the query string for an overlay URL, omitting values that match the defaults. */
export function toQueryString(meta: OverlayMeta, config: OverlayConfig): string {
  const params = new URLSearchParams();
  for (const f of meta.fields) {
    const value = config[f.key];
    if (value === undefined || value === "" || value === f.default) continue;
    params.set(f.key, f.type === "color" ? String(value).replace(/^#/, "") : String(value));
  }
  const qs = params.toString();
  return qs ? `?${qs}` : "";
}

/** Validates a stored or submitted config object, filling in defaults for anything missing or invalid. */
export function normalizeConfig(meta: OverlayMeta, raw: Record<string, unknown>): OverlayConfig {
  const params: Record<string, string> = {};
  for (const [key, value] of Object.entries(raw)) {
    if (typeof value === "string" || typeof value === "number") params[key] = String(value);
  }
  return parseConfig(meta, params);
}
