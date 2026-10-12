# STK Multistream

An OBS Studio plugin that adds a native **Stream Toolkit Multistream** dock for streaming to Twitch, YouTube and Kick at once.

1. Set your main destination in OBS **Settings > Stream** as usual (Twitch or YouTube work best).
2. In the dock, click the gear next to the other platforms and paste their stream keys.
3. Press OBS's normal **Start Streaming**. The extra destinations start and stop with it.

Extra destinations reuse the main stream's encoder, so there is no added CPU or GPU load, only extra upload bandwidth.

## Build (Windows)

Requirements: Visual Studio 2022 (with the "Desktop development with C++" workload) and CMake 3.28+.

```powershell
cmake --preset windows-x64
cmake --build --preset windows-x64 --config RelWithDebInfo
```

The first configure downloads the OBS sources, prebuilt deps and Qt6 (a few hundred MB). Downloads are verified against the hashes in `buildspec.json`.

## Install for testing

Close OBS, then copy the plugin into OBS's per-user plugin folder (no admin needed):

```powershell
$src = "build_x64\rundir\RelWithDebInfo"
$dest = "$env:ProgramData\obs-studio\plugins\stk-multistream"
New-Item -ItemType Directory -Force "$dest\bin\64bit", "$dest\data" | Out-Null
Copy-Item "$src\stk-multistream.dll" "$dest\bin\64bit\"
Copy-Item "$src\stk-multistream\*" "$dest\data\" -Recurse -Force
```

Restart OBS, then open **Docks > Stream Toolkit Multistream**.

## Security notes

- **Stream keys are encrypted at rest** on Windows with DPAPI, tied to your Windows user. They are never logged or shown in the dock, and the key field hides itself again 10 seconds after "Show".
- On macOS and Linux keys are not yet encrypted; the settings file is restricted to the current user, as OBS does for its own keys.
- Server URLs must be `rtmp://` or `rtmps://`, and keys can't contain spaces or control characters. The settings dialog warns when a custom address is unencrypted `rtmp://`.
- Twitch's default ingest is plain `rtmp://`, so its key is sent unencrypted. That is a Twitch limitation, the same as OBS itself.
- The plugin is built with DEP, ASLR and Control Flow Guard, and CI actions are pinned to exact commits.

## Known limits

- Twitch **Enhanced Broadcasting** (multiple video encodes) can't be shared; the dock shows an error asking you to turn it off.
- Optional platform logos can be added as `twitch`, `youtube` and `kick` (`.svg` or `.png`, under 512 KB) in the plugin's `data/icons` folder.
