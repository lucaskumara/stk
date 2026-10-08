# Streamer Toolkit

Free, customizable tools for live streamers, starting with OBS overlays.

## How overlays work

Each overlay has two pages:

- `/overlays/<slug>`: the configurator. Pick options, see a live preview, copy the URL.
- `/overlay/<slug>?<options>`: the overlay itself on a transparent background. This is what you paste into an OBS **Browser** source.

All options live in the URL, so there's no account or database yet.

## Adding an overlay

1. Create `src/overlays/<slug>/meta.ts` with an `OverlayMeta` (name, category, recommended size, and the configurable `fields`).
2. Create `src/overlays/<slug>/<Name>.tsx`, a client component that takes `{ config }`.
3. Register the meta in `src/overlays/registry.ts` and the component in `src/overlays/components.ts`.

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
