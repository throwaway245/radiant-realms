# Radiant Realms: Frontier Campaign

Radiant Realms is a playable, real-time strategy prototype. Build a settlement, gather finite resources, and lead your company through three campaign realms.

## Run the redesign

From the repository root, run `npm install` and `npm run dev`. The game opens directly in Sunlit Meadowlands, with a Keep, villagers, and a small company ready to command. Run `npm run build` for a production build.

The redesigned browser entry point is `src/App.tsx`. It uses the strategy engine in `prototype/src/game/`; the original prototype shell remains in `prototype/` for reference.

## C++ game foundation

A new native C++17 application and lightweight simulation engine live in [`app/`](app/), alongside the web prototype. Build it with CMake:

```sh
cmake -S app -B app/build -DCMAKE_BUILD_TYPE=Release
cmake --build app/build
ctest --test-dir app/build --output-on-failure
./app/build/radiant-realms
```

On Linux with X11 development libraries installed, the executable opens a small pixel-art RTS sandbox. The engine is separate from the renderer and includes a procedurally seeded tile world, continuous unit movement, finite resource deposits, construction, recruitment, combat, fog of war, periodic raids, and seasonal weather; rainy/snowy fronts reduce vision, and winter freezes lakes. This is the playable C++ starting point; the existing browser campaign remains intact while the native version grows toward its full campaign scope. On systems without X11, CMake builds a headless terminal frontend so the core simulation and tests remain available.

Native controls: WASD/arrows pan, mouse wheel zooms, left-click selects or places, and right-click moves selected units. Press 1–4 to place a Cottage, Lumber Camp, Barracks, or Watchtower; V/R recruit Villagers/Spearmen; F selects the army; X arms an attack order; Space pauses; H recenters on the Keep; Escape cancels placement; N restarts after a win or defeat.

## Play the first chapter

1. Select **Lumber Camp** or press **2**, then click a clear patch of land. A villager constructs the camp and it becomes a timber depot.
2. Recruit two Spearmen from the starting Barracks. Press **F** to select your army and right-click to issue orders. Use **Q** to aim the Warden's Solar Flare.
3. Research defenses or archery, survive raids, then scout northeast. Destroy the Dread Stronghold and the other enemy outposts to unlock the next realm.

Use WASD or the arrow keys to pan, scroll to zoom, **H** to return to the Keep, and **Space** to pause. On touchscreens, drag to pan and use the Army tab to issue orders. The Field Guide in the bottom bar lists more controls. Your active chapter is saved locally in the browser.

Weather fronts periodically bring rain or snow and reduce unit and building vision. Summer and winter alternate every three minutes: winter freezes lakes and rivers into walkable ice, and summer thaws them. Current climate and weather timers are included in local saves.

Every realm has a few hills: plateaus one level above the plains with a two-tile cliff face on their south side. Cliffs block movement and pathfinding, so troops climb up the hill's flat side, a short ramp marked by a worn trail. High ground grants troops and buildings +2 tiles of vision, gives archers, mages, and towers one extra tile of reach, and each hilltop carries some gold and stone. Buildings stand on one level and cannot block a ramp. Hills are generated from the realm seed with their own random stream, so rivers, roads, and camps stay where they were. The whole frontier valley is a real tile map too: its winding river, fords, roads, cobbled plaza and the three northern terraces are all baked into the same `TileType[][]`, and the renderer paints every tile through one neighbour-aware pipeline. Those three frontier terraces use the identical hill tiles as the wild mesas — grass crowns, two-tile south cliff faces and a side ramp facing each north road — so the starter escarpment is climbable high ground rather than a painted wall. Existing saves still load: any unit standing where a cliff now rises steps to the nearest open ground.

## Art

The redesign combines original environment and building artwork with selected sprites from Jon Keller's Arclands Asset Pack Teaser I. See [`docs/ART-CREDITS.md`](docs/ART-CREDITS.md) for license and attribution details.