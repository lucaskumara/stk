import { notFound } from "next/navigation";
import { parseConfig } from "@/overlays/config";
import { overlayComponents } from "@/overlays/components";
import { getOverlay } from "@/overlays/registry";

type Props = {
  params: Promise<{ slug: string }>;
  searchParams: Promise<Record<string, string | string[] | undefined>>;
};

export const metadata = { robots: { index: false } };

/** The page OBS loads as a browser source. Renders only the overlay on a transparent background. */
export default async function OverlayRenderPage({ params, searchParams }: Props) {
  const { slug } = await params;
  const meta = getOverlay(slug);
  const Component = overlayComponents[slug];
  if (!meta || !Component) notFound();

  return <Component config={parseConfig(meta, await searchParams)} />;
}
