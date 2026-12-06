# STK

An OBS Studio plugin with three docks for streaming to Twitch, YouTube and Kick:

- **STK Multistream**: stream to several platforms at once, alongside OBS's own Start Streaming button.
- **STK Chat**: your Twitch, YouTube and Kick chats in one dock, as tabs, stacked or side by side.
- **STK Stream Manager**: set your title and category once and sync them to each platform. **Work in progress:** Twitch and Kick sync the title and category; YouTube syncs the title and description of your live or next scheduled stream.

It replaces the separate `stk-multistream`, `stk-chat` and `stk-stream-manager` plugins and brings their settings across.

## Build (Windows)

Run these from the `stk-plugin` folder.

Requirements: Visual Studio 2026 (with the "Desktop development with C++" workload), CMake 4.2+ and Node.js (configuring builds the dock pages in `dock-ui/`). Stream Manager's Kick and YouTube sign-ins need their client secrets in `kick-secret.txt` and `youtube-secret.txt` (git-ignored); without them the build still works.

```powershell
cmake --preset windows-x64
cmake --build --preset windows-x64 --config RelWithDebInfo
```

The first configure downloads the OBS sources, prebuilt deps and Qt6 (a few hundred MB). Downloads are verified against the hashes in `buildspec.json`.

## Install for testing

Close OBS, then copy the plugin into OBS's plugin folder:

```powershell
$dest = "$env:ProgramData\obs-studio\plugins\stk"
New-Item -ItemType Directory -Force $dest | Out-Null
Copy-Item -Recurse -Force "build_x64\rundir\RelWithDebInfo\stk\*" $dest
```

If the old plugins are installed, delete their folders (`stk-multistream`, `stk-chat`, `stk-stream-manager`) from `%ProgramData%\obs-studio\plugins\`. Their settings are copied across the first time STK loads; while an old plugin is still there, STK leaves out that dock and says so.

Restart OBS, then open the docks from the **Docks** menu. They need OBS's browser support, which the standard Windows and macOS builds include.
