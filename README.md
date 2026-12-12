# Radiant Realms: Frontier Campaign

Radiant Realms is a playable, real-time strategy prototype. Build a settlement, gather finite resources, and lead your company through three campaign realms.

## Run the redesign

From the repository root, run `npm install` and `npm run dev`. The game opens directly in Sunlit Meadowlands, with a Keep, villagers, and a small company ready to command. Run `npm run build` for a production build.

The redesigned browser entry point is `src/App.tsx`. It uses the strategy engine in `prototype/src/game/`; the original prototype shell remains in `prototype/` for reference.

## Native C++ port

The native C++17 game lives in [`app/`](app/) alongside the browser prototype. Build and test it with CMake:

```sh
cmake -S app -B app/build -DCMAKE_BUILD_TYPE=Release
cmake --build app/build
ctest --test-dir app/build --output-on-failure
./app/build/radiant-realms
```

The native game opens on the Radiant Realms main menu. Click **Start Test Level** or press **Enter** to enter the existing world. Click **Level Editor** or press **E** to author a separate circular map.

The C++ frontend lives in `app/src/frontend.cpp`; `app/src/main.cpp` contains the small native/headless entry point. Simulation, presentation labels, save, and audio code live in separate engine modules. The renderer draws the whole frame into a logical pixel canvas and presents it through SDL3's GPU renderer with nearest-neighbour scaling. The canvas uses a locked streaming texture and pitch-aware row copies, while SDL's renderer handles GPU upload, scaling, and presentation; a logged SDL_Render fallback keeps software and headless sessions working. VSync paces accelerated frames, with a precise 60 Hz fallback cap when VSync is unavailable. Arclands' 16px art stays crisp at any window size. Terrain assembles from the bundled Arc Lands ground atlas (three families of solid fills, four flecked variants each, plus 3x3 patch blocks for organic transitions), and each realm has its own base ground: green meadow with darker grass regions, amber dunes with meadow oases, and corrupted soil with surviving meadow. Command dock tabs and cards respond to hover with warm gold highlights. Group move orders now form a centered, compact grid around the order point, and selected buildings show their rally path and destination on the ground. Capture a frame headlessly with `app/tools/screenshot.sh out.png [frames] [zoom] [advance-seconds] [click]`; it builds on demand and drives SDL's dummy video driver, so it works on machines without a display. `RR_BENCH=1` on the same run prints per-stage render timings, and `RR_SAVE=<file>` renders a specific save instead of a throwaway one.

The native RTS runs in a resizable SDL3 window on both Linux and Windows, using the same input, drawing, and sprite-rendering code on each platform. SDL selects the native desktop driver at runtime (including Wayland or X11 on Linux and Win32 on Windows); Radiant Realms itself no longer calls Xlib or Win32/GDI. Bundled Arclands sprites are loaded through SDL_image/libpng. Campaign maps use authored circular diameters (72, 88, and 104 tiles), southwest settlement starts, northeast strongholds, outlying camps, distinct corrupted territories, and the opening Frontier's Azure Ford, roads, bridge, plaza, and climbable terraces. The C++ engine includes all player/enemy unit and building classes, continuous movement, finite resources, construction and training queues, research, combat, relics, enemy waves, three realms, saves, fog of war, biomes, hills, weather, and seasons. CMake builds pinned SDL3 and SDL3_image releases and bundled zlib/libpng when configuring the native app; a C++ compiler, CMake, Git, and native video development packages for the target Linux session are needed. The frontend and engine are maintained as separate C++ source units. CTest also checks SDL input translation and pixel-color output on the dummy video driver. Minor differences can remain between operating systems' native window managers.

Native controls: WASD/arrows pan; mouse wheel zooms; left-click selects, box-selects, places, or casts; right-click moves/attacks. The bottom command bar also accepts mouse clicks for building placement and unit training, and research/campaign entries can be selected by mouse or hotkey. Header buttons pause/resume, change simulation speed, and call an early raid. **1–0** select buildings; **V/R/K/E/M/P** queue units; **F** selects the army; **X** toggles attack-move; **Q** aims Solar Flare; **T/U/C/J** open research, Keep upgrade, campaign, and guide; **Space** pauses; **+/-** changes speed; **Y** calls the next raid early; **F1–F5** assign worker roles (Shift removes one); **H** returns to the Keep. Saves use the platform's user-data location (Windows `%APPDATA%/RadiantRealms/save.dat`; Linux `$XDG_DATA_HOME/radiant-realms/save.dat` or `$HOME/.local/share/radiant-realms/save.dat`).

