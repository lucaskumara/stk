"use client";

import Link from "next/link";
import { usePathname } from "next/navigation";

const items = [
  { href: "/overlays", label: "My overlays", match: (p: string) => p === "/overlays" || (p.startsWith("/overlays/") && p !== "/overlays/new") },
  { href: "/overlays/new", label: "Overlay library", match: (p: string) => p === "/overlays/new" },
];

export default function SidebarNav() {
  const pathname = usePathname();
  return (
    <nav className="flex flex-row gap-1 md:flex-col">
      {items.map((item) => {
        const active = item.match(pathname);
        return (
          <Link
            key={item.href}
            href={item.href}
            aria-current={active ? "page" : undefined}
            className={`rounded-md px-3 py-2 text-sm transition ${
              active ? "bg-zinc-800 font-medium text-white" : "text-zinc-400 hover:bg-zinc-900 hover:text-zinc-100"
            }`}
          >
            {item.label}
          </Link>
        );
      })}
    </nav>
  );
}
