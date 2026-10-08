import { notFound } from "next/navigation";
import LiveOverlay from "@/components/LiveOverlay";
import { getSavedOverlay } from "@/lib/store";

export const dynamic = "force-dynamic";
export const metadata = { robots: { index: false } };

/** The page OBS loads as a browser source for a saved overlay. */
export default async function SavedOverlayPage({ params }: { params: Promise<{ id: string }> }) {
  const overlay = await getSavedOverlay((await params).id);
  if (!overlay) notFound();

  return <LiveOverlay id={overlay.id} type={overlay.type} initialConfig={overlay.config} updatedAt={overlay.updatedAt} />;
}
