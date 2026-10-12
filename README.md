# STK Multistream

An OBS Studio plugin that adds a native **Stream Toolkit Multistream** dock for streaming to Twitch, YouTube and Kick at once.

Status: scaffold. The dock currently holds a single `Test` button that writes a line to the OBS log.

## Build (Windows)

Requirements: Visual Studio 2022 (with the "Desktop development with C++" workload) and CMake 3.28+.

```powershell
cmake --preset windows-x64
cmake --build --preset windows-x64 --config RelWithDebInfo
```

The first configure downloads the OBS sources, prebuilt deps and Qt6 (a few hundred MB).

## Install for testing

Copy the built DLL into OBS's per-user plugin folder (no admin needed):

```powershell
$dest = "$env:ProgramData\obs-studio\plugins\stk-multistream\bin\64bit"
New-Item -ItemType Directory -Force $dest
Copy-Item build_x64\RelWithDebInfo\stk-multistream.dll $dest
```

Restart OBS, then open **Docks > Stream Toolkit Multistream**.
