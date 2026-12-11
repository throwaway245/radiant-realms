# Native game artwork

These PNGs are bundled here so the native C++ application does not depend on files in the browser prototype. They are the unmodified Arclands Asset Pack - Teaser I sprites by Jon Keller, licensed under CC BY 4.0. Attribution and adaptation details: [`../../docs/ART-CREDITS.md`](../../docs/ART-CREDITS.md).

The complete Arclands Asset Pack - Teaser I PNG set is bundled under `arclands/`, including `Tiles/basic_nature.png`. The native game draws every explored world tile from that authored atlas (including fog shading); the atlas is the source for ground textures rather than procedural terrain fills. Villagers use the idle, walk, and mining/action strips, and the Warden inspector uses a generated portrait from the Arclands Character Creator. Attribution and license details: [`../../docs/ART-CREDITS.md`](../../docs/ART-CREDITS.md).
