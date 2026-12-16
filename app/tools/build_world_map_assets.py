#!/usr/bin/env python3
"""Build the campaign world map game assets from the concept art references.

Usage:
    python3 app/tools/build_world_map_assets.py [--preview-dir DIR]

Inputs (under concept_art_and_style_references/):
    world_map.png          256x256 parchment map reference. Its torn paper
                           edges, ruled inner border, and corner stains are
                           cut out directly into world_map_frame.png, and its
                           cartographic palette, inked coastlines, two-tone
                           southern sea, parchment margins, and interior
                           parchment basin guide world_map.png.
    world_map_sprites.png  2048x2048 sprite sheet. All 55 map sprites are cut
                           out cleanly onto a transparent background, snapped
                           to the 64-color Arc Lands palette (CIELAB, matching
                           app/include/radiant/arc_lands_palette.hpp), and
                           packed into world_map_sprites.png.

Outputs:
    app/assets/menu/world_map_sprites.png   Packed transparent sprite atlas.
    app/assets/menu/world_map_frame.png     Torn-paper 9-slice corners & edges.
    app/assets/menu/world_map.png           Authored 990x557 terrain sheet
                                            (drawn at 2x inside the frame).
    app/assets/menu/table_wood.png          64x64 dark-walnut plank tile.
    app/include/radiant/world_map_art.hpp   Atlas rects and authored,
                                            depth-sorted prop placements.
"""

from __future__ import annotations

import argparse
import math
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw
from scipy import ndimage

REPO = Path(__file__).resolve().parents[2]
APP = REPO / "app"
REF_MAP = REPO / "concept_art_and_style_references" / "world_map.png"
REF_SPRITES = REPO / "concept_art_and_style_references" / "world_map_sprites.png"

OUT_SPRITES = APP / "assets" / "menu" / "world_map_sprites.png"
OUT_FRAME = APP / "assets" / "menu" / "world_map_frame.png"
OUT_TERRAIN = APP / "assets" / "menu" / "world_map.png"
OUT_TABLE = APP / "assets" / "menu" / "table_wood.png"
OUT_HEADER = APP / "include" / "radiant" / "world_map_art.hpp"

# Full paper sheet in art pixels (drawn 2x -> 2016x1152 logical pixels).
# 1008 = 24 + 10 * 96 + 24; 576 = 24 + 6 * 88 + 24.
ART_W, ART_H = 1008, 576
SCALE = 2
WORLD_W, WORLD_H = ART_W * SCALE, ART_H * SCALE
CORNER = 24
EDGE_T = 12
EDGE_H_LEN = 96
EDGE_V_LEN = 88
# Inner terrain sheet overlaps 1 art px behind the frame's inner parchment mat.
TERRAIN_X, TERRAIN_Y = 9, 10
TERRAIN_W, TERRAIN_H = ART_W - 18, ART_H - 19  # 990 x 557

# Exact 64-color unofficial Arc Lands palette (matches arc_lands_palette.hpp).
ARC_HEX = """
14181e 20212a 3a4758 787c7f 848492 b2c7d1 d7e3cb e8e8e4
faf0d7 8b344e 7c2935 825356 cc3838 e0513e d8897a e19485
f0644b a86756 69432f f8ceaf 9d6532 aa6f37 ca8d4c f1a632
f3c100 f5d95c 909436 b1b642 b1c34f 6fa14a 91cc6a 6ead57
4c9046 31523a 16a56e 477362 518471 528f86 87d8dc 47b7c7
126d80 23b8e2 0091d8 2b74b9 22598f 9daec4 2c7cdd 435267
265ca9 4c5c75 4c6389 2f3d5a 30406c 838cad 67657e 2a2644
443158 76588c b395c8 db95d7 ac52a8 722d6f 933a65 6b4551
""".split()


def hex_rgb(h: str) -> tuple[int, int, int]:
    return (int(h[0:2], 16), int(h[2:4], 16), int(h[4:6], 16))


PAL_RGB = np.array([hex_rgb(h) for h in ARC_HEX], dtype=np.float32)
PAL_SET = {hex_rgb(h) for h in ARC_HEX}


def rgb_to_lab(rgb: np.ndarray) -> np.ndarray:
    c = rgb / 255.0
    lin = np.where(c <= 0.04045, c / 12.92, ((c + 0.055) / 1.055) ** 2.4)
    x = (0.4124564 * lin[..., 0] + 0.3575761 * lin[..., 1] + 0.1804375 * lin[..., 2]) / 0.95047
    y = 0.2126729 * lin[..., 0] + 0.7151522 * lin[..., 1] + 0.0721750 * lin[..., 2]
    z = (0.0193339 * lin[..., 0] + 0.1191920 * lin[..., 1] + 0.9503041 * lin[..., 2]) / 1.08883
    f = lambda t: np.where(t > 0.008856, np.cbrt(t), 7.787 * t + 16.0 / 116.0)
    fx, fy, fz = f(x), f(y), f(z)
    return np.stack([116.0 * fy - 16.0, 500.0 * (fx - fy), 200.0 * (fy - fz)], axis=-1)


PAL_LAB = rgb_to_lab(PAL_RGB)


def snap_rgba(rgba: np.ndarray) -> np.ndarray:
    out = rgba.copy()
    mask = out[..., 3] > 0
    if mask.any():
        lab = rgb_to_lab(out[mask, :3].astype(np.float32))
        d = ((lab[:, None, :] - PAL_LAB[None, :, :]) ** 2).sum(-1)
        out[mask, :3] = PAL_RGB[d.argmin(-1)].astype(np.uint8)
    out[~mask, :3] = 0
    return out


# Cartographic palette drawn directly from world_map.png snapped to Arc Lands.
C_INK_DARK = hex_rgb("14181e")
C_INK = hex_rgb("20212a")
C_BROWN = hex_rgb("69432f")
C_RUSSET = hex_rgb("9d6532")
C_UMBER = hex_rgb("aa6f37")
C_OCHRE = hex_rgb("ca8d4c")
C_CLAY = hex_rgb("a86756")
C_MAUVE = hex_rgb("825356")
C_PLUM_DARK = hex_rgb("6b4551")
C_PARCH_WARM = hex_rgb("f8ceaf")
C_PARCH = hex_rgb("faf0d7")
C_OLIVE = hex_rgb("909436")
C_OLIVE_LT = hex_rgb("b1b642")
C_MEADOW = hex_rgb("6fa14a")
C_MOSS = hex_rgb("518471")
C_WOOD = hex_rgb("477362")
C_WOOD_DK = hex_rgb("31523a")
C_TEAL_MID = hex_rgb("528f86")
C_SEA_DEEP = hex_rgb("126d80")
C_SEA_SHALLOW = hex_rgb("9daec4")
C_SEA_FOAM = hex_rgb("b2c7d1")
C_RIVER_HI = hex_rgb("47b7c7")
C_SAGE_LT = hex_rgb("d7e3cb")
C_SNOW = hex_rgb("e8e8e4")
C_STONE = hex_rgb("787c7f")
C_STONE_LT = hex_rgb("848492")
C_SLATE = hex_rgb("435267")
C_SLATE_DK = hex_rgb("3a4758")
C_SLATE_PLUM = hex_rgb("67657e")
C_EMBER = hex_rgb("e0513e")
C_GOLD = hex_rgb("f1a632")

# Campaign markers in logical world pixels (must match WorldMap::Levels in main_menu.hpp).
LEVELS = [
    ("Test Level",     250,  760, (1,)),
    ("Windmill Vale",  440,  660, (2, 3)),
    ("Pinewatch",      600,  450, (4,)),
    ("Tidehaven",      610,  840, (4,)),
    ("Frostfall",      800,  640, (5, 7)),
    ("Thornwood",      950,  430, (6,)),
    ("Ravenhold",      1150, 390, (8,)),
    ("Saltmarsh",      1010, 830, (8,)),
    ("Dreadspire",     1240, 640, (9, 10)),
    ("Amber Dunes",    1420, 450, (11,)),
    ("Ironmere",       1410, 820, (11,)),
    ("Stonecrown",     1580, 640, (12,)),
    ("Emberfall",      1690, 810, (13,)),
    ("Sunless Throne", 1790, 560, ()),
]

# Signed quadratic-bezier bow per edge (matches drawWorldMap route geometry).
# Positive bows to the right of (a -> b) in screen space (y-down).
def route_bow(src: int, dst: int) -> float:
    return {
        (0, 1): 0.10,
        (1, 2): -0.10,
        (1, 3): 0.12,
        (2, 4): -0.10,
        (3, 4): 0.10,
        (4, 5): -0.10,
        (5, 6): -0.08,
        (6, 8): -0.08,
        (4, 7): 0.10,
        (7, 8): 0.10,
        (8, 9): -0.10,
        (8, 10): 0.10,
        (9, 11): -0.10,
        (10, 11): 0.10,
        (11, 12): 0.10,
        (12, 13): 0.12,
    }.get((src, dst), 0.10)


def sample_route_logical(src: int, dst: int, n: int = 80) -> list[tuple[float, float]]:
    _, ax, ay, _ = LEVELS[src]
    _, bx, by, _ = LEVELS[dst]
    dx, dy = bx - ax, by - ay
    length = max(1.0, math.hypot(dx, dy))
    bow = route_bow(src, dst) * length
    mx = (ax + bx) * 0.5 - dy / length * bow
    my = (ay + by) * 0.5 + dx / length * bow
    pts = []
    for i in range(n + 1):
        t = i / n
        u = 1.0 - t
        pts.append((u * u * ax + 2 * u * t * mx + t * t * bx,
                    u * u * ay + 2 * u * t * my + t * t * by))
    return pts


# ---------------------------------------------------------------------------
# 1. Cut out all 55 sprites from concept_art_and_style_references/world_map_sprites.png
# ---------------------------------------------------------------------------

# (name, (x0, y0, x1, y1) in 2048x2048 multiples of 4, mode)
SPRITE_SPECS = [
    # Mountains & rocks
    ("mtn_peak",      (80,   104, 256,  276), "std"),
    ("mtn_hill_sm",   (264,  104, 448,  276), "std"),
    ("mtn_twin",      (456,  104, 688,  276), "std"),
    ("mtn_range",     (696,   72, 1016, 276), "std"),
    ("mtn_snow",      (1024,  64, 1392, 276), "snow"),
    ("rocks_big",     (1400, 104, 1592, 276), "std"),
    ("rocks_med",     (1600, 104, 1784, 276), "std"),
    ("cave_dark",     (1792, 104, 1968, 276), "std"),
    ("mtn_peak_moss", (80,   288, 256,  440), "std"),
    ("mtn_hill_moss", (264,  288, 448,  440), "std"),
    ("cave_moss",     (456,  288, 660,  440), "std"),
    # Forests & foliage
    ("tree_pine",     (80,   512, 256,  692), "foliage"),
    ("tree_oak",      (264,  512, 448,  692), "foliage"),
    ("forest_med",    (456,  496, 688,  696), "foliage"),
    ("forest_big",    (696,  464, 1016, 700), "foliage"),
    ("forest_dead",   (1024, 472, 1232, 696), "foliage_holes"),
    ("bush_big",      (1240, 512, 1400, 692), "foliage_holes"),
    ("bush_tuft",     (1408, 512, 1508, 692), "foliage_holes"),
    ("bush_round",    (1508, 512, 1608, 692), "foliage"),
    ("dead_tree_sm",  (1616, 512, 1784, 692), "foliage_holes"),
    ("dead_tree_lg",  (1792, 480, 1968, 692), "foliage_holes"),
    # Settlements row 1
    ("house_sm",      (80,   800, 256,  980), "warm"),
    ("house_lg",      (264,  800, 448,  980), "warm"),
    ("village",       (456,  784, 688,  980), "warm"),
    ("walled_town",   (696,  776, 944,  988), "std"),
    ("castle_gold",   (952,  712, 1176, 992), "castle"),
    ("castle_dark",   (1184, 720, 1400, 992), "castle"),
    ("watchtower",    (1408, 760, 1592, 988), "holes"),
    ("tower_round",   (1600, 760, 1784, 988), "std"),
    ("tower_tall",    (1792, 760, 1968, 988), "std"),
    # Settlements row 2
    ("ruin_tower",    (80,   1000, 264, 1208), "std"),
    ("ruin_shrine",   (272,  1016, 472, 1208), "holes"),
    ("citadel",       (480,  996,  688, 1208), "std"),
    ("temple_big",    (696,  1016, 936, 1208), "std"),
    ("windmill",      (944,  1000, 1176, 1208), "warm"),
    ("temple_sm",     (1184, 1016, 1392, 1208), "std"),
    ("ember_spire",   (1400, 1016, 1584, 1208), "warm"),
    ("harbor_crane",  (1596, 1020, 1768, 1204), "harbor"),
    ("dock",          (1796, 1020, 1968, 1204), "dock"),
    # Water & path props
    ("bridge_wood",   (984,  1328, 1160, 1488), "bridge"),
    ("bridge_stone",  (1184, 1328, 1368, 1488), "bridge"),
    ("island",        (1800, 1520, 1968, 1680), "island"),
    # Icons, ships, camps & small rocks
    ("banner_green",  (80,   1784, 232, 1960), "std"),
    ("banner_blue",   (240,  1784, 388, 1960), "std"),
    ("flag_red",      (404,  1784, 536, 1960), "std"),
    ("flag_grey",     (536,  1784, 660, 1960), "std"),
    ("ship_1",        (660,  1784, 808, 1960), "ship"),
    ("ship_2",        (808,  1784, 960, 1960), "ship"),
    ("ship_3",        (960,  1784, 1120, 1960), "ship"),
    ("tent_tipi",     (1144, 1784, 1276, 1960), "warm"),
    ("tent_tan",      (1276, 1784, 1408, 1960), "warm"),
    ("tent_green",    (1408, 1784, 1544, 1960), "warm"),
    ("stone_circle",  (1544, 1784, 1700, 1960), "warm"),
    ("rock_flat",     (1700, 1784, 1824, 1960), "std"),
    ("rock_sm",       (1824, 1784, 1944, 1960), "std"),
]


