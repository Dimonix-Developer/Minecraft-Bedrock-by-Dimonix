# Separate Bedrock splash screen

The Windows package now contains three independent executables:

- `DimonixBedrockLauncher.exe` — startup launcher.
- `DimonixBedrockSplash.exe` — separate branded splash window; closes itself after its short animation.
- `MinecraftBedrockByDimonix.exe` — game prototype window.

Start the game through `DimonixBedrockLauncher.exe`. It waits for the splash process to finish, then starts the game executable. Keep all three EXE files in the same folder.

The splash is not embedded in the game executable and can be redesigned independently. The current game remains an early Windows UI prototype; a full 3D Bedrock-compatible game is not implemented yet.
