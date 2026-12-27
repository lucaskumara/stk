# STK Web

The STK site: a static download page linking to each plugin's latest Windows release, and a chat overlay maker at `/overlays/`.

## Develop

Run these from the `stk-website` folder. Requires Node.js.

```powershell
npm install
npm run dev
```

The dev server runs at http://localhost:5180. `npm run check` type-checks.

YouTube chat also needs the server code: put `YOUTUBE_API_KEY=<key>` in `.env` and run `npm run dev:server` in a second terminal.

## Release a plugin

Publish a GitHub Release tagged `multistream-v<version>` or `chat-v<version>` with the plugin's Windows `.zip` attached. Publishing it rebuilds the site, and that plugin's Download button then points at the new zip. Drafts and pre-releases are skipped. A plugin with no release shows "Not released yet".

## Build

```powershell
npm run build
```

This writes the site to `dist/`.

## Deploy

Pushing to `main` with changes under `stk-website/`, or publishing a release, publishes the site to Cloudflare at https://stk.streamtoolkit.workers.dev/ (`.github/workflows/web.yml`). It can also be run by hand from the repo's Actions tab.