def extract_sprites() -> tuple[dict[str, np.ndarray], dict[str, tuple[int, int, int, int]], Image.Image]:
    ws = np.array(Image.open(REF_SPRITES).convert("RGB"))
    sh, sw, _ = ws.shape

    grid_zone = np.zeros((sh, sw), dtype=bool)
    for y0, y1, x0, x1 in [
        (94, 106, 70, 1978), (278, 290, 70, 1978),
        (502, 514, 70, 1978), (694, 706, 70, 1978),
        (790, 802, 70, 1978), (982, 994, 70, 1978),
        (1006, 1018, 70, 1978), (1206, 1218, 70, 1978),
        (1318, 1330, 70, 1978), (1486, 1498, 70, 1978),
        (1510, 1522, 70, 1978), (1678, 1690, 70, 1978),
        (1774, 1786, 70, 1138), (1958, 1970, 70, 1138),
    ]:
        grid_zone[y0:y1, x0:x1] = True

    bg_ref = np.array([235.0, 207.0, 162.0], dtype=np.float32)
    line_ref = np.array([204.0, 160.0, 113.0], dtype=np.float32)
    b = 4

    sprites: dict[str, np.ndarray] = {}
    for name, (x0, y0, x1, y1), mode in SPRITE_SPECS:
        c = ws[y0:y1, x0:x1].astype(np.float32)
        gz = grid_zone[y0:y1, x0:x1]
        h, w, _ = c.shape
        d_bg = np.linalg.norm(c - bg_ref, axis=2)
        d_ln = np.linalg.norm(c - line_ref, axis=2)
        is_parch = d_bg < 30
        is_line = gz & ((d_ln < 40) | (d_bg < 58))

        seed = np.zeros((h, w), dtype=bool)
        seed[0, :] = seed[-1, :] = seed[:, 0] = seed[:, -1] = True

        if mode == "island":
            sea_ref = np.median(
                np.concatenate([c[:8, :8].reshape(-1, 3), c[:8, -8:].reshape(-1, 3),
                                c[-8:, :8].reshape(-1, 3)]),
                axis=0,
            )
            cand = np.linalg.norm(c - sea_ref, axis=2) < 30
            bg_mask = ndimage.binary_propagation(seed & cand, mask=cand)
            fg = ~bg_mask
        elif mode in ("harbor", "dock"):
            is_warm_bg = (d_bg < 44) | (
                (c[:, :, 0] > 192) & (c[:, :, 1] > 162) & (c[:, :, 2] > 118)
                & (c[:, :, 0] - c[:, :, 2] > 48) & (c[:, :, 0] - c[:, :, 1] < 38)
            )
            is_water = (c[:, :, 2] > c[:, :, 0] + 12) & (c[:, :, 1] > c[:, :, 0] + 2) & (c[:, :, 2] > 88)
            cand = is_warm_bg | is_line | is_water
            bg_mask = ndimage.binary_propagation(seed & cand, mask=cand)
            if mode == "harbor":
                bg_mask |= d_bg < 28
                # Drop any stray bottom-right water-edge speck disconnected from the crane/boat.
                fg = ~bg_mask
                fg[164:, 140:] = False
            else:
                fg = ~bg_mask
                # Remove faint grey-blue shoreline/divider flecks detached on the left.
                fg[:, :6] = False
        elif mode == "bridge":
            is_water = (c[:, :, 2] > c[:, :, 0] + 10) & (c[:, :, 1] > c[:, :, 0] + 2)
            yy = np.arange(h)[:, None]
            is_bank = (
                (yy > 96) & (c[:, :, 0] > 118) & (c[:, :, 1] > 98) & (c[:, :, 2] > 68)
                & (c[:, :, 0] - c[:, :, 2] > 26)
            )
            cand = is_parch | is_line | is_water | is_bank
            bg_mask = ndimage.binary_propagation(seed & cand, mask=cand)
            bg_mask |= d_bg < 28
            fg = ~bg_mask
            # Clip off the vertical riverbank outline stubs hanging beneath the bridge arch.
            if name == "bridge_wood":
                fg[124:, :] = False
                fg[96:, 52:124] = False
                fg[108:, 44:132] = False
            else:
                fg[124:, :] = False
                fg[98:, 56:128] = False
                fg[110:, 46:138] = False
            is_shadow = (d_bg < 68) & (c[:, :, 0] > 162) & (c[:, :, 1] > 142) & (c[:, :, 2] > 102)
            fg &= ~ndimage.binary_propagation(bg_mask, mask=bg_mask | is_shadow)
        else:
            cand = is_parch | is_line
            bg_mask = ndimage.binary_propagation(seed & cand, mask=cand)
            # Strip parchment-tinted contact-shadow fringes outside the dark outline.
            if mode in ("foliage", "foliage_holes"):
                faint = (
                    (d_bg < 72) & (c[:, :, 0] > 168) & (c[:, :, 1] > 152) & (c[:, :, 2] > 110)
                    & (c[:, :, 0] - c[:, :, 2] > 30)
                )
            elif mode in ("warm", "snow"):
                faint = (
                    (d_bg < 44) & (c[:, :, 0] > 190) & (c[:, :, 1] > 168) & (c[:, :, 2] > 125)
                    & (c[:, :, 0] - c[:, :, 2] > 42)
                )
            else:
                faint = (
                    (d_bg < 60) & (c[:, :, 0] > 175) & (c[:, :, 1] > 156) & (c[:, :, 2] > 112)
                    & (c[:, :, 0] - c[:, :, 2] > 34)
                )
            bg_mask = ndimage.binary_propagation(bg_mask, mask=bg_mask | faint)
            if mode in ("holes", "foliage_holes", "castle"):
                # Remove enclosed parchment pockets (watchtower legs, dead-tree forks, shrine arches, turret gaps).
                bg_mask |= d_bg < (26 if mode != "castle" else 20)
                if mode == "foliage_holes":
                    bg_mask |= gz & (d_ln < 36)
            elif mode == "ship":
                bg_mask |= d_bg < 22
            fg = ~bg_mask

        # Downsample 4x4 blocks using foreground-only median so parchment never bleeds into outlines.
        nh, nw = h // b, w // b
        cb = c[:nh * b, :nw * b].reshape(nh, b, nw, b, 3).transpose(0, 2, 1, 3, 4).reshape(nh, nw, b * b, 3)
        fb = fg[:nh * b, :nw * b].reshape(nh, b, nw, b).transpose(0, 2, 1, 3).reshape(nh, nw, b * b)
        out = np.zeros((nh, nw, 4), dtype=np.uint8)
        keep = fb.sum(axis=2) >= (b * b * 0.5)
        ys, xs = np.where(keep)
        for y, x in zip(ys, xs):
            pts = cb[y, x, fb[y, x]]
            out[y, x, :3] = np.median(pts, axis=0).astype(np.uint8)
            out[y, x, 3] = 255

        out = snap_rgba(out)

        # Remove any tiny isolated 1-2px detached fringe flecks (except multi-piece stone_circle & island).
        if name not in ("stone_circle", "island", "harbor_crane"):
            lbl, n_lbl = ndimage.label(out[:, :, 3] > 0, structure=np.ones((3, 3)))
            if n_lbl > 1:
                sizes = ndimage.sum(out[:, :, 3] > 0, lbl, range(1, n_lbl + 1))
                main_lbl = int(np.argmax(sizes)) + 1
                keep_cc = np.zeros_like(lbl, dtype=bool)
                for idx, sz in enumerate(sizes, start=1):
                    if idx == main_lbl or sz >= 6:
                        keep_cc |= lbl == idx
                out[~keep_cc] = 0

        # Clean stray light-parchment or pale-shadow pixels at the outer edge of foliage/dead trees/rocks.
        if mode in ("foliage", "foliage_holes") or name in ("rocks_med", "rocks_big", "mtn_hill_sm", "cave_moss"):
            for _ in range(2):
                alpha = out[:, :, 3] > 0
                border = alpha & ndimage.binary_dilation(~alpha)
                for bad in (C_PARCH_WARM, C_PARCH, hex_rgb("d8897a"), hex_rgb("e19485")):
                    hit = border & (out[:, :, 0] == bad[0]) & (out[:, :, 1] == bad[1]) & (out[:, :, 2] == bad[2])
                    out[hit] = 0
            if name in ("rocks_med", "cave_moss"):
                # Remove parchment-colored pebble/gap tucked at the very bottom of the sprite.
                bot = out[-5:, :, :]
                for bad in (C_PARCH_WARM, C_PARCH, C_SNOW, C_SAGE_LT):
                    hit = (bot[:, :, 3] > 0) & (bot[:, :, 0] == bad[0]) & (bot[:, :, 1] == bad[1]) & (bot[:, :, 2] == bad[2])
                    if name == "cave_moss":
                        bot[hit, :3] = C_STONE
                    else:
                        bot[hit] = 0
            if name in ("dead_tree_sm", "dead_tree_lg", "tree_oak", "tree_pine"):
                # Remove pale grey-sage base-shadow dot left by the parchment sheet.
                alpha = out[:, :, 3] > 0
                border = alpha & ndimage.binary_dilation(~alpha)
                for bad in (C_SEA_FOAM, C_SAGE_LT, C_SNOW, C_SEA_SHALLOW):
                    hit = border & (out[:, :, 0] == bad[0]) & (out[:, :, 1] == bad[1]) & (out[:, :, 2] == bad[2])
                    out[hit] = 0

        # For harbor_crane, drop tiny detached water-edge speck (< 8 px) in lower-right.
        if name == "harbor_crane":
            lbl, n_lbl = ndimage.label(out[:, :, 3] > 0, structure=np.ones((3, 3)))
            if n_lbl > 1:
                sizes = ndimage.sum(out[:, :, 3] > 0, lbl, range(1, n_lbl + 1))
                for idx, sz in enumerate(sizes, start=1):
                    if sz < 8:
                        out[lbl == idx] = 0

        ys, xs = np.where(out[:, :, 3] > 0)
        assert len(ys) > 0, f"empty sprite: {name}"
        out = out[ys.min():ys.max() + 1, xs.min():xs.max() + 1]
        sprites[name] = out

    # Pack all 55 sprites into a compact, readable transparent atlas (width 512, 2px gutter).
    atlas_w = 512
    pad = 2
    # Keep category order visually neat while sorting slightly by row band.
    order = [name for name, _, _ in SPRITE_SPECS]
    x, y, row_h = pad, pad, 0
    rects: dict[str, tuple[int, int, int, int]] = {}
    for name in order:
        sh_i, sw_i = sprites[name].shape[:2]
        if x + sw_i + pad > atlas_w:
            x = pad
            y += row_h + pad
            row_h = 0
        rects[name] = (x, y, sw_i, sh_i)
        x += sw_i + pad
        row_h = max(row_h, sh_i)
    atlas_h = y + row_h + pad
    atlas = Image.new("RGBA", (atlas_w, atlas_h), (0, 0, 0, 0))
    for name in order:
        rx, ry, _, _ = rects[name]
        atlas.paste(Image.fromarray(sprites[name], "RGBA"), (rx, ry))
    return sprites, rects, atlas


# ---------------------------------------------------------------------------
# 2. Cut out the torn-paper frame directly from concept_art_and_style_references/world_map.png
# ---------------------------------------------------------------------------

