# STK Multistream

An OBS Studio plugin that adds an **STK Multistream** dock for streaming to Twitch, YouTube and Kick at once. It works fully offline: the dock is a page bundled with the plugin, never loaded from the web.

1. Set your main destination in OBS **Settings > Stream** as usual. If it's Twitch, YouTube or Kick, that row says "Configure in OBS settings"; any other service shows above the list.
2. In the dock, click another platform's name to open it, paste its stream key (and, for Kick, its stream URL), and Save. Use the switch to turn it on or off, the lock to stop accidental changes, and drag the handle to reorder. All of this also works while you are live: switching a destination on or off starts or stops just that one.
3. Press OBS's normal **Start Streaming**. The destinations that are switched on start and stop with it.

Extra destinations reuse the main stream's encoder, so there is no added CPU or GPU load, only extra upload bandwidth.

## Build (Windows)

Run these from the `stk-multistream` folder.

Requirements: Visual Studio 2026 (with the "Desktop development with C++" workload), CMake 4.2+ and Node.js (configuring builds the dock page in `dock-ui/`).

```powershell
cmake --preset windows-x64
cmake --build --preset windows-x64 --config RelWithDebInfo
```

The first configure downloads the OBS sources, prebuilt deps and Qt6 (a few hundred MB). Downloads are verified against the hashes in `buildspec.json`.

## Install for testing

Close OBS, then copy the plugin into OBS's per-user plugin folder (no admin needed):

```powershell
$dest = "$env:ProgramData\obs-studio\plugins\stk-multistream"
New-Item -ItemType Directory -Force $dest | Out-Null
Copy-Item -Recurse -Force "build_x64\rundir\RelWithDebInfo\stk-multistream\*" $dest
```

This is the OBS 32+ layout (`stk-multistream\stk-multistream.dll` plus `stk-multistream\data\`), which needs OBS 32 or later. If an older install left a `bin` folder in there, delete it; OBS lists a plugin loaded from `bin\64bit` as "Legacy".

Restart OBS, then open **Docks > STK Multistream**. The dock needs OBS's browser support, which the standard Windows and macOS builds include.

## Security notes

- **Stream keys are encrypted at rest** on Windows with DPAPI, tied to your Windows user. They are never logged and never sent to the dock page: a saved key shows only as dots, and an untouched field keeps the saved value.
- On macOS and Linux keys are not yet encrypted; the settings file is restricted to the current user, as OBS does for its own keys.
- Server URLs must be `rtmp://` or `rtmps://`, and keys can't contain spaces or control characters.
- The dock page is a local file with a Content Security Policy that blocks all network access. It talks to the plugin only through its own browser panel, so no other program or web page can reach it.
- Twitch's default ingest is plain `rtmp://`, so its key is sent unencrypted. That is a Twitch limitation, the same as OBS itself.
- The plugin is built with DEP, ASLR and Control Flow Guard.

## Known limits

- Twitch **Enhanced Broadcasting** (multiple video encodes) can't be shared; the dock shows an error asking you to turn it off.
