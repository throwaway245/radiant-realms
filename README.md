# Radiant Realms: Frontier Campaign

Radiant Realms is a playable real-time strategy game written in C++17 with SDL3. Build a settlement, gather finite resources, and lead your company across the frontier.

## Build and run

The native C++17 game lives in [`app/`](app/). Build and test it with CMake:

```sh
cmake -S app -B app/build -DCMAKE_BUILD_TYPE=Release
cmake --build app/build
ctest --test-dir app/build --output-on-failure
./app/build/radiant-realms
```

The native game opens on the Radiant Realms main menu. Click **World Map** or press **Enter** to choose a level. Click the gold **Test Level** marker or its label to enter the existing world. The other locations are placeholders: hover or click a lock to see its name. Use the arrow keys or **Tab** to cycle through locations and **Enter** to select one. **Back** or **Esc** returns to the main menu. Click **Level Editor** or press **E** there to author a separate circular map.

The C++ frontend lives in `app/src/frontend.cpp`; `app/src/main.cpp` is the entry point. Simulation, presentation labels, save, and audio code live in separate engine modules. The renderer draws the whole frame into a fixed 960x540 logical pixel canvas using direct `SDL_GPU` batched atlas rendering (`app/src/gpu_canvas.cpp`) with nearest-neighbour scaling into a centered 16:9 viewport; a logged `SDL_Render` streaming-texture fallback keeps software and headless sessions working. VSync paces accelerated frames, with a precise 60 Hz fallback cap when VSync is unavailable. Arclands' 16px art is snapped to the Ekko-64 palette at load time and stays crisp at any window size. Terrain assembles from the bundled Arc Lands ground atlas (eight flecked variants per family plus 3x3 patch blocks for organic transitions, and Ekko-64 recolored variants for dirt, cobble, and sand). Group move orders form a centered, compact grid around the order point, and selected buildings show their rally path and destination on the ground. Capture a frame headlessly with `app/tools/screenshot.sh out.png [frames] [zoom] [advance-seconds] [click]`; it builds on demand and drives SDL's dummy video driver, so it works on machines without a display. `RR_BENCH=1` on the same run prints per-stage render timings, and `RR_SAVE=<file>` renders a specific save instead of a throwaway one.

The game runs in an SDL3 window on both Linux and Windows, using the same input, drawing, and sprite-rendering code on each platform. SDL selects the native desktop driver at runtime (including Wayland or X11 on Linux and Win32 on Windows). Bundled Arclands PNG sprites are loaded through `SDL3_image`'s built-in `stb_image` decoder. The playable Test Level is a 224x192 mountain-ringed frontier valley featuring the fortified central town of Sunhaven, the winding Azure River crossed by four cobbled bridges, eight multi-level terraced hills (elevations 1–3), outlying corrupted raider camps, and the northeastern Dreadspire Acropolis. The C++ engine includes all player/enemy unit and building classes, continuous movement, finite resources, construction and training queues, research, combat, relics, enemy waves, saves, fog of war, biomes, hills, weather, and seasons. CMake fetches and builds pinned SDL3 and SDL3_image releases when configuring the app; a C++17 compiler, CMake, and native video development packages for the target Linux session are needed. CTest also checks SDL input translation, palette snapping, and pixel-color output on the dummy video driver.

Controls: WASD/arrows pan; mouse wheel zooms; left-click selects, box-selects, places, or casts; right-click moves/attacks. The compact HUD trays accept mouse clicks for tab switching, building placement, unit training, research, and pausing. **1–0** select buildings; **V/R/K/E/M/P** queue units; **F** selects the army; **Z/X** toggle move/attack-move; **Q** aims Solar Flare; **G/B/N** set Aggressive/Hold/Defend stance; **Shift+R** sets a rally point; **T/U/J** open research, upgrade the Keep, and open the field guide; **Space** pauses; **+/-** changes speed; **Y** calls the next raid early; **F1–F5** assign worker roles (Shift removes one); **Ctrl+M** toggles audio mute; **H** returns to the Keep. Saves use the platform's user-data location (Windows `%APPDATA%/RadiantRealms/save.dat`; Linux `$XDG_DATA_HOME/radiant-realms/save.dat` or `$HOME/.local/share/radiant-realms/save.dat`).

### Native level editor

