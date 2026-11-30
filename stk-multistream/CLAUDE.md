# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working in this folder of the `stk` monorepo. Paths and commands below are relative to `stk-multistream/`.

## What this is

`stk-multistream` is a native C++/Qt6 OBS Studio plugin. It adds a "STK Multistream" dock that sends the stream to extra destinations (Twitch, YouTube, Kick) alongside OBS's own **Start Streaming** button. It started from the official `obs-plugintemplate`; `cmake/`, `build-aux/` and `.github/scripts/` are mostly template code.

## Commands

Windows is the only platform built and tested locally (needs Visual Studio 2022 Build Tools with the C++ workload, the Windows 11 SDK 10.0.22621, and CMake 3.28+).

```powershell
cmake --preset windows-x64
cmake --build --preset windows-x64 --config RelWithDebInfo
```

Output lands in `build_x64/rundir/RelWithDebInfo/` (just the DLL; there is no data folder). The first configure downloads OBS sources, prebuilt deps and Qt into `.deps/` (hash-checked via `buildspec.json`). Both `build_x64/` and `.deps/` are git-ignored.

To try a build, close OBS first (it locks the loaded DLL), then copy the DLL to `%ProgramData%\obs-studio\plugins\stk-multistream\bin\64bit\` The README has the exact commands. Renaming the plugin means removing the old folder, or OBS loads both.

There are no automated tests in the repo. CI (`../.github/workflows`) runs clang-format (`.clang-format`) and gersemi (`.gersemirc`) checks plus builds for all platforms.

## Architecture

The plugin never replaces OBS's own streaming. The main stream always goes through whatever is set in OBS **Settings > Stream**; we add extra RTMP outputs that piggyback on it.

- `plugin-main.cpp`: registers the dock in `obs_module_post_load` via `obs_frontend_add_dock_by_id`. OBS owns the widget afterwards.
- `MultistreamDock` (`multistream-dock.*`): the whole UI and the coordinator. It owns one `Row` per entry in `PLATFORMS` and listens to OBS frontend events (`STREAMING_STARTING/STARTED/STOPPING/STOPPED`). On `STARTED` it starts the extras; on `STOPPING` it stops them; on `STOPPED` it releases them and resets state.
- `main-service.*`: reads what Settings > Stream is set to and maps it to a platform id by substring-matching the service name and server URL. That platform's row becomes the "main" row (locked on, gear disabled) and is excluded from the extras. OBS has no signal for settings changes, so the dock re-reads it on show, on a timer while visible, and before a stream starts.
- `ExtraStreams` (`extra-streams.*`): for each enabled, configured destination it creates an `rtmp_custom` service plus an `rtmp_output`, and attaches the **main output's existing video and audio encoders** (so no extra encode cost). Output signals fire on libobs threads, so state changes are marshalled to the Qt thread through `notify()` and a queued `stateChanged` signal.
- `destination-config.hpp`: `PLATFORMS` table, `DestinationConfig`, and `Validation::*`. `isConfigured()` runs the validation, so nothing unvalidated (including a hand-edited settings file) is ever used to stream. Keep new checks here so the dialog and the streaming path stay in agreement.
- `settings-store.*` and `secret-store.*`: persist destinations to `destinations.json` in OBS's per-module config dir. Stream keys go through `SecretStore` (Windows DPAPI with plugin-specific entropy, `dpapi:` prefix). Values without the prefix are treated as legacy plaintext and re-saved encrypted. On non-Windows the store is a pass-through.
- `destination-settings-dialog.*`: per-platform popup; validates on Save and only accepts valid input.

## Things that are easy to get wrong

- Ownership of OBS objects differs: `obs_frontend_get_streaming_output()` returns a new reference (release it), while `obs_frontend_get_streaming_service()` does not (don't release it).
- If the main output has more than one video encoder (Twitch Enhanced Broadcasting), sharing one encoder is wrong, so `ExtraStreams::start` refuses and reports an error instead.
- Row status text is deliberately "Ready" / "Not set up", never "Connected": a pasted key can't be verified until streaming starts. The dot color shows real state.
- Stream keys must never be logged, shown in the dock, or left unredacted in error text (`Validation::redact`).
- Twitch's default server (`rtmp://live.twitch.tv/app`) is unverified; Kick has no default because its address is per-account. Detecting Kick as the main service is a heuristic.
- The plugin is built against OBS 31.1.1 sources (`buildspec.json`) and has only been run on OBS 32.2.x.
- `.gitignore` is an allowlist (`/*` then `!` entries). New files or folders at the top of `stk-multistream/` must be added to its `.gitignore` or git silently ignores them.
- The UI is Qt Widgets only (plus `Qt6::Svg`, which OBS already ships); there are no `.ui` or `.qrc` files. Optional platform logos load at runtime from the plugin's `data/icons/` folder.
