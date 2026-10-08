import Link from "next/link";

export default function SiteLayout({ children }: Readonly<{ children: React.ReactNode }>) {
  return (
    <div className="min-h-screen bg-zinc-950 text-zinc-100">
      <header className="border-b border-zinc-800">
        <nav className="mx-auto flex max-w-6xl items-center gap-8 px-6 py-4">
          <Link href="/" className="text-lg font-bold tracking-tight">
            Streamer<span className="text-violet-400">Toolkit</span>
          </Link>
          <Link href="/overlays" className="text-sm text-zinc-400 hover:text-zinc-100">
            Overlays
          </Link>
        </nav>
      </header>
      <main className="mx-auto max-w-6xl px-6 py-12">{children}</main>
    </div>
  );
}
