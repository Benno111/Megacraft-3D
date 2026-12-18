# Megacraft 3D

An original creative voxel sandbox in C using the public **Benno111 Engine**. Explore seed-generated rolling hills, dunes, waterways, forests and mineral deposits, and construct with 128 distinct 16×16 pixel materials. Three airborne survey scouts use the engine's grid A* pathfinder to navigate around blocks.

## Build
Requires a C compiler, CMake 3.20+, Git, and on Linux the raylib X11/OpenGL/audio development packages (see CI). The pinned engine and its own pinned raylib dependency are acquired from public URLs; no API key or GitHub token is required. The initial configure needs internet access. You can also use an existing checkout of the engine feature revision with `-DMEGACRAFT_ENGINE_SOURCE_DIR=/path/to/Benno111Engene`.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
./build/megacraft
```

On Windows use `build/Release/megacraft.exe` with a multi-config generator. Keep the adjacent `assets/blocks.png` folder. Use the desktop keyboard/mouse controls below, or the mobile controls described further down.

## Controls
- WASD: move; mouse: look; Space: jump/swim up; Ctrl: swim down; Shift: sprint.
- Left click: remove a block; right click: place the selected material. Select blue water in the palette to remove a water source.
- Mouse wheel / 1–9: select materials; E: full material palette.
- F5: save edited blocks; Esc: pause/resume; F10: exit. Edits also save on normal exit.

## Architecture
- Engine `VoxelWorldStream`, `VoxelGet`, and `VoxelSet` manage 16×16×64 editable column chunks, at most 25 active chunks in the default radius (the engine permits 49). World generation is coordinate/seed-based and works across positive and negative boundaries; the playable area streams as the player travels. Horizontal coordinates use a rebased world origin; the engine only indexes nearby chunks, while wide global keys identify terrain and edits.
- Engine `VoxelWaterStep` and `VoxelWaterContains` simulate spreading sources and immersion; only the immediate 17×17-column region steps every 0.4 seconds. Fluid simulation pauses outside this region. Generated sea and placed sources persist; transient flow is recalculated rather than saved.
- Engine `NavFind` navigates survey scouts on an obstacle-aware local horizontal grid, not a fully 3D walking-mob navigation system.
- Engine `RunGameLoop` owns the draw/update lifecycle. Game-specific collision, terrain/block generation, material palette, edit storage and face-culled chunk mesh construction sit above it.
- Original textures: the committed 256×128 RGBA atlas contains 128 unique 16×16 tiles. Regenerate the atlas and block registry with `python3 tools/make_textures.py` (standard library only). Add `--individual` to export the individual PNGs. Water uses transparency; glass and luminous blocks are currently solid decorative materials.
- Each map has a separate edit log (up to 65,536 changed blocks) and player save. The starting seed is fixed; this is a single-player creative prototype.

The engine voxel/water extension is pinned to commit `8262a5d8d842dcefacc792dd81e1ff8b5bdfcecd` on its public feature branch; see [engine PR #7](https://github.com/Benno111-Internal-Projects/Benno111Engene/pull/7).

No assets, characters, or code from Minecraft are used. Megacraft 3D uses GPL-3.0 as the engine is GPL-3.0.

## Mobile builds

Android and iOS are built by separate GitHub Actions workflows on every push and PR.
The public engine dependency remains pinned and requires no API key.

- **Android:** open the `megacraft-android` artifact for a test-signed optimized APK (arm64-v8a and x86_64). Android 6.0 or later is required. Build locally in `android/` using JDK 17, Gradle 8.10.2, Android SDK 35, NDK 27.2.12479018 and CMake 3.22.1: `gradle :app:assembleRelease`. The release test build uses the debug signing key, which may change between CI machines; it is not intended for Play Store publication.
- **iOS:** open the `megacraft-ios-unsigned` artifact for an arm64 device IPA (iOS/iPadOS 15+). It is **unsigned** and needs signing or sideloading before installation. Build locally on macOS with Xcode: see `.github/workflows/ios.yml` for the CMake and packaging commands.
- Mobile controls: left joystick moves, slide on the right to look, use Jump/Dive and Break/Place buttons, tap the material card to choose blocks. Pause and Save are at the top. Changes automatically save after a short interval into the application's private storage.

## Player progress and travel

iOS now selects the engine's native Metal renderer before window creation; other
platforms retain their existing graphics backend. Jump while swimming upward to
receive a 9 m/s upward boost as the player leaves the water.

Press T or tap Teleport to enter X/Z coordinates. Decimal values and scientific
notation (such as `1e100` or `-1.25e308`) are accepted; the former signed
64-bit teleport limit no longer applies. Global block keys are 1056-bit
signed integers, with headroom for local travel, and cover every finite
binary64 coordinate. Floating-point player movement and rendering stay local;
absolute block identities are kept exact to avoid losing neighboring blocks
above 2^53. The world rebases on chunk boundaries when traveling long distances.
There is still a finite representational limit, rather than a mathematically
infinite address space. The game finds the destination surface automatically.
Integer destinations center the player in the target block; decimal destinations
retain their sub-block offset where collision allows. Spawn returns to the
origin area. Teleporting does not count as distance walked.

## World maps and climate

Open Pause > World maps to switch between independently saved maps:
Classic (original terrain), Diverse (new default for fresh installations),
Highlands, Plains, Archipelago, Desert, Frozen, and Rainlands.
The current world is saved before switching; existing legacy saves stay in
Classic. Climate and terrain are seed-based, continuous across chunk borders,
and independent of the current render origin. Temperature and moisture
noise fields determine forests, deserts, tundra and snow-covered ground;
continental, relief and river fields generate oceans, beaches, hills,
mountain ranges, flat plains and river channels. The HUD shows the local
biome and procedural temperature/moisture estimates. The terrain is still
64 blocks high. The preset parameters are in `src/world.c`.

`player_stats.json` (Classic) and `player_stats.<map>.json` (other maps) are
separate from the world edit logs. JSON version 3 writes exact global X/Z
block coordinates as decimal strings and fractional offsets as decimal
numbers. Older version 1/2 player saves and `MEGACRAFT1`/`MEGACRAFT2` edit
logs are read automatically; version 3 edit logs save exact global chunk
keys, local block indices and map preset. The selected map is remembered
in `world_map.cfg`. Each player save includes the seed, camera angles,
selected material, time played, distance traveled, blocks placed/broken,
normal jumps, water exits and teleports.
It loads at startup if the world seed matches. Save/F5 writes both
files, and mobile autosaves the player approximately every eight seconds during
play. Restore Player in the pause menu or F9 reloads the last player snapshot
without undoing world edits. Player saves use app-private storage on mobile; on
desktop they live in the working directory. Delete the JSON to start with a
fresh player. The Android writer uses the engine's internal-storage wrapper;
desktop and iOS replace the JSON via a temporary file.
