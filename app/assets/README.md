# Native game artwork

The complete **Arclands Asset Pack - Teaser I** PNG set by Jon Keller is bundled under `arclands/` (licensed under CC BY 4.0), including `Tiles/basic_nature.png`. The native game loads all Arclands sprites directly from `arclands/` and snaps them to the Ekko-64 palette at load time. Attribution and adaptation details: [`../../docs/ART-CREDITS.md`](../../docs/ART-CREDITS.md).

The separate `menu/` assets were created for Radiant Realms. The title and world map use generated artwork adapted to the game's pixel grid. The main-menu valley is an original daylight castle landscape composed around the title and buttons, with rounded woodland, a river crossing and a small adventuring party; its composition takes inspiration from the supplied Arc Lands header reference without reproducing that artwork. It is rendered at the native 960x540 canvas size and quantized exclusively to the Ekko-64 palette. The map landscape uses the same palette, with dotted routes and a compass drawn over it. `map_ui.png` holds the map banner, buttons, markers and caption frame. The button sprites include their pixel lettering and icons. They are not part of the Arclands pack.

Compiled and source shaders for the `SDL_GPU` batched scene renderer live under `shaders/`.
