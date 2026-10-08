import { randomUUID } from "node:crypto";
import { mkdir, readFile, rename, writeFile } from "node:fs/promises";
import path from "node:path";
import { defaultConfig, normalizeConfig } from "@/overlays/config";
import { getOverlay } from "@/overlays/registry";
import type { OverlayConfig } from "@/overlays/types";

/** An overlay the streamer has created from one of the templates in the registry. */
export type SavedOverlay = {
  id: string;
  name: string;
  /** Template slug from the overlay registry. */
  type: string;
  config: OverlayConfig;
  createdAt: string;
  updatedAt: string;
};

// Single-user JSON file store. Swap for a real database once there are accounts.
function dataFile(): string {
  return path.join(process.env.DATA_DIR ?? path.join(process.cwd(), "data"), "overlays.json");
}

async function readAll(): Promise<SavedOverlay[]> {
  try {
    return JSON.parse(await readFile(dataFile(), "utf8")) as SavedOverlay[];
  } catch (err) {
    if ((err as NodeJS.ErrnoException).code === "ENOENT") return [];
    throw err;
  }
}

async function writeAll(overlays: SavedOverlay[]): Promise<void> {
  const file = dataFile();
  await mkdir(path.dirname(file), { recursive: true });
  const tmp = `${file}.${randomUUID()}.tmp`;
  await writeFile(tmp, JSON.stringify(overlays, null, 2));
  await rename(tmp, file);
}

export async function listOverlays(): Promise<SavedOverlay[]> {
  const all = await readAll();
  return all.sort((a, b) => b.updatedAt.localeCompare(a.updatedAt));
}

export async function getSavedOverlay(id: string): Promise<SavedOverlay | undefined> {
  return (await readAll()).find((o) => o.id === id);
}

export async function createOverlay(type: string, name?: string): Promise<SavedOverlay> {
  const meta = getOverlay(type);
  if (!meta) throw new Error(`Unknown overlay type: ${type}`);
  const now = new Date().toISOString();
  const overlay: SavedOverlay = {
    id: randomUUID(),
    name: name?.trim() || meta.name,
    type,
    config: defaultConfig(meta),
    createdAt: now,
    updatedAt: now,
  };
  await writeAll([...(await readAll()), overlay]);
  return overlay;
}

export async function updateOverlay(
  id: string,
  changes: { name?: string; config?: Record<string, unknown> },
): Promise<SavedOverlay | undefined> {
  const all = await readAll();
  const existing = all.find((o) => o.id === id);
  const meta = existing && getOverlay(existing.type);
  if (!existing || !meta) return undefined;

  const updated: SavedOverlay = {
    ...existing,
    name: changes.name?.trim() || existing.name,
    config: changes.config ? normalizeConfig(meta, changes.config) : existing.config,
    updatedAt: new Date().toISOString(),
  };
  await writeAll(all.map((o) => (o.id === id ? updated : o)));
  return updated;
}

export async function deleteOverlay(id: string): Promise<void> {
  await writeAll((await readAll()).filter((o) => o.id !== id));
}
