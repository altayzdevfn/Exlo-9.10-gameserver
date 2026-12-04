# Exlo-9.10-gameserver

A Fortnite **Chapter 1 Season 9 (v9.10)** gameserver, originally made for the fan project **Exlo**.
Exlo has shut down, so the gameserver is now public.

> ⚠️ **Notice**
> - This is an old gameserver. Not everything works properly.
> - It is **no longer maintained**. Issues and pull requests may not be answered.
> - The original Exlo backend no longer exists, so all API features are off by default.

## Features
- Battle Royale on `Athena_Terrain`
- Building, inventory, looting and abilities
- Optional late game mode
- Optional 1v1 map (needs Exlo's custom map files, which are **not** included)

## Requirements
- Windows
- Visual Studio 2026 with the **Desktop development with C++** workload (the project uses the v145 toolset and C++20).
  On Visual Studio 2022, change the Platform Toolset to v143 under Project → Properties.
- A Fortnite **9.10** build
- A backend/launcher that can start 9.10 as a server and inject a DLL

## Building
1. Open `Exlo-GS.slnx` in Visual Studio.
2. Set the configuration to **Release | x64**.
3. Build with **Build → Build Solution**. The output is `Exlo-GS.dll`.

## Usage
Inject `Exlo-GS.dll` into the 9.10 game process with your launcher.
After about 5 seconds a console opens, the hooks are set up, and the map loads.

## Configuration
Edit `Exlo-GS/Configuration.h` before you build:

| Setting | What it does |
|---|---|
| `bIsLateGame` | Enables late game mode |
| `bIs1V1Map` | Loads the 1v1 map instead of the normal island |
| `bIsProd` | Sends requests to the Exlo backend. **Leave this `false`**: the backend is offline. |
| `Region` / `Playlist` | Region and playlist the server uses |

Don't change the settings marked `DO NOT TOUCH`.

## Credits
- Made by @andreux2025 and a developer who wanted to stay anonymous.
- [MinHook](https://github.com/TsudaKageyu/minhook) for function hooking
- [Dumper-7](https://github.com/Encryqed/Dumper-7) for generating the SDK

## Disclaimer
This project is not affiliated with or endorsed by Epic Games.
Fortnite is a trademark of Epic Games, Inc. This project is for educational purposes only.
