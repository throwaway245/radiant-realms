# Unified Grayscale Terrain Tileset (`terrain.png`)

`app/assets/tiles/terrain.png` is a single **`512 × 576 px`** PNG (**`32 × 36` tiles of `16 × 16 px`**, **1,138 authored tiles**) containing every terrain tile Radiant Realms needs across all biomes, seasons, water states, elevation styles, roads, plazas, bridges, and overlays. It is intended to be rendered with nearest-neighbor scaling (2× = `32 px` logical tile size in `radiant::TileSize`).

## Art Style & Sources

- **Base assets**: Grass tuft patterns, layered rock cliff rim/face silhouettes, tiny/daisy wildflowers, pebbles, and flagstones are adapted from `app/assets/arclands/Tiles/basic_nature.png` (CC BY 4.0, Jon Keller).
- **Steam reference expansion**: Soft-dithered dirt patches, crisp village dirt roads with `^` pebble bumps, un-outlined scalloped water shorelines with broken foam dashes, cliff-into-water bases, tapered ramp cheek walls, ashlar flagstone plazas, weathered overgrown ruin slabs, stepping stones, and plump single-pillow tilled farmland match the visual grammar of the Arclands Steam store screenshots.
- **Original additions**: Sand/dunes, pillowy snow/frost, corrupted/blight crust (including glowing-fissure cracks), rocky bedrock/scree, rounded cobblestones, gentle beach/shallow shore & standalone foam/current overlays, frozen winter ice, mesa/canyon cliffs, earthen banks, dressed stone retaining walls, natural ramps, stone/wood stairs, wooden and stone arch bridges, piers/docks, animated 3-frame waterfalls (plus frozen waterfall), cliff snow/moss/icicle/shadow overlays, ground/water scatter decals, soft-dither fog-of-war/void masks, wooden boardwalks, and a 2×2 radiant sun plaza medallion.

## Grayscale Convention & Recoloring

Every pixel is strictly grayscale (`R == G == B`) with binary alpha (`A ∈ {0, 255}`; transparent pixels are normalized to `(0, 0, 0, 0)`). Opaque pixels use **exactly 9 discrete luminance values** (minimum gap ≥ 15), stored on transparent backgrounds so any transition layer can stack over any base terrain without `N²` pair tiles:

| Index | Value | Hex | Primary Role |
|---:|---:|---|---|
| `V0` | `20` | `#141414` | 2 px dark ink outline (stays near-black under multiply tint; maps to `#14181e`) |
| `V1` | `56` | `#383838` | Deep cliff crevice notch, arch opening, darkest recess |
| `V2` | `92` | `#5c5c5c` | Deep shadow, rim undercut, water-rock contact ring |
| `V3` | `128` | `#808080` | Dark rock stratum, cliff rim bevel, furrow groove, crack, north bank shadow |
| `V4` | `160` | `#a0a0a0` | Mid-dark shading, cobble mortar, wood shadow, deep water accent |
| `V5` | `188` | `#bcbcbc` | Mid-light rock stratum, primary grass tuft / dirt bump, water edge shadow |
| `V6` | `216` | `#d8d8d8` | Water body base, subtle tuft / sand ripple / snow drift, wood plank base |
| `V7` | `240` | `#f0f0f0` | Primary light ground fill (grass/dirt/sand/snow/corrupted/rock/road), sunlit cliff highlight, flagstone face |
| `V8` | `255` | `#ffffff` | Pure highlight: water foam, ice gleam, snow sparkle, flower petals, glowing fissure core |

This supports **both** recoloring pipelines:

1. **Multiplicative GPU tinting** (`atlas.Sample(uv) * input.color`, as in `app/assets/shaders/scene.hlsl`): Because primary fills sit at `V7 = 240` (`0.941`) and highlights at `V8 = 255`, multiplying by a biome color preserves full brightness while retaining crisp internal contrast and near-black `V0` outlines. Layer transparent foam overlays (`cols 28..31, rows 16..19`) independently if you want pale white foam over dark water.
2. **Exact palette-LUT remapping** (ideal for staying strictly inside the unofficial Arc Lands 64-color palette in `app/include/radiant/arc_lands_palette.hpp` with hue-shifted shadows and highlights):

