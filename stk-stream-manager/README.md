# STK Stream Manager

An OBS Studio plugin that adds an **STK Stream Manager** dock for setting your stream info (title, category, and per-platform extras) once for Twitch, YouTube and Kick from one place.

**Work in progress:** Twitch and Kick sync the title and category; YouTube syncs the title and description of your live or next scheduled stream. Building Kick and YouTube support needs their client secrets in `kick-secret.txt` and `youtube-secret.txt` (git-ignored).

## Build (Windows)

Run these from the `stk-stream-manager` folder.

Requirements: Visual Studio 2026 (with the "Desktop development with C++" workload), CMake 4.2+ and Node.js (configuring builds the dock page in `dock-ui/`).

```powershell
cmake --preset windows-x64
cmake --build --preset windows-x64 --config RelWithDebInfo
```

The first configure downloads the OBS sources, prebuilt deps and Qt6 (a few hundred MB). Downloads are verified against the hashes in `buildspec.json`.

## Install for testing

Close OBS, then copy the plugin into OBS's plugin folder:

```powershell
$dest = "$env:ProgramData\obs-studio\plugins\stk-stream-manager"
New-Item -ItemType Directory -Force $dest | Out-Null
Copy-Item -Recurse -Force "build_x64\rundir\RelWithDebInfo\stk-stream-manager\*" $dest
```

Restart OBS, then open **Docks > STK Stream Manager**. The dock needs OBS's browser support, which the standard Windows and macOS builds include.
