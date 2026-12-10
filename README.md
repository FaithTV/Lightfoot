# Lightfoot

My year 3 game for uni.

A top-down 2D stealth heist game in C++17 with SFML 2.6 and Box2D v3. The thief breaks in, steals the loot and escapes past guards whose vision cones are blocked by walls. The loot slows you down, makes you louder or ties up your hands, depending on the level.

## Requirements

| What | Version |
|---|---|
| Windows | 11 x64 (10 x64 also works) |
| Visual Studio | 2022 or later with "Desktop development with C++" (MSVC, C++17) |
| CMake | 3.16 or later (comes with Visual Studio) |
| SFML | 2.6.2 (git submodule `lib/SFML`, built from source) |
| Box2D | 3.2.0 (git submodule `lib/box2d`, built from source) |
| OpenAL Soft | the `openal32.dll` that ships with SFML 2.6.2 |
| Inno Setup | 6.x, only to build the installer |

## Build

1. `git submodule update --init --recursive`
2. Open the folder in Visual Studio as a CMake project and pick the **x64 Debug** or **x64 Release** preset, or from a VS x64 developer prompt:
   - `cmake --preset x64-release`
   - `cmake --build --preset x64-release`
3. The game is in `out/build/<preset>/bin`. That folder (exe, DLLs and `resources/`) runs on its own when copied anywhere. The Release build has no console window and includes the Visual C++ runtime DLLs, so it runs on a PC without Visual Studio.

## Installer

With Inno Setup 6 installed, build the Release preset and then:

- `cmake --build --preset x64-release --target installer`

This makes `installer/output/Lightfoot-Setup-1.0.0.exe`, a single file that installs the game and everything it needs, adds Start menu (and optional desktop) shortcuts, and adds an uninstaller to Windows' Apps list. Settings and best scores are saved in `%APPDATA%\Lightfoot`; uninstalling removes them too.

## Controls

WASD move, Left Ctrl sneak, Left Shift sprint, E interact, Q drop loot, hold and release left mouse to throw a coin, Esc pause. Controllers work too, and every action can be remapped in Options → Controls.

See `resources/sounds/CREDITS.md` for sound credits and `resources/music/CREDITS.md` for music credits.
