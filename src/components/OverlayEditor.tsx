"use client";

import { useEffect, useState, useTransition } from "react";
import { deleteOverlayAction, saveOverlayAction } from "@/app/actions";
import type { SavedOverlay } from "@/lib/store";
import { toQueryString } from "@/overlays/config";
import type { FieldDef, OverlayConfig, OverlayMeta } from "@/overlays/types";
import CopyButton from "./CopyButton";
import { useOrigin } from "./useOrigin";

const inputClass =
  "w-full rounded-md border border-zinc-700 bg-zinc-950 px-3 py-2 text-sm focus:border-violet-500 focus:outline-none";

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
  const id = `field-${field.key}`;
  let input: React.ReactNode;
  switch (field.type) {
    case "text":
      input = (
        <input id={id} className={inputClass} value={value} maxLength={field.maxLength} onChange={(e) => onChange(e.target.value)} />
      );
      break;
    case "number":
      input = (
        <input
          id={id}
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
          id={id}
          className="h-10 w-20 cursor-pointer rounded-md border border-zinc-700 bg-zinc-950"
          type="color"
          value={String(value)}
          onChange={(e) => onChange(e.target.value)}
        />
      );
      break;
    case "select":
      input = (
        <select id={id} className={inputClass} value={value} onChange={(e) => onChange(e.target.value)}>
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
    <div className="flex flex-col gap-1.5">
      <label htmlFor={id} className="text-sm text-zinc-300">
        {field.label}
      </label>
      {input}
    </div>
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

export default function OverlayEditor({ overlay, meta }: { overlay: SavedOverlay; meta: OverlayMeta }) {
  const [name, setName] = useState(overlay.name);
  const [config, setConfig] = useState<OverlayConfig>(overlay.config);
  const [confirmDelete, setConfirmDelete] = useState(false);
  const [saving, startSaving] = useTransition();
  const [deleting, startDeleting] = useTransition();
  const origin = useOrigin();

  const dirty = name !== overlay.name || JSON.stringify(config) !== JSON.stringify(overlay.config);
  const previewSrc = useDebounced(`/preview/${meta.slug}${toQueryString(meta, config)}`, 400);
  const obsPath = `/o/${overlay.id}`;

  function save() {
    startSaving(async () => {
      await saveOverlayAction(overlay.id, name, config);
    });
  }

  return (
    <div className="flex flex-col gap-6">
      <div className="flex flex-wrap items-center justify-between gap-4">
        <div className="flex min-w-0 flex-1 flex-col gap-1">
          <label htmlFor="overlay-name" className="text-xs uppercase tracking-wide text-zinc-500">
            {meta.name}
          </label>
          <input
            id="overlay-name"
            value={name}
            maxLength={60}
            onChange={(e) => setName(e.target.value)}
            className="w-full max-w-md rounded-md border border-transparent bg-transparent px-2 py-1 -ml-2 text-2xl font-bold hover:border-zinc-800 focus:border-violet-500 focus:outline-none"
          />
        </div>
        <div className="flex items-center gap-3">
          <span className="text-sm text-zinc-500" aria-live="polite">
            {saving ? "Saving…" : dirty ? "Unsaved changes" : "All changes saved"}
          </span>
          <button
            type="button"
            onClick={save}
            disabled={!dirty || saving}
            className="rounded-md bg-violet-600 px-4 py-2 text-sm font-semibold text-white hover:bg-violet-500 disabled:cursor-not-allowed disabled:opacity-40"
          >
            Save
          </button>
        </div>
      </div>

      <div className="grid gap-8 lg:grid-cols-[320px_1fr]">
        <form
          className="flex flex-col gap-4 rounded-xl border border-zinc-800 bg-zinc-900 p-5"
          onSubmit={(e) => {
            e.preventDefault();
            if (dirty) save();
          }}
        >
          <h2 className="text-sm font-semibold uppercase tracking-wide text-zinc-400">Settings</h2>
          {meta.fields.map((field) => (
            <Field
              key={field.key}
              field={field}
              value={config[field.key]}
              onChange={(value) => setConfig((c) => ({ ...c, [field.key]: value }))}
            />
          ))}
        </form>

        <div className="flex min-w-0 flex-col gap-6">
          <Preview src={previewSrc} meta={meta} />

          <section className="flex flex-col gap-3 rounded-xl border border-zinc-800 bg-zinc-900 p-5">
            <h2 className="text-sm font-semibold uppercase tracking-wide text-zinc-400">Add to OBS</h2>
            <div className="flex gap-2">
              <input
                readOnly
                value={`${origin}${obsPath}`}
                aria-label="OBS browser source URL"
                className="min-w-0 flex-1 rounded-md border border-zinc-700 bg-zinc-950 px-3 py-2 font-mono text-sm"
                onFocus={(e) => e.target.select()}
              />
              <CopyButton
                path={obsPath}
                className="rounded-md bg-zinc-100 px-4 py-2 text-sm font-semibold text-zinc-900 hover:bg-white"
              />
            </div>
            <ol className="list-decimal space-y-1 pl-5 text-sm text-zinc-400">
              <li>
                In OBS, add a new <strong className="text-zinc-200">Browser</strong> source and paste the URL.
              </li>
              <li>
                Set width to <strong className="text-zinc-200">{meta.size.width}</strong> and height to{" "}
                <strong className="text-zinc-200">{meta.size.height}</strong>.
              </li>
              <li>Saved changes appear in OBS within a few seconds. No need to re-add the source.</li>
            </ol>
          </section>

          <section className="flex flex-wrap items-center justify-between gap-3 rounded-xl border border-red-950 p-5">
            <div>
              <h2 className="text-sm font-semibold">Delete overlay</h2>
              <p className="text-sm text-zinc-400">Its OBS link will stop working.</p>
            </div>
            {confirmDelete ? (
              <div className="flex gap-2">
                <button
                  type="button"
                  onClick={() => setConfirmDelete(false)}
                  className="rounded-md border border-zinc-700 px-3 py-2 text-sm hover:border-zinc-500"
                >
                  Cancel
                </button>
                <button
                  type="button"
                  disabled={deleting}
                  onClick={() => startDeleting(() => deleteOverlayAction(overlay.id))}
                  className="rounded-md bg-red-600 px-3 py-2 text-sm font-semibold text-white hover:bg-red-500 disabled:opacity-50"
                >
                  {deleting ? "Deleting…" : "Yes, delete"}
                </button>
              </div>
            ) : (
              <button
                type="button"
                onClick={() => setConfirmDelete(true)}
                className="rounded-md border border-red-900 px-3 py-2 text-sm text-red-400 hover:border-red-700"
              >
                Delete
              </button>
            )}
          </section>
        </div>
      </div>
    </div>
  );
}
