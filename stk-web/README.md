# STK Web

The STK download page: one static page linking to each plugin's latest Windows release.

## Develop

Run these from the `stk-web` folder. Requires Node.js.

```powershell
npm install
npm run dev
```

The dev server runs at http://localhost:5180. `npm run check` type-checks.

## Release a plugin

Edit its entry in `src/plugins.ts`: set `version`, `windows` (the URL and size of the zip on its GitHub Release) and `releaseNotes`. Until `windows` is set, the page shows a disabled "Not released yet" button.

## Build

```powershell
npm run build
```

This writes the site to `dist/`.

## Deploy

Pushing to `main` with changes under `stk-web/` publishes the site to GitHub Pages at https://lucaskumara.github.io/stk/ (`.github/workflows/web.yml`). It can also be run by hand from the repo's Actions tab.