The editor starts with an empty, fully visible grass circle. **New** offers diameters of 48, 72, 96 or 120 tiles. Pan with WASD, the arrow keys, middle drag or the small map. Zoom with the wheel and press **H** to recenter. **G** toggles the grid. Nothing gathers, fights, builds or changes season while editing.

- Pick a group in the dock (Tab) and a tool (1-7). Left-click to stamp or drag to paint. Red footprints indicate blocked placement. Right-click or **E** erases on the selected layer: restore grass, lower a hill by one level or remove a prop.
- **Terrain** paints seven ground types, including on high ground. **[** and **]** resize both terrain and hill brushes from 1x1 to 7x7 tiles.
- **Hills**: drag **Raise** to add one of three height levels; paint a second or third pass to build higher terraces. **Lower** removes one level at a time. **Slope** opens an edge tile to adjacent dry ground exactly one level below, so ramps connect both ground-to-hill and terrace-to-terrace. Paint several for a wide approach. Use **Raise** on a slope to close it. Filling in its last lower approach closes the slope automatically.
- **Nature** includes harvestable trees, berries, stone and gold. **Props** adds set dressing. Place completed buildings, villagers, troops and enemies on any level without paying costs or unlocking blueprints. Keep slopes clear and building footprints entirely on one level.
- **Ctrl+Z / Ctrl+Y** undo or redo a stroke. **Save** and **Open** use six slots in `levels/level-1.rrlevel` through `levels/level-6.rrlevel`, beside the native campaign save. **Ctrl+S** saves to the current slot; **Ctrl+Shift+S** picks another. An asterisk marks unsaved changes.
- To try a level, place one player Keep and at least one enemy building, then choose **Playtest**. **Esc** returns to the unchanged design and camera. Playtests never write campaign saves. **Menu** or **Esc** in the editor returns to the title screen.

### Windows native build

Open `app/` in CLion with the Visual Studio toolchain, build the `radiant-realms` target, and run it. CMake fetches the pinned SDL3 and SDL3_image sources (PNG decoding uses `stb_image`, so no separate zlib/libpng build is needed). The Windows CI workflow builds the game, runs tests, and smoke-tests window startup and shutdown through `.github/workflows/native-windows.yml`.

## Play the first chapter

1. Select **Lumber Camp** or press **2**, then click a clear patch of land. A villager constructs the camp and it becomes a timber depot.
2. Recruit two Spearmen from the starting Barracks. Press **F** to select your army and right-click to issue orders. Use **Q** to aim the Warden's Solar Flare.
3. Research defenses or archery, survive raids, then scout northeast. Destroy the Dread Stronghold and the other enemy outposts to unlock the next realm.

Villagers look after themselves: when a raider closes in they drop their work, shelter beside the Keep or the nearest Watchtower, and return to the same deposit once the danger has passed. Right-click a damaged building with villagers selected to repair it, or assign builders (**F5**) and they mend battle damage on their own once nothing is left to construct; repairs are free but take twice as long as construction. Soldiers in the Defend stance guard a post (where they were last ordered or came to rest), only engage threats near it, and walk back once the fight is over, so a garrison cannot be lured away one raider at a time. Aggressive troops still roam freely.

Use WASD or the arrow keys to pan, scroll to zoom, **H** to return to the Keep, and **Space** to pause. Press **J** for the in-game Field Guide. Progress is saved automatically to your local user-data directory.

Weather fronts periodically bring rain or snow and reduce unit and building vision. Summer and winter alternate every three minutes: winter freezes lakes and rivers into walkable ice, and summer thaws them. Current climate and weather timers are included in local saves.

Elevation is independent of terrain and supports three tile-height levels. The native game stitches cliff rims, inside corners and exposed south faces directly from neighboring tiles. Cliffs block movement in both directions without taking up extra map rows. Troops use ramps to climb or descend one level, even if that means going around a hill. High ground retains its vision and range bonuses.

The editor writes `RADIANT_LEVEL 3` files with one ground grid and one elevation grid (`0` ground, `1`-`3` raised levels, `a`-`c` ramps at levels 1-3). Version 2 levels (`s` for a level-1 ramp) and version 1 levels still open; version 1 summits keep their height and former access points become edge ramps. The four rows previously reserved for the rock face become usable ground again.

## Art

Radiant Realms combines original environment and menu artwork with sprites from Jon Keller's Arclands Asset Pack Teaser I, quantized to the Ekko-64 palette. See [`docs/ART-CREDITS.md`](docs/ART-CREDITS.md) for license and attribution details.