def extract_frame() -> tuple[dict[str, np.ndarray], dict[str, tuple[int, int, int, int]], Image.Image]:
    wm = np.array(Image.open(REF_MAP).convert("RGBA"))
    # Flood-fill the white exterior backdrop so the deckled paper notches become transparent.
    is_white = (wm[:, :, 0] > 210) & (wm[:, :, 1] > 210) & (wm[:, :, 2] > 210)
    seed = np.zeros((256, 256), dtype=bool)
    seed[0, :] = seed[-1, :] = seed[:, 0] = seed[:, -1] = True
    outside = ndimage.binary_propagation(seed & is_white, mask=is_white)
    # Remove any cool-tinted anti-aliased fringe pixel touching the white exterior.
    for _ in range(2):
        adj = ndimage.binary_dilation(outside) & ~outside
        fringe = adj & (wm[:, :, 2] > wm[:, :, 0] - 5) & (wm[:, :, 0] > 165)
        outside |= fringe
    wm[outside, 3] = 0
    wm_s = snap_rgba(wm)

    # Ensure outer border pixels that snapped to cool/white inside notches become transparent.
    outer_ring = np.ones((256, 256), dtype=bool)
    outer_ring[8:248, 8:248] = False
    cool = (wm_s[:, :, 2] >= wm_s[:, :, 0]) & (wm_s[:, :, 3] > 0) & outer_ring
    wm_s[cool] = 0

    # Replace the inner 1px parchment mat (y=10, y=246, x=9, x=246) where any stray map pixel sits.
    def is_parch_family(arr: np.ndarray) -> np.ndarray:
        ok = np.zeros(arr.shape[:2], dtype=bool)
        for col in (C_PARCH, C_PARCH_WARM, C_OCHRE, C_UMBER, C_RUSSET, C_BROWN, C_CLAY, C_MAUVE):
            ok |= (arr[:, :, 0] == col[0]) & (arr[:, :, 1] == col[1]) & (arr[:, :, 2] == col[2])
        return ok

    # Clean the 4 24x24 corners: preserve authentic outer torn edge, ruled frame, and
    # for top-left / top-right also preserve the authentic aged parchment corner stain!
    tl = wm_s[0:24, 0:24].copy()
    tl_inner = np.zeros((24, 24), dtype=bool)
    tl_inner[11:, 10:] = True
    tl_stain = is_parch_family(tl) & (
        (tl[:, :, 0] != C_PARCH_WARM[0]) | (tl[:, :, 1] != C_PARCH_WARM[1]) | (tl[:, :, 2] != C_PARCH_WARM[2])
    )
    # Keep only the upper-left corner stain (not the forest outline starting around x+y > 28).
    yy, xx = np.mgrid[0:24, 0:24]
    tl[tl_inner & ~(tl_stain & (xx + yy <= 29))] = 0

    tr = wm_s[0:24, 232:256].copy()
    tr_inner = np.zeros((24, 24), dtype=bool)
    tr_inner[11:, :14] = True
    tr_stain = is_parch_family(tr) & (
        (tr[:, :, 0] != C_PARCH_WARM[0]) | (tr[:, :, 1] != C_PARCH_WARM[1]) | (tr[:, :, 2] != C_PARCH_WARM[2])
    )
    tr[tr_inner & ~(tr_stain & ((23 - xx) + yy <= 29))] = 0

    bl = wm_s[232:256, 0:24].copy()
    bl[:14, 10:] = 0  # sea sits cleanly right inside x=10, y=246

    br = wm_s[232:256, 232:256].copy()
    br[:14, :14] = 0

    # Extract top/bottom (96x12) and left/right (12x88) strips directly from world_map.png.
    def make_top(x0: int) -> np.ndarray:
        s = wm_s[0:12, x0:x0 + EDGE_H_LEN].copy()
        # Row 10 is the inner parchment mat; row 11 is transparent (keeps subtle stains only).
        bad10 = ~is_parch_family(s[10:11, :])
        s[10:11, :][bad10] = (*C_PARCH_WARM, 255)
        s[11, :] = 0
        # Ensure clean 1px dark-brown outline continuity at both ends of the strip.
        for ex in (0, EDGE_H_LEN - 1):
            if s[3, ex, 3] == 0 and s[4, ex, 3] > 0:
                s[3, ex] = (*C_BROWN, 255)
                s[4, ex] = (*C_OCHRE, 255)
        return s

    def make_bot(x0: int) -> np.ndarray:
        s = wm_s[244:256, x0:x0 + EDGE_H_LEN].copy()
        s[0:2, :] = 0  # rows 244..245 are sea
        bad2 = ~is_parch_family(s[2:3, :])
        s[2:3, :][bad2] = (*C_PARCH_WARM, 255)
        return s

    def make_left(y0: int) -> np.ndarray:
        s = wm_s[y0:y0 + EDGE_V_LEN, 0:12].copy()
        s[:, 10:12] = 0
        bad9 = ~is_parch_family(s[:, 9:10])
        s[:, 9:10][bad9] = (*C_PARCH_WARM, 255)
        return s

    def make_right(y0: int) -> np.ndarray:
        s = wm_s[y0:y0 + EDGE_V_LEN, 244:256].copy()
        s[:, 0:2] = 0
        bad2 = ~is_parch_family(s[:, 2:3])
        s[:, 2:3][bad2] = (*C_PARCH_WARM, 255)
        return s

    # Clean seam joins on corners' inner mat pixel too.
    for c_arr in (tl, tr, bl, br):
        pass
    # Fix any stray non-parchment pixel on the top/bottom/left/right inner mat of corners.
    for x in range(10, 24):
        if not is_parch_family(tl[10:11, x:x + 1])[0, 0]:
            tl[10, x] = (*C_PARCH_WARM, 255)
        if not is_parch_family(bl[14:15, x:x + 1])[0, 0]:
            bl[14, x] = (*C_PARCH_WARM, 255)
    for x in range(0, 14):
        if not is_parch_family(tr[10:11, x:x + 1])[0, 0]:
            tr[10, x] = (*C_PARCH_WARM, 255)
        if not is_parch_family(br[14:15, x:x + 1])[0, 0]:
            br[14, x] = (*C_PARCH_WARM, 255)

    pieces = {
        "frame_tl": tl,
        "frame_tr": tr,
        "frame_bl": bl,
        "frame_br": br,
        "frame_top_a": make_top(24),
        "frame_top_b": make_top(120),
        "frame_bot_a": make_bot(24),
        "frame_bot_b": make_bot(120),
        "frame_left_a": make_left(24),
        "frame_left_b": make_left(112),
        "frame_left_c": make_left(144),
        "frame_right_a": make_right(24),
        "frame_right_b": make_right(112),
        "frame_right_c": make_right(144),
    }

    # Verify any cut notch right on a strip endpoint is closed with a brown outline pixel.
    for k in ("frame_top_a", "frame_top_b"):
        s = pieces[k]
        for ex in (0, EDGE_H_LEN - 1):
            ys = np.where(s[:, ex, 3] > 0)[0]
            if len(ys) and ys[0] > 3:
                for y in range(3, ys[0]):
                    s[y, ex] = (*C_OCHRE, 255)
                s[3, ex] = (*C_BROWN, 255)
    for k in ("frame_bot_a", "frame_bot_b"):
        s = pieces[k]
        for ex in (0, EDGE_H_LEN - 1):
            ys = np.where(s[:, ex, 3] > 0)[0]
            if len(ys) and ys[-1] < 8:
                for y in range(ys[-1] + 1, 9):
                    s[y, ex] = (*C_OCHRE, 255)
                s[8, ex] = (*C_BROWN, 255)
    for k in ("frame_left_a", "frame_left_b", "frame_left_c"):
        s = pieces[k]
        for ey in (0, EDGE_V_LEN - 1):
            xs = np.where(s[ey, :, 3] > 0)[0]
            if len(xs) and xs[0] > 3:
                for x in range(3, xs[0]):
                    s[ey, x] = (*C_OCHRE, 255)
                s[ey, 3] = (*C_BROWN, 255)
    for k in ("frame_right_a", "frame_right_b", "frame_right_c"):
        s = pieces[k]
        for ey in (0, EDGE_V_LEN - 1):
            xs = np.where(s[ey, :, 3] > 0)[0]
            if len(xs) and xs[-1] < 8:
                for x in range(xs[-1] + 1, 9):
                    s[ey, x] = (*C_OCHRE, 255)
                s[ey, 8] = (*C_BROWN, 255)

    # Pack into a crisp 200x120 transparent PNG.
    rects = {
        "frame_tl":      (2,   2,  24, 24),
        "frame_tr":      (28,  2,  24, 24),
        "frame_bl":      (54,  2,  24, 24),
        "frame_br":      (80,  2,  24, 24),
        "frame_top_a":   (2,   28, 96, 12),
        "frame_top_b":   (2,   42, 96, 12),
        "frame_bot_a":   (2,   56, 96, 12),
        "frame_bot_b":   (2,   70, 96, 12),
        "frame_left_a":  (108, 2,  12, 88),
        "frame_left_b":  (122, 2,  12, 88),
        "frame_left_c":  (136, 2,  12, 88),
        "frame_right_a": (150, 2,  12, 88),
        "frame_right_b": (164, 2,  12, 88),
        "frame_right_c": (178, 2,  12, 88),
    }
    sheet = Image.new("RGBA", (192, 92), (0, 0, 0, 0))
    for k, (rx, ry, rw, rh) in rects.items():
        arr = pieces[k]
        assert arr.shape[:2] == (rh, rw), (k, arr.shape, (rh, rw))
        sheet.paste(Image.fromarray(arr, "RGBA"), (rx, ry))
    return pieces, rects, sheet


# ---------------------------------------------------------------------------
# 3. Craft a clean, non-noisy dark-walnut tabletop plank tile (64x64)
# ---------------------------------------------------------------------------

def build_table_tile() -> Image.Image:
    # Drawn at 2x (128x128) and softly darkened over #14181e in drawWorldMap()
    # so the warm torn parchment edges stand out like a map on an oak war table.
    t = np.zeros((64, 64, 4), dtype=np.uint8)
    t[:, :] = (*C_BROWN, 255)
    plank_tones = [C_BROWN, C_RUSSET, C_BROWN, C_BROWN]
    for p in range(4):
        y0 = p * 16
        base = plank_tones[p]
        t[y0:y0 + 16, :] = (*base, 255)
        # Crisp plank seam + restrained top bevel & bottom shadow.
        t[y0, :] = (*C_INK_DARK, 255)
        t[y0 + 1, :] = (*C_UMBER, 255) if base != C_BROWN else (*C_RUSSET, 255)
        t[y0 + 15, :] = (*C_INK, 255)
        # Vertical staggered butt joint on each plank.
        jx = (p * 23 + 11) % 64
        t[y0:y0 + 16, jx] = (*C_INK_DARK, 255)
        # Subtle smooth wood-grain streaks (hand-patterned, seamlessly tiled).
        grain_dk = C_INK if base == C_BROWN else C_BROWN
        grain_lt = C_RUSSET if base == C_BROWN else C_UMBER
        for row_off, x_start, length, col in [
            (4,  (p * 17 + 3) % 64,  22, grain_dk),
            (5,  (p * 17 + 20) % 64, 18, grain_dk),
            (8,  (p * 29 + 9) % 64,  26, grain_lt),
            (10, (p * 13 + 34) % 64, 20, grain_dk),
            (12, (p * 31 + 5) % 64,  16, grain_dk),
            (13, (p * 19 + 42) % 64, 15, grain_lt),
        ]:
            for i in range(length):
                x = (x_start + i) % 64
                if x != jx:
                    t[y0 + row_off, x] = (*col, 255)
        # Small subtle oval knot on alternating planks.
        if p in (0, 2):
            kx = (p * 19 + 40) % 64
            ky = y0 + 8
            for dx in (-2, -1, 0, 1, 2):
                t[ky - 1, (kx + dx) % 64] = (*grain_dk, 255)
                t[ky + 1, (kx + dx) % 64] = (*grain_dk, 255)
            t[ky, (kx - 3) % 64] = (*grain_dk, 255)
            t[ky, (kx + 3) % 64] = (*grain_dk, 255)
            t[ky, kx] = (*C_INK_DARK, 255)
    return Image.fromarray(t, "RGBA")


# ---------------------------------------------------------------------------
# 4. Authored cartographic terrain (990x557, styled directly after world_map.png)
# ---------------------------------------------------------------------------

def catmull_rom(pts: list[tuple[float, float]], closed: bool = True, steps: int = 12) -> list[tuple[float, float]]:
    n = len(pts)
    out: list[tuple[float, float]] = []
    count = n if closed else n - 1
    for i in range(count):
        p0 = pts[(i - 1) % n] if closed else pts[max(0, i - 1)]
        p1 = pts[i]
        p2 = pts[(i + 1) % n] if closed else pts[min(n - 1, i + 1)]
        p3 = pts[(i + 2) % n] if closed else pts[min(n - 1, i + 2)]
        for s in range(steps):
            t = s / steps
            t2, t3 = t * t, t * t * t
            x = 0.5 * ((2 * p1[0]) + (-p0[0] + p2[0]) * t
                       + (2 * p0[0] - 5 * p1[0] + 4 * p2[0] - p3[0]) * t2
                       + (-p0[0] + 3 * p1[0] - 3 * p2[0] + p3[0]) * t3)
            y = 0.5 * ((2 * p1[1]) + (-p0[1] + p2[1]) * t
                       + (2 * p0[1] - 5 * p1[1] + 4 * p2[1] - p3[1]) * t2
                       + (-p0[1] + 3 * p1[1] - 3 * p2[1] + p3[1]) * t3)
            out.append((x, y))
    if not closed:
        out.append(pts[-1])
    return out


def poly_mask(w: int, h: int, pts: list[tuple[float, float]], steps: int = 10) -> np.ndarray:
    im = Image.new("L", (w, h), 0)
    ImageDraw.Draw(im).polygon(catmull_rom(pts, closed=True, steps=steps), fill=255)
    return np.array(im) > 127


def smooth_grain(h: int, w: int, cell: int, seed: int) -> np.ndarray:
    """Deterministic gentle hand-ink wobble used only to give spline edges organic pixel-art tooth."""
    rng = np.random.default_rng(seed)
    gh, gw = h // cell + 3, w // cell + 3
    g = rng.random((gh, gw), dtype=np.float32)
    fy = np.arange(h, dtype=np.float32) / cell
    fx = np.arange(w, dtype=np.float32) / cell
    y0, x0 = fy.astype(np.int32), fx.astype(np.int32)
    ty, tx = fy - y0, fx - x0
    ty = ty * ty * (3.0 - 2.0 * ty)
    tx = tx * tx * (3.0 - 2.0 * tx)
    top = g[y0[:, None], x0[None, :]] * (1 - tx[None, :]) + g[y0[:, None], x0[None, :] + 1] * tx[None, :]
    bot = g[y0[:, None] + 1, x0[None, :]] * (1 - tx[None, :]) + g[y0[:, None] + 1, x0[None, :] + 1] * tx[None, :]
    return top * (1 - ty[:, None]) + bot * ty[:, None] - 0.5


