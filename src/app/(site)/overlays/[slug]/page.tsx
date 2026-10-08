import type { Metadata } from "next";
import { notFound } from "next/navigation";
import OverlayConfigurator from "@/components/OverlayConfigurator";
import { getOverlay, overlays } from "@/overlays/registry";

type Props = { params: Promise<{ slug: string }> };

export function generateStaticParams() {
  return overlays.map((o) => ({ slug: o.slug }));
}

export async function generateMetadata({ params }: Props): Promise<Metadata> {
  const overlay = getOverlay((await params).slug);
  return { title: overlay ? `${overlay.name} · Streamer Toolkit` : "Overlay not found" };
}

export default async function OverlayDetailPage({ params }: Props) {
  const overlay = getOverlay((await params).slug);
  if (!overlay) notFound();

  return (
    <div className="flex flex-col gap-8">
      <div>
        <span className="text-sm text-violet-400">{overlay.category}</span>
        <h1 className="text-3xl font-bold">{overlay.name}</h1>
        <p className="mt-2 max-w-2xl text-zinc-400">{overlay.description}</p>
      </div>
      <OverlayConfigurator meta={overlay} />
    </div>
  );
}
