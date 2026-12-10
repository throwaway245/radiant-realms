# Radiant Realms: Frontier Campaign

Radiant Realms is a playable, real-time strategy prototype. Build a settlement, gather finite resources, and lead your company through three campaign realms.

## Run the redesign

From the repository root, run `npm install` and `npm run dev`. The game opens directly in Sunlit Meadowlands, with a Keep, villagers, and a small company ready to command. Run `npm run build` for a production build.

The redesigned entry point is `src/App.tsx`. It uses the strategy engine in `prototype/src/game/`; the original prototype shell remains in `prototype/` for reference.

## Play the first chapter

1. Select **Lumber Camp** or press **2**, then click a clear patch of land. A villager constructs the camp and it becomes a timber depot.
2. Recruit two Spearmen from the starting Barracks. Press **F** to select your army and right-click to issue orders. Use **Q** to aim the Warden's Solar Flare.
3. Research defenses or archery, survive raids, then scout northeast. Destroy the Dread Stronghold and the other enemy outposts to unlock the next realm.

Use WASD or the arrow keys to pan, scroll to zoom, **H** to return to the Keep, and **Space** to pause. On touchscreens, drag to pan and use the Army tab to issue orders. The Field Guide in the bottom bar lists more controls. Your active chapter is saved locally in the browser.

Elevated hills appear across all three realms (including the raised northern terrace above your starting Keep in Sunlit Meadowlands). Steep southern and side cliff faces block passage and building footprints must sit on level ground, while the flat northern slope lets units walk straight onto the plateau. High ground grants +2 tiles of vision, +42 px attack range for ranged units and defensive buildings, and +15% damage when attacking lower ground.

Weather fronts periodically bring rain or snow and reduce unit and building vision. Summer and winter alternate every three minutes: winter freezes lakes and rivers into walkable ice, and summer thaws them. Current climate and weather timers are included in local saves.

## Art

The redesign combines original environment and building artwork with selected sprites from Jon Keller's Arclands Asset Pack Teaser I. See [`docs/ART-CREDITS.md`](docs/ART-CREDITS.md) for license and attribution details.