### Native level editor

The editor starts with an empty, fully visible grass circle. **New** offers diameters of 48, 72, 96 or 120 tiles. Pan with WASD, the arrow keys, middle drag or the small map. Zoom with the wheel and press **H** to recenter. **G** toggles the grid. Nothing gathers, fights, builds or changes season while editing.

- Pick a group in the dock (Tab) and a tool (1-7). Left-click to stamp or drag to paint. Red footprints indicate blocked placement. Right-click or **E** erases on the selected layer: restore grass, lower a hill or remove a prop.
- **Terrain** paints seven ground types. Use **[** and **]** to change brush size. **Hills** raises a walkable summit, a four-row cliff and stairs together. Select **Move stairs** and click a different column on the hill. Lowering restores the underlying ground.
- **Nature** includes harvestable trees, berries, stone and gold. **Props** adds set dressing. Place completed buildings, villagers, troops and enemies without paying costs or unlocking blueprints. Keep stair landings clear.
- **Ctrl+Z / Ctrl+Y** undo or redo a stroke. **Save** and **Open** use six slots in `levels/level-1.rrlevel` through `levels/level-6.rrlevel`, beside the native campaign save. **Ctrl+S** saves to the current slot; **Ctrl+Shift+S** picks another. An asterisk marks unsaved changes.
- To try a level, place one player Keep and at least one enemy building, then choose **Playtest**. **Esc** returns to the unchanged design and camera. Playtests never write campaign saves. **Menu** or **Esc** in the editor returns to the title screen.

### Windows native build

Open `app/` in CLion with the Visual Studio toolchain, build the `radiant-realms` target, and run it. CMake fetches the pinned SDL3, SDL3_image, zlib, and libpng sources; no separate X11 or GDI renderer is used. The Windows CI workflow builds the game, runs engine tests, and smoke-tests window startup and shutdown through `.github/workflows/native-windows.yml`.

## Play the first chapter

1. Select **Lumber Camp** or press **2**, then click a clear patch of land. A villager constructs the camp and it becomes a timber depot.
2. Recruit two Spearmen from the starting Barracks. Press **F** to select your army and right-click to issue orders. Use **Q** to aim the Warden's Solar Flare.
3. Research defenses or archery, survive raids, then scout northeast. Destroy the Dread Stronghold and the other enemy outposts to unlock the next realm.

Use WASD or the arrow keys to pan, scroll to zoom, **H** to return to the Keep, and **Space** to pause. On touchscreens, drag to pan and use the Army tab to issue orders. The Field Guide in the bottom bar lists more controls. Your active chapter is saved locally in the browser.

Weather fronts periodically bring rain or snow and reduce unit and building vision. Summer and winter alternate every three minutes: winter freezes lakes and rivers into walkable ice, and summer thaws them. Current climate and weather timers are included in local saves.

Every realm has a few hills: plateaus one level above the plains with a two-tile cliff face on their south side. Cliffs block movement and pathfinding, so troops climb up the hill's flat side, a short ramp marked by a worn trail. High ground grants troops and buildings +2 tiles of vision, gives archers, mages, and towers one extra tile of reach, and each hilltop carries some gold and stone. Buildings stand on one level and cannot block a ramp. Hills are generated from the realm seed with their own random stream, so rivers, roads, and camps stay where they were. The whole frontier valley is a real tile map too: its winding river, fords, roads, cobbled plaza and the three northern terraces are all baked into the same `TileType[][]`, and the renderer paints every tile through one neighbour-aware pipeline. Those three frontier terraces use the identical hill tiles as the wild mesas — grass crowns, two-tile south cliff faces and a side ramp facing each north road — so the starter escarpment is climbable high ground rather than a painted wall. Existing saves still load: any unit standing where a cliff now rises steps to the nearest open ground.

## Art

The redesign combines original environment and building artwork with selected sprites from Jon Keller's Arclands Asset Pack Teaser I. See [`docs/ART-CREDITS.md`](docs/ART-CREDITS.md) for license and attribution details.
