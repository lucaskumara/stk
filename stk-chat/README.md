# STK Chat

An OBS Studio plugin that adds an **STK Chat** dock for following your Twitch, YouTube and Kick chats inside OBS: in tabs, stacked in one column, or side by side.

1. Open **Docks > STK Chat** and click **Add a channel** (or the gear).
2. Click a platform, enter your channel (a name, an @handle or a link to the channel) and Save. Use the switch to show or hide its chat, the lock to stop accidental changes, and drag the handle to reorder chats. Pick **Tabs**, **Stacked** or **Side by side** under Layout.
3. Close settings with the gear. Each chat is that platform's own chat page.

YouTube chat belongs to a live video, not a channel, so the YouTube chat waits until your channel is live, checking every 10 seconds while you're looking at it. A scheduled stream doesn't count until it starts.

The chats are each platform's own popout chat page. If you sign in to a platform inside its chat, you can send messages from its own chat box; sign-ins are kept between sessions in a cookie store used only by this dock.

## Build (Windows)

Run these from the `stk-chat` folder.

Requirements: Visual Studio 2026 (with the "Desktop development with C++" workload), CMake 4.2+ and Node.js (configuring builds the dock page in `dock-ui/`).

```powershell
cmake --preset windows-x64
cmake --build --preset windows-x64 --config RelWithDebInfo
```

The first configure downloads the OBS sources, prebuilt deps and Qt6 (a few hundred MB). Downloads are verified against the hashes in `buildspec.json`.

## Install for testing

Close OBS, then copy the plugin into OBS's plugin folder:

```powershell
$dest = "$env:ProgramData\obs-studio\plugins\stk-chat"
New-Item -ItemType Directory -Force $dest | Out-Null
Copy-Item -Recurse -Force "build_x64\rundir\RelWithDebInfo\stk-chat\*" $dest
```

This is the OBS 32+ layout (`stk-chat\stk-chat.dll` plus `stk-chat\data\`), which needs OBS 32 or later. If an older install left a `bin` folder in there, delete it; OBS lists a plugin loaded from `bin\64bit` as "Legacy".

Restart OBS, then open **Docks > STK Chat**. The dock needs OBS's browser support, which the standard Windows and macOS builds include.

## Privacy and security notes

- Channels are saved in `chats.json` in OBS's plugin config folder. They are public names; nothing secret is stored.
- The dock's own page (header, tabs, settings) is a local file with a Content Security Policy that blocks all network access. The platforms' chat pages load in separate browser panels and can't reach it.
- To find a YouTube channel's live video, the plugin fetches the channel's public `/live` page from youtube.com, as a browser would. No API key, so no API quota. It does this only while the YouTube chat is on and the dock is open.

## Not done yet

- Opening a chat in its own OBS dock (the "pop out" button in the design).
- Live status for Twitch and Kick. Only YouTube is checked, because its chat needs it.
