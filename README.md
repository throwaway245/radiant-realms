# Radiant Realms: Frontier Campaign

Radiant Realms is a playable, real-time strategy prototype. Build a settlement, gather finite resources, and lead your company through three campaign realms.

## Build and run

The C++17 game lives in [`app/`](app/). Build and test it with CMake:

```sh
cmake -S app -B app/build -DCMAKE_BUILD_TYPE=Release
cmake --build app/build
ctest --test-dir app/build --output-on-failure
./app/build/radiant-realms
```

`app/tools/check_assets.sh` verifies the bundled art against the loader: every `loadArt()` path resolves inside `app/assets/`, and every bundled PNG is referenced. It needs no build and is worth running in CI next to `ctest`.

The native game opens on the Radiant Realms main menu. Click **World Map** or press **Enter** to choose a level. Click the gold **Test Level** marker or its label to enter the existing world. The other locations are placeholders: hover or click a lock to see its name. Use the arrow keys or **Tab** to cycle through locations and **Enter** to select one. **Back** or **Esc** returns to the main menu. Click **Level Editor** or press **E** there to author a separate circular map.

The C++ frontend lives in `app/src/frontend.cpp`; `app/src/main.cpp` contains the small native/headless entry point. Simulation, presentation labels, save, and audio code live in separate engine modules. All atlas sprites and solid fills share one ordered instanced scene draw, then the logical pixel canvas is presented through SDL_GPU with nearest-neighbour scaling. SDL_GPU is required: the game exits with a clear error if the GPU device or scene pipeline cannot be initialized; no software renderer is available. VSync paces accelerated frames; when VSync cannot be enabled, a precise 60 Hz cap prevents unbounded rendering. Arclands' 16px art stays crisp at any window size. Terrain assembles from the bundled Arc Lands ground atlas (three families of solid fills, four flecked variants each, plus 3x3 patch blocks for organic transitions), and each realm has its own base ground: green meadow with darker grass regions, amber dunes with meadow oases, and corrupted soil with surviving meadow. Command dock tabs and cards respond to hover with warm gold highlights. Group move orders now form a centered, compact grid around the order point, and selected buildings show their rally path and destination on the ground. Capture a frame with `app/tools/screenshot.sh out.png [frames] [zoom] [advance-seconds] [click]`; it builds on demand, reads the SDL_GPU canvas back to PNG, and requires an SDL_GPU-capable display (physical or virtual). `RR_BENCH=1` on the same run prints per-stage render timings, and `RR_SAVE=<file>` renders a specific save instead of a throwaway one.

The native RTS runs in a resizable SDL3 window on both Linux and Windows, using the same input, drawing, and sprite-rendering code on each platform. SDL selects the native desktop driver at runtime (including Wayland or X11 on Linux and Win32 on Windows); Radiant Realms itself no longer calls Xlib or Win32/GDI. Bundled Arclands sprites are loaded through SDL_image/libpng. The playable Verdant Frontier Test Level is a handcrafted 288 x 224 mountain-ringed valley. You start with Dawnmere, a small raid-free village in the south-east (a tier-1 Keep, three cottages, a windmill, four villagers and the Warden). The Dread Horde holds four static camps: the five-structure Dreadspire Citadel on its blighted two-tier north-western acropolis, Ravenmoor Watch in the north-east, Ironcrag Camp in the west and Blightwood Outpost in the south-west (twelve enemy structures in all). The Azure River winds west to east with three bridged crossings, eight terraced hills include the Level-3 Highcrown Mesa, and the enemy never sends raid waves against the settlement. The C++ engine includes all player/enemy unit and building classes, continuous movement, finite resources, construction and training queues, research, combat, relics, optional enemy waves (used by custom engine maps and editor playtests, disabled on the authored test level), three realms, saves, fog of war, biomes, hills, weather, and seasons. CMake builds pinned SDL3 and SDL3_image releases and bundled zlib/libpng when configuring the native app; a C++ compiler, CMake, Git, and native video development packages for the target Linux session are needed. The frontend and engine are maintained as separate C++ source units. CTest checks SDL input translation and menu state on the dummy video driver. Minor differences can remain between operating systems' native window managers.

Native controls: WASD/arrows pan; mouse wheel zooms; left-click selects, box-selects, places, or casts; right-click moves/attacks. The bottom command bar also accepts mouse clicks for building placement and unit training, and research/campaign entries can be selected by mouse or hotkey. Header buttons pause/resume, change simulation speed, toggle sound, and open the field guide; on custom maps that still have raids, the horn calls the next raid early. **1–0** select buildings; **V/R/K/E/M/P** queue units; **F** selects the army; **X** toggles attack-move; **Q** aims Solar Flare; **T/U/C/J** open research, Keep upgrade, campaign, and guide; **Space** pauses; **+/-** changes speed; **Y** calls the next raid early (custom raid-enabled maps only; the Verdant Frontier replaces the horn with PEACE and shows NO RAIDS instead of a countdown); **F1–F5** assign worker roles (Shift removes one); **H** returns to the Keep. Saves use the platform's user-data location (Windows `%APPDATA%/RadiantRealms/save.dat`; Linux `$XDG_DATA_HOME/radiant-realms/save.dat` or `$HOME/.local/share/radiant-realms/save.dat`).

