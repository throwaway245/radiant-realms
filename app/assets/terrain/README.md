# Grayscale terrain atlas

`terrain_grayscale.png` is the single terrain image: **512 x 704 pixels**, **1,408
16 x 16 tiles**, **32 columns**, no padding. `terrain_grayscale.json` identifies
every cell by stable ID and exact source rectangle. All visible pixels are
neutral grayscale, using 11 discrete values; alpha is exclusively 0 or 255.
Use nearest-neighbor sampling, integer scaling, no mipmaps, and no filtering.

This is a source asset library, not a runtime renderer migration. The existing
`basic_nature.png`, gameplay, save format, and SDL renderer are unchanged.

## Coverage

Each group is 64 consecutive tiles, occupying two full atlas rows.

| Groups | Content |
| --- | --- |
| 0-13 | Grass, meadow, dirt, sand, cobble, stone, gravel, mud, snow, ice, water, corrupted ground, ash, lava |
| 14-17 | Rock, earth, mesa, and frozen cliff rims and vertical faces |
| 18 | Earth, stone, stair, and snow ramps; N/E/S/W; single/left/center/right widths |
| 19 | Dirt paths, cobbled roads, timber bridges, shallow fords; all 16 cardinal connections |
| 20 | Eight-frame ripples, foam edges/corners, waterfall lips/bodies/feet, rapids, shoreline sparkle |
| 21 | Tufts, flowers, pebbles, cracks, puddles, snow drifts, reeds, scorch; eight variants each |

Each surface group has all **47 normalized eight-neighbor blob configurations**
followed by 17 solid-fill variants. This covers islands, one-tile strips,
peninsulas, outer corners, inner corners, diagonal notches, and complete fills.
Transparent transitions can be layered over any other surface, avoiding a
separate image for every material pair. Snow and ice provide seasonal terrain;
neutral ramps, layered cliffs, and repeatable wall faces support multiple hill
heights. Fog of war remains a renderer effect, not a duplicated tile set.

These cover the terrain vocabulary specified in `docs/PROJECT.md` and the
existing `Terrain` enumeration, plus reusable extensions. Future art directions
can extend the atlas; no finite asset set can guarantee all future game designs.

## Selection and layering

1. Draw an opaque fill (`*.fill.*` or `*.blob.ff`). Choose a variant by a stable
   hash of map coordinates, not a per-frame random value.
2. Draw material-transition overlays in a consistent priority order. Blob bits
   represent **same-material neighbors**: N=1, NE=2, E=4, SE=8, S=16, SW=32,
   W=64, NW=128. Clear each diagonal unless both adjoining cardinal bits are
   present, then look up the normalized value in `blobMasks` or the tile `mask`.
3. Draw cliff faces below elevated ground; repeat face pieces vertically for
   height. Face variants 0-8 are top/middle/bottom x left/center/right;
   variants 9-16 are weathered alternatives. Use rim tiles over the plateau.
   The game's `hills::Edge` values describe **exposed** edges and have a different
   bit ordering: convert them rather than passing them directly as blob masks.
4. Ramp direction names indicate ascent. For wide ramps, left/center/right
   positions are relative to the unrotated north-facing tile, then rotated with
   the ramp. Center tiles repeat. Ramps are separate from pathfinding data.
5. Paths use a separate four-neighbor mask: N=1, E=2, S=4, W=8. Draw paths,
   crossings, and details over their substrate. Mask 0 is an isolated segment.
6. Water effects use `frame = floor(timeSeconds * 8) % 8`. Repeat waterfall body
   cells between the lip and foot. Alpha-composite effects over water or rock.

## Recoloring

Use the pixel's grayscale intensity as a palette index. Replace each of
`[24, 40, 60, 84, 108, 132, 156, 180, 204, 228, 244]` with the corresponding
color in an 11-color biome ramp. Preserve alpha. Do not tint the dark outline
into a bright color. Palette lookup is preferable to multiplying by a single
color because it preserves separate shadows, midtones, and highlights.

Choose ramps per material as well as biome: e.g. green grass, blue water,
neutral rock for plains; desaturated teal grass for dark forest; ochre sand
and warm stratified rock for desert/mesa; ivory snow and pale blue ice for
winter. Apply the project's Arc Lands palette in the renderer; the neutral
source image intentionally does not use the final color palette.

## Rebuild and validate

Requires Python 3.9+ and Pillow 9.1+ (`python3 -m pip install Pillow`). From the
repository root:

```sh
python3 app/tools/generate_terrain_atlas.py
python3 app/tools/generate_terrain_atlas.py --check
python3 -m unittest discover -s app/tests -p 'test_terrain_atlas.py' -v
bash app/tools/check_assets.sh
```

Tests check grayscale/alpha, every indexed cell, 47-mask completeness, exhaustive
neighbor seam compatibility, ramps, paths, animation frames, the source digest,
and deterministic regeneration. The original source art is never overwritten.

## Art direction and attribution

Adapted from **Arclands Asset Pack - Teaser I**, **Jon Keller**,
[CC BY 4.0](https://creativecommons.org/licenses/by/4.0/),
[source](https://jonkeller.itch.io/arclands-asset-pack-i).
Changes: grayscale conversion and quantization, tile extraction, new topology,
new materials, ramps, crossings, animated water, and terrain detail extensions.
The derived atlas is also distributed under CC BY 4.0.

Visual reference: [official Arclands Steam screenshots](https://store.steampowered.com/app/1462160/Arclands/)
and the repository's supplied Arc Lands concept screenshots: front-facing,
non-isometric 16px terrain, rounded organic transitions, chunky cliff outlines,
restrained texture clusters, and top-left lighting. No Steam screenshot pixels
are included in the atlas. PixelLab MCP was not available; all extensions are
reproducible pixel operations rather than a claim of PixelLab generation.