# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

`stk` is a monorepo. Each project keeps to its own folder and does not reach into another's.

Before writing or changing any code here (C++, TypeScript or Svelte), invoke the `clean-code` skill and follow it. Do not skip it for small changes.

- `stk-multistream/`: OBS Studio plugin (C++/Qt). Read `stk-multistream/CLAUDE.md` before working on it.
- `stk-chat/`: OBS Studio plugin (C++/Qt) showing platform chats in a dock. Read `stk-chat/CLAUDE.md` before working on it.
- `stk-website/`: the website, https://stk.lucaskumara.workers.dev/ (static Svelte + Vite pages: plugin downloads and a chat overlay maker, plus a small Cloudflare Worker). Read `stk-website/CLAUDE.md` before working on it.

Each project is built on its own: run its commands from inside its folder. There is no root build.

```powershell
# A plugin (stk-multistream/ or stk-chat/): configure, build, then run its C++ checks
cmake --preset windows-x64
cmake --build --preset windows-x64 --config RelWithDebInfo
ctest --test-dir build_x64 -C RelWithDebInfo --output-on-failure

# Any web project (either dock-ui/, or stk-website/)
npm test
npm run check
npm run build
```

Tests:
- Every change ships with tests for the behaviour it adds or fixes, written in the same change. A bug fix starts with a test that fails first. Put the logic in a form that can be tested (Qt-only headers in C++, plain functions in `src/lib/` for the web) instead of leaving it inside OBS-bound or component code. Run the suites before calling work done, and if some part can't be tested without OBS, say so in the summary instead of staying quiet.
- Each plugin's C++ checks are one Qt-only program, `tests/plugin-tests.cpp`, built with the plugin and needing no OBS. To rebuild and run only it: `cmake --build build_x64 --config RelWithDebInfo --target stk-multistream-tests`, then `build_x64/RelWithDebInfo/stk-multistream-tests.exe` (`stk-chat-tests` for chat). It prints each failed check with its line. Logic it tests has to live in headers that need only Qt, not OBS.
- Web tests are `tests/*.test.ts`, run by Node's built-in test runner straight from TypeScript, with no extra packages. This needs Node 22.18 or newer. One file: `node --test tests/bridge.test.ts`; one test: add `--test-name-pattern "<name>"`. The tests sit outside `src/`, so `npm run check` doesn't type-check them.

CI: `.github/workflows/web.yml` is the only workflow (workflows have to live at the repo root). It checks, tests, builds and publishes `stk-website` to Cloudflare: on pushes to main that touch `stk-website/` or the workflow, and again from main whenever a release is published, because the download links come from the releases. The plugins' tests run only locally.

Releases are made by hand, one per plugin: bump `version` in its `buildspec.json`, build, run its tests, push to main, then zip the plugin's folder from `build_x64/rundir/RelWithDebInfo/` without the `.pdb` as `<project>-<version>-windows-x64.zip` and attach it to a GitHub release. Release tags are prefixed per project (`multistream-v1.2.3`, `chat-v0.1.0`); the website finds each plugin's newest release by that prefix.

## Shared by both plugins, but not shared files

The two plugins have the same shape: a C++ dock that hosts a bundled Svelte page (`dock-ui/`) in an obs-browser panel and talks to it over a `document.title` / `window.stkReceive` bridge. Because projects don't share files, these are duplicated and must be kept in step by hand when one changes:

- Build setup: `cmake/`, `build-aux/`, `buildspec.json` (OBS version and deps), `CMakePresets.json`, `.clang-format`, `.gersemirc`.
- `src/third-party/browser-panel.hpp`, `src/browser-start.hpp`, `src/page-file.hpp`, `src/page-link.hpp` and the bridge pattern (`dock-ui/src/lib/bridge.ts`).
- `dock-ui/` tooling (`package.json`, Vite config with its CSP and single-file build, bundled fonts).
- The test setup: the `CHECK` harness in `tests/plugin-tests.cpp`, the test target at the end of `CMakeLists.txt`, and `dock-ui/tests/bridge.test.ts`.

The four headers above, `CMakePresets.json`, `.clang-format`, `.gersemirc`, `cmake/` and `build-aux/` are byte-identical (bar the generated `.CMakeBuildNumber`), so copy those across whole. `bridge.ts`, its test and `vite.config.ts` differ per plugin, so carry changes over by hand.

Each project's `.gitignore` is an allowlist: a new top-level file or folder in a project must be added to it, or git silently ignores it. The root `.gitignore` only covers OS junk, `.env` and `node_modules/`.

## OBS plugin reference

The OBS plugin docs (https://docs.obsproject.com/plugins) are the reference for writing OBS plugins. For OBS behaviour they don't cover (such as how the Plugin Manager loads plugins and labels them "Legacy"), read the OBS sources that configure downloads into `<project>/.deps/obs-studio-<version>/`, which match the version the plugins build against.

## Dev servers

`.claude/launch.json` defines `multistream-dock-ui` (port 5178) and `chat-dock-ui` (port 5179), each running `npm run dev` in its `dock-ui/` against a mock OBS, and `web` (port 5180) for `stk-website`. Use these with the preview tools to check UI changes.

## Design

Both docks and the website follow the STK Plugins design system (https://claude.ai/artifact/HvLeiEV9bcg6fmEgpDNbAo). Every screen in all its states is on the STK UI overview canvas (https://claude.ai/artifact/1fVLEAJyonA3ZxabUqjynq), which is newer than the per-dock canvases the plugins' own CLAUDE.md files link to.

The website matches both. The docks don't yet: the design system's "Not in the code yet" section lists what is left, so a difference there is unfinished work, not a mistake in the design. When a UI change goes in, update the canvas, the design system and that list with it.
