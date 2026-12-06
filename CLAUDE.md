# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

`stk` is a monorepo. Each project keeps to its own folder and does not reach into another's.

- `stk-plugin/`: the `stk` OBS Studio plugin (C++/Qt) with three docks: Multistream, Chat and Stream Manager. Read `stk-plugin/CLAUDE.md` before working on it.
- `stk-website/`: the download website (static Svelte + Vite page). Read `stk-website/CLAUDE.md` before working on it.

Each project is built on its own: run its commands from inside its folder. There is no root build.

```powershell
# The plugin (stk-plugin/): configure, build, then run its C++ checks
cmake --preset windows-x64
cmake --build --preset windows-x64 --config RelWithDebInfo
ctest --test-dir build_x64 -C RelWithDebInfo --output-on-failure

# Any web project (stk-plugin/dock-ui/ or stk-website/)
npm test
npm run check
npm run build
```

Tests:
- The plugin's C++ checks are one Qt-only program, `tests/plugin-tests.cpp`, built with the plugin and needing no OBS. To rebuild and run only it: `cmake --build build_x64 --config RelWithDebInfo --target stk-tests`, then `build_x64/RelWithDebInfo/stk-tests.exe`. It prints each failed check with its line. Logic it tests has to live in headers that need only Qt, not OBS.
- Web tests are `tests/*.test.ts`, run by Node's built-in test runner straight from TypeScript, with no extra packages. This needs Node 22.18 or newer. One file: `node --test tests/bridge.test.ts`; one test: add `--test-name-pattern "<name>"`. The tests sit outside `src/`, so `npm run check` doesn't type-check them.

CI: `.github/workflows/web.yml` is the only workflow (workflows have to live at the repo root). It checks, tests, builds and publishes `stk-website` to GitHub Pages: on pushes to main that touch `stk-website/` or the workflow, and again from main whenever a release is published, because the download links come from the releases. The plugin's tests run only locally.

Plugin release tags are `stk-v1.2.3`; the website finds the newest release by that prefix. Older `multistream-v…` and `chat-v…` releases are from the separate plugins STK replaced.

Each project's `.gitignore` is an allowlist: a new top-level file or folder in a project must be added to it, or git silently ignores it. The root `.gitignore` only covers OS junk, `.env` and `node_modules/`.

## OBS plugin reference

The OBS plugin docs (https://docs.obsproject.com/plugins) are the reference for writing OBS plugins. For OBS behaviour they don't cover (such as how the Plugin Manager loads plugins and labels them "Legacy"), read the OBS sources that configure downloads into `stk-plugin/.deps/obs-studio-<version>/`, which match the version the plugin builds against.

## Dev servers

`.claude/launch.json` defines `dock-ui` (port 5178), which serves the three dock pages against a mock OBS, and `web` (port 5180) for `stk-website`. Use these with the preview tools to check UI changes.

## Design

The docks and the website follow the STK Plugins design system (https://claude.ai/artifact/HvLeiEV9bcg6fmEgpDNbAo).
