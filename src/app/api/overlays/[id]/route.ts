import { getSavedOverlay } from "@/lib/store";

export const dynamic = "force-dynamic";

/** Polled by the OBS browser source so saved edits show up without re-adding the source. */
export async function GET(_req: Request, { params }: { params: Promise<{ id: string }> }) {
  const overlay = await getSavedOverlay((await params).id);
  if (!overlay) return Response.json({ error: "Overlay not found" }, { status: 404 });
  return Response.json({ type: overlay.type, config: overlay.config, updatedAt: overlay.updatedAt });
}
