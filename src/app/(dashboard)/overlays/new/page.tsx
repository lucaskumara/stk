import type { Metadata } from "next";
import { createOverlayAction } from "@/app/actions";
import { overlays } from "@/overlays/registry";

export const metadata: Metadata = { title: "Overlay library · Streamer Toolkit" };

export default function OverlayLibraryPage() {
  return (
    <div className="flex flex-col gap-6">
      <div>
        <h1 className="text-2xl font-bold">Overlay library</h1>
        <p className="mt-1 text-sm text-zinc-400">Pick a template to add it to your overlays. You can customize it next.</p>
      </div>
      <ul className="grid gap-4 sm:grid-cols-2 xl:grid-cols-3">
        {overlays.map((o) => (
          <li key={o.slug} className="flex flex-col gap-3 rounded-xl border border-zinc-800 bg-zinc-900 p-5">
            <span className="w-fit rounded-full bg-zinc-800 px-2.5 py-0.5 text-xs text-zinc-300">{o.category}</span>
            <h2 className="text-lg font-semibold">{o.name}</h2>
            <p className="flex-1 text-sm text-zinc-400">{o.description}</p>
            <form action={createOverlayAction.bind(null, o.slug)}>
              <button
                type="submit"
                className="rounded-md bg-violet-600 px-4 py-2 text-sm font-semibold text-white hover:bg-violet-500"
              >
                Add to my overlays
              </button>
            </form>
          </li>
        ))}
      </ul>
    </div>
  );
}
