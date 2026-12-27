# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working in this folder of the `stk` monorepo. Paths and commands below are relative to `stk-chat/`.

## What this is

`stk-chat` is a C++/Qt6 OBS Studio plugin. It adds an "STK Chat" dock that shows the user's Twitch, YouTube and Kick chats in one of three layouts: tabs (default), stacked or side by side. The dock's own UI (header, tabs, settings, empty states) is a Svelte page (`dock-ui/`); the chats themselves are each platform's own popout chat page in separate browser panels. It copies its build setup from `stk-multistream` (`cmake/`, `build-aux/`, `buildspec.json`, presets): keep the two in step by hand, since projects don't share files.

## Commands

Windows is the only platform built and tested locally (same toolchain as stk-multistream: VS 2026 Build Tools with the "MSVC v143 (14.44)" component, Windows 11 SDK 10.0.26100, CMake 4.2+, Node.js).

```powershell
cmake --preset windows-x64
cmake --build --preset windows-x64 --config RelWithDebInfo
```

Configuring also builds `dock-ui/` into `data/dock/index.html` (git-ignored). Output lands in `build_x64/rundir/RelWithDebInfo/stk-chat/`, laid out as OBS 32+ installs it (`stk-chat.dll` plus `data/`, including the generated `manifest.json`); see stk-multistream's CLAUDE.md for why. The README has the install commands.

To work on the dock UI alone, run `npm run dev` in `dock-ui/` (port 5179; `.claude/launch.json` at the repo root has it as `chat-dock-ui`). A mock OBS (`src/dev/`) answers the page's commands and can make the YouTube check find a stream, nothing, no channel or a network error. In dev the chat area shows a placeholder: the real chats only exist in OBS. `npm run check` type-checks.

Tests: `tests/plugin-tests.cpp` checks `chat-platforms.hpp` (channel normalising and page URLs), `youtube-page.hpp`, `page-file.hpp`, `page-link.hpp`, `browser-start.hpp` and the settings file as its own program that needs no OBS, built with the plugin; run it with `ctest --test-dir build_x64 -C RelWithDebInfo`. In `dock-ui/`, `npm test` checks the page bridge, `order.ts` and `view.ts`. No CI. Format C++ with clang-format 19 and CMake with gersemi before committing.

## Architecture

- `plugin-main.cpp`: registers the dock (`stk-chat-dock`) in `obs_module_post_load`, and inits curl.
- `ChatDock` (`chat-dock.*`): the page panel fills the dock; chat panels, one per platform, are children of the dock laid over it. The page draws the chosen layout with an empty "slot" element where each chat goes and reports the slots' rects in CSS px (`setSlots`, sent on every change, deduped). C++ places each ready chat's panel at its slot and hides the rest, so all layout lives in the page. Panels are created the first time they show and kept, so switching tabs or layouts keeps chat history. The layout is saved with `setLayout`.
- The page bridge is the same as stk-multistream's (`document.title` = `stk:` + JSON one way, `window.stkReceive` the other, one command at a time with acks). `dock-ui/src/lib/types.ts` is the contract; keep it in step with `pushState`/`handleCommand`.
- `chat-platforms.hpp`: the `PLATFORMS` table, channel normalising/validation (`Channels::normalise`) and the chat page URLs. Every channel, from the page or the settings file, goes through `normalise`, and URLs are built only from normalised channels.
- `YouTubeLive` (`youtube-live.*`): fetches `youtube.com/<channel>/live` with libcurl on a worker thread; `youtube-page.hpp` reads the canonical `watch?v=` link to find the live video. That page also shows scheduled streams (even ones abandoned long ago), so the video only counts when `liveBroadcastDetails` says `isLiveNow:true`. The destructor cancels and joins the worker, because OBS unloads the plugin at exit.
- `settings-store.*`: `chats.json` in OBS's per-module config dir (order, channel, on/off, lock, open tab, layout). The reading and writing is in `settings-file.*`, free of OBS so it can be tested; `settings-store` gives it the path and the log.
- Chat panels share one persistent cookie store (`stk_chat`), so signing in to a platform in its chat tab sticks.

## Things that are easy to get wrong

- The page panel only ever loads the bundled `file://` page; `onPageUrl` sends it back if it navigates. Its CSP blocks the network. Never load a platform page in it: platform pages go in chat panels only.
- OBS tears its browser down at exit while the dock still exists. Reach the page only through `PageLink` (`page-link.hpp`), which `onObsExit` closes on `OBS_FRONTEND_EVENT_EXIT`, and check `page_.isClosed()` in anything else that can run late. OBS also hangs if a panel's browser is created during that shutdown, so give every new panel a `BrowserStart` (`browser-start.hpp`) before it is shown; `onObsExit` waits for those still starting.
- YouTube's `/live` page format is not an API and can change. If the YouTube chat stops finding streams, check the canonical-link and `isLiveNow` regexes in `youtube-page.hpp` first.
- `.gitignore` is an allowlist, as in stk-multistream.
- The design is on Claude Design canvases: the dock (https://claude.ai/artifact/QyinW15kfpWk8e4EHQFWHe) and the shared STK Plugins design system (https://claude.ai/artifact/HvLeiEV9bcg6fmEgpDNbAo). Tabs is the default layout.
