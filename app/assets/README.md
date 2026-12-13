# Native game artwork

The sprites in this directory are bundled here so the native C++ application does not depend on files in the browser prototype. They are the unmodified Arclands Asset Pack - Teaser I sprites by Jon Keller, licensed under CC BY 4.0. Attribution and adaptation details: [`../../docs/ART-CREDITS.md`](../../docs/ART-CREDITS.md).

The separate `menu/` assets were created for Radiant Realms. The valley, title and world map use generated artwork adapted to the game's pixel grid. The map landscape uses the Ekko-64 palette, with dotted routes and a compass drawn over it. `map_ui.png` holds the map banner, buttons, markers and caption frame. The button sprites include their pixel lettering and icons. They are not part of the Arclands pack.

The complete Arclands Asset Pack - Teaser I PNG set is bundled under `arclands/`, including `Tiles/basic_nature.png`. The native game draws every explored world tile from that authored atlas (including fog shading); the atlas is the source for ground textures rather than procedural terrain fills. Villagers use the idle, walk, and mining/action strips, and the Warden inspector uses a generated portrait from the Arclands Character Creator. Attribution and license details: [`../../docs/ART-CREDITS.md`](../../docs/ART-CREDITS.md).
