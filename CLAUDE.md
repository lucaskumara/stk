# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

`stk` is a monorepo. Each project keeps to its own folder and does not reach into another's.

- `stk-multistream/`: OBS Studio plugin (C++/Qt). Read `stk-multistream/CLAUDE.md` before working on it.
- `stk-chat/`: OBS Studio plugin (C++/Qt) showing platform chats in a dock. Read `stk-chat/CLAUDE.md` before working on it.
- `stk-website/`: the download website (static Svelte + Vite page). Read `stk-website/CLAUDE.md` before working on it.

Each project is built on its own: run its commands from inside its folder (for the plugins `cmake --preset windows-x64`, then `cmake --build --preset windows-x64 --config RelWithDebInfo`; for the site `npm run build`). There is no root build. Each project has tests: the plugins' C++ checks run with `ctest --test-dir build_x64 -C RelWithDebInfo` after a build, and every web project (both `dock-ui/`s and `stk-website`) runs `npm test` (Node's built-in test runner on `tests/*.test.ts`, no extra packages). The only CI is `.github/workflows/web.yml`, which publishes `stk-website` to GitHub Pages (workflows have to live at the repo root).

## Shared by both plugins, but not shared files

The two plugins have the same shape: a C++ dock that hosts a bundled Svelte page (`dock-ui/`) in an obs-browser panel and talks to it over a `document.title` / `window.stkReceive` bridge. Because projects don't share files, these are duplicated and must be kept in step by hand when one changes:

- Build setup: `cmake/`, `build-aux/`, `buildspec.json` (OBS version and deps), `CMakePresets.json`, `.clang-format`, `.gersemirc`.
- `src/third-party/browser-panel.hpp` and the bridge pattern (`dock-ui/src/lib/bridge.ts`).
- `dock-ui/` tooling (`package.json`, Vite config with its CSP and single-file build, bundled fonts).

Each project's `.gitignore` is an allowlist; the root `.gitignore` only covers OS junk, `.env` and `node_modules/`.

## OBS plugin reference

The OBS plugin docs (https://docs.obsproject.com/plugins) are the reference for writing OBS plugins. For OBS behaviour they don't cover (such as how the Plugin Manager loads plugins and labels them "Legacy"), read the OBS sources that configure downloads into `<project>/.deps/obs-studio-<version>/`, which match the version the plugins build against.

## Dev servers

`.claude/launch.json` defines `multistream-dock-ui` (port 5178) and `chat-dock-ui` (port 5179), each running `npm run dev` in its `dock-ui/` against a mock OBS, and `web` (port 5180) for `stk-website`. Use these with the preview tools to check UI changes.

## Design

Both docks and the website follow the STK Plugins design system (https://claude.ai/artifact/HvLeiEV9bcg6fmEgpDNbAo).

Release tags are prefixed per project (`multistream-v1.2.3`, `chat-v0.1.0`).
