# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working in this folder of the `stk` monorepo. Paths and commands below are relative to `stk-plugin/`.

## What this is

`stk` is one C++/Qt6 OBS Studio plugin (display name "STK") with three docks for people who stream to Twitch, YouTube and Kick:

- **STK Multistream** sends the stream to extra destinations alongside OBS's own **Start Streaming** button.
- **STK Chat** shows the platforms' chats in one dock: tabs (default), stacked or side by side.
- **STK Stream Manager** sets the stream info (title, category, and YouTube's description when added) once and syncs it to each connected platform. No go live notification field (Twitch has no API for it) and no thumbnail field (dropped by choice).

Each dock's UI is a Svelte page (`dock-ui/`) shown in an obs-browser panel; C++ does everything else. It started from the official `obs-plugintemplate`; `cmake/` and `build-aux/` are mostly template code.

It replaces three separate plugins (`stk-multistream`, `stk-chat`, `stk-stream-manager`). The docks keep those plugins' dock ids, DPAPI entropy, chat cookie store and OAuth ports, so users keep their layout, keys and sign-ins.

## Commands

Windows is the only platform built and tested locally (needs Visual Studio 2026 Build Tools with the C++ workload plus the "MSVC v143 (14.44)" component, the Windows 11 SDK 10.0.26100, CMake 4.2+ and Node.js with npm).

```powershell
cmake --preset windows-x64
cmake --build --preset windows-x64 --config RelWithDebInfo
ctest --test-dir build_x64 -C RelWithDebInfo --output-on-failure
```

Configuring also builds `dock-ui/` (`npm ci` the first time, then `npm run build`) into `data/docks/<dock>.html` (git-ignored); editing `dock-ui/` re-runs configure on the next build. The first configure downloads OBS sources, prebuilt deps and Qt into `.deps/` (hash-checked via `buildspec.json`). Output lands in `build_x64/rundir/RelWithDebInfo/stk/`, laid out as OBS installs it: `stk.dll` plus `data/` (the pages and `manifest.json`).

The dock pages alone: `npm run dev` in `dock-ui/` (port 5178, `dock-ui` in the root `.claude/launch.json`). The index links the three pages; each answers its commands from a mock OBS in `src/<dock>/dev/`. Multistream's mock can switch the OBS service, stream and fail connections; Chat's can make the YouTube check find a stream, nothing, no channel or a network error (the chats themselves only exist in OBS); Stream Manager's can connect accounts and sync (YouTube always fails, to show the error). Also `npm test` and `npm run check`.

To try a build, close OBS first (it locks the loaded DLL), then copy the output folder to `%ProgramData%\obs-studio\plugins\stk\` (the README has the commands). Use the OBS 32+ layout (DLL directly in the plugin folder): a DLL under `bin\64bit\` still loads but OBS's Plugin Manager marks it "Legacy". `data/manifest.json` is generated from `buildspec.json`.

Tests: `tests/plugin-tests.cpp` is one Qt-only program, built with the plugin and needing no OBS, that checks the pure logic of every dock. Keep tested logic in headers that need only Qt. In `dock-ui/`, `npm test` checks the bridge, `reorder.ts` and `validation.ts` (give it the same inputs as the C++ checks). No CI for the plugin. Format C++ with clang-format 19 (`.clang-format`) and CMake with gersemi (`.gersemirc`) before committing.

## Architecture

- `plugin-main.cpp`: inits curl, copies the old plugins' settings (`core/migration.hpp`), and in `obs_module_post_load` adds the three docks with `obs_frontend_add_dock_by_id`. A dock whose old plugin is still loaded is skipped (two Multistream docks would stream twice), and once OBS has loaded a message box names the old folders to delete.

### `src/core/`: shared by every dock

- `BridgeDock` (`bridge-dock.*`): the base of the three docks. It hosts the bundled page in an obs-browser panel and runs the bridge: page to C++, the page sets `document.title` to `stk:` + a JSON command (with a seq), read from the panel's `titleChanged`; C++ to page, `executeJavaScript("window.stkReceive(...)")` with the full state or an ack. One command at a time: ack, then `afterCommand()`, then `pushState()`. Subclasses implement `handleCommand` and `pushState`; C++ re-checks every command and never trusts the page. `dock-ui/src/lib/bridge.ts` is the other end, and each dock's `types.ts` its contract.
- `third-party/browser-panel.hpp` is a copy of obs-browser's header (OBS's source download has no submodules). It is deliberately not in `target_sources`, so moc doesn't make a second `QCefWidget` meta-object; connect to its signals with the string `SIGNAL()`/`SLOT()` form. The page panel only ever loads its bundled `file://` page, and `onPageUrl` sends it back if it goes anywhere else. Without obs-browser a dock shows a notice (Multistream's extras still work).
- `json-file.*`: the settings files in `plugin_config/stk/` (size cap, `QSaveFile`, owner-only permissions set after `open()`). `secret-store.*`: Windows DPAPI with per-purpose entropy (`STREAM_KEY`, `SIGN_IN`), `dpapi:` prefix; a pass-through elsewhere.
- `platforms.hpp`: the one `PLATFORMS` table (id, name, default server, key page, channel page). `http.*`: one libcurl call (https only, 20 s timeout, cancellable, `Options` for size cap, redirects, user agent and cookie). `worker.hpp`: one job at a time on a thread, results posted back to the Qt thread; subclasses call `stop()` in their destructor because OBS unloads the plugin at exit. `url-form.hpp`: percent-encoding.

### `src/multistream/`

The plugin never replaces OBS's own streaming: the main stream goes through **Settings > Stream**, and extra RTMP outputs piggyback on it.

- `MultistreamDock`: the coordinator. One `Row` per platform (in the user's order); on `STREAMING_STARTED` it starts the extras, on `STOPPING` stops them, on `STOPPED` releases them.
- `main-service.*`: maps Settings > Stream to a platform id by service name or server URL (Twitch and Kick share Amazon IVS hosts). That platform's row becomes the "main" row ("Configure in OBS settings", no switch); any other service shows as an "OBS <service>" strip. OBS has no signal for settings changes, so the dock re-reads it on show, on a timer while visible, and before a stream starts.
- `ExtraStreams`: for each enabled, configured destination an `rtmp_custom` service plus an `rtmp_output`, using the **main output's existing encoders** (no extra encode). Output signals fire on libobs threads and are marshalled to the Qt thread.
- `destination-config.hpp`: `DestinationConfig` and `Validation::*`. `isConfigured()` runs the validation, so nothing unvalidated (even a hand-edited file) streams. `dock-ui/src/multistream/validation.ts` mirrors it for quick feedback only.
- `settings-store.*`: `destinations.json` (order, switch, lock, Kick's server, keys encrypted with `STREAM_KEY`).

### `src/chat/`

- `ChatDock`: the page fills the dock; one chat panel per platform is laid over it. The page draws the layout with an empty "slot" where each chat goes and reports the slots' rects (`setSlots`, deduped); C++ places each ready chat's panel there and hides the rest, so all layout lives in the page. Panels are created on first show and kept, so switching keeps chat history. They share one persistent cookie store (`stk_chat`), so a platform sign-in in its chat sticks.
- `chat-platforms.hpp`: `Channels::normalise` and the chat page URLs. Every channel, from the page or the file, is normalised, and URLs are built only from normalised channels.
- `YouTubeLive`: a `Worker` that fetches `youtube.com/<channel>/live` and reads the canonical `watch?v=` link. That page also shows scheduled (even long-abandoned) streams, so the video counts only when `isLiveNow:true`.
- `settings-store.*`: `chats.json` (order, channel, on/off, lock, open tab, layout).

### `src/manager/` and `src/accounts/`

- `ManagerDock`: the stream info form and each platform's connect, disconnect and sync. `manager-fields.hpp`: the optional fields, which platform each belongs to, the text limits and checks (`dock-ui/src/manager/fields.ts` mirrors the list). `settings-store.*`: `stream-info.json`.
- `accounts/`: platform sign-ins, today used by Stream Manager. `accounts-store.*`: `accounts.json` (per platform user id, login and the refresh token encrypted with `SIGN_IN`); sign-ins never go to the page. `AccountService` (`account-service.*`) is the base of `Twitch`, `Kick` and `YouTube`: their signals and `refreshOrFail`, the first step of every sync. `oauth.hpp`: `Tokens`/`parseTokens`, PKCE and the redirect request line.
- `Twitch`: device code flow with the public client id (no secret): Twitch gives a code, the plugin opens twitch.tv/activate and polls. Sync looks up the category (exact name, then search) and PATCHes `/helix/channels`.
- `Loopback`: the browser half of Kick's and YouTube's OAuth with PKCE: opens the platform's page and listens on localhost (Qt Network, IPv4 and IPv6) for the redirect.
- `Kick`: OAuth 2.1 with PKCE on localhost:43117, which must match the redirect URL in the Kick app's settings exactly. Sync finds the category with `/public/v2/categories?name=` and PATCHes `/public/v1/channels`.
- `YouTube`: Google OAuth for a "Desktop app" client (Google Cloud project "stream-toolkit") on 127.0.0.1:43118, scope `youtube`. Sync takes the live broadcast, else the next upcoming one (`broadcastType=all`), and PUTs its snippet; YouTube clears snippet values left out and requires `scheduledStartTime`, so the broadcast's own values are sent back. The API can't set the game. While the Google app is in Testing only its test users can sign in, and sign-ins expire after 7 days.
- `*-api.hpp`: each platform's request building and answer parsing, tested in `tests/`.
- Client secrets: Kick and Google require one, from `kick-secret.txt` and `youtube-secret.txt` (git-ignored), which CMake (`stk_secret`) turns into `build_x64/generated/<name>-secret.h`. Without a file the build works and that platform says it can't sign in.

### `dock-ui/`

One Vite + Svelte project, three pages (`multistream.html`, `chat.html`, `manager.html`). `vite-plugin-singlefile` takes one entry per build, so `npm run build` runs `vite build --mode <dock>` for each. Shared parts are in `src/lib/`: the bridge, `Logo`, the row parts (`Grip`, `Switch`, `LockButton`, `RowForm`), `Reorderable` and `reorder.ts`. `src/app.css` holds the design tokens.

## Things that are easy to get wrong

- Dock ids (`stk-multistream-dock`, `stk-chat-dock`, `stk-stream-manager-dock`), DPAPI entropy, the `stk_chat` cookie store and ports 43117/43118 are the old plugins' values on purpose. Changing one loses users' layout, keys or sign-ins, or breaks Kick's registered redirect URL.
- The pages' CSP blocks the network, and the pages must work offline (one self-contained file, bundled fonts). Platform API calls are made from C++, never the page. Never load a platform page in a page panel: they go in chat panels only.
- Saved stream keys, server URLs and sign-ins never go to the page. A set-up Multistream row shows a stand-in of dots; `save` leaves out untouched fields and C++ keeps the saved value. Stream keys are never logged or shown unredacted (`Validation::redact`); a save puts the key in `document.title` for a moment, the page resets it once acked, and C++ never logs titles.
- Ownership of OBS objects differs: `obs_frontend_get_streaming_output()` returns a new reference (release it), `obs_frontend_get_streaming_service()` does not.
- If the main output has more than one video encoder (Twitch Enhanced Broadcasting), sharing one is wrong, so `ExtraStreams::start` refuses with an error.
- Twitch's refresh tokens work once: every refresh returns a new one, which must be saved even when the rest of the sync fails. A failed refresh drops the sign-in only on 400/401 (`Http::signedOut`), so a platform outage doesn't sign the user out.
- YouTube's `/live` page is not an API and can change. If Chat stops finding YouTube streams, check the regexes in `youtube-live.cpp` first.
- Built against OBS 33.0.3 sources and deps (`buildspec.json`) with VS 2026 and the v143 14.44 toolset like OBS itself; a newer MSVC fails on warnings in OBS's sources.
- Renaming or moving the folder breaks the CMake caches in `build_x64/` and `.deps/obs-studio-*/build_*`: delete them and configure again.
- `.gitignore` is an allowlist (`/*` then `!` entries): a new top-level file or folder must be added to it, or git silently ignores it.
- Design: the STK Plugins design system (https://claude.ai/artifact/HvLeiEV9bcg6fmEgpDNbAo) and the dock canvases: Multistream (https://claude.ai/artifact/GPZKx9aAKodtH4dsbDd8JZ), Chat (https://claude.ai/artifact/QyinW15kfpWk8e4EHQFWHe), Stream Manager (https://claude.ai/artifact/DNA96EjFST89GGiSrBqPBM).