| Biome | Ground Base (`V7` / `V6` / `V5`) | Cliff (`V0` / `V1` / `V3` / `V5` / `V7`) | Water (`V8` / `V7` / `V6` / `V5`) |
|---|---|---|---|
| **Plains** (Grass / Meadow) | `#6ead57` / `#4c9046` / `#528f86` (`#b1c34f` / `#91cc6a` / `#6ead57`) | `#14181e` / `#2a2644` / `#67657e` / `#838cad` / `#9daec4` | `#d7e3cb` / `#47b7c7` / `#2b74b9` / `#22598f` |
| **Dark Forest** | `#528f86` / `#477362` / `#4c6389` | `#14181e` / `#2a2644` / `#4c5c75` / `#67657e` / `#838cad` | `#b2c7d1` / `#528f86` / `#22598f` / `#2f3d5a` |
| **Desert / Mesa** | `#ca8d4c` / `#aa6f37` / `#9d6532` (dunes `#f5d95c`) | `#14181e` / `#69432f` / `#9d6532` / `#ca8d4c` / `#f8ceaf` | `#faf0d7` / `#87d8dc` / `#47b7c7` / `#126d80` |
| **Winter / Frozen** | `#e8e8e4` / `#b2c7d1` / `#9daec4` | `#14181e` / `#2f3d5a` / `#4c6389` / `#9daec4` / `#e8e8e4` | `#e8e8e4` / `#87d8dc` / `#47b7c7` / `#2b74b9` |
| **Corrupted / Volcanic** | `#443158` / `#2a2644` / `#722d6f` | `#14181e` / `#14181e` / `#2a2644` / `#443158` / `#76588c` | `#f5d95c` / `#f1a632` / `#f0644b` / `#cc3838` |
| **Autumn** | `#b1b642` / `#909436` / `#9d6532` (meadow `#f1a632`) | `#14181e` / `#2a2644` / `#67657e` / `#838cad` / `#9daec4` | `#d7e3cb` / `#47b7c7` / `#2b74b9` / `#22598f` |

## Canonical 47-Tile Blob Layout (`12 × 4`)

Every primary terrain autotile fills a `12 × 4` block using standard canonical 8-neighbor bitmasks (`N=1, NE=2, E=4, SE=8, S=16, SW=32, W=64, NW=128`; diagonals are set only when both adjacent cardinals are set). Slot `(11, 3)` is intentionally blank.

- `cols 0..2, rows 0..2`: 3×3 outer island (solid `255` at `(1, 1)`)
- `col 3, rows 0..2`: 1-tile-wide vertical strip (`S`, `N|S`, `N`)
- `cols 0..2, row 3`: 1-tile-wide horizontal strip (`E`, `E|W`, `W`)
- `(3, 3)`: isolated 1×1 island (`0`)
- `cols 4..6, rows 0..2`: open-corner L/T/+ tiles (no diagonals)
- `cols 7..8, rows 0..1`: the 4 single concave inner corners (`255^SE`, `255^SW`, `255^NE`, `255^NW`)
- Remaining cells: all remaining valid 1/2/3-diagonal combinations (see `radiant::terrain_atlas::kBlob47` in `app/include/radiant/terrain_atlas.hpp`).

## Atlas Region Map (`col, row`, 16×16 cells)

### Ground & Surface Autotiles (Rows `0..15`)
Each `16 × 4` module pairs a `12 × 4` 47-tile blob with a `4 × 4` block of 16 seamless interior fill variants.

| Region (`x, y, w×h`) | Contents |
|---|---|
| `(0, 0, 16×4)` | **Grass / Turf** — Arclands scalloped-dither blob + 1 solid + 8 `basic_nature.png` tuft variants + 7 sparse/dense/tall fills |
| `(16, 0, 16×4)` | **Dirt / Earth** — soft-dither organic patch blob + 16 fills (solid, `^` pebble bumps, gravel, damp soil, dry cracked earth) |
| `(0, 4, 16×4)` | **Sand / Dunes** — smooth scalloped blob + 16 fills (solid, wind ripples, dune crests, pebbles/shells, wet sand, cracked saltflat) |
| `(16, 4, 16×4)` | **Snow / Frost** — pillowy rounded-drift blob + 16 fills (solid, wind scoops, sparkles, tracks, icy crust, 2 transparent frost dustings) |
| `(0, 8, 16×4)` | **Corrupted / Blight** — jagged creeping blob + 16 fills (solid, cracks, dark veins, withered stubble, ash crust, 2 glowing-fissure tiles) |
| `(16, 8, 16×4)` | **Rocky / Bedrock** — angular bevel blob + 16 fills (solid, shale fractures, pebble scree, flat stones, dark-crevice basalt) |
| `(0, 12, 16×4)` | **Crisp Village Road** — neat notched-edge road blob + 16 fills (solid, pebble bumps, H/V wagon ruts, gravel, trampled specks) |
| `(16, 12, 16×4)` | **Cobblestone** — rounded medieval cobble blob + 16 fills (running-bond, irregular river cobble, weathered transparent-mortar, cracked) |

### Water, Ice, Plazas & Farmland (Rows `16..23`)