### Native level editor

The editor starts with an empty, fully visible grass circle. **New** offers diameters of 48, 72, 96 or 120 tiles. Pan with WASD, the arrow keys, middle drag or the small map. Zoom with the wheel and press **H** to recenter. **G** toggles the grid. Nothing gathers, fights, builds or changes season while editing.

- Pick a group in the dock (Tab) and a tool (1-7). Left-click to stamp or drag to paint. Red footprints indicate blocked placement. Right-click or **E** erases on the selected layer: restore grass, lower a hill by one level or remove a prop.
- **Terrain** paints seven ground types, including on high ground. **[** and **]** resize both terrain and hill brushes from 1x1 to 7x7 tiles.
- **Hills**: drag **Raise** to add one of three height levels; paint a second or third pass to build higher terraces. **Lower** removes one level at a time. **Slope** opens an edge tile to adjacent dry ground exactly one level below, so ramps connect both ground-to-hill and terrace-to-terrace. Paint several for a wide approach. Use **Raise** on a slope to close it. Filling in its last lower approach closes the slope automatically.
- **Nature** includes harvestable trees, berries, stone and gold. **Props** adds set dressing. Place completed buildings, villagers, troops and enemies on any level without paying costs or unlocking blueprints. Keep slopes clear and building footprints entirely on one level.
- **Ctrl+Z / Ctrl+Y** undo or redo a stroke. **Save** and **Open** use six slots in `levels/level-1.rrlevel` through `levels/level-6.rrlevel`, beside the native campaign save. **Ctrl+S** saves to the current slot; **Ctrl+Shift+S** picks another. An asterisk marks unsaved changes.
- To try a level, place one player Keep and at least one enemy building, then choose **Playtest**. **Esc** returns to the unchanged design and camera. Playtests never write campaign saves. **Menu** or **Esc** in the editor returns to the title screen.

### Windows native build

Open `app/` in CLion with the Visual Studio toolchain, build the `radiant-realms` target, and run it. CMake fetches the pinned SDL3, SDL3_image, zlib, and libpng sources; no separate X11 or GDI renderer is used. The Windows CI workflow builds the game, runs engine tests, and smoke-tests window startup and shutdown through `.github/workflows/native-windows.yml`.

## Play the first chapter

1. Your woodcutters can start on the oak groves around the green. Select **Lumber Camp** or press **2**, then click a clear patch of land to add a timber depot. Build a **Barracks** when you can afford it, recruit two soldiers, press **F** to take command and use **Q** to aim the Warden's Solar Flare.
2. Follow the dirt tracks out of Dawnmere: King's Bridge on the north-west highroad, West Timber Ford on the Ironcrag road and Eastwater Bridge on the north-east trail cross the Azure River. Ironcrag Camp lies west, Blightwood Outpost south-west, Ravenmoor Watch north-east, and the Dreadspire Citadel (with its Warlord) on the blighted hill far to the north-west.
3. There is no raid countdown and no early-raid horn in this level: the Dread Horde waits in its camps and never marches on Dawnmere, so take your time. Claim the hills for gold and stone, research improvements and Sun Sanctum rites, then raise an army and destroy all twelve Dread structures to secure the frontier and unlock the next realm.

Villagers look after themselves: when a raider closes in they drop their work, shelter beside the Keep or the nearest Watchtower, and return to the same deposit once the danger has passed. Right-click a damaged building with villagers selected to repair it, or assign builders (**F5**) and they mend battle damage on their own once nothing is left to construct; repairs are free but take twice as long as construction. Soldiers in the Defend stance guard a post (where they were last ordered or came to rest), only engage threats near it, and walk back once the fight is over, so a garrison cannot be lured away one raider at a time. Aggressive troops still roam freely.

Use WASD or the arrow keys to pan, scroll to zoom, **H** to return to the Keep, and **Space** to pause. The Field Guide in the bottom bar lists more controls. Your active chapter is saved to the native user-data location listed above.

Weather fronts periodically bring rain or snow and reduce unit and building vision. Summer and winter alternate every three minutes: winter freezes lakes and rivers into walkable ice, and summer thaws them. Current climate and weather timers are included in local saves.

Elevation is independent of terrain and supports three tile-height levels. The native game stitches cliff rims, inside corners and exposed south faces directly from neighboring tiles. Cliffs block movement in both directions without taking up extra map rows. Troops use ramps to climb or descend one level, even if that means going around a hill. High ground retains its vision and range bonuses.

The editor writes `RADIANT_LEVEL 3` files with one ground grid and one elevation grid (`0` ground, `1`-`3` raised levels, `a`-`c` ramps at levels 1-3). Version 2 levels (`s` for a level-1 ramp) and version 1 levels still open; version 1 summits keep their height and former access points become edge ramps. The four rows previously reserved for the rock face become usable ground again.

## Art

The game combines original environment and building artwork with selected sprites from Jon Keller's Arclands Asset Pack Teaser I. Every sprite ships exactly once, under `app/assets/arclands/`; the loader in `app/src/frontend.cpp` references those pack paths directly. See [`docs/ART-CREDITS.md`](docs/ART-CREDITS.md) for license and attribution details.
