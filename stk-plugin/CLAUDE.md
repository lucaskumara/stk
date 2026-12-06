# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working in this folder of the `stk` monorepo. Paths and commands below are relative to `stk-stream-manager/`.

## What this is

`stk-stream-manager` is a C++/Qt6 OBS Studio plugin. It adds an "STK Stream Manager" dock for setting stream info once and syncing it to Twitch, YouTube and Kick. Title and category are always on the form; connecting YouTube offers an optional description field, which the user adds or removes. There's no go live notification field (Twitch has no API to set it) and no thumbnail field (dropped by choice).

Built so far: the dock page (matching the design canvas, https://claude.ai/artifact/DNA96EjFST89GGiSrBqPBM), C++ that saves the stream info, Twitch and Kick (sign-in, syncing the title and category) and YouTube (sign-in, syncing the title and, when added, the description). Each connected platform has a Disconnect link, which forgets the sign-in here without revoking it at the platform. Platform sign-ins are kept like stk-multistream's stream keys (`secret-store.*` is a copy of its file, with its own DPAPI entropy) and never sent to the page.

It copies its build setup from `stk-chat` (`cmake/`, `build-aux/`, `buildspec.json`, presets, `dock-ui/` tooling, the bridge): keep them in step by hand.

## Commands

Same as stk-chat: `cmake --preset windows-x64`, `cmake --build --preset windows-x64 --config RelWithDebInfo`, `ctest --test-dir build_x64 -C RelWithDebInfo --output-on-failure`. The dock UI alone: `npm run dev` in `dock-ui/` (port 5181, `stream-manager-dock-ui` in `.claude/launch.json`) against a mock OBS in `src/dev/` that can connect accounts and sync (YouTube always fails, to show the error); also `npm test` and `npm run check`.

## Architecture

- `plugin-main.cpp` registers the dock (`stk-stream-manager-dock`) in `obs_module_post_load`.
- `ManagerDock` (`manager-dock.*`) hosts the bundled page in an obs-browser panel and talks to it over the same `document.title` / `window.stkReceive` bridge as the other plugins. `dock-ui/src/lib/types.ts` is the contract; keep it in step with `pushState`/`handleCommand`.
- `manager-fields.hpp`: the optional fields and which platform each belongs to, the text limits, and the checks every text and field list goes through (from the page or the settings file). `dock-ui/src/lib/fields.ts` mirrors the field list. `manager-platforms.hpp`: the `PLATFORMS` table. Tested logic lives in these Qt-only headers.
- `settings-store.*`: `stream-info.json` in OBS's per-module config dir (title, category, optional field texts, which fields are added) and `accounts.json` (per platform: user id, login and the DPAPI-encrypted refresh token).
- `Twitch` (`twitch.*`): sign-in and sync on a worker thread, results back on the Qt thread as signals. Sign-in is the device code flow with the Public client id in `twitch-api.hpp` (no client secret): Twitch gives a code, the plugin opens twitch.tv/activate and polls. Sync refreshes the token first, looks up the category id (exact name, then Twitch's search), then PATCHes `/helix/channels`. `twitch-api.hpp` holds the request building and answer parsing, tested in `tests/`. `http.*` is the libcurl call (https only, 20 s timeout, cancelled when OBS closes).
- `Loopback` (`loopback.*`): the browser half of Kick's and YouTube's OAuth with PKCE. It opens the platform's page and listens on a localhost port (Qt Network, both IPv4 and IPv6 loopback) for the redirect, checks the state, and hands back the code and verifier. `oauth.hpp` is its tested part (PKCE challenge, parsing the request line).
- Client secrets: Kick and Google require one. They come from `kick-secret.txt` and `youtube-secret.txt` (git-ignored, not in the repo), which CMake (`stk_secret`) turns into `build_x64/generated/<name>-secret.h`. Without a file the build works and that platform says it can't sign in.
- `Kick` (`kick.*`): OAuth 2.1 with PKCE through `Loopback` on localhost:43117, which must match the redirect URL in the Kick app's settings exactly. The code is traded for tokens on the worker thread. Sync refreshes, finds the category with `/public/v2/categories?name=` (exact name, else Kick's first match), then PATCHes `/public/v1/channels`. `kick-api.hpp` is the tested request building and parsing.
- `YouTube` (`youtube.*`): Google OAuth with a "Desktop app" client (Google Cloud project "stream-toolkit"), through `Loopback` on 127.0.0.1:43118 (desktop clients accept any loopback port, so nothing to register), scope `youtube`. The account is the channel (id and title). Sync refreshes, takes the live broadcast, else the next upcoming one (`broadcastType=all`, so the persistent "Stream now" one counts), and PUTs its snippet with the title and, if added, the description. YouTube clears snippet values left out and requires `scheduledStartTime`, so the broadcast's own values are sent back. The API can't set the game, so the category isn't synced; titles over 100 characters fail. With no live or scheduled broadcast it fails with a message. While the Google app is in Testing, only its test users can sign in, and their sign-in expires after 7 days. `youtube-api.hpp` is the tested part.
- `worker.hpp` is the shared one-job-at-a-time thread both platforms use; `url-form.hpp` the percent-encoding.
- The page sends text fields with `setInfo` when a field loses focus, and ignores incoming state for the field being edited.

## Things that are easy to get wrong

- The page's CSP blocks the network. Platform API calls must be made from C++ (libcurl ships with OBS), never from the page, and tokens never go to the page.
- Twitch refresh tokens from a public client work once: every refresh returns a new one, which must be saved even when the rest of the sync fails (`keepTwitchToken`), or the user is signed out.
- A failed token refresh drops the saved sign-in only on 400/401 (`Http::signedOut`); any other failure keeps it, so a platform outage doesn't sign the user out.
- Renaming or moving the folder breaks the CMake caches in `build_x64/` and `.deps/obs-studio-*/build_*`: delete them and configure again.
- `.gitignore` is an allowlist, as in the other plugins.
