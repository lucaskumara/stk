# Streamer Toolkit

Free, customizable tools for live streamers, starting with OBS overlays.

## How it works

The site is a single-user dashboard (no accounts yet).

- `/overlays`: **My overlays**, the overlays you've created, each with its own OBS link.
- `/overlays/new`: **Overlay library**, the templates you can create overlays from.
- `/overlays/<id>`: the editor. Change settings with a live preview, then save.
- `/o/<id>`: the overlay itself on a transparent background. Paste this into an OBS **Browser** source. It polls for changes, so saved edits show up in OBS within a few seconds.
- `/preview/<template>?<settings>`: renders a template from query params. Used by the editor's unsaved preview.

Saved overlays live in `data/overlays.json` (set `DATA_DIR` to move it). This is a stand-in until there's a real database.

## Adding an overlay

1. Create `src/overlays/<slug>/meta.ts` with an `OverlayMeta` (name, category, recommended size, and the configurable `fields`).
2. Create `src/overlays/<slug>/<Name>.tsx`, a client component that takes `{ config }`.
3. Register the meta in `src/overlays/registry.ts` and the component in `src/overlays/components.ts`. It then shows up in the overlay library.

Field values are parsed and validated from the URL by `src/overlays/config.ts`, so components always get a complete config.

## Development

```bash
npm install
npm run dev        # http://localhost:3000
npm run lint
npm run typecheck
npm test
npm run build
```
