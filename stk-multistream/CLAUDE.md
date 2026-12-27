# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working in this folder of the `stk` monorepo. Paths and commands below are relative to `stk-multistream/`.

## What this is

`stk-multistream` is a C++/Qt6 OBS Studio plugin. It adds a "STK Multistream" dock that sends the stream to extra destinations (Twitch, YouTube, Kick) alongside OBS's own **Start Streaming** button. The dock's UI is a Svelte page (`dock-ui/`) shown in an OBS browser panel; C++ does everything else. It started from the official `obs-plugintemplate`; `cmake/` and `build-aux/` are mostly template code.

## Commands

Windows is the only platform built and tested locally (needs Visual Studio 2026 Build Tools with the C++ workload plus the "MSVC v143 (14.44)" component, the Windows 11 SDK 10.0.26100, CMake 4.2+ and Node.js with npm).

```powershell
cmake --preset windows-x64
cmake --build --preset windows-x64 --config RelWithDebInfo
```

Configuring also builds `dock-ui/` (`npm ci` the first time, then `npm run build`) into `data/dock/index.html` (git-ignored); editing `dock-ui/` re-runs configure on the next build. The first configure also downloads OBS sources, prebuilt deps and Qt into `.deps/` (hash-checked via `buildspec.json`). Both `build_x64/` and `.deps/` are git-ignored. Output lands in `build_x64/rundir/RelWithDebInfo/stk-multistream/`, laid out as OBS installs it: `stk-multistream.dll` plus `data/` (`dock/index.html` and `manifest.json`).

To work on the dock UI alone, run `npm run dev` in `dock-ui/` (port 5178; `.claude/launch.json` at the repo root has it as `multistream-dock-ui`). In dev mode a mock OBS (`src/dev/`) answers the page's commands through the same title transport, with a panel to switch the OBS service, start streaming and fail connections. `npm run check` type-checks.

To try a build, close OBS first (it locks the loaded DLL), then copy that folder's contents to `%ProgramData%\obs-studio\plugins\stk-multistream\`. The README has the exact commands. Use the OBS 32+ layout (DLL directly in the plugin folder): a DLL under `bin\64bit\` still loads but OBS's Plugin Manager marks it "Legacy". `data/manifest.json` is generated from `buildspec.json` (`cmake/common/manifest.json.in`) and gives the Plugin Manager the display name and version. Renaming the plugin means removing the old folder, or OBS loads both.

Tests: `tests/plugin-tests.cpp` checks the pure logic (`detectPlatform`, `destination-config.hpp`, the settings file, key encryption, bitrate, `page-file.hpp`, `page-link.hpp`, `browser-start.hpp`, `streaming-stopped.hpp`) as its own program that needs no OBS, built with the plugin; run it with `ctest --test-dir build_x64 -C RelWithDebInfo`. Keep that logic in headers that need only Qt so it stays testable. In `dock-ui/`, `npm test` checks the page bridge, `order.ts`, `health.ts`, `save-command.ts` and `validation.ts` (`tests/`, Node's test runner; give `validation.ts` the same inputs as the C++ checks). There is, for now, no CI (the template's GitHub Actions were removed; restore them from `obs-plugintemplate` when needed). Format C++ with clang-format 19 (`.clang-format`) and CMake with gersemi (`.gersemirc`) before committing.

## Architecture

The plugin never replaces OBS's own streaming. The main stream always goes through whatever is set in OBS **Settings > Stream**; we add extra RTMP outputs that piggyback on it.

