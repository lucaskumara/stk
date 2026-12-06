# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working in this folder of the `stk` monorepo. Paths and commands below are relative to `stk-website/`.

## What this is

`stk-website` is the STK website: one static Svelte 5 + Vite page with a download link for each plugin. No router, no backend, no analytics.

## Commands

```powershell
npm install
npm run dev     # http://localhost:5180 (`web` in the root .claude/launch.json)
npm run check   # svelte-check
npm test        # tests/*.test.ts with Node's test runner
npm run build   # static site in dist/ (git-ignored)
```

`tests/plugins.test.ts` checks how `plugins.ts` picks each download, with a module hook standing in for `virtual:releases`. Pushing to main with changes under `stk-website/`, or publishing a release, runs `.github/workflows/web.yml` at the repo root, which type-checks, tests, builds and publishes `dist/` to GitHub Pages (https://lucaskumara.github.io/stk/). Asset paths are relative (`base: './'`) because the site is served under `/stk/`.

## Layout

- `vite.config.ts`: the `githubReleases` plugin fetches the repo's published releases (GitHub API, with `GITHUB_TOKEN` when set) when the site builds or the dev server starts, and serves them as `virtual:releases` (typed in `src/releases.d.ts`). A failed fetch fails `npm run build` but only warns in dev. Visitors' browsers never call GitHub.
- `src/plugins.ts`: the plugins listed (name, description, tag prefix) and, for each, its newest release with a `.zip` link. Release tags are `stk-v…` (the older `multistream-v…` and `chat-v…` releases are not listed).
- `src/App.svelte`: header (with the GitHub link), intro, plugin list, install steps, footer.
- `src/lib/PluginRow.svelte`, `src/lib/PlatformLogos.svelte`: one row per plugin and its platform logos (the same marks as the docks' `Logo.svelte`; copied, since projects don't share files).

## Design

The design is on a Claude Design canvas (https://claude.ai/artifact/CRXr2UGHSpT4KXXXdQfnRR) and follows the STK Plugins design system (https://claude.ai/artifact/HvLeiEV9bcg6fmEgpDNbAo): its colors, fonts and primary button, with no accent color. Where a web page differs from a dock: body text is 15px (docks cap at 13px) and the page is one 720px column.

- Windows only for now. Add macOS and Linux downloads when those builds exist.
- Fonts are self-hosted from `@fontsource`, as in the docks; the page loads nothing from other origins.
- Keep the footer's "not affiliated" line while the page shows platform logos.
