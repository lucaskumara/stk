import type { Metadata } from "next";
import Link from "next/link";
import { overlays } from "@/overlays/registry";

export const metadata: Metadata = { title: "Overlays · Streamer Toolkit" };

export default function OverlaysPage() {
  return (
    <div className="flex flex-col gap-8">
      <div>
        <h1 className="text-3xl font-bold">Overlays</h1>
        <p className="mt-2 text-zinc-400">Customize any overlay and add it to OBS as a browser source.</p>
      </div>
      <ul className="grid gap-6 sm:grid-cols-2 lg:grid-cols-3">
        {overlays.map((o) => (
          <li key={o.slug}>
            <Link
              href={`/overlays/${o.slug}`}
              className="flex h-full flex-col gap-3 rounded-xl border border-zinc-800 bg-zinc-900 p-5 transition hover:border-violet-500"
            >
              <span className="w-fit rounded-full bg-zinc-800 px-2.5 py-0.5 text-xs text-zinc-300">
                {o.category}
              </span>
              <h2 className="text-lg font-semibold">{o.name}</h2>
              <p className="text-sm text-zinc-400">{o.description}</p>
            </Link>
          </li>
        ))}
      </ul>
    </div>
  );
}
