import { mkdtemp, rm } from "node:fs/promises";
import { tmpdir } from "node:os";
import path from "node:path";
import { afterEach, beforeEach, describe, expect, it } from "vitest";
import { createOverlay, deleteOverlay, getSavedOverlay, listOverlays, updateOverlay } from "./store";

let dir: string;

beforeEach(async () => {
  dir = await mkdtemp(path.join(tmpdir(), "stk-store-"));
  process.env.DATA_DIR = dir;
});

afterEach(async () => {
  delete process.env.DATA_DIR;
  await rm(dir, { recursive: true, force: true });
});

describe("overlay store", () => {
  it("starts empty", async () => {
    expect(await listOverlays()).toEqual([]);
  });

  it("creates an overlay with the template's defaults", async () => {
    const created = await createOverlay("countdown");
    expect(created.name).toBe("Starting Soon Countdown");
    expect(created.config.minutes).toBe(5);
    expect(await getSavedOverlay(created.id)).toEqual(created);
  });

  it("rejects unknown overlay types", async () => {
    await expect(createOverlay("nope")).rejects.toThrow("Unknown overlay type");
  });

  it("validates config on update and keeps the old name when given a blank one", async () => {
    const created = await createOverlay("countdown");
    const updated = await updateOverlay(created.id, { name: "  ", config: { title: "BRB", minutes: "999", accent: "bad" } });
    expect(updated?.name).toBe("Starting Soon Countdown");
    expect(updated?.config).toMatchObject({ title: "BRB", minutes: 180, accent: "#8b5cf6" });
  });

  it("deletes overlays", async () => {
    const a = await createOverlay("countdown", "A");
    const b = await createOverlay("countdown", "B");
    await deleteOverlay(a.id);
    expect((await listOverlays()).map((o) => o.id)).toEqual([b.id]);
  });
});
