import Link from "next/link";

export default function Home() {
  return (
    <section className="flex flex-col items-start gap-6 py-16">
      <h1 className="max-w-2xl text-5xl font-bold tracking-tight">
        Quality tools to level up your stream.
      </h1>
      <p className="max-w-xl text-lg text-zinc-400">
        Pick an overlay, customize it, and paste the link into OBS as a browser source. No account
        needed.
      </p>
      <Link
        href="/overlays"
        className="rounded-lg bg-violet-600 px-5 py-3 font-semibold text-white hover:bg-violet-500"
      >
        Browse overlays
      </Link>
    </section>
  );
}
