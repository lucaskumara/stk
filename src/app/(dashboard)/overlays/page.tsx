import type { Metadata } from "next";
import Link from "next/link";
import CopyButton from "@/components/CopyButton";
import { listOverlays } from "@/lib/store";
import { getOverlay } from "@/overlays/registry";

export const metadata: Metadata = { title: "My overlays · Streamer Toolkit" };
export const dynamic = "force-dynamic";

const dateFormat = new Intl.DateTimeFormat("en", { dateStyle: "medium", timeStyle: "short" });

export default async function MyOverlaysPage() {
  const overlays = await listOverlays();

  return (
    <div className="flex flex-col gap-6">
      <div className="flex flex-wrap items-end justify-between gap-4">
        <div>
          <h1 className="text-2xl font-bold">My overlays</h1>
          <p className="mt-1 text-sm text-zinc-400">
            Each overlay has its own OBS link. Edits you save show up in OBS within a few seconds.
          </p>
        </div>
        <Link
          href="/overlays/new"
          className="rounded-md bg-violet-600 px-4 py-2 text-sm font-semibold text-white hover:bg-violet-500"
        >
          New overlay
        </Link>
      </div>

      {overlays.length === 0 ? (
        <div className="flex flex-col items-center gap-3 rounded-xl border border-dashed border-zinc-800 px-6 py-16 text-center">
          <p className="font-medium">No overlays yet</p>
          <p className="max-w-sm text-sm text-zinc-400">
            Pick a template from the library, customize it, and add it to OBS as a browser source.
          </p>
          <Link href="/overlays/new" className="text-sm font-semibold text-violet-400 hover:text-violet-300">
            Browse the overlay library
          </Link>
        </div>
      ) : (
        <div className="overflow-x-auto rounded-xl border border-zinc-800">
          <table className="w-full text-left text-sm">
            <thead className="border-b border-zinc-800 bg-zinc-900 text-xs uppercase tracking-wide text-zinc-500">
              <tr>
                <th className="px-4 py-3 font-medium">Name</th>
                <th className="px-4 py-3 font-medium">Type</th>
                <th className="px-4 py-3 font-medium">Last edited</th>
                <th className="px-4 py-3" />
              </tr>
            </thead>
            <tbody className="divide-y divide-zinc-800">
              {overlays.map((o) => (
                <tr key={o.id} className="hover:bg-zinc-900/60">
                  <td className="px-4 py-3">
                    <Link href={`/overlays/${o.id}`} className="font-medium hover:text-violet-300">
                      {o.name}
                    </Link>
                  </td>
                  <td className="px-4 py-3 text-zinc-400">{getOverlay(o.type)?.name ?? o.type}</td>
                  <td className="whitespace-nowrap px-4 py-3 text-zinc-400 tabular-nums">
                    {dateFormat.format(new Date(o.updatedAt))}
                  </td>
                  <td className="px-4 py-3">
                    <div className="flex justify-end gap-2 whitespace-nowrap">
                      <CopyButton
                        path={`/o/${o.id}`}
                        label="Copy OBS link"
                        className="rounded-md border border-zinc-700 px-3 py-1.5 text-xs hover:border-zinc-500"
                      />
                      <Link
                        href={`/overlays/${o.id}`}
                        className="rounded-md border border-zinc-700 px-3 py-1.5 text-xs hover:border-zinc-500"
                      >
                        Edit
                      </Link>
                    </div>
                  </td>
                </tr>
              ))}
            </tbody>
          </table>
        </div>
      )}
    </div>
  );
}
