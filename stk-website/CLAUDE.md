# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working in this folder of the `stk` monorepo. Paths and commands below are relative to `stk-website/`.

## What this is

`stk-website` is the STK website: a static Svelte 5 + Vite site with a download link for each plugin and a chat overlay maker, plus one small Cloudflare Worker (`worker/`) that calls YouTube. No router, no database, no analytics.

## Commands

```powershell
npm install
npm run dev     # http://localhost:5180 (`web` in the root .claude/launch.json)
npm run dev:server  # the Worker on port 8787; `npm run dev` passes /api to it, and only YouTube chat needs it
npm run check   # svelte-check, which also checks worker/
npm test        # tests/*.test.ts with Node's test runner
npm run build   # static site in dist/ (git-ignored)
```

`tests/plugins.test.ts` checks how `plugins.ts` picks each download, with a module hook standing in for `virtual:releases`. `tests/pages.test.ts` renders the pages to HTML through Vite, for wording and layout order; nothing tests clicks or drags, so try those in the browser. Pushing to main with changes under `stk-website/`, or publishing a release, runs `.github/workflows/web.yml` at the repo root, which type-checks, tests and builds, then `wrangler deploy` publishes `dist/` and the Worker to Cloudflare (`wrangler.jsonc`). The site is https://stk.lucaskumara.workers.dev/; the YouTube key only accepts that address, so change both the key's restriction in Google Cloud and `SITE` in `worker/youtube.ts` if it moves. Deploying needs the repo secrets `CLOUDFLARE_API_TOKEN`, `CLOUDFLARE_ACCOUNT_ID` and `YOUTUBE_API_KEY`. Stay on Cloudflare's free plan: the pages are unlimited, the Worker gets 100,000 requests a day.

## Layout

- `vite.config.ts`: the `githubReleases` plugin fetches the repo's published releases (GitHub API, with `GITHUB_TOKEN` when set) when the site builds or the dev server starts, and serves them as `virtual:releases` (typed in `src/releases.d.ts`). A failed fetch fails `npm run build` but only warns in dev. Visitors' browsers never call GitHub.
- `src/plugins.ts`: the plugins listed (name, description, tag prefix) and, for each, its newest release with a `.zip` link. Release tags are `multistream-v…` and `chat-v…`.
- `src/App.svelte`: header (with the GitHub link), intro, plugin list, tools list, install steps, footer. Header and footer are in `src/lib/`, shared with the overlay builder.
- `src/lib/PluginRow.svelte`, `src/lib/PlatformLogos.svelte`: one row per plugin and its platform logos. The marks are in `src/lib/PlatformIcon.svelte`, also used on chat lines (the same as the docks' `Logo.svelte`; copied, since projects don't share files).

## Overlays

`overlays/index.html` builds a link; `overlays/chat/index.html` is the overlay that link opens in an OBS Browser source. Each is its own Vite entry (listed in `vite.config.ts`). The whole config is in the link's query string (`src/lib/overlay/config.ts`), and `ChatBox.svelte` draws both the overlay and the builder's preview. The preview shows sample chatters or the added channels' real chat; both pages connect through `connectChannels` in `connect.ts`, and the preview stops it when hidden or switched back, because live YouTube chat spends the shared quota. Dragging the preview's corner sets the overlay's width and height (`draggedSize` in `config.ts`). A channel is added only after `lookup.ts` finds it (Twitch: ROOMSTATE after joining; Kick: its channel lookup).

The overlay page loads `fonts.css` but not `app.css`, whose background would cover the stream, so the color variables don't exist there: write colors out in `ChatOverlay.svelte` and `ChatBox.svelte`.

The overlay is the one page that shows chat from other origins, from the streamer's own OBS (the builder also asks them whether a channel exists): Twitch IRC over a websocket (anonymous), and Kick's channel lookup plus Pusher socket, both undocumented, so check `kick.ts` first if Kick chat stops. Kick sends its role badges without images, so `kick-badges.ts` draws them; the order and the limit of four copy Kick's own chat. YouTube chat uses its official Data API (`youtube.ts`), because YouTube refuses its own chat endpoints to other sites. That API sends roles but no badge images, so `youtube-badges.ts` holds the icons of YouTube's own live chat page (every member gets its standard icon, not the channel's own art), and the owner gets a highlighted name, as on YouTube. The API needs a key, which must never reach the browser: the pages ask the Worker (`/api/youtube/…`), which adds `YOUTUBE_API_KEY` and passes chat back as it arrives. The key comes from the git-ignored `.env` locally and from the repo secret of the same name when deploying; `tests/worker.test.ts` fails if anything in `src/` could hold it. Everyone shares its quota: 10,000 units a day, 5 per 10-second streaming connection, so the Worker answers only the site's own pages and limits each visitor (`VISITOR_LIMIT`). Twitch channels' own subscriber and bits badge art needs a registered app, so only the global badges are drawn. Parsing lives in plain files under `src/lib/overlay/`, tested by `tests/overlay.test.ts`.

## Legal pages

`privacy/index.html` and `terms/index.html` show the pages in `src/legal/`, linked from every footer. They cover the site, the overlay and both plugins, and YouTube's API rules require them. Keep them true: update the text and its date when any of these starts storing something or contacts a new service.

## Design

The design is on a Claude Design canvas (https://claude.ai/artifact/1fVLEAJyonA3ZxabUqjynq) and follows the STK Plugins design system (https://claude.ai/artifact/HvLeiEV9bcg6fmEgpDNbAo): its colors, fonts and primary button, with no accent color. Where a web page differs from a dock: body text is 15px (docks cap at 13px) and the page is one 720px column (the overlay builder widens it to 1100px: two equal columns with a line between them, the preview on the left with the overlay link in a fixed-size strip above it, the options on the right).

- Windows only for now. Add macOS and Linux downloads when those builds exist.
- Fonts are self-hosted from `@fontsource`, as in the docks; nothing but the chat overlay and its builder loads from other origins.
- Keep the footer's "not affiliated" line while the page shows platform logos.
