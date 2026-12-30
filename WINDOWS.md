# LUCID — Bay City for Windows

**1.0.1 · Private build kit · Windows x64**

This kit contains the Unreal project, game content, artwork and packaging tools. It needs a Windows build before anyone can play it. Keep the source ZIP private. The Linux release is separate.

## Make the game

1. On a 64-bit Windows PC, install **Unreal Engine 5.9** with Windows support. The original content was saved with 5.9.0. Install **Visual Studio 2022 17.14** with Game development with C++, an up-to-date MSVC v143 14.44 x64 toolset and Windows SDK 10.0.26100.0. The tool versions follow the engine's `Engine/Config/Windows/Windows_SDK.json`. See [Epic’s Visual Studio setup guide](https://dev.epicgames.com/documentation/en-us/unreal-engine/setting-up-visual-studio-development-environment-for-cplusplus-projects-in-unreal-engine).
2. Extract the whole kit to a short, writable local path such as `C:\Bay`. Keep the files together. Do not open the project in an older editor. Close Unreal Editor before building.
3. Double-click **BuildWindows.cmd**. The script looks up the Epic installation, builds the editor module and runs Unreal's [packaging process](https://dev.epicgames.com/documentation/en-us/unreal-engine/packaging-your-project). The first cook compiles shaders for both DirectX versions and can take a while.
4. Open the new time-stamped directory inside **dist**. There will be a game folder, a player ZIP and its SHA-256 checksum. The build stages a new copy on every run. A failed build leaves earlier releases alone.

For a custom engine path, open PowerShell in the extracted folder and run the following. Set the path to the folder containing `Engine`. Use `-CheckOnly` to check the environment without starting the build. The compiler and SDK are validated by UnrealBuildTool when the build runs.

```powershell
$env:UE_ROOT = 'D:\Epic Games\UE_5.9'
.\BuildWindows.cmd
```

For an optional interaction check on **both** renderers, use this instead of the double-click build. It loads the city offscreen with disposable save files, exercises the menus and activities, and checks the log before packaging. This needs a GPU that supports both modes.

```powershell
powershell.exe -NoProfile -ExecutionPolicy RemoteSigned -File .\scripts\BuildWindows.ps1 -Review
```

The review logs are under `build\win\<run>\`. If the build fails, look for the first UnrealBuildTool or AutomationTool error in the console. If a script is blocked by local policy, use an approved development machine. No permanent change to PowerShell policy is required.

## Check the player copy

Extract the **player ZIP** into a different folder, ideally on a PC without Unreal Editor. The normal game opens from **LUCID.exe** using DirectX 12 and Shader Model 6. If prompted, install the bundled Microsoft Visual C++ runtime. Use **Compatibility.cmd** for DirectX 11 and Shader Model 5 with lighter graphics at 1280 × 720.

- [ ] Start the city, move and look around. Check sound, the map, traffic and weather.
- [ ] Open the guide, visit CHROMA and take a photograph. Open the pass with P from the pause menu and export with Enter. Check both images in Pictures under LUCID.
- [ ] Change a setting, quit from the pause menu and start again. Check Continue, location and the setting.
- [ ] Close the game and launch Compatibility.cmd. Confirm the city and the same profile load.
- [ ] Share only the player ZIP and optional checksum after those checks pass. Keep the player guide, terms and notices in the archive.

## Move progress

With the game closed, back up both profiles first. Copy the Linux progress files from `~/.local/share/LUCID/` to `%LOCALAPPDATA%\LUCID\BayCity` and the prints from `~/Pictures/LUCID/` to the Windows Pictures folder under `LUCID`. Skip preferences.txt to start with fresh display settings. The Windows build honors redirected Pictures folders. Avoid replacing newer progress.

## Verification status

The shared code compiled and the city interaction review passed on Linux. PowerShell packaging was checked with a synthetic stage. Native Windows compilation, DirectX rendering and Windows save behavior still need the checks above. No Windows executable is included in this kit.