def wobble_mask(mask: np.ndarray, amp: float, seed: int, cell: int = 12) -> np.ndarray:
    h, w = mask.shape
    sdf = ndimage.distance_transform_edt(mask) - ndimage.distance_transform_edt(~mask)
    n = smooth_grain(h, w, cell, seed) * 1.4 + smooth_grain(h, w, max(4, cell // 2), seed + 17) * 0.7
    return (sdf + n * amp) > 0.0


def ordered_dither_4x4(h: int, w: int) -> np.ndarray:
    bayer = np.array([
        [0,  8,  2, 10],
        [12, 4, 14,  6],
        [3, 11,  1,  9],
        [15, 7, 13,  5],
    ], dtype=np.float32) / 16.0
    return np.tile(bayer, (h // 4 + 1, w // 4 + 1))[:h, :w]


# Authored meandering river polylines in FULL ART PIXELS (1008x576).
# Each tuple is (points, start_radius, end_radius); headwaters begin tucked
# beneath a mountain peak, forest canopy, or lake, curve in organic S-bends,
# keep a brief vertical stretch under each bridge, and flare into the sea!
RIVERS_ART = [
    # 1. Amberbrook: NW Deepwood -> meandering between Test Level & Windmill Vale -> SW cove.
    #    Bridge at art (174, ~360) -> logical (348, ...).
    ([(106, 108), (126, 148), (114, 186), (146, 218), (170, 248), (154, 286),
      (166, 318), (174, 344), (174, 376), (158, 408), (168, 434), (158, 468)], 0.7, 1.9),
    # 1b. Western forest brook joining Amberbrook.
    ([(68, 206), (92, 234), (122, 242), (142, 268), (156, 286)], 0.5, 1.1),
    # 2. Millstream: NW ridge -> curving past Windmill Vale & Pinewatch/Tidehaven -> Tidehaven bay.
    #    Bridges at art (262, ~274) [1->2] and (264, ~382) [1->3].
    ([(228, 72), (246, 114), (232, 156), (258, 194), (248, 232), (262, 260),
      (262, 292), (246, 326), (258, 352), (264, 370), (264, 398), (244, 424), (252, 456)], 0.6, 1.9),
    # 3. Frostwater: Northern snow massif -> curving west of Frostfall -> southern bay.
    #    Bridges at art (352, ~280) [2->4] and (356, ~372) [3->4].
    ([(382, 68), (362, 112), (344, 154), (360, 196), (340, 232), (352, 264),
      (352, 296), (368, 326), (356, 356), (356, 390), (374, 420), (368, 448), (380, 476)], 0.6, 1.9),
    # 4. Thornmire / Saltmarsh River: North-central peaks -> between Thornwood & Ravenhold
    #    -> forks into the braided Saltmarsh estuary.
    #    Bridges at art (524, ~202) [5->6], (456, ~378) [4->7], (552, ~374) [7->8].
    ([(528, 66), (512, 108), (532, 148), (524, 184), (524, 218), (508, 250),
      (494, 282), (464, 314), (470, 342), (456, 362), (456, 394), (442, 424), (452, 460)], 0.6, 1.9),
    # 4b. Frostmere lake outlet draining into Thornmire.
    ([(418, 234), (394, 240), (366, 228), (342, 232)], 0.6, 1.1),
    # 4c. East Saltmarsh branch looping past Dreadspire's western edge into the delta.
    ([(494, 282), (526, 304), (542, 332), (552, 358), (552, 392), (568, 422), (560, 452), (566, 478)], 1.1, 1.9),
    # 5. Ironmere River: NE peaks -> curving between Dreadspire & Amber Dunes -> Ironmere fjord.
    #    Bridges at art (652, ~274) [8->9] and (664, ~372) [8->10].
    ([(646, 74), (626, 118), (640, 162), (624, 204), (642, 240), (652, 262),
      (652, 290), (674, 322), (664, 356), (664, 390), (650, 418), (660, 448)], 0.6, 2.0),
    # 6. Crownrun: NE mountain spine -> between Stonecrown & Sunless Throne/Emberfall -> SE cove.
    #    Bridge at art (822, ~368) [11->12].
    ([(864, 88), (842, 134), (856, 178), (834, 222), (846, 262), (828, 302),
      (834, 332), (822, 354), (822, 386), (806, 418), (814, 446), (804, 480)], 0.6, 1.9),
]


def build_terrain() -> tuple[Image.Image, np.ndarray, np.ndarray, np.ndarray]:
    """Paint the 1008x576 full-sheet terrain, then crop the 990x557 interior."""
    W, H = ART_W, ART_H
    yy, xx = np.mgrid[0:H, 0:W]
    bayer = ordered_dither_4x4(H, W)
    rng = np.random.default_rng(2026)

    # --- Base: warm ivory parchment with aged #f8ceaf & #ca8d4c margins (echoing world_map.png).
    img = np.zeros((H, W, 3), dtype=np.uint8)
    img[:, :] = C_PARCH

    edge_d = np.minimum(np.minimum(xx - 10, W - 11 - xx), np.minimum(yy - 10, H - 11 - yy)).astype(np.float32)
    age_n = smooth_grain(H, W, 28, 11) * 18.0 + smooth_grain(H, W, 10, 12) * 7.0
    corner_d = np.minimum(
        np.minimum(np.hypot(xx - 10, yy - 10), np.hypot(W - 11 - xx, yy - 10)),
        np.minimum(np.hypot(xx - 10, H - 11 - yy), np.hypot(W - 11 - xx, H - 11 - yy)),
    )
    warm_mask = (edge_d + age_n < 24) | (corner_d + age_n < 72)
    img[warm_mask] = C_PARCH_WARM
    stain_mask = (corner_d + age_n * 0.7 < 28) | (edge_d + age_n * 0.45 < 4)
    img[stain_mask] = C_OCHRE

    # Subtle vertical map-fold creases on the bare parchment margin.
    for fx in (W // 3, (2 * W) // 3):
        img[:, fx] = np.where((bayer[:, fx, None] < 0.5), C_PARCH_WARM, img[:, fx])

    # --- Southern Sea envelope (meets bottom, lower-left, and lower-right ruled border,
    #     leaving bare parchment margins along the north, upper-west, and upper-east —
    #     just like concept_art_and_style_references/world_map.png!).
    sea_zone = poly_mask(W, H, [
        (0, 368), (58, 368), (140, 415), (280, 420), (460, 415),
        (650, 415), (820, 425), (945, 416), (W, 416),
        (W, H), (0, H),
    ])

    # --- Hand-authored continent silhouette (in art pixels 1008x576).
    continent_pts = [
        # NW corner (deep forest, rounded scalloped margin like world_map.png)
        (46, 56), (92, 34), (168, 30), (242, 42), (308, 30), (382, 28),
        # North-central & NE mountain crown
        (456, 40), (530, 28), (610, 36), (695, 28), (780, 36), (868, 30),
        (938, 48), (972, 92),
        # Eastern mountain wall (close to the right parchment border like world_map.png)
        (978, 165), (974, 248), (978, 330), (968, 402),
        # SE temple peninsula (homage to world_map.png bottom-right!)
        (952, 448), (940, 498), (904, 504), (880, 460),
        # Emberfall coast & Crownrun cove
        (846, 464), (818, 474), (802, 442), (782, 482), (746, 494),
        # Ironmere deep fjord / bay
        (722, 452), (692, 446), (664, 422), (642, 454), (620, 492),
        # Saltmarsh indented delta
        (586, 482), (564, 440), (542, 474), (512, 464), (488, 486),
        (458, 442), (440, 478), (410, 498),
        # Frostwater mouth & Tidehaven peninsula + bay
        (378, 452), (350, 484), (324, 460), (294, 450), (272, 470),
        (252, 434), (226, 474), (192, 492),
        # Amberbrook cove & SW Verdant Frontier headland
        (160, 446), (130, 466), (88, 462), (56, 430), (36, 392),
        # Western scalloped edge against bare parchment
        (30, 340), (40, 276), (28, 206), (38, 134), (34, 84),
    ]
    land = wobble_mask(poly_mask(W, H, continent_pts, steps=10), amp=10.0, seed=101, cell=13)

    # Hand-authored southern offshore islands (varied shapes & depths like world_map.png!).
    islands = [
        # SW ruin island (below Test Level)
        [(60, 486), (96, 480), (116, 498), (100, 522), (66, 524), (46, 504)],
        # Small SW islet
        [(142, 520), (164, 516), (170, 530), (148, 536), (136, 528)],
        # Tidehaven shrine island (just south of Tidehaven harbor!)
        [(286, 492), (324, 486), (344, 504), (332, 526), (294, 528), (274, 510)],
        # Tiny Tidehaven skerry
        [(228, 510), (246, 508), (252, 520), (234, 524)],
        # Saltmarsh barrier islands
        [(464, 506), (490, 500), (502, 514), (482, 526), (458, 518)],
        [(528, 502), (552, 500), (558, 514), (536, 522), (522, 512)],
        # Ironmere rocky isle
        [(668, 490), (702, 484), (718, 502), (702, 522), (672, 520), (656, 504)],
        # SE small isle
        [(832, 504), (860, 500), (868, 516), (842, 526), (826, 516)],
    ]
    for idx, ipts in enumerate(islands):
        land |= wobble_mask(poly_mask(W, H, ipts, steps=8), amp=4.0, seed=200 + idx, cell=7)

    sea = sea_zone & ~land
    # Inland lake (Frostmere) and Amber Dunes oasis (tucked east of the 9->11 road!).
    lake_frost = wobble_mask(poly_mask(W, H, [
        (420, 224), (446, 218), (456, 232), (440, 246), (416, 242),
    ], steps=8), amp=2.8, seed=310, cell=6)
    lake_oasis = wobble_mask(poly_mask(W, H, [
        (764, 226), (780, 223), (784, 233), (770, 238), (759, 233),
    ], steps=6), amp=1.6, seed=311, cell=5)
    land &= ~(lake_frost | lake_oasis)

    # --- Paint the two-tone Southern Sea (exact world_map.png aesthetic: #126d80 deep,
    #     #9daec4 organic coastal shallows, #b2c7d1 crisp 1-2px foam rim!).
    dist_land = ndimage.distance_transform_edt(~land)
    sea_wob = smooth_grain(H, W, 22, 303) * 14.0 + smooth_grain(H, W, 9, 304) * 5.0
    img[sea] = C_SEA_DEEP
    shallow_d = dist_land + sea_wob
    # Slightly narrower shallows in the far south so the deep teal ocean frames the islands.
    shallow_limit = np.where(yy > 508, 17.5, 22.0)
    img[sea & (shallow_d < shallow_limit)] = C_SEA_SHALLOW
    img[sea & (dist_land <= 2.3)] = C_SEA_FOAM
    parch_only = ~land & ~sea & ~lake_frost & ~lake_oasis
    sea_parch_edge = sea & ndimage.binary_dilation(parch_only)
    img[sea_parch_edge] = C_SEA_FOAM

    # Sparse, restrained horizontal cartographic wave ticks in the deep sea.
    for wy in range(472, H - 18, 12):
        for wx in range(28 + ((wy * 19) % 31), W - 36, 46):
            if sea[wy, wx:wx + 8].all() and (shallow_d[wy, wx:wx + 8] > 25).all():
                ln = 4 + ((wx + wy) % 4)
                img[wy, wx:wx + ln] = C_TEAL_MID
                if (wx // 7 + wy) % 3 == 0 and wy + 2 < H - 14:
                    img[wy + 2, wx + 2:wx + 2 + max(2, ln - 2)] = C_TEAL_MID

    # --- Paint the Landmass Biomes (crisp hand-brushed cartographic patches, no noisy Bayer bands!).
    img[land] = C_OLIVE

    g_med = smooth_grain(H, W, 26, 401) + 0.55 * smooth_grain(H, W, 10, 402)
    g_fine = smooth_grain(H, W, 6, 403)
    img[land & (g_med > 0.22)] = C_OLIVE_LT
    img[land & (g_med < -0.22)] = C_WOOD
    img[land & (g_med >= -0.22) & (g_med < -0.15) & (g_fine > -0.05)] = C_MOSS
    # Subtle warm ochre dry-grass patches like world_map.png.
    g_dry = smooth_grain(H, W, 30, 409) + 0.4 * g_fine
    img[land & (g_dry > 0.30)] = C_OCHRE

    def paint_biome(pts, core_col, rim_col=None, seed=500, amp=10.0, rim_w=6.0, accent_col=None, cell=13):
        base = wobble_mask(poly_mask(W, H, pts, steps=10), amp=amp, seed=seed, cell=cell) & land
        if rim_col is not None:
            d_out = ndimage.distance_transform_edt(~base)
            rn = smooth_grain(H, W, 8, seed + 3) * rim_w * 0.9 + smooth_grain(H, W, 4, seed + 9) * 2.2
            rim = land & ~base & (d_out + rn < rim_w * 0.75)
            img[rim] = rim_col
        img[base] = core_col
        if accent_col is not None:
            d_in = ndimage.distance_transform_edt(base)
            gn = smooth_grain(H, W, 14, seed + 5) + 0.4 * smooth_grain(H, W, 6, seed + 11)
            img[base & (d_in > 4) & (gn > 0.08)] = accent_col
        return base

    # 1. Verdant Frontier & Windmill Vale sunlit golden-olive meadows.
    paint_biome(
        [(70, 315), (165, 290), (255, 295), (275, 365), (210, 420), (95, 425)],
        C_OLIVE, rim_col=C_OLIVE_LT, seed=501, amp=8.0, rim_w=5.0, accent_col=C_OLIVE_LT,
    )
    paint_biome(
        [(190, 312), (242, 304), (252, 344), (214, 360), (184, 344)],
        C_OLIVE_LT, rim_col=C_OLIVE, seed=502, amp=6.0, rim_w=4.0, accent_col=C_OCHRE,
    )

    # 2. NW Deepwood & Pinewatch (rich dark woodland floor, just like world_map.png's NW!).
    paint_biome(
        [(44, 58), (150, 38), (295, 42), (336, 118), (332, 232), (276, 268),
         (188, 250), (112, 272), (46, 240), (38, 130)],
        C_WOOD, rim_col=C_MOSS, seed=510, amp=11.0, rim_w=7.0, accent_col=C_WOOD_DK,
    )
    # Cozy olive clearing inside NW Deepwood around the hidden stone circle (145, 155).
    paint_biome(
        [(128, 144), (164, 140), (170, 166), (132, 170)],
        C_OLIVE, rim_col=C_MOSS, seed=512, amp=4.0, rim_w=4.0,
    )
    # Western grove above Test Level.
    paint_biome(
        [(42, 286), (98, 278), (110, 330), (62, 348), (38, 322)],
        C_WOOD, rim_col=C_MOSS, seed=511, amp=6.0, rim_w=5.0, accent_col=C_WOOD_DK,
    )

    # 3. Thornwood dark tangled forest (north-central, around 475, 220).
    paint_biome(
        [(434, 126), (518, 122), (524, 228), (492, 266), (440, 256), (424, 190)],
        C_WOOD, rim_col=C_MOSS, seed=520, amp=9.0, rim_w=7.0, accent_col=C_WOOD_DK,
    )

    # 4. Frostfall snowy highland — organic broad alpine massif tapering into a curved highland pass
    #    (NOT a straight vertical stripe!).
    frost_outer = paint_biome(
        [(336, 44), (474, 42), (464, 118), (430, 168), (416, 226), (438, 282),
         (448, 330), (402, 360), (366, 334), (374, 274), (360, 212), (350, 128)],
        C_SAGE_LT, rim_col=C_MOSS, seed=530, amp=11.0, rim_w=7.0, accent_col=C_SEA_FOAM,
    )
    frost_snow = wobble_mask(poly_mask(W, H, [
        (356, 56), (452, 54), (442, 112), (414, 160), (398, 218), (422, 278),
        (432, 322), (400, 344), (378, 320), (384, 264), (374, 198), (366, 122),
    ], steps=8), amp=8.0, seed=531, cell=10) & frost_outer
    img[frost_snow] = C_SNOW
    img[frost_snow & (g_fine < -0.10)] = C_SEA_FOAM

    # 5. Saltmarsh coastal fenland (around 505, 415).
    paint_biome(
        [(456, 378), (558, 376), (574, 446), (518, 470), (460, 462)],
        C_MOSS, rim_col=C_WOOD, seed=540, amp=8.0, rim_w=6.0, accent_col=C_TEAL_MID,
    )

    # 6. Ravenhold rocky northern crag (around 575, 195).
    paint_biome(
        [(536, 108), (626, 104), (628, 218), (576, 236), (536, 212)],
        C_OLIVE, rim_col=C_WOOD, seed=545, amp=7.0, rim_w=5.0, accent_col=C_STONE,
    )

    # 7. Dreadspire blighted slate-plum basin (around 620, 320) — irregular, framed by olive & stone.
    paint_biome(
        [(578, 276), (624, 264), (650, 286), (652, 338), (618, 358), (574, 334)],
        C_SLATE_PLUM, rim_col=C_STONE, seed=550, amp=9.5, rim_w=7.0, accent_col=C_PLUM_DARK,
    )

    # 8. Amber Dunes — irregular, scalloped warm golden-parchment desert basin with olive
    #    headlands poking in and an inked brown contour rim (directly echoing world_map.png!).
    dunes = wobble_mask(poly_mask(W, H, [
        (658, 162), (694, 134), (728, 148), (762, 132), (802, 152),
        (822, 192), (804, 216), (818, 246), (784, 268), (744, 258),
        (716, 274), (674, 256), (664, 224), (648, 196),
    ], steps=10), amp=9.0, seed=560, cell=10) & land
    # Carve a tiny olive-and-ochre mesa outcrop inside the northern rim (like world_map.png!).
    mesa = wobble_mask(poly_mask(W, H, [
        (736, 154), (754, 152), (758, 164), (740, 166),
    ], steps=6), amp=2.0, seed=561, cell=5)
    dunes &= ~mesa
    dunes_d = ndimage.distance_transform_edt(dunes)
    dunes_out = ndimage.distance_transform_edt(~dunes)
    img[land & ~dunes & (dunes_out <= 3.5)] = C_OCHRE
    img[dunes] = C_PARCH_WARM
    img[dunes & (dunes_d > 14) & (g_med > 0.22)] = C_PARCH
    img[dunes & (g_med < -0.18)] = C_OCHRE
    img[dunes & (dunes_d <= 4.0)] = C_OCHRE
    dune_rim = dunes & ~ndimage.binary_erosion(dunes)
    img[dune_rim & (g_fine > -0.22)] = C_BROWN
    # Hand-drawn sweeping crescent dune ridges in #ca8d4c / #aa6f37 with #faf0d7 sunlit crests.
    for dx0, dy0, dw in [
        (668, 178, 22), (700, 160, 24), (762, 168, 24), (784, 190, 20),
        (668, 212, 18), (736, 202, 22), (688, 246, 22), (776, 250, 18),
        (718, 182, 20), (682, 196, 16), (748, 244, 18),
    ]:
        for i in range(dw):
            px = dx0 + i
            py = int(round(dy0 - 2.4 * math.sin(math.pi * i / dw)))
            if 0 <= px < W and 0 <= py < H and dunes[py, px]:
                img[py, px] = C_UMBER if (3 < i < dw - 3) else C_OCHRE
                if 2 < i < dw - 2 and dunes[py - 1, px]:
                    img[py - 1, px] = C_PARCH

    # 9. Ironmere rocky mineral coast (around 705, 410).
    paint_biome(
        [(674, 374), (742, 370), (754, 434), (706, 448), (670, 424)],
        C_STONE, rim_col=C_OCHRE, seed=570, amp=8.0, rim_w=5.0, accent_col=C_STONE_LT,
    )

    # 10. Stonecrown terraced highland (around 790, 320).
    paint_biome(
        [(746, 278), (820, 278), (818, 352), (756, 358), (736, 318)],
        C_OLIVE, rim_col=C_OCHRE, seed=575, amp=7.0, rim_w=5.0, accent_col=C_OLIVE_LT,
    )

    # 11. Emberfall scorched russet-clay badlands (around 855, 405).
    paint_biome(
        [(828, 368), (898, 362), (912, 422), (866, 448), (826, 432)],
        C_CLAY, rim_col=C_OCHRE, seed=580, amp=8.5, rim_w=6.0, accent_col=C_MAUVE,
    )

    # 12. Sunless Throne shadowed dark-slate citadel vale (around 895, 280) + eastern mountain scree.
    paint_biome(
        [(852, 206), (966, 178), (972, 342), (894, 346), (846, 304)],
        C_SLATE, rim_col=C_SLATE_PLUM, seed=590, amp=9.0, rim_w=7.0, accent_col=C_SLATE_DK,
    )
    # Northern & eastern mountain-foot wooded/rocky apron (anchors the continuous mountain chains).
    paint_biome(
        [(460, 36), (955, 40), (974, 185), (856, 182), (812, 126), (640, 110), (460, 108)],
        C_WOOD, rim_col=C_MOSS, seed=595, amp=8.0, rim_w=6.0, accent_col=C_STONE,
    )
    # Warm olive-gold SE temple peninsula (around 920, 468).
    paint_biome(
        [(890, 434), (954, 426), (944, 498), (898, 500)],
        C_OLIVE, rim_col=C_OCHRE, seed=596, amp=4.5, rim_w=4.0, accent_col=C_OLIVE_LT,
    )

    # --- Soft, hand-painted ochre dirt trails along the campaign routes (matching world_map.png!).
    road_im = Image.new("L", (W, H), 0)
    rdraw = ImageDraw.Draw(road_im)
    for src, (_, _, _, nexts) in enumerate(LEVELS):
        for dst in nexts:
            pts = [(px / SCALE, py / SCALE) for px, py in sample_route_logical(src, dst, 64)]
            rdraw.line(pts, fill=255, width=3)
    for idx, (_, lx, ly, _) in enumerate(LEVELS):
        ax, ay = lx // SCALE, ly // SCALE
        rdraw.ellipse((ax - 10, ay - 8, ax + 10, ay + 7), fill=255)
    road_mask = (np.array(road_im) > 127) & land
    road_core = ndimage.binary_erosion(road_mask)
    dark_land = (
        ((img[:, :, 0] == C_SLATE[0]) & (img[:, :, 1] == C_SLATE[1]) & (img[:, :, 2] == C_SLATE[2]))
        | ((img[:, :, 0] == C_SLATE_DK[0]) & (img[:, :, 1] == C_SLATE_DK[1]) & (img[:, :, 2] == C_SLATE_DK[2]))
        | ((img[:, :, 0] == C_SLATE_PLUM[0]) & (img[:, :, 1] == C_SLATE_PLUM[1]) & (img[:, :, 2] == C_SLATE_PLUM[2]))
    )
    img[road_mask & ~dunes & ~dark_land] = C_OCHRE
    img[road_core & ~dunes & ~dark_land & ~frost_snow] = C_PARCH_WARM
    img[road_mask & dunes] = C_OCHRE
    img[road_mask & dark_land] = C_STONE
    img[road_core & dark_land] = C_STONE_LT

    # --- Subtle pixel-art grass/terrain tufts (like world_map.png's hand-painted texture).
    for _ in range(420):
        tx = int(rng.integers(36, W - 36))
        ty = int(rng.integers(36, H - 36))
        if not land[ty, tx] or road_mask[ty, tx]:
            continue
        cur = tuple(int(v) for v in img[ty, tx])
        if cur == C_OLIVE:
            col = C_WOOD if rng.random() < 0.55 else C_OLIVE_LT
            img[ty, tx] = col
            if land[ty, tx + 1] and rng.random() < 0.7:
                img[ty, tx + 1] = col
        elif cur == C_WOOD:
            img[ty, tx] = C_WOOD_DK
            if land[ty, tx + 1]:
                img[ty, tx + 1] = C_WOOD_DK
        elif cur == C_MOSS:
            img[ty, tx] = C_WOOD
        elif cur == C_CLAY:
            img[ty, tx] = C_BROWN if rng.random() < 0.5 else C_OCHRE
        elif cur == C_SLATE:
            img[ty, tx] = C_SLATE_DK

    # --- Paint inland lakes (Frostmere & Amber Dunes oasis).
    for lk, rim_c in ((lake_frost, C_INK), (lake_oasis, C_WOOD)):
        img[lk] = C_SEA_SHALLOW
        lk_in = ndimage.binary_erosion(lk, iterations=2)
        img[lk_in] = C_RIVER_HI if lk is lake_oasis else C_SEA_DEEP
        lk_edge = ndimage.binary_dilation(lk) & ~lk
        img[lk_edge] = rim_c
        if lk is lake_oasis:
            # Lush tiny green ring around the desert oasis!
            oasis_ring = ndimage.binary_dilation(lk, iterations=3) & ~ndimage.binary_dilation(lk) & land
            img[oasis_ring] = C_OLIVE

    # --- Paint tapering, meandering rivers with crisp 1px inked banks (world_map.png style!).
    riv_im = Image.new("L", (W, H), 0)
    rv_draw = ImageDraw.Draw(riv_im)
    for rpts, r_start, r_end in RIVERS_ART:
        smooth = catmull_rom(rpts, closed=False, steps=22)
        total = max(1, len(smooth) - 1)
        for i in range(total):
            t = i / total
            rad = r_start + (r_end - r_start) * (t ** 0.75)
            x0, y0 = smooth[i]
            x1, y1 = smooth[i + 1]
            rv_draw.line([(x0, y0), (x1, y1)], fill=255, width=max(1, int(round(rad * 2))))
            if rad >= 0.9:
                rv_draw.ellipse((x0 - rad, y0 - rad, x0 + rad, y0 + rad), fill=255)
    river_mask = (np.array(riv_im) > 127) & (land | (sea & (dist_land < 2.0)))
    river_bank = ndimage.binary_dilation(river_mask) & ~river_mask & land
    river_shore = ndimage.binary_dilation(river_bank) & ~river_bank & ~river_mask & land
    img[river_shore & ~dark_land & ~frost_snow & (g_fine > -0.15)] = C_OCHRE
    img[river_bank] = C_BROWN
    shaded_bank = np.zeros_like(river_bank)
    shaded_bank[:, 1:] |= river_mask[:, :-1]
    shaded_bank[1:, :] |= river_mask[:-1, :]
    img[river_bank & shaded_bank] = C_INK
    img[river_mask] = C_SEA_SHALLOW
    # Soft teal-blue shimmer in wider lower reaches, matching world_map.png.
    river_core = ndimage.binary_erosion(river_mask)
    img[river_core] = C_RIVER_HI
    img[river_core & (yy > 420)] = C_SEA_FOAM

    # --- Crisp 1px inked coastline & land-to-parchment outline + warm 1-2px ochre rim!
    land_inner_d = ndimage.distance_transform_edt(land)
    # Warm shore rim along the sea (excluding dark-slate/river mouths).
    near_sea = land & (ndimage.distance_transform_edt(~sea) <= 2.6) & ~river_mask
    img[near_sea] = C_OCHRE
    # Warm subtle rim along the bare-parchment northern/western/eastern edge.
    near_parch = land & (ndimage.distance_transform_edt(~parch_only) <= 2.2) & ~river_mask
    img[near_parch & ~frost_snow & ~dark_land] = C_OCHRE

    # 1px crisp dark-ink outline where land meets sea (with #69432f on sunlit north-west, #14181e on south/east).
    coast_sea = land & ndimage.binary_dilation(sea) & ~river_mask
    coast_parch = land & ndimage.binary_dilation(parch_only) & ~river_mask
    img[coast_parch] = C_BROWN
    # Slightly darker ink on bottom/right of parchment-bordered land and all sea coasts.
    img[coast_sea] = C_INK_DARK
    # Open river mouths cleanly into the sea shallows!
    mouth = river_mask & ndimage.binary_dilation(sea, iterations=2)
    img[mouth] = C_SEA_SHALLOW

    # Subtle 1px drop-shadow lip along southern coastlines in the water (matches world_map.png!).
    south_lip = np.zeros_like(sea)
    south_lip[1:, :] = coast_sea[:-1, :]
    img[sea & south_lip] = C_SEA_FOAM

    # --- Subtle aged parchment corner stain & inner-frame crease matching world_map.png.
    # Copy the authentic inner crease accent at the top-right and a couple of soft margin speckles.
    for sx, sy, sl in [(226, 11, 7), (512, 11, 6), (792, 11, 8), (11, 180, 5), (W - 16, 140, 5)]:
        if sy == 11:
            for k in range(sl):
                if parch_only[sy + k, sx]:
                    img[sy + k, sx] = C_OCHRE if k > 2 else C_CLAY
        else:
            for k in range(sl):
                if parch_only[sy, sx + k]:
                    img[sy, sx + k] = C_OCHRE

    # Crop to the exact interior rectangle framed by world_map_frame.png.
    cropped = img[TERRAIN_Y:TERRAIN_Y + TERRAIN_H, TERRAIN_X:TERRAIN_X + TERRAIN_W]
    rgba = np.dstack([cropped, np.full((TERRAIN_H, TERRAIN_W), 255, dtype=np.uint8)])
    return Image.fromarray(rgba, "RGBA"), land, sea, river_mask


# ---------------------------------------------------------------------------
# 5. Authored world-building prop layout using ALL 55 cut-out sprites!
# ---------------------------------------------------------------------------

def build_props(
    sprites: dict[str, np.ndarray],
    land: np.ndarray,
    sea: np.ndarray,
    river_mask: np.ndarray,
) -> list[tuple[str, int, int, bool, bool, bool]]:
    """Return list of (sprite_name, x, y, flip, ground_layer, bob) in logical pixels.

    (x, y) is the bottom-center anchor of the sprite (snapped to even pixels so
    the 2x2 art-pixel grid stays aligned with the terrain and paper frame).
    ground_layer=True draws before the dotted campaign routes (bridges, docks,
    islands, flat rocks); False draws depth-sorted by y after the routes.
    """
    props: list[tuple[str, int, int, bool, bool, bool]] = []

    def add(name: str, x: int, y: int, flip: bool = False, ground: bool = False, bob: bool = False):
        assert name in sprites, f"unknown sprite {name}"
        sh, sw = sprites[name].shape[:2]
        # Snap anchor to even logical pixel and clamp inside the inner ruled frame.
        ex = (int(round(x)) // 2) * 2
        ey = (int(round(y)) // 2) * 2
        min_x = 24 + sw // 2
        max_x = WORLD_W - 24 - (sw - sw // 2)
        min_y = 26 + sh
        max_y = WORLD_H - 24
        ex = max(min_x, min(max_x, ex))
        ey = max(min_y, min(max_y, ey))
        props.append((name, ex, ey, flip, ground, bob))

    # --- A. Bridges right on the exact river crossings of the campaign routes! ---
    # Compute exact intersection of each route with its river's vertical stretch.
    def route_y_at_x(src: int, dst: int, target_x: float) -> int:
        pts = sample_route_logical(src, dst, 160)
        best = min(pts, key=lambda p: abs(p[0] - target_x))
        return int(round(best[1]))

    add("bridge_wood",  348,  route_y_at_x(0, 1, 348) + 12,   ground=True)   # Amberbrook (0->1)
    add("bridge_wood",  524,  route_y_at_x(1, 2, 524) + 12,   ground=True)   # Millstream N (1->2)
    add("bridge_wood",  528,  route_y_at_x(1, 3, 528) + 12,   ground=True)   # Millstream S (1->3)
    add("bridge_stone", 704,  route_y_at_x(2, 4, 704) + 12,   ground=True)   # Frostwater N (2->4)
    add("bridge_stone", 712,  route_y_at_x(3, 4, 712) + 12,   ground=True)   # Frostwater S (3->4)
    add("bridge_stone", 1048, route_y_at_x(5, 6, 1048) + 12,  ground=True)   # Thornmire N (5->6)
    add("bridge_wood",  912,  route_y_at_x(4, 7, 912) + 12,   ground=True)   # Saltmarsh W (4->7)
    add("bridge_wood",  1104, route_y_at_x(7, 8, 1104) + 12,  ground=True)   # Saltmarsh E (7->8)
    add("bridge_stone", 1304, route_y_at_x(8, 9, 1304) + 12,  ground=True)   # Ironmere N (8->9)
    add("bridge_stone", 1328, route_y_at_x(8, 10, 1328) + 12, ground=True)   # Ironmere S (8->10)
    add("bridge_stone", 1644, route_y_at_x(11, 12, 1644) + 12, ground=True)  # Crownrun (11->12)

    # --- B. 14 Campaign Level Hero Landmarks (anchored cleanly above each marker!) ---
    # 0. Test Level (250, 760) — Verdant Frontier / Amberbrook village
    add("village",      250, 738)
    add("house_sm",     202, 746)
    add("house_lg",     300, 746)
    add("banner_blue",  206, 774)
    add("tree_oak",     174, 732)
    add("bush_round",   290, 768)

    # 1. Windmill Vale (440, 660) — pastoral valley with windmill & cottages
    add("windmill",     440, 638)
    add("house_lg",     396, 648)
    add("house_sm",     480, 646)
    add("banner_green", 400, 674)
    add("bush_tuft",    478, 670)
    add("tree_oak",     468, 616)

    # 2. Pinewatch (600, 450) — woodland watchtower & ranger outpost
    add("watchtower",   600, 428)
    add("tent_green",   564, 440)
    add("house_sm",     636, 438)
    add("banner_green", 638, 464)
    add("cave_moss",    566, 376)  # bear den in the woods!

    # 3. Tidehaven (610, 840) — coastal harbor town, dock, crane & shrine island
    add("village",      610, 818)
    add("house_sm",     566, 826)
    add("house_lg",     654, 830)
    add("dock",         598, 938, ground=True)
    add("harbor_crane", 648, 930)
    add("banner_blue",  570, 856)
    # Offshore Tidehaven shrine island (art ~310, 506 -> logical 620, 1012)
    add("ruin_shrine",  620, 1020)
    add("tree_pine",    582, 1024)
    add("bush_round",   654, 1024)

    # 4. Frostfall (800, 640) — frozen highland pass & snow peaks
    add("mtn_snow",     798, 578)
    add("tower_round",  800, 618)
    add("tent_tan",     762, 628)
    add("cave_moss",    844, 616)
    add("flag_grey",    832, 646)
    add("tree_pine",    752, 604)
    add("tree_pine",    854, 636)

    # 5. Thornwood (950, 430) — haunted dark woodland shrine & stone circle
    add("ruin_shrine",  950, 408)
    add("dead_tree_lg", 908, 412)
    add("dead_tree_sm", 990, 416)
    add("stone_circle", 996, 456)
    add("bush_big",     914, 444)

    # 6. Ravenhold (1150, 390) — northern walled highland fortress
    add("walled_town",  1150, 368)
    add("tower_tall",   1106, 364)
    add("tower_round",  1194, 366)
    add("flag_grey",    1186, 396)
    add("house_sm",     1104, 396)

    # 7. Saltmarsh (1010, 830) — sunken estuary ruin & marsh outpost
    add("ruin_tower",   1010, 808)
    add("house_sm",     972, 818)
    add("tent_green",   1048, 818)
    add("dead_tree_sm", 960, 848)
    add("bush_tuft",    1056, 846)
    add("dock",         1036, 954, ground=True)

    # 8. Dreadspire (1240, 640) — corrupted citadel & twin spire towers
    add("citadel",      1240, 618)
    add("tower_tall",   1200, 614)
    add("tower_round",  1278, 618)
    add("flag_red",     1274, 648)
    add("dead_tree_lg", 1176, 636)
    add("dead_tree_sm", 1296, 636)
    add("rock_flat",    1204, 650, ground=True)

    # 9. Amber Dunes (1420, 450) — ancient desert temple, oasis & nomad camp
    add("temple_big",   1420, 428)
    add("tent_tipi",    1366, 436)
    add("tent_tan",     1470, 438)
    add("flag_grey",    1390, 464)
    add("rock_sm",      1472, 466, ground=True)
    add("bush_round",   1562, 452)  # beside the oasis (logical ~1542, 460)!
    add("tree_oak",     1522, 458)  # oasis shade tree
    add("tent_tan",     1578, 474)  # oasis merchant tent
    add("stone_circle", 1548, 368)  # buried desert sun-ring
    add("temple_sm",    1348, 356)  # ruined northern desert shrine
    add("rocks_med",    1594, 412)
    add("rock_flat",    1342, 462, ground=True)
    add("rock_sm",      1492, 344, ground=True)

    # 10. Ironmere (1410, 820) — dwarven mine-port & walled bastion
    add("walled_town",  1410, 798)
    add("cave_dark",    1464, 792)
    add("rocks_big",    1362, 796)
    add("harbor_crane", 1384, 912)
    add("dock",         1432, 922, flip=True, ground=True)
    add("rock_sm",      1454, 834, ground=True)

    # 11. Stonecrown (1580, 640) — gleaming golden-roofed highland castle
    add("castle_gold",  1580, 618)
    add("tower_round",  1534, 618)
    add("house_lg",     1620, 626)
    add("banner_blue",  1540, 650)
    add("rocks_med",    1518, 586)

    # 12. Emberfall (1690, 810) — jagged volcanic spire & raider camp
    add("ember_spire",  1690, 788)
    add("cave_dark",    1738, 784)
    add("tent_tipi",    1652, 800)
    add("flag_red",     1728, 816)
    add("dead_tree_lg", 1766, 808)
    add("rocks_med",    1748, 846)

    # 13. Sunless Throne (1790, 560) — grand dark finale castle against the eastern peaks!
    add("castle_dark",  1790, 538)
    add("tower_tall",   1744, 534)
    add("tower_tall",   1836, 534, flip=True)
    add("flag_red",     1748, 566)
    add("flag_red",     1832, 566, flip=True)
    add("dead_tree_lg", 1720, 558)
    add("dead_tree_sm", 1854, 578)
    add("rocks_big",    1848, 616)

    # --- C. Secondary points of interest (echoing world_map.png's rich storybook world!) ---
    # SW offshore island (art ~82, 504 -> logical 164, 1008)
    add("ruin_tower",   164, 1018)
    add("tree_oak",     132, 1024)
    add("rock_sm",      194, 1026, ground=True)
    # SW tiny islet (logical 300, 1044)
    add("rock_flat",    300, 1048, ground=True)
    # Western frontier hamlet & coastal watch
    add("house_sm",     142, 844)
    add("house_lg",     178, 858)
    add("dock",         212, 956, ground=True)
    add("watchtower",   130, 540)
    add("tent_green",   162, 554)
    # NW hidden forest clearing (stone circle & hermit cottage)
    add("stone_circle", 290, 310)
    add("house_sm",     418, 286)
    # Frostmere lakeside camp (lake at art ~438, 232 -> logical 876, 464)
    add("tent_tan",     818, 496)
    add("tree_pine",    804, 468)
    # Saltmarsh barrier islands
    add("dead_tree_sm", 956, 1026)
    add("bush_tuft",    976, 1030)
    add("rock_sm",      1078, 1020, ground=True)
    # Ironmere offshore rocky island (art ~688, 504 -> logical 1376, 1008)
    add("cave_moss",    1376, 1014)
    add("rocks_med",    1348, 1028)
    add("tree_pine",    1406, 1022)
    # SE temple peninsula (direct homage to world_map.png's bottom-right temple!)
    add("temple_sm",    1842, 946)
    add("tree_oak",     1804, 932)
    add("bush_round",   1874, 956)
    add("rock_sm",      1832, 976, ground=True)
    # SE small isle
    add("rock_flat",    1692, 1030, ground=True)
    # Northern dwarven gate & mountain monastery
    add("cave_dark",    1308, 240)
    add("ruin_tower",   1604, 242)
    add("temple_sm",    1014, 236)
    # Mid-south coastal cottage & ruins between Tidehaven & Saltmarsh
    add("house_sm",     812, 892)
    add("windmill",     782, 880)
    add("bush_big",     842, 904)
    # Coastal ruin between Saltmarsh & Ironmere
    add("ruin_shrine",  1228, 916)
    add("tree_oak",     1196, 924)

    # --- D. Tightly Overlapping Mountain Ranges (north crown, Frostfall massif, & sweeping
    #        eastern wall directly modeled on concept_art_and_style_references/world_map.png!) ---
    north_mtns = [
        # Snow-capped Frostfall northern massif (also caps Frostwater headwater at 764,136)
        ("mtn_snow", 726, 128, True),  ("mtn_snow", 776, 122, False),
        ("mtn_snow", 832, 118, True),  ("mtn_snow", 888, 126, False),
        ("mtn_range", 704, 152, False), ("mtn_snow", 756, 148, False),
        ("mtn_snow", 808, 146, True),  ("mtn_snow", 862, 150, False),
        ("mtn_range", 914, 152, True), ("mtn_snow", 784, 176, False),
        ("mtn_snow", 838, 174, False), ("mtn_snow", 886, 180, True),
        ("mtn_peak", 748, 198, False), ("mtn_snow", 806, 206, True),
        ("mtn_snow", 856, 208, False), ("mtn_twin", 898, 212, False),
        # Overlapping Frostfall alpine spine curving south toward node 4 (800, 640)
        ("mtn_snow", 774, 240, False), ("mtn_snow", 826, 244, True),
        ("mtn_snow", 796, 274, False), ("mtn_peak", 844, 282, True),
        ("mtn_snow", 764, 304, True),  ("mtn_snow", 814, 312, False),
        ("mtn_snow", 786, 344, False), ("mtn_peak", 828, 356, True),
        ("mtn_twin", 756, 376, False), ("mtn_snow", 800, 384, True),
        ("mtn_snow", 780, 418, False), ("mtn_peak", 824, 424, False),
        ("mtn_snow", 766, 456, True),  ("mtn_peak", 798, 464, False),
        ("mtn_snow", 782, 502, False), ("mtn_peak", 828, 524, True),
        ("mtn_snow", 796, 536, True),  ("mtn_peak", 748, 550, True),
        ("mtn_hill_sm", 848, 556, False), ("mtn_hill_sm", 858, 584, False),
        # North-central continuous ridge (caps Thornmire headwater at 1056,132)
        ("mtn_range", 944, 124, False), ("mtn_range", 996, 120, True),
        ("mtn_snow", 1048, 124, False), ("mtn_range", 1102, 122, False),
        ("mtn_snow", 1158, 118, True),  ("mtn_range", 1212, 124, False),
        ("mtn_snow", 1266, 120, True),  ("mtn_snow", 1322, 122, False),
        ("mtn_range", 964, 150, True),  ("mtn_range", 1018, 148, False),
        ("mtn_peak", 1060, 148, False), ("mtn_range", 1126, 148, True),
        ("mtn_range", 1180, 150, False), ("mtn_snow", 1236, 148, False),
        ("mtn_range", 1290, 150, True),  ("mtn_range", 1344, 148, False),
        ("mtn_twin", 936, 178, False),   ("mtn_peak_moss", 986, 176, True),
        ("mtn_peak", 1104, 178, False),  ("mtn_range", 1156, 178, False),
        ("mtn_range", 1212, 180, True),  ("mtn_peak", 1262, 176, False),
        ("mtn_peak_moss", 1094, 206, False), ("mtn_twin", 1148, 208, True),
        ("mtn_range", 1204, 210, False), ("mtn_peak", 1238, 232, True),
        ("mtn_hill_moss", 1126, 246, False), ("mtn_twin", 1184, 248, False),
        ("mtn_hill_sm", 1164, 282, False),
        # NE continuous massif above Amber Dunes (caps Ironmere 1292,148 & Crownrun 1728,176)
        ("mtn_range", 1378, 124, False), ("mtn_snow", 1434, 118, True),
        ("mtn_snow", 1492, 122, False),  ("mtn_range", 1548, 124, True),
        ("mtn_snow", 1604, 120, False),  ("mtn_range", 1660, 124, False),
        ("mtn_snow", 1718, 118, True),   ("mtn_snow", 1776, 124, False),
        ("mtn_range", 1834, 132, True),  ("mtn_range", 1886, 152, False),
        ("mtn_range", 1396, 152, True),  ("mtn_range", 1452, 150, False),
        ("mtn_snow", 1508, 150, True),   ("mtn_range", 1566, 152, False),
        ("mtn_range", 1622, 152, True),  ("mtn_snow", 1678, 150, False),
        ("mtn_snow", 1736, 152, True),   ("mtn_range", 1794, 156, False),
        ("mtn_snow", 1852, 166, False),  ("mtn_range", 1906, 184, True),
        ("mtn_range", 1368, 182, False), ("mtn_peak", 1424, 180, True),
        ("mtn_range", 1478, 180, False), ("mtn_range", 1536, 182, True),
        ("mtn_peak", 1592, 182, False),  ("mtn_range", 1648, 182, False),
        ("mtn_range", 1708, 182, True),  ("mtn_snow", 1764, 184, False),
        ("mtn_range", 1822, 192, True),  ("mtn_range", 1878, 206, False),
        ("mtn_peak", 1924, 224, False),
        ("mtn_twin", 1396, 212, False),  ("mtn_hill_moss", 1456, 212, False),
        ("mtn_twin", 1516, 212, True),   ("mtn_peak_moss", 1568, 214, False),
        ("mtn_peak_moss", 1642, 214, True), ("mtn_range", 1744, 216, False),
        ("mtn_range", 1802, 222, True),  ("mtn_range", 1858, 234, False),
        ("mtn_range", 1910, 252, True),
        # Sweeping Eastern Mountain Wall (dense overlapping spine like world_map.png!)
        ("mtn_range", 1776, 252, False), ("mtn_snow", 1834, 260, True),
        ("mtn_range", 1888, 276, False), ("mtn_peak", 1928, 294, True),
        ("mtn_range", 1756, 286, True),  ("mtn_range", 1814, 292, False),
        ("mtn_snow", 1872, 304, True),   ("mtn_range", 1918, 322, False),
        ("mtn_peak", 1784, 324, False),  ("mtn_range", 1842, 332, True),
        ("mtn_range", 1898, 348, False), ("mtn_range", 1806, 360, False),
        ("mtn_snow", 1866, 372, True),   ("mtn_range", 1916, 388, False),
        ("mtn_range", 1834, 402, True),  ("mtn_snow", 1892, 416, False),
        ("mtn_peak", 1930, 434, True),   ("mtn_range", 1856, 444, False),
        ("mtn_range", 1910, 458, True),  ("mtn_range", 1882, 488, False),
        ("mtn_range", 1922, 506, True),  ("mtn_range", 1904, 536, False),
        ("mtn_range", 1920, 566, True),  ("mtn_range", 1896, 594, False),
        ("mtn_range", 1920, 622, True),  ("mtn_range", 1886, 648, False),
        ("mtn_range", 1916, 676, True),  ("mtn_range", 1878, 704, False),
        ("mtn_range", 1912, 730, True),  ("mtn_peak", 1860, 742, False),
        ("mtn_range", 1896, 764, False), ("mtn_twin", 1856, 790, True),
        ("mtn_range", 1902, 804, True),  ("mtn_peak", 1878, 830, False),
        ("mtn_hill_moss", 1846, 848, False),
        # Flanking hills & crags around NW, Dreadspire, Stonecrown, Emberfall, Ironmere
        ("mtn_range", 588, 128, False),  ("mtn_range", 648, 134, True),
        ("mtn_peak_moss", 618, 156, False), ("mtn_twin", 666, 162, True),
        ("mtn_hill_moss", 308, 538, False), ("mtn_hill_sm", 360, 560, True),
        ("mtn_hill_moss", 404, 522, False), ("mtn_hill_sm", 604, 566, False),
        ("mtn_peak", 1164, 534, False),  ("mtn_twin", 1218, 520, True),
        ("mtn_peak", 1266, 538, False),  ("mtn_hill_sm", 1132, 566, False),
        ("mtn_range", 1606, 540, False), ("mtn_peak", 1554, 546, True),
        ("mtn_twin", 1716, 444, False),  ("mtn_peak", 1720, 486, True),
        ("mtn_range", 1708, 650, False), ("mtn_peak", 1712, 686, True),
        ("mtn_twin", 1752, 712, True),   ("mtn_hill_sm", 1492, 742, False),
        ("mtn_peak", 1518, 782, True),   ("mtn_hill_moss", 1486, 868, False),
        ("mtn_hill_moss", 158, 622, False), ("mtn_hill_sm", 214, 600, True),
        ("mtn_hill_moss", 456, 846, False), ("mtn_hill_sm", 412, 872, True),
        ("mtn_hill_moss", 892, 608, False), ("mtn_hill_sm", 944, 600, True),
        ("mtn_twin", 1024, 646, False),  ("mtn_hill_moss", 1412, 616, False),
        ("mtn_hill_sm", 1468, 668, True),
    ]
    for name, mx, my, fl in north_mtns:
        add(name, mx, my, flip=fl)

    # --- E. Dense Layered Forests (NW Deepwood, Pinewatch, Thornwood, & scattered groves!) ---
    forest_clusters = [
        # NW Deepwood (tight overlapping canopy, caps Amberbrook 212,216 & Millstream 456,144!)
        ("forest_big", 136, 134, False), ("forest_big", 196, 126, True),
        ("forest_big", 258, 124, False), ("forest_big", 322, 128, True),
        ("forest_big", 386, 126, False), ("forest_big", 450, 136, True),
        ("forest_med", 512, 140, False), ("forest_big", 112, 168, True),
        ("forest_big", 172, 162, False), ("forest_big", 232, 158, False),
        ("forest_big", 294, 164, True),  ("forest_big", 358, 162, False),
        ("forest_big", 422, 168, True),  ("forest_med", 472, 174, False),
        ("forest_big", 120, 206, False), ("forest_big", 184, 202, True),
        ("forest_big", 240, 206, False), ("forest_big", 304, 204, False),
        ("forest_big", 368, 206, True),  ("forest_big", 430, 212, False),
        ("forest_big", 112, 246, True),  ("forest_big", 176, 244, False),
        ("forest_med", 228, 250, True),  ("forest_big", 336, 248, True),
        ("forest_big", 398, 250, False), ("forest_med", 456, 254, True),
        ("forest_big", 118, 288, False), ("forest_big", 182, 286, True),
        ("forest_med", 226, 304, False), ("forest_big", 356, 294, False),
        ("forest_med", 464, 292, True),  ("forest_big", 116, 330, True),
        ("forest_big", 184, 332, False), ("forest_med", 354, 336, True),
        ("forest_big", 418, 338, False), ("forest_med", 466, 344, False),
        ("forest_big", 122, 372, False), ("forest_big", 188, 374, True),
        ("forest_big", 244, 382, False), ("forest_big", 386, 382, True),
        ("forest_big", 446, 384, False), ("forest_med", 126, 416, True),
        ("forest_big", 184, 420, False), ("forest_med", 246, 426, True),
        ("forest_med", 388, 428, False), ("forest_med", 446, 434, True),
        ("forest_med", 228, 476, False), ("tree_oak", 160, 460, False),
        ("tree_pine", 282, 462, False),  ("tree_pine", 362, 462, True),
        ("tree_pine", 422, 472, False),  ("tree_oak", 476, 462, True),
        ("bush_big", 192, 488, False),   ("tree_oak", 326, 366, False),
        # Pinewatch surrounding deep forest
        ("forest_big", 564, 190, False), ("forest_big", 626, 196, True),
        ("forest_big", 552, 232, True),  ("forest_big", 614, 236, False),
        ("forest_med", 660, 242, True),  ("forest_big", 566, 276, False),
        ("forest_big", 628, 282, True),  ("forest_med", 552, 322, True),
        ("forest_big", 616, 326, False), ("forest_med", 648, 362, False),
        ("tree_pine", 668, 396, False),  ("tree_pine", 542, 412, False),
        ("tree_pine", 662, 430, True),   ("tree_pine", 644, 474, False),
        ("tree_pine", 568, 488, False),  ("tree_pine", 612, 368, False),
        ("bush_big", 538, 362, False),
        # Western grove above Test Level
        ("forest_big", 128, 598, False), ("forest_med", 112, 646, True),
        ("forest_med", 168, 654, False), ("tree_oak", 104, 690, False),
        ("tree_oak", 144, 702, True),    ("bush_big", 122, 742, False),
        ("tree_pine", 102, 782, False),  ("tree_oak", 120, 824, False),
        ("tree_oak", 290, 654, False),   ("tree_oak", 264, 622, True),
        ("bush_round", 242, 662, False),
        # Between Windmill Vale, Pinewatch, Tidehaven & Frostfall
        ("forest_med", 404, 786, False), ("tree_oak", 442, 796, False),
        ("tree_oak", 374, 818, True),    ("bush_round", 432, 826, False),
        ("tree_oak", 282, 868, False),   ("bush_big", 244, 878, False),
        ("forest_med", 602, 632, False), ("forest_med", 646, 654, True),
        ("tree_pine", 568, 666, False),  ("tree_oak", 618, 686, False),
        ("bush_round", 654, 698, False), ("tree_pine", 576, 588, True),
        ("tree_oak", 636, 584, False),   ("bush_tuft", 604, 732, False),
        ("tree_oak", 748, 842, False),   ("tree_oak", 856, 868, True),
        # Thornwood haunted dark forest (dense & gnarled around 950, 430)
        ("forest_dead", 920, 250, False), ("forest_big", 974, 266, True),
        ("forest_dead", 896, 294, True),  ("forest_big", 952, 300, False),
        ("forest_dead", 1004, 308, False), ("forest_dead", 888, 342, False),
        ("forest_big", 944, 346, True),   ("forest_dead", 1002, 354, True),
        ("forest_dead", 964, 512, False), ("dead_tree_sm", 922, 502, False),
        ("dead_tree_lg", 1016, 496, True), ("bush_big", 936, 536, False),
        ("tree_pine", 872, 386, False),   ("dead_tree_sm", 1034, 278, False),
        # Central-south groves & Saltmarsh deadwood
        ("forest_med", 1036, 566, False), ("tree_oak", 1078, 578, False),
        ("forest_med", 968, 666, True),   ("tree_oak", 1006, 688, False),
        ("bush_round", 948, 704, False),
        ("forest_dead", 1094, 694, False), ("dead_tree_sm", 1054, 728, True),
        ("bush_big", 968, 760, False),    ("bush_tuft", 1044, 768, False),
        ("dead_tree_sm", 982, 896, False), ("bush_round", 1068, 892, False),
        ("dead_tree_sm", 1112, 882, True), ("bush_tuft", 942, 884, False),
        # Ravenhold & Dreadspire outskirts
        ("forest_med", 1084, 312, False), ("tree_pine", 1226, 324, False),
        ("tree_pine", 1244, 364, True),   ("forest_dead", 1152, 482, False),
        ("dead_tree_sm", 1224, 470, False), ("dead_tree_lg", 1278, 696, False),
        ("dead_tree_sm", 1192, 718, True), ("bush_tuft", 1236, 738, False),
        ("forest_med", 1196, 844, False),  ("tree_oak", 1252, 858, False),
        # Between Dreadspire & Stonecrown
        ("forest_med", 1412, 696, False), ("tree_oak", 1456, 712, True),
        ("tree_oak", 1372, 664, False),   ("bush_big", 1484, 622, False),
        # Stonecrown & Eastern foothills
        ("forest_med", 1564, 718, False), ("tree_oak", 1528, 704, False),
        ("tree_pine", 1602, 726, True),   ("forest_med", 1722, 372, False),
        ("forest_med", 1682, 306, True),  ("tree_pine", 1718, 266, True),
        ("forest_med", 1568, 872, False), ("tree_oak", 1524, 902, False),
        ("bush_big", 1606, 900, False),   ("dead_tree_sm", 1662, 878, False),
        ("dead_tree_sm", 1796, 862, True), ("dead_tree_sm", 1732, 616, False),
        ("dead_tree_lg", 1846, 668, True), ("dead_tree_sm", 1788, 660, False),
        ("tree_oak", 1892, 898, False),   ("bush_round", 1812, 898, False),
    ]
    for name, fx, fy, fl in forest_clusters:
        add(name, fx, fy, flip=fl)

    # --- F. Small scattered rocks, bushes, & camps for organic detail ---
    details = [
        ("rocks_big", 1286, 304, False, False),
        ("rocks_med", 1076, 488, True, False),
        ("rock_flat", 744, 672, False, True),
        ("rock_sm",   856, 680, False, True),
        ("rock_flat", 1422, 654, False, True),
        ("rock_sm",   1378, 628, True, True),
        ("rocks_med", 1396, 578, False, False),
        ("rock_flat", 1618, 356, False, True),
        ("rock_sm",   1646, 424, False, True),
        ("rock_flat", 1790, 742, False, True),
        ("rock_sm",   1688, 862, False, True),
        ("rocks_med", 1762, 634, False, False),
        ("rocks_big", 1824, 718, True, False),
        ("bush_tuft", 316, 690, False, False),
        ("bush_round", 494, 712, False, False),
        ("bush_tuft", 548, 764, False, False),
        ("bush_round", 684, 772, False, False),
        ("bush_big",  882, 748, False, False),
        ("bush_tuft", 1446, 562, False, False),
        ("bush_round", 1616, 674, False, False),
        ("tent_tipi", 1632, 488, False, False),
        ("stone_circle", 1456, 628, False, False),
        ("cave_moss", 304, 514, False, False),
        ("rocks_big", 1756, 434, True, False),
    ]
    for name, dx, dy, fl, gr in details:
        add(name, dx, dy, flip=fl, ground=gr)

    # --- G. Southern Sea: asymmetrically placed islands & gently bobbing ships! ---
    sea_props = [
        ("island", 404,  1082, False, True,  False),
        ("island", 784,  1058, True,  True,  False),
        ("island", 1216, 1086, False, True,  False),
        ("island", 1566, 1052, True,  True,  False),
        ("island", 1818, 1094, False, True,  False),
        ("ship_1", 268,  992,  False, False, True),
        ("ship_2", 528,  1004, True,  False, True),
        ("ship_3", 732,  1088, False, False, True),
        ("ship_1", 1142, 996,  True,  False, True),
        ("ship_2", 1318, 956,  False, False, True),
        ("ship_3", 1492, 1084, True,  False, True),
        ("ship_1", 1916, 1028, False, False, True),
    ]
    for name, sx, sy, fl, gr, bob in sea_props:
        add(name, sx, sy, flip=fl, ground=gr, bob=bob)

    # --- Filter out any non-hero mountain/forest/detail prop that accidentally sits on top
    #     of a campaign marker circle, TestLabel, or straight across a route line!
    sea_count = len(sea_props)
    protected_count = len(props) - (len(north_mtns) + len(forest_clusters) + len(details) + sea_count)
    route_pts = []
    for src, (_, _, _, nexts) in enumerate(LEVELS):
        for dst in nexts:
            route_pts.extend(sample_route_logical(src, dst, 40))

    # TestLabel rect in logical coords: (250-84, 760+22, 168, 36)
    tl_x0, tl_y0, tl_x1, tl_y1 = 250 - 84, 760 + 22, 250 + 84, 760 + 58

    kept: list[tuple[str, int, int, bool, bool, bool]] = []
    for idx, p in enumerate(props):
        name, px, py, fl, gr, bob = p
        if idx < protected_count or idx >= len(props) - sea_count:
            kept.append(p)
            continue
        sh, sw = sprites[name].shape[:2]
        bx0, by0, bx1, by1 = px - sw // 2, py - sh, px + (sw - sw // 2), py
        # Keep clear of all 14 marker discs (radius 26) and their hero landmark right above.
        blocked = False
        for li, (_, lx, ly, _) in enumerate(LEVELS):
            r = 34 if li == 0 else 28
            cx = max(bx0, min(lx, bx1))
            cy = max(by0, min(ly, by1))
            if (cx - lx) ** 2 + (cy - ly) ** 2 < r * r:
                blocked = True
                break
            # Also don't overlap the hero landmark immediately above (lx, ly-36).
            if abs(px - lx) < (sw // 2 + 24) and (ly - 58 < py < ly + 10):
                blocked = True
                break
        if blocked:
            continue
        # Keep clear of TestLabel.
        if not (bx1 < tl_x0 or bx0 > tl_x1 or by1 < tl_y0 or by0 > tl_y1):
            continue
        # Keep base of non-hero trees/mountains off the dotted campaign route centerline.
        for rx, ry in route_pts:
            if bx0 + 4 < rx < bx1 - 4 and by0 + sh * 0.35 < ry < by1 - 2:
                blocked = True
                break
        if blocked:
            continue
        # Ensure land props' anchor sits on land (not in the sea or outside the continent).
        ax = max(0, min(ART_W - 1, px // SCALE))
        ay = max(0, min(ART_H - 1, (py - 4) // SCALE))
        if not land[ay, ax]:
            continue
        kept.append(p)

    # Sort: ground layer first, then upright layer, each depth-sorted by baseline y then x.
    kept.sort(key=lambda p: (0 if p[4] else 1, p[2], p[1], p[0]))

    used = {p[0] for p in kept}
    missing = set(sprites.keys()) - used
    if missing:
        print("NOTE: unused sprites:", sorted(missing))
    return kept


# ---------------------------------------------------------------------------
# 6. Emit app/include/radiant/world_map_art.hpp
# ---------------------------------------------------------------------------

def write_header(
    sprite_rects: dict[str, tuple[int, int, int, int]],
    frame_rects: dict[str, tuple[int, int, int, int]],
    props: list[tuple[str, int, int, bool, bool, bool]],
) -> None:
    sprite_names = list(sprite_rects.keys())
    name_to_idx = {n: i for i, n in enumerate(sprite_names)}

    lines = [
        "#pragma once",
        "",
        "// Generated by app/tools/build_world_map_assets.py from",
        "// concept_art_and_style_references/world_map.png and world_map_sprites.png.",
        "",
        "#include <array>",
        "#include <cstdint>",
        "",
        "namespace radiant::world_map_art {",
        "",
        "struct AtlasSlice {",
        "  const char* key;",
        "  int x, y, w, h;",
        "};",
        "",
        "struct Prop {",
        "  std::uint8_t sprite;  // index into kSprites",
        "  std::int16_t x, y;    // bottom-center anchor in logical WorldMap pixels",
        "  bool flip;",
        "  bool ground;          // drawn beneath campaign route dots (bridges, docks, islands)",
        "  bool bob;             // gentle sea-swell bobbing for ships",
        "};",
        "",
        "struct RouteEdge {",
        "  std::uint8_t from, to;",
        "  float bow;            // signed quadratic-bezier bend (fraction of edge length)",
        "};",
        "",
        f"inline constexpr int kScale = {SCALE};",
        f"inline constexpr int kArtWidth = {ART_W};",
        f"inline constexpr int kArtHeight = {ART_H};",
        f"inline constexpr int kTerrainX = {TERRAIN_X * SCALE};",
        f"inline constexpr int kTerrainY = {TERRAIN_Y * SCALE};",
        f"inline constexpr int kTerrainW = {TERRAIN_W * SCALE};",
        f"inline constexpr int kTerrainH = {TERRAIN_H * SCALE};",
        f"inline constexpr int kCornerSize = {CORNER * SCALE};",
        f"inline constexpr int kEdgeThickness = {EDGE_T * SCALE};",
        f"inline constexpr int kEdgeHLen = {EDGE_H_LEN * SCALE};",
        f"inline constexpr int kEdgeVLen = {EDGE_V_LEN * SCALE};",
        "",
        f"inline constexpr std::array<AtlasSlice, {len(frame_rects)}> kFrameSlices{{{{",
    ]
    for k, (x, y, w, h) in frame_rects.items():
        lines.append(f'  {{"wm_{k}", {x}, {y}, {w}, {h}}},')
    lines += [
        "}};",
        "",
        f"inline constexpr std::array<AtlasSlice, {len(sprite_rects)}> kSprites{{{{",
    ]
    for k, (x, y, w, h) in sprite_rects.items():
        lines.append(f'  {{"wm_{k}", {x}, {y}, {w}, {h}}},')
    lines += [
        "}};",
        "",
        "inline constexpr std::array<RouteEdge, 16> kRouteBows{{",
    ]
    for src, (_, _, _, nexts) in enumerate(LEVELS):
        for dst in nexts:
            lines.append(f"  {{{src}, {dst}, {route_bow(src, dst):.2f}f}},")
    lines += [
        "}};",
        "",
        "inline float routeBow(int from, int to) {",
        "  for (const auto& e : kRouteBows)",
        "    if (e.from == from && e.to == to) return e.bow;",
        "  return 0.10f;",
        "}",
        "",
        "// Ground props first, then upright props, each sorted back-to-front by y.",
        f"inline constexpr std::array<Prop, {len(props)}> kProps{{{{",
    ]
    for name, x, y, fl, gr, bob in props:
        lines.append(
            f"  {{{name_to_idx[name]:2d}, {x:4d}, {y:4d}, "
            f"{'true' if fl else 'false':5s}, {'true' if gr else 'false':5s}, {'true' if bob else 'false':5s}}},  // {name}"
        )
    lines += [
        "}};",
        "",
        "}  // namespace radiant::world_map_art",
        "",
    ]
    OUT_HEADER.write_text("\n".join(lines), encoding="utf-8")


# ---------------------------------------------------------------------------
# 7. Optional preview renderer (mirrors drawWorldMap() exactly)
# ---------------------------------------------------------------------------

def render_previews(
    preview_dir: Path,
    sprites: dict[str, np.ndarray],
    frame_pieces: dict[str, np.ndarray],
    terrain_img: Image.Image,
    table_img: Image.Image,
    props: list[tuple[str, int, int, bool, bool, bool]],
) -> None:
    preview_dir.mkdir(parents=True, exist_ok=True)
    # Compose full 2016x1152 sheet over dark walnut table (with 64px margin).
    pad = 48
    full = Image.new("RGBA", (WORLD_W + 2 * pad, WORLD_H + 2 * pad), (*C_INK_DARK, 255))
    t2 = table_img.resize((128, 128), Image.NEAREST).copy()
    t2.putalpha(115)
    for ty in range(0, full.height, 128):
        for tx in range(0, full.width, 128):
            full.alpha_composite(t2, (tx, ty))

    # Drop shadow behind the paper sheet.
    sh = Image.new("RGBA", full.size, (0, 0, 0, 0))
    sd = ImageDraw.Draw(sh)
    sd.rectangle((pad + 14, pad + 16, pad + WORLD_W + 2, pad + WORLD_H + 4), fill=(*C_INK_DARK, 110))
    sd.rectangle((pad + 10, pad + 12, pad + WORLD_W - 2, pad + WORLD_H), fill=(*C_INK_DARK, 150))
    full.alpha_composite(sh)

    # Terrain at 2x.
    ter2 = terrain_img.resize((TERRAIN_W * 2, TERRAIN_H * 2), Image.NEAREST)
    full.alpha_composite(ter2, (pad + TERRAIN_X * 2, pad + TERRAIN_Y * 2))

    # Ground props.
    for name, px, py, fl, gr, _ in props:
        if not gr:
            continue
        im = Image.fromarray(sprites[name], "RGBA")
        if fl:
            im = im.transpose(Image.FLIP_LEFT_RIGHT)
        full.alpha_composite(im, (pad + px - im.width // 2, pad + py - im.height))

    # Dotted campaign routes (crisp outlined dashes).
    rd = ImageDraw.Draw(full)
    for src, (_, ax, ay, nexts) in enumerate(LEVELS):
        for dst in nexts:
            _, bx, by, _ = LEVELS[dst]
            length = math.hypot(bx - ax, by - ay)
            steps = max(1, int(length / 10))
            pts = sample_route_logical(src, dst, steps)
            for px, py in pts:
                if math.hypot(px - ax, py - ay) < 24 or math.hypot(px - bx, py - by) < 24:
                    continue
                ix, iy = pad + int(round(px)), pad + int(round(py))
                rd.rectangle((ix - 1, iy - 1, ix, iy), fill=(*C_INK, 255))

    # Upright props (with subtle contact shadow under buildings/tents/towers).
    for name, px, py, fl, gr, _ in props:
        if gr:
            continue
        im = Image.fromarray(sprites[name], "RGBA")
        if fl:
            im = im.transpose(Image.FLIP_LEFT_RIGHT)
        full.alpha_composite(im, (pad + px - im.width // 2, pad + py - im.height))

    # Torn-paper 9-slice frame at 2x.
    def paste_f(key: str, fx: int, fy: int, flip: bool = False):
        im = Image.fromarray(frame_pieces[key], "RGBA")
        if flip:
            im = im.transpose(Image.FLIP_LEFT_RIGHT)
        im = im.resize((im.width * 2, im.height * 2), Image.NEAREST)
        full.alpha_composite(im, (pad + fx, pad + fy))

    top_seq = [("frame_top_a", False), ("frame_top_b", False), ("frame_top_a", True),
               ("frame_top_b", False), ("frame_top_a", False), ("frame_top_b", True),
               ("frame_top_a", False), ("frame_top_b", False), ("frame_top_a", True),
               ("frame_top_b", True)]
    bot_seq = [("frame_bot_a", False), ("frame_bot_b", False), ("frame_bot_b", True),
               ("frame_bot_a", True),  ("frame_bot_b", False), ("frame_bot_a", False),
               ("frame_bot_b", True),  ("frame_bot_a", False), ("frame_bot_b", False),
               ("frame_bot_a", True)]
    for i, (k, fl) in enumerate(top_seq):
        paste_f(k, CORNER * 2 + i * EDGE_H_LEN * 2, 0, fl)
    for i, (k, fl) in enumerate(bot_seq):
        paste_f(k, CORNER * 2 + i * EDGE_H_LEN * 2, WORLD_H - EDGE_T * 2, fl)
    left_seq = ["frame_left_a", "frame_left_b", "frame_left_c", "frame_left_a", "frame_left_b", "frame_left_c"]
    right_seq = ["frame_right_a", "frame_right_c", "frame_right_b", "frame_right_a", "frame_right_c", "frame_right_b"]
    for i, k in enumerate(left_seq):
        paste_f(k, 0, CORNER * 2 + i * EDGE_V_LEN * 2)
    for i, k in enumerate(right_seq):
        paste_f(k, WORLD_W - EDGE_T * 2, CORNER * 2 + i * EDGE_V_LEN * 2)
    paste_f("frame_tl", 0, 0)
    paste_f("frame_tr", WORLD_W - CORNER * 2, 0)
    paste_f("frame_bl", 0, WORLD_H - CORNER * 2)
    paste_f("frame_br", WORLD_W - CORNER * 2, WORLD_H - CORNER * 2)

    # Overlay map_ui markers for preview.
    ui = Image.open(APP / "assets" / "menu" / "map_ui.png").convert("RGBA")
    ui_title = ui.crop((0, 0, 328, 68))
    ui_back = ui.crop((0, 68, 106, 108))
    ui_label = ui.crop((106, 68, 274, 104))
    ui_play = ui.crop((0, 108, 48, 156))
    ui_lock = ui.crop((48, 108, 88, 148))
    for i, (_, lx, ly, _) in enumerate(LEVELS):
        if i == 0:
            full.alpha_composite(ui_play, (pad + lx - 24, pad + ly - 24))
            full.alpha_composite(ui_label, (pad + lx - 84, pad + ly + 22))
        else:
            full.alpha_composite(ui_lock, (pad + lx - 20, pad + ly - 20))

    full.save(preview_dir / "preview_full.png")

    # 2x2 grid of 960x540 real-scale viewports (saved at 1920x1080 -> crisp 1:1 logical pixels!).
    def make_view(cam_x: int, cam_y: int) -> Image.Image:
        v = Image.new("RGBA", (960, 540), (*C_INK_DARK, 255))
        ox = -((cam_x) % 128)
        oy = -((cam_y) % 128)
        for ty in range(oy, 540, 128):
            for tx in range(ox, 960, 128):
                v.alpha_composite(t2, (tx, ty))
        # Paste visible slice of full
        sx0 = max(0, cam_x + pad)
        sy0 = max(0, cam_y + pad)
        sx1 = min(full.width, cam_x + pad + 960)
        sy1 = min(full.height, cam_y + pad + 540)
        if sx1 > sx0 and sy1 > sy0:
            crop = full.crop((sx0, sy0, sx1, sy1))
            v.alpha_composite(crop, (sx0 - (cam_x + pad), sy0 - (cam_y + pad)))
        v.alpha_composite(ui_title, (316, 6))
        v.alpha_composite(ui_back, (18, 18))
        return v

    grid = Image.new("RGBA", (1920, 1080), (0, 0, 0, 255))
    grid.paste(make_view(-120, 490), (0, 0))      # Initial view (Test Level)
    grid.paste(make_view(520, 180), (960, 0))     # North-central (Pinewatch/Frostfall/Thornwood/Ravenhold)
    grid.paste(make_view(1120, 320), (0, 540))    # East (Dreadspire/Amber Dunes/Stonecrown/Sunless Throne)
    grid.paste(make_view(1120, 660), (960, 540))  # SE coast (Ironmere/Emberfall/temple/bottom-right edge)
    grid.save(preview_dir / "preview_views.png")

    # Also save a small zoomed strip of the tricky polished sprites + frame atlas.
    tricky = ["dock", "harbor_crane", "bridge_wood", "bridge_stone", "forest_dead",
              "dead_tree_sm", "tree_oak", "rocks_med", "cave_moss", "castle_gold", "castle_dark", "island"]
    strip = Image.new("RGBA", (len(tricky) * 110, 160), (*C_SEA_DEEP, 255))
    sd = ImageDraw.Draw(strip)
    for i, n in enumerate(tricky):
        bg = C_SEA_DEEP if n in ("dock", "harbor_crane", "island") else C_OLIVE
        sd.rectangle((i * 110, 0, (i + 1) * 110 - 1, 159), fill=(*bg, 255), outline=(*C_INK, 255))
        im = Image.fromarray(sprites[n], "RGBA")
        im2 = im.resize((im.width * 2, im.height * 2), Image.NEAREST)
        strip.alpha_composite(im2, (i * 110 + (110 - im2.width) // 2, (140 - im2.height) // 2))
        sd.text((i * 110 + 4, 144), n, fill=(*C_PARCH, 255))
    strip.save(preview_dir / "preview_tricky.png")


def verify_palette(img: Image.Image, label: str) -> None:
    arr = np.array(img.convert("RGBA"))
    op = arr[arr[:, :, 3] > 0][:, :3]
    used = {tuple(int(v) for v in row) for row in np.unique(op, axis=0)}
    extra = used - PAL_SET
    assert not extra, f"{label} has off-palette colors: {extra}"
    print(f"  {label}: {img.size[0]}x{img.size[1]}, {len(used)} Arc Lands colors")


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--preview-dir", type=Path, default=None)
    args = parser.parse_args()

    sprites, sprite_rects, sprite_atlas = extract_sprites()
    frame_pieces, frame_rects, frame_atlas = extract_frame()
    table_img = build_table_tile()
    terrain_img, land, sea, river_mask = build_terrain()
    props = build_props(sprites, land, sea, river_mask)

    sprite_atlas.save(OUT_SPRITES, optimize=True)
    frame_atlas.save(OUT_FRAME, optimize=True)
    terrain_img.save(OUT_TERRAIN, optimize=True)
    table_img.save(OUT_TABLE, optimize=True)
    write_header(sprite_rects, frame_rects, props)

    print("Wrote world map assets:")
    verify_palette(sprite_atlas, OUT_SPRITES.name)
    verify_palette(frame_atlas, OUT_FRAME.name)
    verify_palette(terrain_img, OUT_TERRAIN.name)
    verify_palette(table_img, OUT_TABLE.name)
    print(f"  {OUT_HEADER.name}: {len(sprite_rects)} sprites, {len(frame_rects)} frame slices, {len(props)} props")

    if args.preview_dir:
        render_previews(args.preview_dir, sprites, frame_pieces, terrain_img, table_img, props)
        print(f"  previews saved to {args.preview_dir}")


if __name__ == "__main__":
    main()
