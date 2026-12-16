#!/usr/bin/env python3
"""Build the campaign world map from the concept art and the sprite sheet.

Usage: python3 app/tools/build_campaign_map.py

Inputs (concept_art_and_style_references/):
  world_map.png          Hand-made reference map. Its torn paper border becomes the
                         sheet edge, and its terrain (sea tiers, grass, sand, rock)
                         is the palette and layout the game map follows.
  world_map_sprites.png  Sprite sheet. Each sprite is cut out by its box below,
                         its background is keyed out, and it is saved to
                         app/assets/menu/world_sprites/ as a game asset.

Output:
  app/assets/menu/world_map.png  1240x715 map, the size WorldMap expects.
  Sprites are placed on land only and kept clear of the campaign markers (NODES,
  which mirror WorldMap::Levels / 2). Keep NODES in sync with the campaign route.
"""

from pathlib import Path

import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
REF = ROOT.parent / "concept_art_and_style_references"
CONCEPT = REF / "world_map.png"
SHEET = REF / "world_map_sprites.png"
OUT = ROOT / "assets" / "menu" / "world_map.png"
SPRITE_DIR = ROOT / "assets" / "menu" / "world_sprites"

W, H = 1240, 715
# Campaign markers in art pixels (WorldMap::Levels / 2).
NODES = [(150, 505), (260, 450), (350, 360), (345, 530), (460, 445), (540, 340), (645, 300),
         (565, 530), (710, 410), (800, 310), (800, 520), (900, 415), (1005, 450), (1110, 380)]

# Sprite boxes (x0, y0, x1, y1) measured on the sheet as displayed at 1568 px wide.
# They are scaled to the real sheet size below. Boxes are inset to skip the grid lines.
DISPLAY_W = 1568
BOXES = {
    "mountain_grey": (66, 84, 196, 206),
    "mountain_small": (226, 124, 320, 180),
    "mountain_green": (364, 116, 512, 180),
    "mountain_cluster": (548, 74, 776, 196),
    "mountain_snow": (800, 70, 1062, 200),
    "rocks": (1086, 100, 1206, 194),
    "cave_rock": (1376, 96, 1500, 196),
    "tree_small": (100, 424, 152, 500),
    "tree_round": (236, 424, 306, 504),
    "bush_large": (356, 392, 512, 524),
    "forest_grove": (540, 368, 772, 526),
    "bush_small": (972, 430, 1054, 514),
    "bush_pair": (1084, 448, 1224, 512),
    "hut": (84, 646, 166, 726),
    "houses": (224, 644, 326, 726),
    "village": (362, 614, 516, 744),
    "walled_town": (542, 600, 716, 752),
    "castle": (742, 566, 888, 752),
    "tower_wood": (1110, 600, 1192, 744),
    "tower_stone": (1262, 606, 1336, 744),
    "windmill": (762, 782, 862, 912),
    "tent": (890, 1392, 972, 1480),
}
# Sprites that may be dropped onto the map, grouped by the terrain they belong on.
MOUNTAIN_SPRITES = ["mountain_grey", "mountain_green", "mountain_cluster", "mountain_snow", "mountain_small"]
FOREST_SPRITES = ["tree_small", "tree_round", "bush_large", "forest_grove", "bush_small", "bush_pair"]
SETTLEMENT_SPRITES = ["hut", "houses", "village", "tower_wood", "tower_stone", "windmill"]
CAMP_SPRITES = ["tent"]


def key_background(sprite, bg):
    rgba = np.array(sprite.convert("RGBA"))
    diff = np.abs(rgba[:, :, :3].astype(int) - np.array(bg[:3], dtype=int)).sum(axis=2)
    rgba[:, :, 3] = np.where(diff < 60, 0, 255)
    return Image.fromarray(rgba, "RGBA")


def cut_sprites(sheet):
    scale = sheet.width / DISPLAY_W
    bg = sheet.getpixel((4, 4))
    SPRITE_DIR.mkdir(parents=True, exist_ok=True)
    sprites = {}
    for name, box in BOXES.items():
        crop = sheet.crop(tuple(int(round(v * scale)) for v in box))
        keyed = key_background(crop, bg)
        bbox = keyed.getbbox()
        if bbox:
            keyed = keyed.crop(bbox)
        keyed.save(SPRITE_DIR / f"{name}.png", optimize=True)
        sprites[name] = keyed
    return sprites


def scaled(sprite, height):
    width = max(1, round(sprite.width * height / sprite.height))
    small = sprite.resize((width, height), Image.BOX)
    arr = np.array(small)
    arr[:, :, 3] = np.where(arr[:, :, 3] > 127, 255, 0)  # crisp, binary edges
    return Image.fromarray(arr, "RGBA")


def main():
    concept = Image.open(CONCEPT).convert("RGBA")
    # The concept's own paper border is kept: stretching the whole sheet to the
    # wide map makes its torn edge run around the full sheet.
    base = concept.resize((W, H), Image.NEAREST)
    px = np.array(base).astype(int)
    r, g, b = px[:, :, 0], px[:, :, 1], px[:, :, 2]

    water = (b > r + 20) & (b >= g)
    land = (g > b + 25) & (g >= r * 0.8)
    rock = (np.abs(r - g) < 14) & (np.abs(g - b) < 14) & (r > 60) & (r < 200)
    inner = np.zeros((H, W), dtype=bool)
    inner[30:H - 30, 30:W - 30] = True

    rng = np.random.default_rng(7351)
    sprites = cut_sprites(Image.open(SHEET).convert("RGB"))
    img = Image.fromarray(np.array(base).astype(np.uint8), "RGBA")

    placed = []

    def far_from_nodes(x, y, radius):
        return all((x - nx) ** 2 + (y - ny) ** 2 > radius ** 2 for nx, ny in NODES)

    def place(mask, names, count, heights, spacing, node_radius):
        candidates = np.argwhere(mask & inner)
        rng.shuffle(candidates)
        done = 0
        for cy, cx in candidates:
            if done >= count:
                break
            if not far_from_nodes(cx, cy, node_radius):
                continue
            if any((cx - px_) ** 2 + (cy - py_) ** 2 < spacing ** 2 for px_, py_ in placed):
                continue
            name = names[int(rng.integers(0, len(names)))]
            sprite = scaled(sprites[name], int(rng.integers(heights[0], heights[1] + 1)))
            img.paste(sprite, (int(cx) - sprite.width // 2, int(cy) - sprite.height + 2), sprite)
            placed.append((cx, cy))
            done += 1
        return done

    # Mountains ride the grey rock on the concept's ridges.
    n_mountains = place(rock & ~water, MOUNTAIN_SPRITES, 16, (22, 34), 26, 30)
    # Forest groves across the green land.
    n_forest = place(land & ~water, FOREST_SPRITES, 120, (12, 20), 13, 30)
    # Settlements sit on open land, well away from the markers.
    n_settle = place(land & ~water, SETTLEMENT_SPRITES, 9, (20, 28), 70, 55)
    # A few camps near the markers' edges.
    n_camp = place(land & ~water, CAMP_SPRITES, 4, (12, 16), 60, 60)

    img.save(OUT, optimize=True)

    open_nodes = sum(1 for nx, ny in NODES if land[ny, nx])
    print(f"mountains={n_mountains} forest={n_forest} settlements={n_settle} camps={n_camp}")
    print(f"markers on land: {open_nodes}/{len(NODES)}")


if __name__ == "__main__":
    main()
