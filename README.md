# Lightfoot

My year 3 game for uni.

A top-down 2D stealth heist game in C++17 with SFML 2.6 and Box2D v3. The thief breaks in, steals the loot and escapes past guards whose vision cones are blocked by walls. The loot slows you down, makes you louder or ties up your hands, depending on the level.

## Build

1. `git submodule update --init --recursive`
2. Open the folder in Visual Studio as a CMake project (or `cmake --build out/build/x64-debug` from a VS x64 developer prompt).
3. Run the `lightfoot` target. Its bin folder (exe, DLLs and `resources/`) runs on its own when copied anywhere.

## Controls

WASD move, Left Ctrl sneak, Left Shift sprint, E interact, Q drop loot, hold and release left mouse to throw a coin, Esc pause.

See `resources/sounds/CREDITS.md` for sound credits and `resources/music/CREDITS.md` for music credits.
