import type { Metadata } from "next";
import Link from "next/link";
import { notFound } from "next/navigation";
import OverlayEditor from "@/components/OverlayEditor";
import { getSavedOverlay } from "@/lib/store";
import { getOverlay } from "@/overlays/registry";

type Props = { params: Promise<{ id: string }> };

export const dynamic = "force-dynamic";

export async function generateMetadata({ params }: Props): Promise<Metadata> {
  const overlay = await getSavedOverlay((await params).id);
  return { title: overlay ? `${overlay.name} · Streamer Toolkit` : "Overlay not found" };
}

export default async function EditOverlayPage({ params }: Props) {
  const overlay = await getSavedOverlay((await params).id);
  const meta = overlay && getOverlay(overlay.type);
  if (!overlay || !meta) notFound();

  return (
    <div className="flex flex-col gap-6">
      <Link href="/overlays" className="w-fit text-sm text-zinc-400 hover:text-zinc-100">
        ← My overlays
      </Link>
      <OverlayEditor key={overlay.updatedAt} overlay={overlay} meta={meta} />
    </div>
  );
}
