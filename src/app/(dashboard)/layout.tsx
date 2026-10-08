import Link from "next/link";
import SidebarNav from "@/components/SidebarNav";

export default function DashboardLayout({ children }: Readonly<{ children: React.ReactNode }>) {
  return (
    <div className="flex min-h-screen flex-col bg-zinc-950 text-zinc-100 md:flex-row">
      <aside className="flex shrink-0 flex-col gap-6 border-b border-zinc-800 bg-zinc-950 p-4 md:sticky md:top-0 md:h-screen md:w-60 md:border-r md:border-b-0">
        <Link href="/overlays" className="px-3 text-lg font-bold tracking-tight">
          Streamer<span className="text-violet-400">Toolkit</span>
        </Link>
        <SidebarNav />
      </aside>
      <main className="min-w-0 flex-1 px-4 py-8 md:px-10">{children}</main>
    </div>
  );
}