| Region (`x, y, w×h`) | Contents |
|---|---|
| `(0, 16, 16×4)` | **Banked Water Shoreline** — un-outlined scalloped Arclands shoreline blob (north shaded bank + broken foam) + 16 fills (4 calm, 4 deep wave, 4 shallow/ford, 4 bubbly swamp/lava) |
| `(16, 16, 16×4)` | **Gentle Shore / Shallow Water** — soft 2-step foam-rim blob + 16 transparent overlays (4 ripple frames, 4 foam strips, 4 foam corners, 4 river current streaks) |
| `(0, 20, 16×4)` | **Frozen Ice** — frosted jagged-edge blob + 16 fills (solid, 4 diagonal gleams, 4 cracks, 3 snow-dusted, 4 thin-ice/holes) |
| `(16, 20, 4×4)` | **Ashlar Flagstone Plaza** — 16-tile 4-neighbor set (with 4 inner corners at `(24..25, 23)` and `(30..31, 20)`) |
| `(20, 20, 6×4)` | **Weathered Flagstones & Stepping Stones** — transparent overlays (intact, cracked, diagonal, chipped corners, half-slabs, flat/pebble sets, stepping stones) |
| `(26, 20, 6×4)` | **Tilled Farmland** — 16-tile 4-neighbor + 4 inner corners of plump rounded single-tile soil pillows + 2 ridge fills (dry/wet) |

### Cliffs & Retaining Walls (Rows `24..28`)
All rim tiles have **transparent interiors** so they overlay any terrain type.

| Region (`x, y, w×h`) | Contents |
|---|---|
| `(0, 24, 12×5)` | **Primary Layered Rock Cliff** (from `basic_nature.png`) — 3×3 rim + overhang grass-fringe at `(1, 25)` and `(11, 27)`, 4 inner corners, 2 saddles, 1-wide H/V & pillar rims, bare smooth N/S lips, upper/mid/lower/1-tall faces (L/M/R/pillar), weathered alternates, cliff-into-water bases, recessed corner faces, ramp-flank cheek walls, shadow strip |
| `(12, 24, 8×5)` | **Mesa / Canyon Cliff** — chamfered rim, 4 inner corners, 1-wide/pillar rims, stepped horizontal sandstone upper/mid/lower/1-tall faces, cliff-into-water bases |
| `(20, 24, 6×5)` | **Earthen / Grassy Bank** — soft un-outlined rim with overhang notches, 4 inner corners, 1-wide rims, smooth sloped earth upper/lower/1-tall faces |
| `(26, 24, 6×5)` | **Dressed Stone / Ruin Wall** — bevelled curb rim, 4 inner corners, 1-wide/cracked/mossy curbs, ashlar masonry upper/lower/1-tall faces, cracked/mossy faces, quay-into-water |

### Ramps, Bridges, Waterfalls & Overlays (Rows `29..32`)

| Region (`x, y, w×h`) | Contents |
|---|---|
| `(0, 29, 8×4)` | **Ramps & Stairs** — row 29: natural ramp overlays (S/N/E/W); rows 30–31: carved stone stairs (S/N/E/W, cracked); row 32: wooden steps (V/H) |
| `(8, 29, 12×4)` | **Bridges & Piers** — cols `8..13`: wooden plank bridges (H/V, 1-wide & wide, railings, pilings, pier/dock); cols `14..19`: stone arch bridges (H/V, paved deck, arch underside, piers) |
| `(20, 29, 6×4)` | **Waterfalls** — 1-wide (3 animation frames) & wide L/M/R + alt mid frame + frozen icicle waterfall (top/mid/bot) |
| `(26, 29, 6×4)` | **Cliff Overlays & Shadows** — hanging snow-caps, icicles, hanging moss, climbing vines, dithered cast-shadow edges/corners, 50%/25%/solid black masks |

### Ground Details, Fog of War & Extras (Rows `33..35`)

| Region (`x, y, w×h`) | Contents |
|---|---|
| `(0, 33, 16×3)` | **Ground & Water Details** (transparent) — grass/reed/scrub tufts, tiny & daisy wildflowers, clover, pine needles, autumn leaves, pebbles, cracks, puddles, tracks, twigs/bones, snow mounds/shells, water rocks, lily pads (+ blooms), water reeds, ford stones, driftwood, ripple ring |
| `(16, 33, 8×3)` | **Fog-of-War / Void Mask** — soft-dithered 4-neighbor + 4 inner corners + 2 diagonal saddles + solid void (`V0`) & solid explored-fog (`V2`) |
| `(24, 33, 8×3)` | **Boardwalk & Sanctum Extras** — wooden plank boardwalk (H/V/+/pad/ends + 4 L-corners), 2×2 carved radiant sun medallion, 4 decorative plaza/rune flagstones, moss blotch, scorch mark, stone drain grate, solid `V8` white utility tile |

## Regenerating

```sh
python3 app/tools/generate_terrain_tiles.py
```

The script requires Pillow and verifies dimensions, binary alpha, strict `R == G == B` grayscale alignment to the 9-step ramp, exact 47-tile blob coverage, and connected edge opacity before writing `app/assets/tiles/terrain.png`.
