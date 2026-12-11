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

With X11 development libraries installed, this opens the native RTS campaign in a resizable window with discrete zoom steps. The world zoom adapts to wider or taller windows so those aspect ratios do not reveal more map area than the 16:9 baseline. Campaign maps use their authored circular diameters (72, 88, and 104 tiles), southwest settlement starts, northeast strongholds, outlying camps, and distinct corrupted territories; the opening Frontier also has its Azure Ford, roads, bridge, village plaza, and climbable terraces. The C++ engine includes all player/enemy unit and building classes, continuous movement with a fine 24-pixel navigation grid, finite resource nodes and worker roles, construction and training queues, tech unlocks, Keep upgrades, combat/stances, the Warden's Solar Flare, relic choices, enemy camps and waves, three unlockable realms, saves, fog of war, biomes, sheer hill edges and ramps, rain/snow, and frozen winter lakes. On Linux the native renderer uses X11 and can use the prototype's licensed Arclands cottage, tree, rock, wagon, crate, jar, mushroom, villager, and spearman sprites when libpng and XRender are available; otherwise it falls back to procedural shapes. Windows builds use a native Win32 window and GDI drawing backend, with the procedural art path. Visual parity work remains active, so this is not yet a pixel-for-pixel clone. Linux systems without X11 build the headless engine frontend; Windows builds the native graphical frontend and the same engine tests.

Native controls: WASD/arrows pan; mouse wheel zooms; left-click selects, box-selects, places, or casts; right-click moves/attacks. The bottom command bar also accepts mouse clicks for building placement and unit training, and research/campaign entries can be selected by mouse or hotkey. Header buttons pause/resume, change simulation speed, and call an early raid. **1–0** select buildings; **V/R/K/E/M/P** queue units; **F** selects the army; **X** toggles attack-move; **Q** aims Solar Flare; **T/U/C/J** open research, Keep upgrade, campaign, and guide; **Space** pauses; **+/-** changes speed; **Y** calls the next raid early; **F1–F5** assign worker roles (Shift removes one); **H** returns to the Keep. Saves use the platform's user-data location (Windows `%APPDATA%/RadiantRealms/save.dat`; Linux `$XDG_DATA_HOME/radiant-realms/save.dat` or `$HOME/.local/share/radiant-realms/save.dat`).

### Windows native build

The native frontend now has a Win32/GDI backend, so Windows does not need X11, WSL, a VM, or third-party runtime libraries. Open `app/` in CLion with the Visual Studio toolchain, build the `radiant-realms` target, and run it. The Windows build uses the bundled Arclands sprites for villagers, spearmen, trees, rocks, cottages, and frontier props through GDI+; other entities still use the procedural renderer. An automated MSVC build/test and window-start/close smoke check runs through `.github/workflows/native-windows.yml`; the Windows runner result is the remaining validation gate before calling this port fully verified.

## Play the first chapter

1. Select **Lumber Camp** or press **2**, then click a clear patch of land. A villager constructs the camp and it becomes a timber depot.
2. Recruit two Spearmen from the starting Barracks. Press **F** to select your army and right-click to issue orders. Use **Q** to aim the Warden's Solar Flare.
3. Research defenses or archery, survive raids, then scout northeast. Destroy the Dread Stronghold and the other enemy outposts to unlock the next realm.

Use WASD or the arrow keys to pan, scroll to zoom, **H** to return to the Keep, and **Space** to pause. On touchscreens, drag to pan and use the Army tab to issue orders. The Field Guide in the bottom bar lists more controls. Your active chapter is saved locally in the browser.

Weather fronts periodically bring rain or snow and reduce unit and building vision. Summer and winter alternate every three minutes: winter freezes lakes and rivers into walkable ice, and summer thaws them. Current climate and weather timers are included in local saves.

Every realm has a few hills: plateaus one level above the plains with a two-tile cliff face on their south side. Cliffs block movement and pathfinding, so troops climb up the hill's flat side, a short ramp marked by a worn trail. High ground grants troops and buildings +2 tiles of vision, gives archers, mages, and towers one extra tile of reach, and each hilltop carries some gold and stone. Buildings stand on one level and cannot block a ramp. Hills are generated from the realm seed with their own random stream, so rivers, roads, and camps stay where they were. The whole frontier valley is a real tile map too: its winding river, fords, roads, cobbled plaza and the three northern terraces are all baked into the same `TileType[][]`, and the renderer paints every tile through one neighbour-aware pipeline. Those three frontier terraces use the identical hill tiles as the wild mesas — grass crowns, two-tile south cliff faces and a side ramp facing each north road — so the starter escarpment is climbable high ground rather than a painted wall. Existing saves still load: any unit standing where a cliff now rises steps to the nearest open ground.

## Art

The redesign combines original environment and building artwork with selected sprites from Jon Keller's Arclands Asset Pack Teaser I. See [`docs/ART-CREDITS.md`](docs/ART-CREDITS.md) for license and attribution details.