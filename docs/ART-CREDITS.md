# Art Credits

## Arclands

The sprites bundled under `app/assets/arclands/` are from **Arclands Asset Pack - Teaser I** by **Jon Keller**, available on [itch.io](https://jonkeller.itch.io/arclands-asset-pack-i) under [Creative Commons Attribution 4.0 International](https://creativecommons.org/licenses/by/4.0/).

The complete teaser-pack PNG set is bundled as source files under `app/assets/arclands/`; the native C++ world terrain uses `Tiles/basic_nature.png` as its tile atlas. At runtime, selected sprites are cropped, resized with nearest-neighbor sampling, mirrored, or recolored to fit Radiant Realms. This includes the cottage, wagon, firs, oaks, rocks, villagers, and spearmen. The campaign, custom buildings, terrain renderer, interface, and original pixel icons are Radiant Realms adaptations, not part of Arclands.

## Arclands Character Creator

The Warden inspector portrait (`app/assets/arclands/Characters/warden_portrait.png`) is a cropped portrait generated with the **Arclands Character Creator** by Jon Keller: [creator page](https://jonkeller.itch.io/arclands-character-creator). The creator states that generated portraits are licensed under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). The portrait is cropped/resized in-game; attribution: **Jon Keller, Arclands Character Creator, CC BY 4.0**.

## Typefaces

The native game draws every string with the built-in 5x7 pixel glyph table in `app/include/radiant/sdl_compat.hpp`, so no font files ship in this repository. Earlier browser builds of the design used Pixelify Sans, DM Sans, and DM Mono, which are distributed under the SIL Open Font License 1.1.