- `plugin-main.cpp`: registers the dock in `obs_module_post_load` via `obs_frontend_add_dock_by_id`. OBS owns the widget afterwards.
- `MultistreamDock` (`multistream-dock.*`): hosts the page and is the coordinator. It owns one `Row` per entry in `PLATFORMS` (in the user's order) and listens to OBS frontend events (`STREAMING_STARTING/STARTED/STOPPING/STOPPED`). On `STARTED` it starts the extras; on `STOPPING` it stops them; on `STOPPED` it releases them and resets state. Destinations can be changed while live: `applyToStream` removes that one output and starts it again if it should be running. It only acts while `mainStreamUp_` is true, because only then are there encoders to share. A destination first set up mid-stream stays off until the user switches it on.
- The page bridge (also in `multistream-dock.cpp`, with `dock-ui/src/lib/bridge.ts` and `types.ts` as the other end; keep them in step). Page to C++: the page sets `document.title` to `stk:` + a JSON command, read from the panel's `titleChanged`. C++ to page: `executeJavaScript("window.stkReceive(...)")` with either the full state or an ack for one command. The page sends one command at a time and waits for its ack. C++ re-checks every command (locked, main row, validation) and never trusts the page.
- The browser panel comes from obs-browser through `src/third-party/browser-panel.hpp`, a copy of its header (OBS's source download has no submodules). It is deliberately not in `target_sources`, so moc doesn't make a second `QCefWidget` meta-object; connect to its signals with the string `SIGNAL()`/`SLOT()` form. The panel only ever loads the bundled `file://` page, and `onPageUrl` sends it back if it ends up anywhere else. Without obs-browser the dock shows a notice and the extras still work.
- `main-service.*`: reads what Settings > Stream is set to and maps it to a platform id by substring-matching the service name (for a service picked from OBS's list) or the server URL (for a custom server; Twitch and Kick share Amazon IVS hosts, and Amazon IVS and Whowatch in OBS's list share them too). That platform's row becomes the "main" row ("Configure in OBS settings", no switch) and is excluded from the extras. Any other service shows as an "OBS <service name>" strip above the rows. OBS has no signal for settings changes, so the dock re-reads it on show, on a timer while visible, and before a stream starts.
- `ExtraStreams` (`extra-streams.*`): for each enabled, configured destination it creates an `rtmp_custom` service plus an `rtmp_output`, and attaches the **main output's existing video and audio encoders** (so no extra encode cost). Output signals fire on libobs threads, so state changes are marshalled to the Qt thread through `notify()` and a queued `stateChanged` signal. `remove` stops and frees one output; `stats` reads its bitrate and dropped frames (`stream-stats.hpp`), which the dock polls every 2 seconds while live and visible and the page shows through `health.ts`.
- `destination-config.hpp`: `PLATFORMS` table, `DestinationConfig`, and `Validation::*`. `isConfigured()` runs the validation, so nothing unvalidated (including a hand-edited settings file) is ever used to stream. Keep new checks here so saving and the streaming path stay in agreement; `dock-ui/src/lib/validation.ts` mirrors them for quick feedback only.
- `settings-store.*` and `secret-store.*`: persist destinations (in the user's order, with enabled/locked flags) to `destinations.json` in OBS's per-module config dir. The reading and writing is in `settings-file.*`, free of OBS so it can be tested; `settings-store` gives it the path and the log. Stream keys go through `SecretStore` (Windows DPAPI with plugin-specific entropy, `dpapi:` prefix). Values without the prefix are treated as legacy plaintext and re-saved encrypted. On non-Windows the store is a pass-through.

## Things that are easy to get wrong

- OBS tears its browser down at exit while the dock still exists. Reach the page only through `PageLink` (`page-link.hpp`), which `onObsExit` closes on `OBS_FRONTEND_EVENT_EXIT`, and check `page_.isClosed()` in anything else that can run late. OBS also hangs if a panel's browser is created during that shutdown, so give every new panel a `BrowserStart` (`browser-start.hpp`) before it is shown; `onObsExit` waits for those still starting.
- A stream that fails to start gets `OBS_FRONTEND_EVENT_STREAMING_STARTING` but never `STOPPED`. The main window's `StreamingStopped` signal (`streaming-stopped.hpp`) covers it, so both lead to `endStream`.
- Ownership of OBS objects differs: `obs_frontend_get_streaming_output()` returns a new reference (release it), while `obs_frontend_get_streaming_service()` does not (don't release it).
- If the main output has more than one video encoder (Twitch Enhanced Broadcasting), sharing one encoder is wrong, so `ExtraStreams::start` refuses and reports an error instead.
- Saved stream keys and server URLs never go to the page. A set-up platform's empty fields show dots as a placeholder; `save` leaves out any field left empty, and C++ keeps the saved value for it. Keep it that way: the page is a browser, and anything sent there can be read by its scripts.
- Stream keys must never be logged, shown in the dock, or left unredacted in error text (`Validation::redact`). A save command puts the key in `document.title` for a moment; the page resets the title once C++ acks, and C++ never logs titles.
- The dock must work offline: the page is one self-contained file (vite-plugin-singlefile), fonts are bundled from `@fontsource`, and a build-time CSP (`vite.config.ts`) blocks every network request. Don't add anything that loads from the web.
- Twitch's default server (`rtmp://live.twitch.tv/app`) is unverified; Kick has no default because its address is per-account. Detecting Kick as the main service is a heuristic.
- The plugin is built against OBS 33.0.3 sources and deps (`buildspec.json`, copied from OBS's own `CMakePresets.json` for that tag), with VS 2026 and the v143 14.44 toolset like OBS itself. A newer MSVC fails on warnings in OBS's sources.
- `.gitignore` is an allowlist (`/*` then `!` entries). New files or folders at the top of `stk-multistream/` must be added to its `.gitignore` or git silently ignores them.
- Only Twitch and YouTube's fixed servers are used (no custom server); Kick asks for its URL.
- The dock design was worked out on a Claude Design canvas (https://claude.ai/artifact/GPZKx9aAKodtH4dsbDd8JZ); `dock-ui/` follows it.
