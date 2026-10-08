"use client";

import { useEffect, useState, useSyncExternalStore } from "react";
import { defaultConfig, toQueryString } from "@/overlays/config";
import type { FieldDef, OverlayConfig, OverlayMeta } from "@/overlays/types";

const noopSubscribe = () => () => {};

function useOrigin(): string {
  return useSyncExternalStore(noopSubscribe, () => window.location.origin, () => "");
}

/** Returns `value` once it has stopped changing for `ms`, so the preview doesn't reload on every keystroke. */
function useDebounced<T>(value: T, ms: number): T {
  const [debounced, setDebounced] = useState(value);
  useEffect(() => {
    const id = setTimeout(() => setDebounced(value), ms);
    return () => clearTimeout(id);
  }, [value, ms]);
  return debounced;
}

function Field({
  field,
  value,
  onChange,
}: {
  field: FieldDef;
  value: string | number;
  onChange: (value: string | number) => void;
}) {
  const inputClass =
    "w-full rounded-md border border-zinc-700 bg-zinc-950 px-3 py-2 text-sm focus:border-violet-500 focus:outline-none";

  let input: React.ReactNode;
  switch (field.type) {
    case "text":
      input = (
        <input
          className={inputClass}
          value={value}
          maxLength={field.maxLength}
          onChange={(e) => onChange(e.target.value)}
        />
      );
      break;
    case "number":
      input = (
        <input
          className={inputClass}
          type="number"
          value={value}
          min={field.min}
          max={field.max}
          step={field.step ?? 1}
          onChange={(e) => onChange(e.target.value === "" ? "" : Number(e.target.value))}
        />
      );
      break;
    case "color":
      input = (
        <input
          className="h-10 w-20 cursor-pointer rounded-md border border-zinc-700 bg-zinc-950"
          type="color"
          value={String(value)}
          onChange={(e) => onChange(e.target.value)}
        />
      );
      break;
    case "select":
      input = (
        <select className={inputClass} value={value} onChange={(e) => onChange(e.target.value)}>
          {field.options.map((o) => (
            <option key={o.value} value={o.value}>
              {o.label}
            </option>
          ))}
        </select>
      );
      break;
  }

  return (
    <label className="flex flex-col gap-1.5">
      <span className="text-sm text-zinc-300">{field.label}</span>
      {input}
    </label>
  );
}

function Preview({ src, meta }: { src: string; meta: OverlayMeta }) {
  const [container, setContainer] = useState<HTMLDivElement | null>(null);
  const [scale, setScale] = useState(1);

  useEffect(() => {
    if (!container) return;
    const observer = new ResizeObserver(([entry]) => {
      setScale(Math.min(1, entry.contentRect.width / meta.size.width));
    });
    observer.observe(container);
    return () => observer.disconnect();
  }, [container, meta.size.width]);

  return (
    <div
      ref={setContainer}
      className="relative overflow-hidden rounded-xl border border-zinc-800 bg-[length:24px_24px] bg-[conic-gradient(#27272a_25%,#18181b_0_50%,#27272a_0_75%,#18181b_0)]"
      style={{ height: meta.size.height * scale }}
    >
      <iframe
        title="Overlay preview"
        src={src}
        width={meta.size.width}
        height={meta.size.height}
        className="absolute left-0 top-0 origin-top-left border-0"
        style={{ transform: `scale(${scale})`, colorScheme: "normal" }}
      />
    </div>
  );
}

export default function OverlayConfigurator({ meta }: { meta: OverlayMeta }) {
  const [config, setConfig] = useState<OverlayConfig>(() => defaultConfig(meta));
  const [copied, setCopied] = useState(false);
  const origin = useOrigin();

  const path = `/overlay/${meta.slug}${toQueryString(meta, config)}`;
  const previewPath = useDebounced(path, 400);
  const url = `${origin}${path}`;

  async function copy() {
    await navigator.clipboard.writeText(url);
    setCopied(true);
    setTimeout(() => setCopied(false), 1500);
  }

  return (
    <div className="grid gap-8 lg:grid-cols-[320px_1fr]">
      <form className="flex flex-col gap-4 rounded-xl border border-zinc-800 bg-zinc-900 p-5" onSubmit={(e) => e.preventDefault()}>
        {meta.fields.map((field) => (
          <Field
            key={field.key}
            field={field}
            value={config[field.key]}
            onChange={(value) => setConfig((c) => ({ ...c, [field.key]: value }))}
          />
        ))}
        <button
          type="button"
          className="text-left text-sm text-zinc-500 hover:text-zinc-300"
          onClick={() => setConfig(defaultConfig(meta))}
        >
          Reset to defaults
        </button>
      </form>

      <div className="flex min-w-0 flex-col gap-6">
        <Preview src={previewPath} meta={meta} />

        <div className="flex flex-col gap-2">
          <span className="text-sm text-zinc-300">Browser source URL</span>
          <div className="flex gap-2">
            <input
              readOnly
              value={url}
              aria-label="Browser source URL"
              className="min-w-0 flex-1 rounded-md border border-zinc-700 bg-zinc-950 px-3 py-2 font-mono text-sm"
              onFocus={(e) => e.target.select()}
            />
            <button
              type="button"
              onClick={copy}
              className="rounded-md bg-violet-600 px-4 py-2 text-sm font-semibold text-white hover:bg-violet-500"
            >
              {copied ? "Copied" : "Copy"}
            </button>
          </div>
        </div>

        <ol className="list-decimal space-y-1 pl-5 text-sm text-zinc-400">
          <li>In OBS, add a new <strong className="text-zinc-200">Browser</strong> source.</li>
          <li>Paste the URL above.</li>
          <li>
            Set width to <strong className="text-zinc-200">{meta.size.width}</strong> and height to{" "}
            <strong className="text-zinc-200">{meta.size.height}</strong>.
          </li>
        </ol>
      </div>
    </div>
  );
}
