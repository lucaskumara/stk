# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working in this folder of the `stk` monorepo. Paths and commands below are relative to `stk-web/`.

## What this is

`stk-web` is the STK website: one static Svelte 5 + Vite page with a download link for each plugin. No router, no backend, no analytics.

## Commands

```powershell
npm install
npm run dev     # http://localhost:5180 (`web` in the root .claude/launch.json)
npm run check   # svelte-check
npm run build   # static site in dist/ (git-ignored)
```

No automated tests. Pushing to main with changes under `stk-web/` runs `.github/workflows/web.yml` at the repo root, which type-checks, builds and publishes `dist/` to GitHub Pages (https://lucaskumara.github.io/stk/). Asset paths are relative (`base: './'`) because the site is served under `/stk/`.

## Layout

- `src/plugins.ts`: the plugins listed, with each one's version, download URL and size, and release notes link. Releasing a plugin means editing its entry here; nothing is fetched at runtime. Downloads point at the plugin's zip on its GitHub Release (`multistream-v…`, `chat-v…`).
- `src/App.svelte`: header, intro, plugin list, footer.
- `src/lib/PluginRow.svelte`, `src/lib/PlatformLogos.svelte`: one row per plugin and its platform logos (the same marks as the docks' `Logo.svelte`; copied, since projects don't share files).

## Design

The design is on a Claude Design canvas (https://claude.ai/artifact/CRXr2UGHSpT4KXXXdQfnRR) and follows the STK Plugins design system (https://claude.ai/artifact/HvLeiEV9bcg6fmEgpDNbAo): its colors, fonts and primary button, with no accent color. Where a web page differs from a dock: body text is 15px (docks cap at 13px) and the page is one 720px column.

- Windows only for now. Add macOS and Linux downloads when those builds exist.
- Fonts are self-hosted from `@fontsource`, as in the docks; the page loads nothing from other origins.
- Keep the footer's "not affiliated" line while the page shows platform logos.
