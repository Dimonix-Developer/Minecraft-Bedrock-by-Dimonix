# Minecraft Bedrock by Dimonix

An original C++ voxel sandbox game with a Bedrock-inspired, cross-device design.

> Independent project by Dimonix. Not affiliated with Mojang or Microsoft. It will use original code, branding, UI artwork, textures and sounds—not Minecraft's proprietary files or Xbox branding assets.

## Target platforms

- **Windows PC:** primary desktop application and first release target.
- **Android phones/tablets:** planned mobile build with touch controls and adaptive UI.
- **Xbox consoles:** long-term target, subject to Microsoft's official developer access, platform SDK, certification and publishing requirements. A regular Windows build cannot simply be installed on an Xbox.

## Startup and interface

The game will have an original cinematic console-style startup screen inspired by the clean presentation of console games. It may use a custom animation, sound and Dimonix logo. It will not reproduce the official Xbox splash screen, logo animation or proprietary audio.

The Bedrock-inspired UI will adapt to:
- Keyboard and mouse on Windows
- Touch controls on Android
- Controller navigation on supported devices

## Planned gameplay

- Block-based 3D worlds and procedural terrain
- First-person movement, camera and collision
- Mining and placing blocks
- Hotbar, inventory and crafting
- Survival and Creative modes
- Health, hunger, day/night and creatures
- World save/load
- Graphics, audio and control settings

## Development roadmap

1. **Windows prototype:** startup screen, main menu, player, camera and a small block world.
2. Chunk generation, mining, placement and hotbar.
3. Inventory, crafting and world persistence.
4. Survival systems, creatures, sound and settings.
5. Android build with touch UI and mobile performance work.
6. Investigate Xbox release requirements and pursue official access if available.

## Technology

- C++17 or newer
- CMake
- Cross-platform rendering/input layer, selected for Windows and Android support

This is a staged roadmap. Features are not considered complete until implemented and tested on their target platforms.
## Current Windows prototype

The repository now includes a first native Windows shell: a Dimonix-branded startup screen followed by a main menu with Play, Settings and About entries. This is an interface milestone only; the 3D world, player and block mechanics are not implemented yet. The Play entry currently displays a milestone notice.

### Build on Windows

1. Install Visual Studio 2022 Build Tools with the **Desktop development with C++** workload and CMake.
2. Open PowerShell in the repository folder.
3. Run:

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
.\build\Release\MinecraftBedrockByDimonix.exe
```

A GitHub Actions workflow also builds the Windows executable on pushes to `main`; download it from the workflow run's Artifacts section after a successful run.
