#!/usr/bin/env python3
"""Generate Radiant Realms' unified grayscale terrain tileset.

Outputs ``app/assets/tiles/terrain.png`` (512x576 px, 32x36 tiles of 16x16 px).
Strictly grayscale RGBA (R == G == B, A in {0, 255}) quantized to a 9-step
master luminance ramp so every tile can be recolored cleanly into any biome via
either multiplicative GPU tinting or exact palette-LUT remapping onto the
unofficial Arc Lands 64-color palette.

Directly adapts ground tuft patterns, layered rock cliff silhouettes, flowers,
pebbles, and flagstones from ``app/assets/arclands/Tiles/basic_nature.png``
(CC BY 4.0, Jon Keller) and expands them with terrain families inspired by the
Arclands Steam screenshots (dirt roads/patches, banked water shorelines,
ashlar flagstones, weathered ruin slabs, tilled farmland, cliffs-into-water,
and ramps) plus every biome and elevation tile needed by Radiant Realms.
"""

from __future__ import annotations

from pathlib import Path
from PIL import Image

TILE = 16
COLS = 32
ROWS = 36
WIDTH = COLS * TILE
HEIGHT = ROWS * TILE

ROOT = Path(__file__).resolve().parents[1]
BASIC_NATURE = ROOT / "assets" / "arclands" / "Tiles" / "basic_nature.png"
OUTPUT = ROOT / "assets" / "tiles" / "terrain.png"

# 9-step discrete grayscale ramp (minimum gap >= 15 for unambiguous LUT remap).
# Transparent pixels are always stored as (0, 0, 0, 0).
T = 0
V0, V1, V2, V3, V4, V5, V6, V7, V8 = 20, 56, 92, 128, 160, 188, 216, 240, 255
MASTER_RAMP = (V0, V1, V2, V3, V4, V5, V6, V7, V8)
RAMP_SET = frozenset(MASTER_RAMP)

RGBA = tuple[int, int, int, int]
CLEAR: RGBA = (0, 0, 0, 0)
PAL: dict[str, RGBA] = {
    ".": CLEAR,
    " ": CLEAR,
    "0": (V0, V0, V0, 255),
    "1": (V1, V1, V1, 255),
    "2": (V2, V2, V2, 255),
    "3": (V3, V3, V3, 255),
    "4": (V4, V4, V4, 255),
    "5": (V5, V5, V5, 255),
    "6": (V6, V6, V6, 255),
    "7": (V7, V7, V7, 255),
    "8": (V8, V8, V8, 255),
}

def g(v: int) -> RGBA:
    return (v, v, v, 255)

# 8-neighbor bitmask flags (canonical 47-tile blob; diagonal bits are valid
# only when both adjacent cardinal bits are set).
N, NE, E, SE, S, SW, W, NW = 1, 2, 4, 8, 16, 32, 64, 128
ALL = 255

# 12x4 canonical 47-tile blob layout (slot (11, 3) intentionally empty).
# (0..2, 0..2): 3x3 island; (3, 0..2): V strip; (0..2, 3): H strip; (3, 3): 1x1.
# (4..6, 0..2): open-corner L/T/+ set; (7..8, 0..1): 4 single inner corners.
BLOB_47: list[list[int | None]] = [
    [E|S|SE, E|S|W|SE|SW, S|W|SW, S,    E|S,     E|S|W,     S|W,     ALL^SE,      ALL^SW,      N|E|S|W|SW, N|E|S|W|SE, ALL^(NW|NE)],
    [N|E|S|NE|SE, ALL,    N|S|W|NW|SW, N|S, N|E|S, N|E|S|W, N|S|W,   ALL^NE,      ALL^NW,      N|E|S|W|NW, N|E|S|W|NE, ALL^(SE|SW)],
    [N|E|NE, N|E|W|NE|NW, N|W|NW, N,    N|E,     N|E|W,     N|W,     E|S|W|SE,    E|S|W|SW,    N|E|S|NE,   N|S|W|NW,   ALL^(NW|SW)],
    [E,      E|W,         W,      0,    N|E|W|NE, N|E|W|NW, N|E|S|SE, N|S|W|SW,   N|E|S|W|NW|SE, N|E|S|W|NE|SW, ALL^(NE|SE), None],
]

Tile = list[list[str]]
Quad = list[str]

def blank_tile(ch: str = ".") -> Tile:
    return [[ch] * TILE for _ in range(TILE)]

def parse_tile(rows: list[str]) -> Tile:
    assert len(rows) == TILE and all(len(r) == TILE for r in rows), "Expected 16x16 tile"
    return [list(r) for r in rows]

def parse_quad(rows: list[str]) -> Quad:
    assert len(rows) == 8 and all(len(r) == 8 for r in rows), "Expected 8x8 quad"
    return list(rows)

def flip_h_q(q: Quad) -> Quad:
    return [r[::-1] for r in q]

def flip_v_q(q: Quad) -> Quad:
    return list(reversed(q))

def rot_t_q(q: Quad) -> Quad:
    return ["".join(q[y][x] for y in range(8)) for x in range(8)]

def flip_h_t(t: Tile) -> Tile:
    return [r[::-1] for r in t]

def flip_v_t(t: Tile) -> Tile:
    return [r[:] for r in reversed(t)]

def clone_t(t: Tile) -> Tile:
    return [r[:] for r in t]

def overlay_t(base: Tile, top: Tile) -> Tile:
    out = clone_t(base)
    for y in range(TILE):
        for x in range(TILE):
            if top[y][x] not in (".", " "):
                out[y][x] = top[y][x]
    return out

def remap_t(t: Tile, mapping: dict[str, str]) -> Tile:
    return [[mapping.get(c, c) for c in row] for row in t]

def remap_q(q: Quad, mapping: dict[str, str]) -> Quad:
    return ["".join(mapping.get(c, c) for c in row) for row in q]

def put_px(t: Tile, x: int, y: int, ch: str) -> None:
    if 0 <= x < TILE and 0 <= y < TILE:
        t[y][x] = ch

def rect_t(t: Tile, x: int, y: int, w: int, h: int, ch: str) -> None:
    for yy in range(y, y + h):
        for xx in range(x, x + w):
            put_px(t, xx, yy, ch)

def put_stamp(t: Tile, ox: int, oy: int, rows: list[str], tr: dict[str, str] | None = None) -> None:
    for dy, row in enumerate(rows):
        for dx, ch in enumerate(row):
            if ch in (".", " "):
                continue
            put_px(t, ox + dx, oy + dy, tr.get(ch, ch) if tr else ch)

def put_tile(img: Image.Image, col: int, row: int, t: Tile) -> None:
    assert 0 <= col < COLS and 0 <= row < ROWS, f"Out of bounds ({col},{row})"
    px = img.load()
    ox, oy = col * TILE, row * TILE
    for y in range(TILE):
        for x in range(TILE):
            px[ox + x, oy + y] = PAL[t[y][x]]

def make_sym_quads(outer: Quad, top: Quad, left: Quad | None, inner: Quad, solid: Quad) -> dict[str, dict[str, Quad]]:
    """Build TL/TR/BL/BR 5-state quads from TL prototypes (mirroring cleanly)."""
    if left is None:
        left = rot_t_q(top)
    tl = {"O": outer, "H": top, "V": left, "I": inner, "S": solid}
    tr = {k: flip_h_q(v) for k, v in tl.items()}
    bl = {k: flip_v_q(v) for k, v in tl.items()}
    br = {k: flip_v_q(flip_h_q(v)) for k, v in tl.items()}
    return {"TL": tl, "TR": tr, "BL": bl, "BR": br}

def build_blob_tile(qset: dict[str, dict[str, Quad]], mask: int) -> Tile:
    def pick(c1: bool, c2: bool, diag: bool) -> str:
        if not c1 and not c2:
            return "O"
        if not c1 and c2:
            return "H"
        if c1 and not c2:
            return "V"
        return "S" if diag else "I"

    n, ne, e, se, s, sw, w, nw = (bool(mask & b) for b in (N, NE, E, SE, S, SW, W, NW))
    q_tl = qset["TL"][pick(n, w, nw)]
    q_tr = qset["TR"][pick(n, e, ne)]
    q_bl = qset["BL"][pick(s, w, sw)]
    q_br = qset["BR"][pick(s, e, se)]
    t = blank_tile()
    for y in range(8):
        for x in range(8):
            t[y][x] = q_tl[y][x]
            t[y][x + 8] = q_tr[y][x]
            t[y + 8][x] = q_bl[y][x]
            t[y + 8][x + 8] = q_br[y][x]
    return t

def emit_blob(img: Image.Image, ox: int, oy: int, qset: dict[str, dict[str, Quad]],
              post=None) -> dict[int, Tile]:
    tiles: dict[int, Tile] = {}
    for r in range(4):
        for c in range(12):
            m = BLOB_47[r][c]
            if m is None:
                continue
            t = build_blob_tile(qset, m)
            if post is not None:
                t = post(t, m)
            put_tile(img, ox + c, oy + r, t)
            tiles[m] = t
    return tiles

def emit_grid(img: Image.Image, ox: int, oy: int, w: int, tiles: list[Tile | None]) -> None:
    for i, t in enumerate(tiles):
        if t is not None:
            put_tile(img, ox + i % w, oy + i // w, t)

def extract_bn(bn: Image.Image, col: int, row: int, cmap: dict[tuple[int, int, int], str],
               alpha_ch: str = ".") -> Tile:
    t = blank_tile()
    for y in range(TILE):
        for x in range(TILE):
            r, gr, b, a = bn.getpixel((col * TILE + x, row * TILE + y))
            if a == 0:
                t[y][x] = alpha_ch
            else:
                t[y][x] = cmap.get((r, gr, b), ".")
    return t

# Signature Arclands miniature stamps (exact basic_nature.png 1px-spaced blades!)
TUFT_3 = ["..5..", "5.5.5", "5...5"]
TUFT_2 = ["..5.", "5.5."]
TUFT_4 = [".5.5...", "5.5.5.5", "5...5.5"]
TUFT_SOFT = ["..6..", "6.6.6", "6...6"]
BUMP = [".5.", "5.5"]
BUMP_S = [".6.", "6.6"]
DOT = ["5"]

def sprinkle_tufts(base: Tile, pts: list[tuple[int, int]], stamp: list[str] = TUFT_3) -> Tile:
    t = clone_t(base)
    for x, y in pts:
        # Only place tuft pixels where tile interior is solidly filled ('7')
        sh, sw = len(stamp), len(stamp[0])
        ok = True
        for dy in range(sh):
            for dx in range(sw):
                if stamp[dy][dx] != ".":
                    xx, yy = x + dx, y + dy
                    if not (0 <= xx < TILE and 0 <= yy < TILE and t[yy][xx] in ("7", "6", "5")):
                        ok = False
        if ok:
            put_stamp(t, x, y, stamp)
    return t

def build_ground_and_water(img: Image.Image, bn: Image.Image) -> dict[str, dict[int, Tile]]:
    blobs: dict[str, dict[int, Tile]] = {}
    solid7 = parse_quad(["77777777"] * 8)

    # ------------------------------------------------------------------
    # BAND 0 LEFT (0..15, 0..3): GRASS / TURF (Arclands scalloped dither edge)
    # ------------------------------------------------------------------
    # Wide 4-5px rounded feathered dither with 1px grass-blade cutouts,
    # directly inspired by basic_nature.png (0..2, 0..2) & (8..9, 0..1).
    grass_q = make_sym_quads(
        outer=parse_quad([
            "........",
            "........",
            "......7.",
            "....7.77",
            "...7.7.7",
            "..7.7777",
            ".7.77777",
            "..777.77",
        ]),
        top=parse_quad([
            "........",
            "..7...7.",
            ".7.7.7.7",
            "777.7777",
            "7.777.77",
            "77777777",
            "77777777",
            "77777777",
        ]),
        left=parse_quad([
            "...77777",
            "..77.777",
            ".7.77777",
            "..777777",
            ".7.7.777",
            "..777777",
            "...7.777",
            "..777777",
        ]),
        inner=parse_quad([
            "...77777",
            "....7.77",
            "..7.7777",
            ".777.777",
            "7.777777",
            "77777777",
            "77777777",
            "77777777",
        ]),
        solid=solid7,
    )
    def grass_post(t: Tile, m: int) -> Tile:
        if m == ALL:
            return t
        if m == 0:
            put_stamp(t, 6, 7, TUFT_3)
        elif not (m & N) and (m & E) and (m & W):
            t = sprinkle_tufts(t, [(3, 6), (9, 7)], TUFT_3)
        elif not (m & S) and (m & E) and (m & W):
            t = sprinkle_tufts(t, [(4, 6), (10, 7)], TUFT_SOFT)
        elif not (m & W) and (m & N) and (m & S):
            t = sprinkle_tufts(t, [(6, 6)], TUFT_3)
        elif not (m & E) and (m & N) and (m & S):
            t = sprinkle_tufts(t, [(5, 7)], TUFT_3)
        return t
    blobs["grass"] = emit_blob(img, 0, 0, grass_q, grass_post)

    # 16 Grass fills: 1 solid + 8 exact basic_nature.png tuft variants + 7 extras
    bn_meadow_map = {(0xb1, 0xc3, 0x4f): "7", (0x6e, 0xad, 0x57): "5"}
    bn_tufts = [extract_bn(bn, c, r, bn_meadow_map) for r in (3, 4) for c in range(4)]
    grass_fills: list[Tile] = [
        blank_tile("7"),
        *bn_tufts,
        sprinkle_tufts(blank_tile("7"), [(2, 3), (10, 11)], TUFT_SOFT),
        sprinkle_tufts(blank_tile("7"), [(6, 6)], TUFT_3),
        sprinkle_tufts(blank_tile("7"), [(1, 10), (11, 2)], TUFT_3),
        sprinkle_tufts(blank_tile("7"), [(1, 2), (7, 1), (12, 4), (3, 8), (9, 7), (2, 12), (11, 11)], TUFT_3),
        sprinkle_tufts(blank_tile("7"), [(0, 4), (5, 2), (10, 1), (4, 9), (9, 10), (12, 7)], TUFT_SOFT),
        sprinkle_tufts(blank_tile("7"), [(2, 5), (9, 3), (5, 11)], TUFT_4),
        sprinkle_tufts(blank_tile("7"), [(3, 2), (10, 9)], TUFT_3),
    ]
    # Add tiny bright blade/pebble flick on last grass fill
    put_stamp(grass_fills[-1], 6, 12, ["6"])
    put_stamp(grass_fills[-1], 12, 5, ["6"])
    emit_grid(img, 12, 0, 4, grass_fills)

    # ------------------------------------------------------------------
    # BAND 0 RIGHT (16..31, 0..3): DIRT / EARTH (Steam soft-dither patch)
    # ------------------------------------------------------------------
    dirt_q = make_sym_quads(
        outer=parse_quad([
            "........",
            "........",
            ".....7.7",
            "...7.7.7",
            "..7.7777",
            ".7.77777",
            "..777777",
            ".7777777",
        ]),
        top=parse_quad([
            "........",
            ".7.7..7.",
            "7.7.77.7",
            "77777777",
            "77777777",
            "77777777",
            "77777777",
            "77777777",
        ]),
        left=parse_quad([
            "..777777",
            ".7.77777",
            "..777777",
            ".7.77777",
            ".7777777",
            "..7.7777",
            ".7777777",
            "..777777",
        ]),
        inner=parse_quad([
            "...77777",
            "..7.7777",
            ".7.77777",
            "77777777",
            "77777777",
            "77777777",
            "77777777",
            "77777777",
        ]),
        solid=solid7,
    )
    def dirt_post(t: Tile, m: int) -> Tile:
        if m == 0:
            put_stamp(t, 6, 7, BUMP)
        elif not (m & N) and (m & E) and (m & W):
            put_stamp(t, 6, 5, BUMP_S)
        elif not (m & S) and (m & E) and (m & W):
            put_stamp(t, 8, 9, BUMP_S)
        return t
    blobs["dirt"] = emit_blob(img, 16, 0, dirt_q, dirt_post)

    dirt_fills: list[Tile] = [blank_tile("7")]
    bump_sets = [
        [(3, 4), (10, 9)], [(6, 3), (2, 11), (11, 12)], [(8, 6)],
        [(2, 2), (11, 5), (5, 11)], [(4, 8), (11, 2)], [(7, 11), (2, 5), (12, 8)],
        [(5, 5), (9, 10)],
    ]
    for pts in bump_sets:
        dirt_fills.append(sprinkle_tufts(blank_tile("7"), pts, BUMP))
    # Subtle soft bumps & pebble-flecked dirt (3)
    for pts, dots in [
        ([(3, 6), (10, 4)], [(7, 11), (12, 12), (2, 13)]),
        ([(8, 10)], [(2, 3), (5, 4), (11, 3), (4, 12)]),
        ([(4, 3), (11, 10)], [(8, 7), (1, 9), (13, 6)]),
    ]:
        t = sprinkle_tufts(blank_tile("7"), pts, BUMP_S)
        for x, y in dots:
            put_px(t, x, y, "5")
            put_px(t, x, y - 1, "6")
        dirt_fills.append(t)
    # Damp / trodden dark-speckled soil (3)
    for specks in [
        [(2, 3), (3, 3), (4, 4), (10, 9), (11, 9), (10, 10), (6, 12)],
        [(7, 2), (8, 2), (8, 3), (2, 10), (3, 10), (12, 6), (13, 6)],
        [(4, 6), (5, 6), (5, 7), (9, 12), (10, 12), (11, 4), (3, 13)],
    ]:
        t = blank_tile("7")
        for x, y in specks:
            put_px(t, x, y, "6")
        dirt_fills.append(t)
    # Dry cracked earth (2)
    cr1 = blank_tile("7")
    put_stamp(cr1, 2, 2, ["5....5..", ".5555...", "...5.5..", "..5...55", ".5....5."])
    put_stamp(cr1, 8, 9, ["..5.5...", "55.5..5.", "...555.."])
    cr2 = blank_tile("7")
    put_stamp(cr2, 1, 7, ["55.55...", "..5..55.", ".5....5."])
    put_stamp(cr2, 8, 2, ["...55...", "..5..5..", "55...55.", ".....5.."])
    dirt_fills.extend([cr1, cr2])
    emit_grid(img, 28, 0, 4, dirt_fills)

    # ------------------------------------------------------------------
    # BAND 1 LEFT (0..15, 4..7): SAND / DUNES
    # ------------------------------------------------------------------
    sand_q = make_sym_quads(
        outer=parse_quad([
            "........",
            ".....7.7",
            "...77777",
            "..777777",
            "..777777",
            ".7777777",
            ".7777777",
            "77777777",
        ]),
        top=parse_quad([
            "..7...7.",
            ".7777777",
            "77777777",
            "77777777",
            "77777777",
            "77777777",
            "77777777",
            "77777777",
        ]),
        left=parse_quad([
            ".7777777",
            ".7777777",
            "77777777",
            ".7777777",
            ".7777777",
            "77777777",
            ".7777777",
            ".7777777",
        ]),
        inner=parse_quad([
            "...7.777",
            "..777777",
            ".7777777",
            ".7777777",
            "77777777",
            "77777777",
            "77777777",
            "77777777",
        ]),
        solid=solid7,
    )
    def sand_post(t: Tile, m: int) -> Tile:
        if m == 0:
            put_stamp(t, 5, 7, ["666.."])
            put_stamp(t, 7, 10, ["666"])
        return t
    blobs["sand"] = emit_blob(img, 0, 4, sand_q, sand_post)

    sand_fills: list[Tile] = [blank_tile("7")]
    ripple_specs = [
        [(2, 4, ".6666."), (9, 10, ".6666.")],
        [(1, 3, "666.."), (6, 4, "..666"), (8, 11, "6666.")],
        [(3, 6, ".8888."), (3, 7, "66..66")],
        [(2, 2, ".666."), (9, 6, ".6666"), (4, 12, "6666.")],
        [(5, 5, "66666."), (2, 11, ".6666.")],
        [(1, 8, ".6666."), (10, 3, ".666.")],
    ]
    for spec in ripple_specs:
        t = blank_tile("7")
        for x, y, s in spec:
            put_stamp(t, x, y, [s])
        sand_fills.append(t)
    # Curved dune crests (3, seamless horizontal waves!)
    for yoff in (4, 9, 6):
        t = blank_tile("7")
        for x in range(TILE):
            dy = 0 if (x % 8) in (0, 1, 6, 7) else 1
            if x % 8 in (3, 4):
                dy = 2
            yy = (yoff + dy) % TILE
            put_px(t, x, (yy - 1) % TILE, "8")
            put_px(t, x, yy, "6")
            if yoff == 6 and x % 8 in (2, 3, 4, 5):
                put_px(t, x, (yy + 1) % TILE, "5")
        sand_fills.append(t)
    # Pebble/shell sand (2)
    for pts in [[(3, 4), (11, 10), (7, 13)], [(2, 11), (10, 3), (12, 8)]]:
        t = blank_tile("7")
        for x, y in pts:
            put_px(t, x, y, "5")
            put_px(t, x + 1, y, "8")
        sand_fills.append(t)
    # Wet/damp compact sand (2)
    for dots in [[(2, 5), (5, 2), (9, 8), (12, 12), (4, 13)], [(1, 9), (7, 4), (11, 6), (6, 11), (13, 2)]]:
        t = blank_tile("6")
        for x, y in dots:
            put_px(t, x, y, "5")
        sand_fills.append(t)
    # Cracked dry saltflat/playa (2)
    for off in (0, 4):
        t = blank_tile("7")
        for x in range(TILE):
            put_px(t, x, (3 + (x // 4) % 2 + off) % TILE, "6")
            put_px(t, x, (11 - (x // 5) % 2 + off) % TILE, "6")
        for y in range(TILE):
            put_px(t, (4 + (y // 4) % 2 + off) % TILE, y, "6")
            put_px(t, (12 + off) % TILE, y, "6")
        sand_fills.append(t)
    emit_grid(img, 12, 4, 4, sand_fills)

    # ------------------------------------------------------------------
    # BAND 1 RIGHT (16..31, 4..7): SNOW / FROST (pillowy rounded drift)
    # ------------------------------------------------------------------
    snow_tl = {
        "O": parse_quad([
            "........",
            ".....888",
            "...88777",
            "..877777",
            "..877777",
            ".8777777",
            ".7777777",
            ".7777777",
        ]),
        "H": parse_quad([
            "........",
            ".888888.",
            "87777778",
            "77777777",
            "77777777",
            "77777777",
            "77777777",
            "77777777",
        ]),
        "V": parse_quad([
            ".7777777",
            ".7777777",
            "..777777",
            "..777777",
            ".7777777",
            ".7777777",
            ".7777777",
            ".7777777",
        ]),
        "I": parse_quad([
            ".7777777",
            "..777777",
            "87777777",
            "77777777",
            "77777777",
            "77777777",
            "77777777",
            "77777777",
        ]),
        "S": solid7,
    }
    snow_bl = {
        "O": parse_quad([
            ".7777777",
            ".7777777",
            ".7777777",
            ".6777777",
            "..677777",
            "..667777",
            "...66666",
            ".....55.",
        ]),
        "H": parse_quad([
            "77777777",
            "77777777",
            "77777777",
            "77777777",
            "77777777",
            "77777777",
            "66666666",
            ".555555.",
        ]),
        "V": snow_tl["V"],
        "I": parse_quad([
            "77777777",
            "77777777",
            "77777777",
            "77777777",
            "77777777",
            "77777777",
            ".5677777",
            ".5777777",
        ]),
        "S": solid7,
    }
    snow_q = {
        "TL": snow_tl,
        "TR": {k: flip_h_q(v) for k, v in snow_tl.items()},
        "BL": snow_bl,
        "BR": {k: flip_h_q(v) for k, v in snow_bl.items()},
    }
    def snow_post(t: Tile, m: int) -> Tile:
        if m == 0:
            put_stamp(t, 5, 6, ["88.."])
            put_stamp(t, 7, 10, ["666"])
        return t
    blobs["snow"] = emit_blob(img, 16, 4, snow_q, snow_post)

    snow_fills: list[Tile] = [blank_tile("7")]
    for spec in [
        [(2, 4, "6666."), (9, 10, ".6666")],
        [(5, 3, ".888."), (4, 4, "66666")],
        [(1, 9, ".666."), (9, 4, ".666."), (6, 12, "888")],
        [(3, 6, "8888."), (4, 7, "66666"), (10, 12, "666")],
        [(2, 11, "6666"), (8, 3, "66666")],
    ]:
        t = blank_tile("7")
        for x, y, s in spec:
            put_stamp(t, x, y, [s])
        snow_fills.append(t)
    # Sparkle / dimple flecks (3)
    for sp, dm in [
        ([(3, 3), (11, 9)], [(8, 5), (5, 12)]),
        ([(7, 2), (2, 11), (13, 6)], [(10, 12)]),
        ([(5, 7), (12, 3)], [(2, 4), (9, 11)]),
    ]:
        t = blank_tile("7")
        for x, y in sp:
            put_px(t, x, y, "8")
        for x, y in dm:
            put_px(t, x, y, "6")
        snow_fills.append(t)
    # Packed / lightly tracked snow (3)
    for pts in [
        [(3, 4), (5, 6), (3, 9), (5, 11)],
        [(3, 6), (6, 8), (9, 6), (12, 8)],
        [(4, 3), (6, 5), (9, 8), (11, 10)],
    ]:
        t = blank_tile("7")
        for x, y in pts:
            put_stamp(t, x, y, ["66", "56"])
        snow_fills.append(t)
    # Icy-crust snow (2)
    for cr in [[(2, 2, "886."), (8, 8, "8866"), (3, 12, "668")], [(6, 3, "8886"), (2, 8, "866"), (10, 11, "886")]]:
        t = blank_tile("7")
        for x, y, s in cr:
            put_stamp(t, x, y, [s])
        snow_fills.append(t)
    # Thin frost / sparse snow-dusting (2, transparent base for winter overlay!)
    for pts in [
        [(1, 2), (2, 2), (5, 1), (9, 3), (10, 3), (13, 5), (3, 7), (4, 7), (4, 8), (11, 9), (12, 9), (2, 12), (7, 13), (8, 13)],
        [(3, 1), (4, 1), (11, 2), (2, 5), (3, 6), (8, 6), (9, 6), (13, 9), (5, 11), (6, 11), (10, 13), (11, 13)],
    ]:
        t = blank_tile(".")
        for x, y in pts:
            put_px(t, x, y, "7" if (x + y) % 2 == 0 else "8")
        snow_fills.append(t)
    emit_grid(img, 28, 4, 4, snow_fills)

    # ------------------------------------------------------------------
    # BAND 2 LEFT (0..15, 8..11): CORRUPTED / BLIGHT / VOLCANIC CRUST
    # ------------------------------------------------------------------
    corr_q = make_sym_quads(
        outer=parse_quad([
            ".......7",
            "....7.7.",
            "..7..777",
            "...77.77",
            ".7.77777",
            "..777777",
            "7..77777",
            ".7777777",
        ]),
        top=parse_quad([
            "7..7..7.",
            ".77.777.",
            "77777777",
            "77777777",
            "77777777",
            "77777777",
            "77777777",
            "77777777",
        ]),
        left=parse_quad([
            ".7777777",
            "7.777777",
            "77777777",
            ".7777777",
            "7.777777",
            ".7777777",
            "77777777",
            ".7777777",
        ]),
        inner=parse_quad([
            "....7777",
            "...7.777",
            "..77.777",
            ".7.77777",
            ".7777777",
            "7.777777",
            "77777777",
            "77777777",
        ]),
        solid=solid7,
    )
    blobs["corrupted"] = emit_blob(img, 0, 8, corr_q)

    corr_fills: list[Tile] = [blank_tile("7")]
    # Cracked blight fractures (4)
    fractures = [
        [(2, 2, ["3....", ".333.", "..3.3", ".3..."]), (9, 9, ["..3.", "33.3", ".3.."])],
        [(5, 1, ["3.3.", ".3..", ".333", "...3"]), (1, 10, ["33..", ".333", "..3."])],
        [(3, 5, ["33.33.", "..3..3", ".3..3."]), (10, 2, ["3..", "33.", ".33"])],
        [(1, 3, ["3..", ".33", "..3", ".3."]), (7, 8, ["..3.3.", "3333..", "...33."])],
    ]
    for spec in fractures:
        t = blank_tile("7")
        for x, y, st in spec:
            put_stamp(t, x, y, st)
        corr_fills.append(t)
    # Creeping dark veins (3)
    for spec in [
        [(0, 4, ["44..", ".444", "...44"]), (9, 8, ["44..", ".44.", "..444"])],
        [(4, 0, ["4.", "44", ".4", ".44"]), (10, 10, ["44", ".4", "44"])],
        [(2, 10, ["44.4", ".44."]), (7, 3, ["4.44", "44.."])],
    ]:
        t = blank_tile("7")
        for x, y, st in spec:
            put_stamp(t, x, y, st)
        corr_fills.append(t)
    # Withered stubble tufts (3)
    for pts in [[(2, 4), (10, 3), (6, 11)], [(4, 8), (11, 10)], [(1, 2), (8, 6), (12, 12), (3, 12)]]:
        t = blank_tile("7")
        for x, y in pts:
            put_stamp(t, x, y, ["4.4", ".4."])
        corr_fills.append(t)
    # Scorched/ashy crust (3)
    for pts in [
        [(2, 3), (3, 3), (3, 4), (9, 10), (10, 10), (11, 10), (6, 6)],
        [(7, 2), (8, 2), (2, 11), (3, 11), (12, 5), (12, 6)],
        [(4, 5), (5, 5), (10, 12), (11, 12), (1, 8), (13, 3)],
    ]:
        t = blank_tile("7")
        for x, y in pts:
            put_px(t, x, y, "5")
            put_px(t, x + 1, y, "6")
        corr_fills.append(t)
    # Glowing fissure cracks (2: dark border '3' + bright core '8' for lava/void!)
    for st in [
        [(2, 2, ["33....3.", "3833333.", ".338883.", "..33383.", "...383..", "...33..."]),
         (10, 10, [".33.", "3883", ".33."])],
        [(1, 8, ["333....", "388333.", ".33383.", "...33.."]),
         (8, 2, ["..33..", ".3833.", "38383.", ".333.."])],
    ]:
        t = blank_tile("6")
        for x, y, s in st:
            put_stamp(t, x, y, s)
        corr_fills.append(t)
    emit_grid(img, 12, 8, 4, corr_fills)

    # ------------------------------------------------------------------
    # BAND 2 RIGHT (16..31, 8..11): ROCKY GROUND / BEDROCK / SCREE
    # ------------------------------------------------------------------
    rock_tl = {
        "O": parse_quad([
            "........",
            "....8888",
            "...87777",
            "..877777",
            ".8777777",
            ".7777777",
            ".7777777",
            ".7777777",
        ]),
        "H": parse_quad([
            "........",
            "88888888",
            "77777777",
            "77777777",
            "77777777",
            "77777777",
            "77777777",
            "77777777",
        ]),
        "V": parse_quad([
            ".6777777",
            ".6777777",
            ".6777777",
            ".6777777",
            ".6777777",
            ".6777777",
            ".6777777",
            ".6777777",
        ]),
        "I": parse_quad([
            "...87777",
            "..877777",
            ".8777777",
            "87777777",
            "77777777",
            "77777777",
            "77777777",
            "77777777",
        ]),
        "S": solid7,
    }
    rock_bl = {
        "O": parse_quad([
            ".6777777",
            ".6777777",
            ".6777777",
            ".6777777",
            ".5677777",
            "..556666",
            "...44444",
            "....3333",
        ]),
        "H": parse_quad([
            "77777777",
            "77777777",
            "77777777",
            "77777777",
            "77777777",
            "66666666",
            "44444444",
            "33333333",
        ]),
        "V": rock_tl["V"],
        "I": parse_quad([
            "77777777",
            "77777777",
            "77777777",
            "77777777",
            "67777777",
            ".5677777",
            "..457777",
            "...34777",
        ]),
        "S": solid7,
    }
    rock_q = {
        "TL": rock_tl,
        "TR": {k: flip_h_q(v) for k, v in rock_tl.items()},
        "BL": rock_bl,
        "BR": {k: flip_h_q(v) for k, v in rock_bl.items()},
    }
    blobs["rock"] = emit_blob(img, 16, 8, rock_q)

    rock_fills: list[Tile] = [blank_tile("7")]
    # Flat layered bedrock / shale fractures (5)
    for lines in [
        [(1, 3, "88888"), (1, 4, "55555"), (8, 10, "888888"), (8, 11, "555555")],
        [(2, 2, "5555"), (5, 3, "5"), (6, 4, "555"), (1, 11, "55555"), (10, 9, "555")],
        [(3, 5, "555555"), (2, 6, "888888"), (9, 12, "5555")],
        [(1, 7, "8888."), (1, 8, "4444."), (9, 2, "8888"), (9, 3, "4444")],
        [(4, 4, "555"), (6, 5, "555"), (8, 6, "555"), (2, 12, "8888"), (2, 13, "5555")],
    ]:
        t = blank_tile("7")
        for x, y, s in lines:
            put_stamp(t, x, y, [s])
        rock_fills.append(t)
    # Scree / pebble scatter (4)
    peb = [".88.", "8777", ".44."]
    peb_s = ["87", "45"]
    for bigs, smalls in [
        ([(2, 3), (10, 10)], [(8, 4), (4, 11), (12, 5)]),
        ([(6, 6)], [(2, 2), (11, 3), (3, 12), (11, 11)]),
        ([(1, 9), (9, 2)], [(7, 9), (12, 11), (5, 4)]),
        ([(3, 2), (10, 7), (5, 11)], [(1, 12), (12, 2)]),
    ]:
        t = blank_tile("7")
        for x, y in bigs:
            put_stamp(t, x, y, peb)
        for x, y in smalls:
            put_stamp(t, x, y, peb_s)
        rock_fills.append(t)
    # Chunky flat exposed stones (3)
    slab = [".8888.", "877777", "777777", ".4444."]
    for pts in [[(2, 2), (8, 9)], [(7, 2), (2, 8)], [(4, 5)]]:
        t = blank_tile("6")
        for x, y in pts:
            put_stamp(t, x, y, slab)
        rock_fills.append(t)
    # Dark-crevice basalt/slate (3)
    for pts in [
        [(0, 5, "33333"), (10, 5, "333333"), (5, 0, "3"), (5, 1, "3"), (5, 2, "3"), (5, 3, "3"), (5, 4, "3")],
        [(2, 2, "3333"), (2, 3, "3..3"), (10, 8, "3333"), (10, 9, "3")],
        [(0, 10, "333333"), (6, 9, "3333"), (10, 10, "333333")],
    ]:
        t = blank_tile("6")
        for x, y, s in pts:
            put_stamp(t, x, y, [s])
        rock_fills.append(t)
    emit_grid(img, 28, 8, 4, rock_fills)

    # ------------------------------------------------------------------
    # BAND 3 LEFT (0..15, 12..15): CRISP PACKED VILLAGE ROAD (Steam SS 0/4)
    # ------------------------------------------------------------------
    road_q = make_sym_quads(
        outer=parse_quad([
            "........",
            "........",
            "....7777",
            "...77777",
            "..777777",
            "..777777",
            "..777777",
            "..777777",
        ]),
        top=parse_quad([
            "........",
            "..7...7.",
            "77777777",
            "77777777",
            "77777777",
            "77777777",
            "77777777",
            "77777777",
        ]),
        left=parse_quad([
            "..777777",
            "..777777",
            ".7777777",
            "..777777",
            "..777777",
            "..777777",
            ".7777777",
            "..777777",
        ]),
        inner=parse_quad([
            "..777777",
            "..777777",
            "77777777",
            "77777777",
            "77777777",
            "77777777",
            "77777777",
            "77777777",
        ]),
        solid=solid7,
    )
    def road_post(t: Tile, m: int) -> Tile:
        if m == (E | W):
            put_stamp(t, 4, 7, BUMP_S)
            put_stamp(t, 10, 8, BUMP_S)
        elif m == (N | S):
            put_stamp(t, 6, 5, BUMP_S)
            put_stamp(t, 7, 10, BUMP_S)
        elif m == 0:
            put_stamp(t, 6, 7, BUMP_S)
        return t
    blobs["road"] = emit_blob(img, 0, 12, road_q, road_post)

    road_fills: list[Tile] = [blank_tile("7")]
    for pts in [[(6, 7)], [(3, 4), (10, 10)], [(10, 4), (4, 11)], [(2, 7), (7, 5), (11, 9)], [(6, 3), (8, 11)]]:
        road_fills.append(sprinkle_tufts(blank_tile("7"), pts, BUMP))
    # Subtle worn wagon-wheel ruts (4: H, H alt, V, V alt)
    for horiz, alt in [(True, False), (True, True), (False, False), (False, True)]:
        t = blank_tile("7")
        for i in range(TILE):
            if alt and i % 4 == 2:
                continue
            if horiz:
                put_px(t, i, 4, "6")
                put_px(t, i, 11, "6")
                if i % 5 == 0:
                    put_px(t, i, 5, "5")
            else:
                put_px(t, 4, i, "6")
                put_px(t, 11, i, "6")
                if i % 5 == 0:
                    put_px(t, 5, i, "5")
        road_fills.append(t)
    # Fine gravel road (3)
    for seed in range(3):
        t = blank_tile("7")
        for i in range(10):
            x = (i * 5 + seed * 3) % TILE
            y = (i * 7 + seed * 5) % TILE
            put_px(t, x, y, "5" if i % 2 == 0 else "6")
            if i % 3 == 0:
                put_px(t, (x + 1) % TILE, y, "8")
        road_fills.append(t)
    # Trampled earth specks (3)
    for seed in range(3):
        t = blank_tile("7")
        for i in range(6):
            x = (i * 7 + seed * 4 + 2) % 14 + 1
            y = (i * 5 + seed * 6 + 1) % 14 + 1
            put_stamp(t, x, y, ["66", ".5"])
        road_fills.append(t)
    emit_grid(img, 12, 12, 4, road_fills)

    # ------------------------------------------------------------------
    # BAND 3 RIGHT (16..31, 12..15): COBBLESTONE STREET
    # ------------------------------------------------------------------
    # Seamless 16x16 chunky rounded medieval cobblestone pattern (varied sizes,
    # clipped 1px corners, soft mortar '4', mixed flat-top tones '6'/'7'/'8').
    cobble_base = parse_tile([
        "4487744448777444",
        "4877774487777744",
        "4777774477777744",
        "4455544466665444",
        "7444448774444487",
        "7744487777444866",
        "7744477777444666",
        "5444477777444665",
        "4444445554444454",
        "4877444444877744",
        "8666744448777774",
        "6666744447777774",
        "4555448744777754",
        "4444487774455544",
        "7444477774444486",
        "5444445544444455",
    ])
    cobble_mask_q = make_sym_quads(
        outer=parse_quad([
            "........",
            "...11111",
            "..111111",
            ".1111111",
            ".1111111",
            ".1111111",
            ".1111111",
            ".1111111",
        ]),
        top=parse_quad([
            "........",
            ".11111.1",
            "11111111",
            "11111111",
            "11111111",
            "11111111",
            "11111111",
            "11111111",
        ]),
        left=parse_quad([
            ".1111111",
            ".1111111",
            ".1111111",
            ".1111111",
            "..111111",
            ".1111111",
            ".1111111",
            ".1111111",
        ]),
        inner=parse_quad([
            "...11111",
            "..111111",
            ".1111111",
            "11111111",
            "11111111",
            "11111111",
            "11111111",
            "11111111",
        ]),
        solid=parse_quad(["11111111"] * 8),
    )
    def cobble_post(mt: Tile, m: int) -> Tile:
        out = blank_tile(".")
        for y in range(TILE):
            for x in range(TILE):
                if mt[y][x] == "1":
                    out[y][x] = cobble_base[y][x]
                    # Add crisp shadow pixel on bottom-most exposed stone edge
                    if y == 15 or mt[y + 1][x] != "1":
                        out[y][x] = "3"
                    elif (y == 0 or mt[y - 1][x] != "1") and out[y][x] == "7":
                        out[y][x] = "8"
        return out
    blobs["cobble"] = emit_blob(img, 16, 12, cobble_mask_q, cobble_post)

    cobble_fills: list[Tile] = [clone_t(cobble_base)]
    # 3 running-bond variants
    c2 = clone_t(cobble_base); put_stamp(c2, 1, 2, ["6", ".6"]); put_stamp(c2, 10, 7, ["6"])
    c3 = clone_t(cobble_base); put_stamp(c3, 9, 2, ["66"]); put_stamp(c3, 4, 12, ["6"])
    c4 = clone_t(cobble_base); put_stamp(c4, 5, 7, ["88"]); put_stamp(c4, 12, 12, ["66"])
    cobble_fills.extend([c2, c3, c4])
    # 4 irregular river-cobble variants
    irr = parse_tile([
        "3333333333333333",
        "3877438877743873",
        "3777437777743773",
        "3444334444433443",
        "3333333333333333",
        "7743887438777438",
        "7743777437777437",
        "7743777437777437",
        "4433444334444334",
        "3333333333333333",
        "3887774388774387",
        "3777774377774377",
        "3444443344443344",
        "3333333333333333",
        "7743877743877743",
        "4433444433444433",
    ])
    for off in range(4):
        t = [[irr[(y + off * 4) % TILE][(x + off * 3) % TILE] for x in range(TILE)] for y in range(TILE)]
        cobble_fills.append(t)
    # 4 weathered / grass-peek cobble (transparent mortar gaps)
    for k in range(4):
        t = clone_t(cobble_base if k < 2 else irr)
        for y in range(TILE):
            for x in range(TILE):
                if t[y][x] in ("3", "4") and ((x + y + k) % 3 != 0):
                    t[y][x] = "."
        cobble_fills.append(t)
    # 4 cracked / worn cobbles (subtle dark mortar lines / missing corner)
    for cx, cy in [(2, 2), (10, 2), (6, 7), (10, 12)]:
        t = clone_t(cobble_base)
        put_stamp(t, cx, cy, ["3..", ".33", "..3"])
        cobble_fills.append(t)
    emit_grid(img, 28, 12, 4, cobble_fills)

    # ------------------------------------------------------------------
    # BAND 4 LEFT (0..15, 16..19): BANKED WATER SHORELINE (Steam SS 4)
    # ------------------------------------------------------------------
    # No stark black outline around water (matching crop_water_shore_cliff.png!).
    # North edge has soft overhanging grass-notch lip, 2px shaded bank drop,
    # broken pale foam dashes, and 1px shadow reflection. W/E/S have organic
    # jagged grass-tooth overhang edges directly over shaded water edge ('5').
    w_tl = {
        "O": parse_quad([
            "........",
            "........",
            ".....3.3",
            "...34444",
            "..455878",
            "..555555",
            ".5566666",
            "..566666",
        ]),
        "H": parse_quad([
            "........",
            "........",
            ".3..3.3.",
            "34434443",
            "58857885",
            "55555555",
            "66666666",
            "66666666",
        ]),
        "V": parse_quad([
            "..566666",
            ".5566666",
            "..556666",
            ".5566666",
            "...56666",
            ".5566666",
            "..566666",
            "..566666",
        ]),
        "I": parse_quad([
            "..566666",
            ".5566666",
            ".3456666",
            "34456666",
            "58566666",
            "55666666",
            "66666666",
            "66666666",
        ]),
        "S": parse_quad(["66666666"] * 8),
    }
    w_bl = {
        "O": parse_quad([
            "..566666",
            ".5566666",
            "..566666",
            "..556666",
            "...55566",
            "....5.55",
            "........",
            "........",
        ]),
        "H": parse_quad([
            "66666666",
            "66666666",
            "66666666",
            "66666666",
            "55555555",
            ".5.55.5.",
            "........",
            "........",
        ]),
        "V": w_tl["V"],
        "I": parse_quad([
            "66666666",
            "66666666",
            "66666666",
            "66666666",
            "55566666",
            ".5566666",
            "..566666",
            "..566666",
        ]),
        "S": parse_quad(["66666666"] * 8),
    }
    water_q = {
        "TL": w_tl,
        "TR": {k: flip_h_q(v) for k, v in w_tl.items()},
        "BL": w_bl,
        "BR": {k: flip_h_q(v) for k, v in w_bl.items()},
    }
    def water_post(t: Tile, m: int) -> Tile:
        if m == 0:
            put_stamp(t, 6, 9, ["888"])
        return t
    blobs["water"] = emit_blob(img, 0, 16, water_q, water_post)

    # 16 interior water tiles: calm mid (4), deep wave (4), shallow/ford (4), bubbly swamp/lava (4)
    water_fills: list[Tile] = []
    # Calm mid water
    for dashes in [[], [(3, 5, "888"), (9, 11, "77")], [(6, 4, "8888"), (2, 12, "777")], [(10, 6, "88"), (4, 10, "888")]]:
        t = blank_tile("6")
        for x, y, s in dashes:
            put_stamp(t, x, y, [s])
        water_fills.append(t)
    # Deep water with subtle mottle & wave crests
    for f in range(4):
        t = blank_tile("5")
        dx = f * 3
        put_stamp(t, (2 + dx) % 13, 4, ["666"])
        put_stamp(t, (8 + dx) % 13, 10, ["777"])
        put_stamp(t, (4 + dx) % 12, 8, ["4444"])
        put_stamp(t, (10 + dx) % 12, 13, ["444"])
        water_fills.append(t)
    # Shallow water / walkable ford
    for dashes in [[(2, 4, "888"), (10, 10, "88")], [(5, 6, "888"), (3, 12, "88")],
                   [(8, 3, "88"), (2, 9, "888"), (11, 13, "88")], [(4, 5, "88"), (9, 11, "888")]]:
        t = blank_tile("7")
        for x, y, s in dashes:
            put_stamp(t, x, y, [s])
        put_px(t, 7, 8, "6"); put_px(t, 12, 5, "6")
        water_fills.append(t)
    # Bubbly liquid (swamp/poison/lava; base '6' matches water blob interior!)
    for b in [
        [(3, 4, [".8.", "878", ".4."]), (10, 10, ["88", "46"])],
        [(4, 4, ["88", "48"]), (10, 9, [".8.", "878", ".4."])],
        [(3, 5, ["7"]), (11, 10, ["7"]), (6, 7, [".88.", "8778", ".44."])],
        [(6, 7, [".8.8", "8..8", ".77."]), (2, 11, ["8"])],
    ]:
        t = blank_tile("6")
        for x, y, st in b:
            put_stamp(t, x, y, st)
        water_fills.append(t)
    emit_grid(img, 12, 16, 4, water_fills)

    # ------------------------------------------------------------------
    # BAND 4 RIGHT (16..31, 16..19): GENTLE/BEACH/SHALLOW SHORE + FOAM OVERLAYS
    # ------------------------------------------------------------------
    shore_q = make_sym_quads(
        outer=parse_quad([
            "........",
            "....8.88",
            "..887777",
            ".8777777",
            ".7776666",
            ".8766666",
            ".7766666",
            ".7766666",
        ]),
        top=parse_quad([
            "........",
            "8.888.88",
            "77777777",
            "77777777",
            "66666666",
            "66666666",
            "66666666",
            "66666666",
        ]),
        left=parse_quad([
            ".8766666",
            ".7766666",
            ".8766666",
            ".7766666",
            ".8766666",
            ".7766666",
            ".8766666",
            ".7766666",
        ]),
        inner=parse_quad([
            "...87666",
            "..877666",
            ".8776666",
            "87766666",
            "77666666",
            "66666666",
            "66666666",
            "66666666",
        ]),
        solid=parse_quad(["66666666"] * 8),
    )
    blobs["shallow"] = emit_blob(img, 16, 16, shore_q)

    # 16 transparent foam / ripple / current overlays (pure V8/V7 on '.')
    foam: list[Tile] = []
    # 4 ripple dash frames
    for f in range(4):
        t = blank_tile(".")
        put_stamp(t, (2 + f * 3) % 13, 4, ["888"])
        put_stamp(t, (9 + f * 3) % 13, 11, ["888"])
        put_stamp(t, (5 + f * 2) % 14, 8, ["77"])
        foam.append(t)
    # 4 shoreline foam edge strips (N, S, W, E)
    fn = blank_tile("."); put_stamp(fn, 0, 1, ["888.8888.888.888", ".7...77...7...7."])
    fs = flip_v_t(fn)
    fw = blank_tile(".")
    for y in range(TILE):
        if y % 4 != 3:
            put_px(fw, 1, y, "8")
        if y % 4 == 1:
            put_px(fw, 2, y, "7")
    fe = flip_h_t(fw)
    foam.extend([fn, fs, fw, fe])
    # 4 corner foam arcs (TL, TR, BL, BR)
    fc = blank_tile(".")
    put_stamp(fc, 1, 1, ["....8888", "..887...", ".87.....", ".8......", "8......."])
    foam.extend([fc, flip_h_t(fc), flip_v_t(fc), flip_v_t(flip_h_t(fc))])
    # 4 flowing river current streaks (E, W, S, N)
    ce = blank_tile("."); put_stamp(ce, 3, 4, ["7888..", "....8."]); put_stamp(ce, 7, 10, ["78888."])
    cw = flip_h_t(ce)
    cs = blank_tile(".")
    for y in (2, 3, 4, 5): put_px(cs, 5, y, "8" if y > 2 else "7")
    for y in (8, 9, 10, 11): put_px(cs, 10, y, "8" if y > 8 else "7")
    cn = flip_v_t(cs)
    foam.extend([ce, cw, cs, cn])
    emit_grid(img, 28, 16, 4, foam)

    # ------------------------------------------------------------------
    # BAND 5 LEFT (0..15, 20..23): FROZEN ICE / WINTER LAKE
    # ------------------------------------------------------------------
    ice_q = make_sym_quads(
        outer=parse_quad([
            "........",
            "...88888",
            "..877777",
            ".8777777",
            ".8777777",
            ".8777777",
            ".8777777",
            ".8777777",
        ]),
        top=parse_quad([
            "........",
            "88888.88",
            "77777877",
            "77777777",
            "77777777",
            "77777777",
            "77777777",
            "77777777",
        ]),
        left=parse_quad([
            ".8777777",
            ".8777777",
            "..877777",
            ".8777777",
            ".8777777",
            ".8777777",
            "..877777",
            ".8777777",
        ]),
        inner=parse_quad([
            "..877777",
            ".8777777",
            "87777777",
            "77777777",
            "77777777",
            "77777777",
            "77777777",
            "77777777",
        ]),
        solid=solid7,
    )
    def ice_post(t: Tile, m: int) -> Tile:
        if m == 0:
            put_stamp(t, 5, 6, ["..8", ".8.", "8.."])
        elif m == ALL:
            pass
        return t
    blobs["ice"] = emit_blob(img, 0, 20, ice_q, ice_post)

    ice_fills: list[Tile] = [blank_tile("7")]
    # 4 diagonal specular gleam variants
    for segs in [
        [(2, 5, 4), (10, 12, 3)],
        [(4, 4, 5), (9, 10, 4)],
        [(1, 10, 5), (9, 3, 4)],
        [(3, 7, 6), (6, 8, 5)],
    ]:
        t = blank_tile("7")
        for x, y, ln in segs:
            for k in range(ln):
                put_px(t, x + k, y - k, "8")
        ice_fills.append(t)
    # 4 crisp crack/fracture variants
    for st in [
        [(2, 2, ["5....", ".555.", "...5.", "....5"]), (9, 10, ["..5", "55."])],
        [(1, 7, ["55.555", "..5..5", ".5...."])],
        [(5, 5, ["5...5", ".5.5.", "..5..", ".5.5.", "5...5"])],
        [(3, 1, ["4..", ".44", "..4", "..44", "...4", "..4."])],
    ]:
        t = blank_tile("7")
        for x, y, s in st:
            put_stamp(t, x, y, s)
        ice_fills.append(t)
    # 3 snow-dusted ice
    for pts in [
        [(2, 3), (3, 3), (4, 3), (10, 9), (11, 9), (10, 10)],
        [(6, 2), (7, 2), (2, 11), (3, 11), (4, 11), (12, 6)],
        [(1, 6), (2, 6), (9, 4), (10, 4), (7, 12), (8, 12)],
    ]:
        t = blank_tile("6")
        for x, y in pts:
            put_px(t, x, y, "8")
        put_px(t, 11, 12, "8"); put_px(t, 12, 11, "8")
        ice_fills.append(t)
    # 4 cracked / thin-ice / ice-hole variants
    for hole in [
        [(4, 4, ["..888..", ".83338.", "8322238", "8322238", ".83338.", "..888.."])],
        [(6, 5, [".88.", "8338", "8328", ".88."])],
        [(2, 3, ["88..88", ".5555.", "..5.5."]), (9, 10, ["55.5", ".5.."])],
        [(0, 0, ["8888............", "87788...........", "87778...........", ".8778..........."])],
    ]:
        t = blank_tile("7")
        for x, y, s in hole:
            put_stamp(t, x, y, s)
        ice_fills.append(t)
    emit_grid(img, 12, 20, 4, ice_fills)

    # ------------------------------------------------------------------
    # BAND 5 RIGHT (16..31, 20..23):
    #   (16..19, 20..23) Ashlar Flagstone Plaza (4-neighbor 16-tile set)
    #   (20..25, 20..23) Weathered Flagstones & Stepping Stones (24 overlays)
    #   (26..31, 20..23) Tilled Farmland (Steam SS 4)
    # ------------------------------------------------------------------
    ash_q = make_sym_quads(
        outer=parse_quad([
            "........",
            ".3333333",
            ".3888888",
            ".3877777",
            ".3877777",
            ".3877777",
            ".3877777",
            ".3877777",
        ]),
        top=parse_quad([
            "........",
            "33333333",
            "88888888",
            "77777777",
            "77777777",
            "77777777",
            "77777777",
            "77777777",
        ]),
        left=parse_quad([
            ".3877777",
            ".3877777",
            ".3877777",
            ".3877777",
            ".3877777",
            ".3877777",
            ".3877777",
            ".3877777",
        ]),
        inner=parse_quad([
            ".3877777",
            "33777777",
            "87777777",
            "77777777",
            "77777777",
            "77777777",
            "77777777",
            "77777777",
        ]),
        solid=solid7,
    )
    # Override bottom edge with crisp mortar shadow bevel (5 -> 4 -> 3)
    ash_q["BL"]["H"] = parse_quad(["77777777", "77777777", "77777777", "77777777", "77777777", "55555555", "33333333", "........"])
    ash_q["BR"]["H"] = flip_h_q(ash_q["BL"]["H"])
    ash_q["BL"]["O"] = parse_quad([".3877777", ".3877777", ".3877777", ".3877777", ".3877777", ".3555555", ".3333333", "........"])
    ash_q["BR"]["O"] = flip_h_q(ash_q["BL"]["O"])
    ash_masks = [
        E|S|SE, E|S|W|SE|SW, S|W|SW, S,
        N|E|S|NE|SE, ALL, N|S|W|NW|SW, N|S,
        N|E|NE, N|E|W|NE|NW, N|W|NW, N,
        E, E|W, W, 0,
    ]
    for i, m in enumerate(ash_masks):
        t = build_blob_tile(ash_q, m)
        # Add clean subtle internal slab mortar seam at x=0/15, y=0/15 where solid
        if m & N:
            for x in range(TILE):
                if t[0][x] == "7":
                    t[0][x] = "6"
        if m & S:
            for x in range(TILE):
                if t[15][x] == "7":
                    t[15][x] = "5"
        if m & W:
            for y in range(TILE):
                if t[y][0] == "7":
                    t[y][0] = "6"
        if m & E:
            for y in range(TILE):
                if t[y][15] == "7":
                    t[y][15] = "5"
        put_tile(img, 16 + i % 4, 20 + i // 4, t)

    # 24 Weathered Flagstones & Stepping Stones (from basic_nature 8..9, 5..6 + Steam SS 0/2)
    bn_stone_map = {(0xfa, 0xf0, 0xd7): "7", (0x83, 0x8c, 0xad): "4", (0x67, 0x65, 0x7e): "3"}
    bn_peb = extract_bn(bn, 8, 5, bn_stone_map)
    bn_flat = extract_bn(bn, 9, 5, bn_stone_map)
    bn_diag = extract_bn(bn, 8, 6, bn_stone_map)
    bn_sq = extract_bn(bn, 9, 6, bn_stone_map)
    # Give crisp subtle top highlight row on extracted flagstones
    def polish_slab(t: Tile) -> Tile:
        out = clone_t(t)
        for y in range(1, TILE):
            for x in range(TILE):
                if out[y][x] == "7" and out[y - 1][x] == ".":
                    out[y][x] = "8"
        return out
    sq = polish_slab(bn_sq)
    diag = polish_slab(bn_diag)
    sq_cr1 = clone_t(sq); put_stamp(sq_cr1, 3, 2, ["4.", ".44", "..4", "...44"])
    sq_cr2 = clone_t(sq); put_stamp(sq_cr2, 8, 5, ["..44", ".4..", "44.."])
    sq_chip_tl = clone_t(sq); rect_t(sq_chip_tl, 0, 0, 5, 5, "."); put_stamp(sq_chip_tl, 1, 5, ["8888"]); put_stamp(sq_chip_tl, 5, 1, ["8", "8", "8", "8"])
    sq_chip_tr = flip_h_t(sq_chip_tl)
    sq_chip_bl = clone_t(sq); rect_t(sq_chip_bl, 0, 11, 5, 5, "."); put_stamp(sq_chip_bl, 1, 10, ["4444"])
    sq_chip_br = flip_h_t(sq_chip_bl)
    # Half & quarter ruined slabs (matching crop_cobble_flagstones.png!)
    half_n = clone_t(sq); rect_t(half_n, 0, 9, 16, 7, "."); put_stamp(half_n, 1, 8, ["44444444444444"])
    half_s = flip_v_t(half_n)
    half_w = clone_t(sq); rect_t(half_w, 9, 0, 7, 16, "."); put_stamp(half_w, 8, 1, ["4"]*14)
    half_e = flip_h_t(half_w)
    # 2x2 split plaza slab (opaque interior)
    ash_grid = blank_tile("7")
    for i in range(TILE):
        ash_grid[0][i] = "6"; ash_grid[8][i] = "5"; ash_grid[15][i] = "5"
        ash_grid[i][0] = "6"; ash_grid[i][8] = "5"; ash_grid[i][15] = "5"
    ash_grid_cr = clone_t(ash_grid); put_stamp(ash_grid_cr, 2, 2, ["4..", ".44"]); put_stamp(ash_grid_cr, 10, 10, [".4", "4."])
    # Diagonal-cut flagstone & twin-slab
    diag_tr = flip_h_t(diag)
    twin_slab = blank_tile(".")
    put_stamp(twin_slab, 1, 1, [".88888.", "7777777", "7777777", "7777777", ".44444."])
    put_stamp(twin_slab, 8, 8, [".88888.", "7777777", "7777777", "7777777", ".44444."])
    # Stepping stones (Steam SS 0 crop_stepping_stones_grass.png!)
    step_c = blank_tile("."); put_stamp(step_c, 4, 4, [".888888.", "87777777", "77777777", "77777777", "77777777", "77777777", "47777774", ".444444."])
    step_s = blank_tile("."); put_stamp(step_s, 5, 5, [".8888.", "777777", "777777", "777777", "477774", ".4444."])
    step_2 = blank_tile(".")
    put_stamp(step_2, 2, 3, [".888.", "77777", "77777", ".444."])
    put_stamp(step_2, 9, 9, [".888.", "77777", "77777", ".444."])
    step_3 = blank_tile(".")
    put_stamp(step_3, 2, 2, [".88.", "7777", ".44."])
    put_stamp(step_3, 9, 4, [".888.", "77777", "77777", ".444."])
    put_stamp(step_3, 4, 10, [".888.", "77777", ".444."])
    # Ashlar inner corners (4 tiles) so the 4-neighbor plaza becomes full 8-neighbor!
    ash_in_se = build_blob_tile(ash_q, ALL ^ SE)
    ash_in_sw = build_blob_tile(ash_q, ALL ^ SW)
    ash_in_ne = build_blob_tile(ash_q, ALL ^ NE)
    ash_in_nw = build_blob_tile(ash_q, ALL ^ NW)
    weathered = [
        sq, sq_cr1, sq_cr2, diag, diag_tr, ash_grid,
        sq_chip_tl, sq_chip_tr, sq_chip_bl, sq_chip_br, twin_slab, ash_grid_cr,
        half_n, half_s, half_w, half_e, polish_slab(bn_flat), polish_slab(bn_peb),
        step_c, step_s, step_2, step_3, ash_in_se, ash_in_sw,
    ]
    emit_grid(img, 20, 20, 6, weathered)

    # Tilled Farmland (26..31, 20..23): 16-tile 4-neighbor + 4 inner corners + 4 furrow fills
    farm_q = make_sym_quads(
        outer=parse_quad([
            "........",
            "...55555",
            "..577777",
            ".5777777",
            ".5777777",
            ".5777777",
            ".5777777",
            ".5777777",
        ]),
        top=parse_quad([
            "........",
            "55555555",
            "77777777",
            "77777777",
            "77777777",
            "77777777",
            "77777777",
            "77777777",
        ]),
        left=parse_quad([
            ".5777777",
            "..577777",
            ".5777777",
            ".5777777",
            ".5777777",
            ".5777777",
            "..577777",
            ".5777777",
        ]),
        inner=parse_quad([
            ".5777777",
            "55777777",
            "77777777",
            "77777777",
            "77777777",
            "77777777",
            "77777777",
            "77777777",
        ]),
        solid=solid7,
    )
    farm_q["BL"]["H"] = parse_quad(["77777777", "77777777", "77777777", "77777777", "77777777", "66666666", "44444444", "........"])
    farm_q["BR"]["H"] = flip_h_q(farm_q["BL"]["H"])
    farm_q["BL"]["O"] = parse_quad([".5777777", ".5777777", ".5777777", ".5777777", ".5666666", "..444444", "...44444", "........"])
    farm_q["BR"]["O"] = flip_h_q(farm_q["BL"]["O"])
    def make_farmland(m: int) -> Tile:
        t = build_blob_tile(farm_q, m)
        # Each farmland tile is ONE plump rounded soil pillow (matching
        # crop_farmland_dirt_path.png's 3x3 plot of 9 rounded dirt mounds!).
        # Fill interior background with rich dark soil furrow ('3') and plump
        # rounded '7' pillow mounds (exact crop_farmland_dirt_path.png look!).
        for y in range(16):
            for x in range(16):
                if t[y][x] == "7":
                    t[y][x] = "5"
        pillow = parse_tile([
            "................",
            "....33333333....",
            "..333333333333..",
            ".33788888888733.",
            ".37777777777773.",
            ".37777777777773.",
            ".37777777777773.",
            ".37777777777773.",
            ".37777777777773.",
            ".37777777777773.",
            ".37777777777773.",
            ".36777777777763.",
            ".33666666666633.",
            "..333333333333..",
            "....33333333....",
            "................",
        ])
        for y in range(16):
            for x in range(16):
                if pillow[y][x] != "." and t[y][x] != ".":
                    t[y][x] = pillow[y][x]
        return t
    for i, m in enumerate(ash_masks):
        put_tile(img, 26 + i % 4, 20 + i // 4, make_farmland(m))
    # Inner corners + ashlar NE/NW + 4 dedicated furrow fills in cols 30..31
    farm_extra: list[Tile] = [
        ash_in_ne, ash_in_nw,
        make_farmland(ALL ^ SE), make_farmland(ALL ^ SW),
        make_farmland(ALL ^ NE), make_farmland(ALL ^ NW),
    ]
    # Dry horizontal ridge & wet/watered vertical ridge
    fur_h = blank_tile("7")
    for y in range(TILE):
        if y % 4 == 0: rect_t(fur_h, 0, y, 16, 1, "3")
        elif y % 4 == 1: rect_t(fur_h, 0, y, 16, 1, "8")
        elif y % 4 == 3: rect_t(fur_h, 0, y, 16, 1, "5")
    fur_wet = remap_t(fur_h, {"8": "6", "7": "5", "5": "4", "3": "2"})
    farm_extra.extend([fur_h, fur_wet])
    emit_grid(img, 30, 20, 2, farm_extra)

    return blobs


def compose_cliff_1wide(left_t: Tile, right_t: Tile, seam_x: int = 7, seam_ch: str | None = None) -> Tile:
    """Merge left half of a left cliff tile and right half of a right cliff tile."""
    t = blank_tile(".")
    for y in range(TILE):
        for x in range(8):
            t[y][x] = left_t[y][x]
            t[y][x + 8] = right_t[y][x + 8]
        if seam_ch is not None and t[y][seam_x] not in (".", "0"):
            t[y][seam_x] = seam_ch
    return t


def compose_cliff_1tall_v(top_t: Tile, bot_t: Tile) -> Tile:
    t = blank_tile(".")
    for y in range(8):
        t[y] = top_t[y][:]
        t[y + 8] = bot_t[y + 8][:]
    return t


def build_cliffs_and_structures(img: Image.Image, bn: Image.Image) -> None:
    # ------------------------------------------------------------------
    # BAND 6A (0..11, 24..28): PRIMARY LAYERED ROCK CLIFF (basic_nature)
    # ------------------------------------------------------------------
    # Strip baked-in meadow green/tuft to '.' so the rim overlays any terrain!
    bn_cliff_map = {
        (0x14, 0x18, 0x1e): "0",  # 2px dark outline
        (0x2a, 0x26, 0x44): "1",  # deep crevice notch
        (0x67, 0x65, 0x7e): "3",  # dark rock stratum / bevel
        (0x83, 0x8c, 0xad): "5",  # mid-light rock stratum
        (0x9d, 0xae, 0xc4): "7",  # sunlit right highlight bevel
    }
    rim_3x3 = [[extract_bn(bn, c, 5 + r, bn_cliff_map) for c in range(3)] for r in range(3)]
    for r in range(3):
        for c in range(3):
            if r == 1 and c == 1:
                continue
            put_tile(img, c, 24 + r, rim_3x3[r][c])
    # Center (1,25) left clean for grass-rim overhang fringe overlay (exact basic_nature M tufts!)
    bn_fringe_map = {(0x6e, 0xad, 0x57): "5"}
    put_tile(img, 1, 25, extract_bn(bn, 1, 7, bn_fringe_map))

    # 4 concave inner corners (3..4, 24..25) directly from basic_nature (3..4, 5..6)
    in_se = extract_bn(bn, 3, 5, bn_cliff_map)
    in_sw = extract_bn(bn, 4, 5, bn_cliff_map)
    in_ne = extract_bn(bn, 3, 6, bn_cliff_map)
    in_nw = extract_bn(bn, 4, 6, bn_cliff_map)
    emit_grid(img, 3, 24, 2, [in_se, in_sw, in_ne, in_nw])
    # 2 opposite-diagonal saddles (5, 24..25)
    put_tile(img, 5, 24, extract_bn(bn, 5, 5, bn_cliff_map))
    put_tile(img, 5, 25, extract_bn(bn, 5, 6, bn_cliff_map))
    # 1-wide horizontal ridge rim (3..5, 26)
    put_tile(img, 3, 26, compose_cliff_1tall_v(rim_3x3[0][0], rim_3x3[2][0]))
    put_tile(img, 4, 26, compose_cliff_1tall_v(rim_3x3[0][1], rim_3x3[2][1]))
    put_tile(img, 5, 26, compose_cliff_1tall_v(rim_3x3[0][2], rim_3x3[2][2]))
    # 1-wide vertical ridge rim (6, 24..26)
    put_tile(img, 6, 24, compose_cliff_1wide(rim_3x3[0][0], rim_3x3[0][2]))
    put_tile(img, 6, 25, compose_cliff_1wide(rim_3x3[1][0], rim_3x3[1][2]))
    put_tile(img, 6, 26, compose_cliff_1wide(rim_3x3[2][0], rim_3x3[2][2]))
    # Isolated 1x1 cliff pillar rim (7, 24)
    pillar_rim = compose_cliff_1tall_v(
        compose_cliff_1wide(rim_3x3[0][0], rim_3x3[0][2]),
        compose_cliff_1wide(rim_3x3[2][0], rim_3x3[2][2]),
    )
    put_tile(img, 7, 24, pillar_rim)
    # Bare smooth N/S cliff rim lips (7, 25..26) for dirt/sand/cobble reaching cliff edge
    bare_n = blank_tile("."); rect_t(bare_n, 0, 0, 16, 2, "0"); rect_t(bare_n, 0, 2, 16, 2, "3"); rect_t(bare_n, 0, 4, 16, 1, "5")
    bare_s = blank_tile("."); rect_t(bare_s, 0, 13, 16, 2, "3"); rect_t(bare_s, 0, 15, 16, 1, "5"); rect_t(bare_s, 0, 12, 16, 1, "7")
    put_tile(img, 7, 25, bare_n)
    put_tile(img, 7, 26, bare_s)

    # Vertical cliff faces: upper (0..2, 27) and lower/base (0..2, 28) from basic_nature
    fu_l, fu_m, fu_r = (extract_bn(bn, c, 8, bn_cliff_map) for c in range(3))
    fl_l, fl_m, fl_r = (extract_bn(bn, c, 9, bn_cliff_map) for c in range(3))
    emit_grid(img, 0, 27, 3, [fu_l, fu_m, fu_r, fl_l, fl_m, fl_r])
    # 1-wide pillar upper & lower (3, 27..28, matching Steam SS 4 pillar!)
    fu_p = compose_cliff_1wide(fu_l, fu_r, 8, "3")
    fl_p = compose_cliff_1wide(fl_l, fl_r, 8, "3")
    put_tile(img, 3, 27, fu_p)
    put_tile(img, 3, 28, fl_p)
    # Repeatable middle face for 3+ elevation tiers (4..7, 27)
    def mid_face(upper: Tile) -> Tile:
        t = clone_t(upper)
        # Keep top and bottom rows continuous with wavy stratum band
        return t
    fm_l, fm_m, fm_r = mid_face(fu_l), mid_face(fu_m), mid_face(fu_r)
    # Add tiny vertical fissure detail to distinguish mid from upper cleanly
    put_stamp(fm_m, 11, 1, ["3", "3", "1", "3"])
    put_stamp(fm_l, 12, 12, ["3", "3"])
    put_stamp(fm_r, 4, 1, ["3", "3"])
    fm_p = compose_cliff_1wide(fm_l, fm_r, 7, "1")
    emit_grid(img, 4, 27, 4, [fm_l, fm_m, fm_r, fm_p])
    # 1-tile-tall short/single-step face (4..7, 28) with one clean wavy stratum band
    def short_face(upper: Tile, lower: Tile) -> Tile:
        t = clone_t(lower)
        for y in range(3):
            t[y] = upper[y][:]
        return t
    fs_l = short_face(fu_l, fl_l)
    fs_m = short_face(fu_m, fl_m)
    fs_r = short_face(fu_r, fl_r)
    fs_p = compose_cliff_1wide(fs_l, fs_r, 8, "3")
    emit_grid(img, 4, 28, 4, [fs_l, fs_m, fs_r, fs_p])

    # Alternate weathered middle faces (8..10, 24) & base faces (8..10, 25)
    fa_l = clone_t(fu_l); put_stamp(fa_l, 9, 3, ["1", "3", "3"])
    fa_m = clone_t(fu_m); put_stamp(fa_m, 4, 2, ["1", "1", "3"]); put_stamp(fa_m, 12, 11, ["3", "1", "3"])
    fa_r = clone_t(fu_r); put_stamp(fa_r, 5, 11, ["3", "3", "1"])
    fb_l = clone_t(fl_l); put_stamp(fb_l, 10, 8, ["1", "3"])
    fb_m = clone_t(fl_m); put_stamp(fb_m, 7, 1, ["3", "1"]); put_stamp(fb_m, 3, 12, ["3", "3"])
    fb_r = clone_t(fl_r); put_stamp(fb_r, 6, 9, ["3", "1"])
    emit_grid(img, 8, 24, 3, [fa_l, fa_m, fa_r, fb_l, fb_m, fb_r])

    # Cliff-into-water base faces (8..10, 26 + pillar at 11, 26, matching Steam SS 4!)
    def water_base(src: Tile) -> Tile:
        t = clone_t(src)
        for x in range(TILE):
            if t[11][x] != ".":
                if t[11][x] == "0":
                    t[12][x] = "0"; t[13][x] = "."; t[14][x] = "."; t[15][x] = "."
                else:
                    t[11][x] = "3" if t[11][x] in ("5", "3") else "5"
                    t[12][x] = "1"  # crisp dark waterline
                    t[13][x] = "8" if (x % 5) not in (4,) else "6"  # bright foam line
                    t[14][x] = "3" if (x % 3) != 2 else "4"  # submerged shadow reflection
                    t[15][x] = "4" if (x % 4) in (1, 2) else "."
        return t
    fw_l, fw_m, fw_r, fw_p = water_base(fl_l), water_base(fl_m), water_base(fl_r), water_base(fl_p)
    emit_grid(img, 8, 26, 4, [fw_l, fw_m, fw_r, fw_p])

    # Recessed / stepped inner-corner faces (8..10, 27)
    rec_l = clone_t(fu_m)
    for y in range(TILE):
        rec_l[y][0] = "1"; rec_l[y][1] = "1"; rec_l[y][2] = "3"; rec_l[y][3] = "3"
    rec_r = clone_t(fu_m)
    for y in range(TILE):
        rec_r[y][15] = "1"; rec_r[y][14] = "1"; rec_r[y][13] = "3"
    rec_both = clone_t(rec_l)
    for y in range(TILE):
        rec_both[y][15] = "1"; rec_both[y][14] = "1"; rec_both[y][13] = "3"
    emit_grid(img, 8, 27, 3, [rec_l, rec_r, rec_both])

    # Ramp-flank cheek walls (8..10, 28, matching Steam SS 0 dirt ramp opening!)
    # Vertical stub wall terminating smoothly against a climbable ramp.
    cheek_r = blank_tile(".")  # cliff on LEFT, ramp opens on RIGHT
    for y in range(TILE):
        w = 10 if y < 6 else (9 if y < 12 else 8)
        for x in range(w):
            if x >= w - 2:
                cheek_r[y][x] = "0" if y < 14 else ("0" if x == w - 2 else ".")
            elif x >= w - 4:
                cheek_r[y][x] = "7" if (y < 5 or y > 10) else "5"
            else:
                cheek_r[y][x] = "5" if (y < 5 or y > 10) else "3"
        if y == 15:
            for x in range(w - 2):
                cheek_r[y][x] = "." if x % 3 == 1 else "5"
    cheek_l = remap_t(flip_h_t(cheek_r), {"7": "3"})
    # Low tapered ramp cheek stub (sits at bottom half of 2-tile ramp)
    cheek_short = blank_tile(".")
    for y in range(6, 16):
        w = 7
        for x in range(w):
            if y < 8:
                cheek_short[y][x] = "0" if x >= w - 2 or y == 6 else "3"
            elif x >= w - 2:
                cheek_short[y][x] = "0" if y < 14 else "."
            elif x >= w - 4:
                cheek_short[y][x] = "7" if y < 11 else "5"
            else:
                cheek_short[y][x] = "5" if y < 11 else "3"
        if y == 15:
            for x in range(w - 2):
                cheek_short[y][x] = "." if x % 2 == 1 else "5"
    emit_grid(img, 8, 28, 3, [cheek_l, cheek_r, cheek_short])

    # Col 11 extras: pillar alt, pillar 1-tall cracked, (11,26 already water pillar), rim fringe N, cliff shadow strip
    put_tile(img, 11, 24, compose_cliff_1wide(fa_l, fa_r, 8, "1"))
    fp_cr = clone_t(fs_p); put_stamp(fp_cr, 6, 5, ["1", "1", "3"])
    put_tile(img, 11, 25, fp_cr)
    put_tile(img, 11, 27, extract_bn(bn, 1, 5, bn_fringe_map))
    sh_s = blank_tile("."); rect_t(sh_s, 0, 0, 16, 2, "1"); rect_t(sh_s, 0, 2, 16, 2, "2")
    for x in range(0, 16, 2): put_px(sh_s, x, 4, "2")
    put_tile(img, 11, 28, sh_s)

    # ------------------------------------------------------------------
    # BAND 6B (12..19, 24..28): MESA / BLOCKY CANYON CLIFF
    # ------------------------------------------------------------------
    def make_cliff_rim_set(edge_dark: str, edge_mid: str, edge_hi: str, thick_out: bool,
                           jagged_top: bool = False) -> list[list[Tile]]:
        out_ch = "0" if thick_out else edge_dark
        g3 = [[blank_tile(".") for _ in range(3)] for _ in range(3)]
        # T
        rect_t(g3[0][1], 0, 0, 16, 2, out_ch)
        rect_t(g3[0][1], 0, 2, 16, 1, edge_dark)
        rect_t(g3[0][1], 0, 3, 16, 1, edge_hi if not jagged_top else edge_mid)
        if jagged_top:
            for x in range(0, 16, 4):
                put_px(g3[0][1], x + 1, 3, ".")
                put_px(g3[0][1], x + 2, 3, ".")
        # B
        rect_t(g3[2][1], 0, 12, 16, 1, edge_hi if not jagged_top else edge_mid)
        rect_t(g3[2][1], 0, 13, 16, 2, edge_dark)
        rect_t(g3[2][1], 0, 15, 16, 1, edge_mid)
        if jagged_top:
            for x in range(0, 16, 4):
                put_px(g3[2][1], x + 1, 12, ".")
                put_px(g3[2][1], x + 2, 12, ".")
        # L & R
        rect_t(g3[1][0], 0, 0, 2, 16, out_ch); rect_t(g3[1][0], 2, 0, 2, 16, edge_dark)
        rect_t(g3[1][2], 14, 0, 2, 16, out_ch); rect_t(g3[1][2], 12, 0, 2, 16, edge_dark)
        # Corners (clean chamfered Arclands silhouettes)
        tl = overlay_t(g3[0][1], g3[1][0])
        for x, y in [(0,0),(1,0),(2,0),(0,1),(1,1),(0,2)]: put_px(tl, x, y, ".")
        for x, y in [(2,1),(1,2),(3,0),(0,3),(2,2),(3,1),(1,3)]: put_px(tl, x, y, out_ch)
        g3[0][0] = tl
        g3[0][2] = flip_h_t(tl)
        bl = overlay_t(g3[2][1], g3[1][0])
        rect_t(bl, 2, 13, 3, 3, edge_dark); put_px(bl, 3, 14, "1")
        g3[2][0] = bl
        br = overlay_t(g3[2][1], g3[1][2])
        rect_t(br, 11, 13, 3, 3, edge_hi)
        g3[2][2] = br
        return g3

    mesa_rim = make_cliff_rim_set("3", "5", "7", True, jagged_top=False)
    for r in range(3):
        for c in range(3):
            if r == 1 and c == 1:
                continue
            put_tile(img, 12 + c, 24 + r, mesa_rim[r][c])
    # 4 mesa inner corners
    mi = blank_tile("."); put_stamp(mi, 12, 12, ["..33", ".330", "3300", "3000"])
    emit_grid(img, 15, 24, 2, [mi, flip_h_t(mi), flip_v_t(mi), flip_v_t(flip_h_t(mi))])
    # Mesa 1-wide & caps (15..19, 24..26)
    put_tile(img, 15, 26, compose_cliff_1tall_v(compose_cliff_1wide(mesa_rim[0][0], mesa_rim[0][2]),
                                                compose_cliff_1wide(mesa_rim[2][0], mesa_rim[2][2])))
    put_tile(img, 16, 26, compose_cliff_1wide(mesa_rim[1][0], mesa_rim[1][2]))
    put_tile(img, 17, 26, compose_cliff_1tall_v(mesa_rim[0][1], mesa_rim[2][1]))
    put_tile(img, 18, 26, compose_cliff_1wide(mesa_rim[0][0], mesa_rim[0][2]))
    put_tile(img, 19, 26, compose_cliff_1wide(mesa_rim[2][0], mesa_rim[2][2]))
    put_tile(img, 17, 24, compose_cliff_1tall_v(mesa_rim[0][0], mesa_rim[2][0]))
    put_tile(img, 18, 24, compose_cliff_1tall_v(mesa_rim[0][2], mesa_rim[2][2]))

    def make_mesa_face(left_end: bool, right_end: bool, bottom: bool, alt: bool = False) -> Tile:
        t = blank_tile("5")
        # Bold stepped horizontal sedimentary sandstone strata (no busy grid!)
        bands = "6665533366655335" if not alt else "5566655333366555"
        for y, ch in enumerate(bands):
            rect_t(t, 0, y, 16, 1, ch)
        # Subtle stepped ledge shelf notch in middle
        if not alt:
            rect_t(t, 2, 5, 5, 1, "5"); rect_t(t, 10, 12, 4, 1, "5")
            for y in range(2, 6): put_px(t, 8, y, "3")
        else:
            rect_t(t, 4, 7, 6, 1, "5")
            for y in range(7, 13): put_px(t, 6, y, "2" if y in (9, 10) else "3")
            put_px(t, 7, 8, "7"); put_px(t, 7, 11, "7")
        if left_end:
            rect_t(t, 0, 0, 2, 16, "0"); rect_t(t, 2, 0, 3, 16, "3")
            for y in (5, 6, 7, 13, 14): rect_t(t, 2, y, 2, 1, "1")
        if right_end:
            rect_t(t, 14, 0, 2, 16, "0"); rect_t(t, 11, 0, 3, 16, "7")
            for y in (5, 6, 7, 13, 14): rect_t(t, 12, y, 2, 1, "5")
        if bottom:
            for x in range(TILE):
                if t[14][x] != "0":
                    t[15][x] = "." if (x % 4 == 2) else "5"
            if left_end:
                for x, y in [(0,14),(0,15),(1,15),(2,15)]: put_px(t, x, y, ".")
                put_px(t, 1, 14, "0")
            if right_end:
                for x, y in [(15,14),(15,15),(14,15),(13,15)]: put_px(t, x, y, ".")
                put_px(t, 14, 14, "0")
        return t
    mu = [make_mesa_face(True, False, False), make_mesa_face(False, False, False),
          make_mesa_face(False, True, False), make_mesa_face(True, True, False)]
    ml = [make_mesa_face(True, False, True), make_mesa_face(False, False, True),
          make_mesa_face(False, True, True), make_mesa_face(True, True, True)]
    mm = [make_mesa_face(True, False, False, True), make_mesa_face(False, False, False, True),
          make_mesa_face(False, True, False, True), make_mesa_face(True, True, False, True)]
    ms = [compose_cliff_1tall_v(mu[i], ml[i]) for i in range(4)]
    emit_grid(img, 12, 27, 4, mu + ml)
    emit_grid(img, 16, 27, 4, mm + ms)
    # Mesa cliff-into-water (17..19, 25) + bare top variant (19, 24)
    emit_grid(img, 17, 25, 3, [water_base(ml[0]), water_base(ml[1]), water_base(ml[2])])
    put_tile(img, 19, 24, compose_cliff_1wide(mesa_rim[1][0], mesa_rim[1][2]))

    # ------------------------------------------------------------------
    # BAND 6C (20..25, 24..28): EARTHEN / GRASSY BANK (soft embankment)
    # ------------------------------------------------------------------
    earth_rim = make_cliff_rim_set("3", "4", "6", False, jagged_top=True)
    for r in range(3):
        for c in range(3):
            if r == 1 and c == 1:
                continue
            put_tile(img, 20 + c, 24 + r, earth_rim[r][c])
    ei = blank_tile("."); put_stamp(ei, 12, 12, ["..44", ".433", "4322", "4322"])
    emit_grid(img, 23, 24, 2, [ei, flip_h_t(ei), flip_v_t(ei), flip_v_t(flip_h_t(ei))])
    put_tile(img, 25, 24, compose_cliff_1tall_v(compose_cliff_1wide(earth_rim[0][0], earth_rim[0][2]),
                                                compose_cliff_1wide(earth_rim[2][0], earth_rim[2][2])))
    put_tile(img, 25, 25, compose_cliff_1wide(earth_rim[1][0], earth_rim[1][2]))
    put_tile(img, 25, 26, compose_cliff_1tall_v(earth_rim[0][1], earth_rim[2][1]))
    # Soft earthen bank overhang shadow strips (23..24, 26)
    es_n = blank_tile("."); rect_t(es_n, 0, 1, 16, 2, "4")
    for x in range(0, 16, 2): put_px(es_n, x, 3, "5")
    es_s = flip_v_t(es_n)
    put_tile(img, 23, 26, es_n); put_tile(img, 24, 26, es_s)

    def make_earth_face(left_end: bool, right_end: bool, bottom: bool) -> Tile:
        t = blank_tile("5")
        # Smooth organic sloped earth (3 gentle bands + sparse pebble/root specks)
        rect_t(t, 0, 0, 16, 2, "3")
        rect_t(t, 0, 2, 16, 4, "4")
        rect_t(t, 0, 6, 16, 6, "5")
        rect_t(t, 0, 12, 16, 4, "6")
        for x in (3, 10, 14): put_px(t, x, 2, "3")
        for x in (1, 7, 12): put_px(t, x, 6, "4")
        put_stamp(t, 4, 8, ["4.", ".6"])
        put_stamp(t, 11, 9, ["64"])
        if left_end:
            rect_t(t, 0, 0, 1, 16, "."); rect_t(t, 1, 0, 2, 16, "3"); rect_t(t, 3, 0, 1, 16, "4")
        if right_end:
            rect_t(t, 15, 0, 1, 16, "."); rect_t(t, 13, 0, 2, 16, "3"); rect_t(t, 12, 0, 1, 16, "6")
        if bottom:
            for x in range(TILE):
                if t[13][x] != ".":
                    t[14][x] = "6" if x % 3 != 1 else "."
                    t[15][x] = "." if x % 2 == 0 else "6"
            if left_end:
                rect_t(t, 0, 13, 4, 3, ".")
            if right_end:
                rect_t(t, 12, 13, 4, 3, ".")
        return t
    eu = [make_earth_face(True, False, False), make_earth_face(False, False, False),
          make_earth_face(False, True, False), make_earth_face(True, True, False)]
    el = [make_earth_face(True, False, True), make_earth_face(False, False, True),
          make_earth_face(False, True, True), make_earth_face(True, True, True)]
    emit_grid(img, 20, 27, 4, eu + el)
    es = [compose_cliff_1tall_v(eu[i], el[i]) for i in range(4)]
    emit_grid(img, 24, 27, 2, es)

    # ------------------------------------------------------------------
    # BAND 6D (26..31, 24..28): DRESSED STONE / RUIN RETAINING WALL (SS 2)
    # ------------------------------------------------------------------
    wall_rim = make_cliff_rim_set("3", "6", "8", True, jagged_top=False)
    for r in range(3):
        for c in range(3):
            if r == 1 and c == 1:
                continue
            put_tile(img, 26 + c, 24 + r, wall_rim[r][c])
    wi = blank_tile("."); put_stamp(wi, 12, 12, ["..88", ".830", "8300", "8000"])
    emit_grid(img, 29, 24, 2, [wi, flip_h_t(wi), flip_v_t(wi), flip_v_t(flip_h_t(wi))])
    put_tile(img, 31, 24, compose_cliff_1tall_v(compose_cliff_1wide(wall_rim[0][0], wall_rim[0][2]),
                                                compose_cliff_1wide(wall_rim[2][0], wall_rim[2][2])))
    put_tile(img, 31, 25, compose_cliff_1wide(wall_rim[1][0], wall_rim[1][2]))
    put_tile(img, 31, 26, compose_cliff_1tall_v(wall_rim[0][1], wall_rim[2][1]))
    # Cracked & mossy curb segments (29..30, 26)
    wc_s = clone_t(wall_rim[2][1]); put_stamp(wc_s, 6, 12, ["0.", ".0", "0."])
    wm_s = clone_t(wall_rim[2][1]); put_stamp(wm_s, 4, 11, [".66.", "6666", ".44."])
    put_tile(img, 29, 26, wc_s); put_tile(img, 30, 26, wm_s)

    def make_wall_face(left_end: bool, right_end: bool, bottom: bool, cracked: bool = False) -> Tile:
        t = blank_tile("5")
        # Clean ashlar block courses with subtle brick accents (Steam SS 2!)
        for y in (0, 8):
            rect_t(t, 0, y, 16, 1, "6")
            rect_t(t, 0, y + 7, 16, 1, "3")
        for y in range(1, 7): put_px(t, 7, y, "4")
        for y in range(9, 15): put_px(t, 15, y, "4")
        # Recessed tiny 3-brick relief stamp (iconic in crop_ruins_terrace.png!)
        put_stamp(t, 2, 3, ["44.44", "33.33"])
        put_stamp(t, 9, 11, ["44.44", "33.33"])
        if cracked:
            put_stamp(t, 5, 1, ["1..", ".11", "..1", ".1.", "1.."])
            put_stamp(t, 11, 5, [".1", "11", "1."])
        if left_end:
            rect_t(t, 0, 0, 2, 16, "0"); rect_t(t, 2, 0, 2, 16, "3")
        if right_end:
            rect_t(t, 14, 0, 2, 16, "0"); rect_t(t, 12, 0, 2, 16, "7")
        if bottom:
            rect_t(t, 2 if left_end else 0, 14, 16 - (2 if left_end else 0) - (2 if right_end else 0), 2, "3")
        return t
    ru = [make_wall_face(True, False, False), make_wall_face(False, False, False),
          make_wall_face(False, True, False), make_wall_face(True, True, False)]
    rl = [make_wall_face(True, False, True), make_wall_face(False, False, True),
          make_wall_face(False, True, True), make_wall_face(True, True, True)]
    emit_grid(img, 26, 27, 4, ru + rl)
    # Cracked face (30,27), mossy face (31,27), quay-into-water (30,28), 1-tall low wall (31,28)
    put_tile(img, 30, 27, make_wall_face(False, False, False, True))
    rm = make_wall_face(False, False, False)
    put_stamp(rm, 1, 0, ["66666.", "6666..", "446...", ".4...."])
    put_stamp(rm, 10, 0, [".66666", "..666.", "...44."])
    put_tile(img, 31, 27, rm)
    put_tile(img, 30, 28, water_base(rl[1]))
    put_tile(img, 31, 28, compose_cliff_1tall_v(ru[1], rl[1]))

    # ------------------------------------------------------------------
    # BAND 7A (0..7, 29..32): RAMPS & STAIRS (32 tiles)
    # ------------------------------------------------------------------
    # Natural cliff-ramp grade overlays (row 29, 0..7): transparent terrain interior!
    # S-facing (L, M, R, 1-wide), N-facing (L, M, R), plus subtle horizontal slope lines
    def nat_ramp_s(left: bool, right: bool) -> Tile:
        t = blank_tile(".")
        for y in range(TILE):
            if left:
                t[y][0] = "0"; t[y][1] = "3" if y < 12 else "4"; t[y][2] = "5" if y < 10 else "."
            if right:
                t[y][15] = "0"; t[y][14] = "3" if y < 12 else "4"; t[y][13] = "5" if y < 10 else "."
        for y in (4, 9, 13):
            for x in range(4 if left else 2, 12 if right else 14):
                if (x + y) % 3 != 0:
                    put_px(t, x, y, "6")
        return t
    nr_s = [nat_ramp_s(True, False), nat_ramp_s(False, False), nat_ramp_s(False, True), nat_ramp_s(True, True)]
    nr_e = blank_tile(".")
    rect_t(nr_e, 0, 0, 16, 1, "0"); rect_t(nr_e, 0, 1, 16, 2, "3")
    rect_t(nr_e, 0, 14, 16, 2, "3")
    for x in (4, 8, 12):
        for y in range(4, 13, 2): put_px(nr_e, x, y, "6")
    nr_w = flip_h_t(nr_e)
    nr_n = flip_v_t(nr_s[3])
    nr_n_m = flip_v_t(nr_s[1])
    emit_grid(img, 0, 29, 8, [*nr_s, nr_n, nr_n_m, nr_e, nr_w])

    # Carved stone stairs (rows 30..31, 0..7 = 16 tiles)
    def stone_stairs_v(left: bool, right: bool, facing_s: bool = True, cracked: bool = False) -> Tile:
        t = blank_tile("7")
        for step in range(4):
            y0 = step * 4
            if facing_s:
                rect_t(t, 0, y0, 16, 1, "8")
                rect_t(t, 0, y0 + 1, 16, 1, "7")
                rect_t(t, 0, y0 + 2, 16, 1, "4")
                rect_t(t, 0, y0 + 3, 16, 1, "2")
            else:
                rect_t(t, 0, y0, 16, 1, "2")
                rect_t(t, 0, y0 + 1, 16, 1, "4")
                rect_t(t, 0, y0 + 2, 16, 1, "7")
                rect_t(t, 0, y0 + 3, 16, 1, "8")
            put_px(t, 5 + (step % 2) * 5, y0 + 1, "6")
        if cracked:
            put_stamp(t, 6, 4, ["2.", ".2", "2."]); put_stamp(t, 9, 10, ["22"])
        if left:
            rect_t(t, 0, 0, 2, 16, "0"); rect_t(t, 2, 0, 2, 16, "5"); rect_t(t, 4, 0, 1, 16, "3")
        if right:
            rect_t(t, 14, 0, 2, 16, "0"); rect_t(t, 12, 0, 2, 16, "8"); rect_t(t, 11, 0, 1, 16, "3")
        return t

    def stone_stairs_h(top: bool, bot: bool, facing_e: bool = True) -> Tile:
        t = blank_tile("7")
        for step in range(4):
            x0 = step * 4
            cols = ("8", "7", "4", "2") if facing_e else ("2", "4", "7", "8")
            for dx, ch in enumerate(cols):
                rect_t(t, x0 + dx, 0, 1, 16, ch)
        if top:
            rect_t(t, 0, 0, 16, 2, "0"); rect_t(t, 0, 2, 16, 2, "6"); rect_t(t, 0, 4, 16, 1, "3")
        if bot:
            rect_t(t, 0, 12, 16, 1, "8"); rect_t(t, 0, 13, 16, 1, "5"); rect_t(t, 0, 14, 16, 2, "0")
        return t

    ss_row0 = [
        stone_stairs_v(True, False, True), stone_stairs_v(False, False, True),
        stone_stairs_v(False, True, True), stone_stairs_v(True, True, True),
        stone_stairs_v(True, False, False), stone_stairs_v(False, False, False),
        stone_stairs_v(False, True, False), stone_stairs_v(True, True, False),
    ]
    ss_row1 = [
        stone_stairs_h(True, False, True), stone_stairs_h(False, False, True),
        stone_stairs_h(False, True, True), stone_stairs_h(True, True, True),
        stone_stairs_h(True, True, False), stone_stairs_v(False, False, True, True),
        stone_stairs_v(True, True, True, True), stone_stairs_h(False, True, False),
    ]
    emit_grid(img, 0, 30, 8, ss_row0 + ss_row1)

    # Wooden steps / timber ramp (row 32, 0..7 = 8 tiles)
    def wood_stairs_v(left: bool, right: bool) -> Tile:
        t = blank_tile("6")
        for step in range(4):
            y0 = step * 4
            rect_t(t, 0, y0, 16, 1, "7"); rect_t(t, 0, y0 + 1, 16, 1, "6")
            rect_t(t, 0, y0 + 2, 16, 1, "4"); rect_t(t, 0, y0 + 3, 16, 1, "1")
            put_px(t, 3 + (step % 2) * 8, y0 + 1, "5")
        if left:
            rect_t(t, 0, 0, 2, 16, "0"); rect_t(t, 2, 0, 2, 16, "4")
        if right:
            rect_t(t, 14, 0, 2, 16, "0"); rect_t(t, 12, 0, 2, 16, "7")
        return t
    def wood_stairs_h(top: bool, bot: bool, facing_e: bool = True) -> Tile:
        t = blank_tile("6")
        for step in range(4):
            x0 = step * 4
            cols = ("7", "6", "4", "1") if facing_e else ("1", "4", "6", "7")
            for dx, ch in enumerate(cols): rect_t(t, x0 + dx, 0, 1, 16, ch)
        if top: rect_t(t, 0, 0, 16, 2, "0"); rect_t(t, 0, 2, 16, 2, "5")
        if bot: rect_t(t, 0, 12, 16, 2, "5"); rect_t(t, 0, 14, 16, 2, "0")
        return t
    ws = [
        wood_stairs_v(True, False), wood_stairs_v(False, False), wood_stairs_v(False, True), wood_stairs_v(True, True),
        wood_stairs_h(True, True, True), wood_stairs_h(True, True, False),
        wood_stairs_h(True, False, True), wood_stairs_h(False, True, True),
    ]
    emit_grid(img, 0, 32, 8, ws)

    # ------------------------------------------------------------------
    # BAND 7B (8..19, 29..32): WOODEN & STONE BRIDGES + PIERS (48 tiles)
    # ------------------------------------------------------------------
    def wood_deck_h(top_rail: bool, bot_rail: bool, w_end: bool, e_end: bool, pilings: bool = False) -> Tile:
        t = blank_tile(".")
        y0 = 0 if not top_rail else 2
        y1 = 16 if not bot_rail else 12
        for x in range(TILE):
            if (w_end and x == 0) or (e_end and x == 15):
                continue
            ch = "3" if x % 4 == 0 else ("7" if x % 4 == 1 else "6")
            if x % 4 == 3: ch = "5"
            for y in range(y0, y1):
                t[y][x] = ch
        # Top railing
        if top_rail:
            rect_t(t, 0, 0, 16, 1, "0"); rect_t(t, 0, 1, 16, 1, "7"); rect_t(t, 0, 2, 16, 1, "4")
            for px_x in (1, 13):
                rect_t(t, px_x, 0, 2, 3, "0" if (px_x == 1 and w_end) or (px_x == 13 and e_end) else "8")
                put_px(t, px_x, 0, "8"); put_px(t, px_x + 1, 0, "7")
                put_px(t, px_x, 1, "5"); put_px(t, px_x + 1, 1, "4")
                put_px(t, px_x, 2, "3"); put_px(t, px_x + 1, 2, "3")
        # Bottom railing + deck underside thickness
        if bot_rail:
            rect_t(t, 0, 10, 16, 1, "7"); rect_t(t, 0, 11, 16, 1, "4"); rect_t(t, 0, 12, 16, 1, "2")
            rect_t(t, 0, 13, 16, 1, "3"); rect_t(t, 0, 14, 16, 1, "0")
            for px_x in (1, 13):
                rect_t(t, px_x, 9, 2, 5, "5"); put_px(t, px_x, 9, "8"); put_px(t, px_x + 1, 9, "7")
                put_px(t, px_x, 14, "0"); put_px(t, px_x + 1, 14, "0")
        if pilings:
            for px_x in (2, 12):
                rect_t(t, px_x, 13, 2, 3, "3"); put_px(t, px_x, 15, "8"); put_px(t, px_x + 1, 15, "8")
        # End bevels (ramp lip on W/E)
        if w_end:
            for y in range(y0 + 1, y1): t[y][0] = "4"
        if e_end:
            for y in range(y0 + 1, y1): t[y][15] = "4"
        return t

    def wood_deck_v(l_rail: bool, r_rail: bool, n_end: bool, s_end: bool) -> Tile:
        t = blank_tile(".")
        x0 = 0 if not l_rail else 2
        x1 = 16 if not r_rail else 14
        for y in range(TILE):
            if (n_end and y == 0) or (s_end and y == 15):
                continue
            ch = "3" if y % 4 == 0 else ("7" if y % 4 == 1 else "6")
            if y % 4 == 3: ch = "5"
            for x in range(x0, x1):
                t[y][x] = ch
        if l_rail:
            rect_t(t, 0, 0, 1, 16, "0"); rect_t(t, 1, 0, 1, 16, "7"); rect_t(t, 2, 0, 1, 16, "3")
            for py in (1, 13):
                put_px(t, 1, py, "8"); put_px(t, 1, py + 1, "4"); put_px(t, 2, py, "5")
        if r_rail:
            rect_t(t, 15, 0, 1, 16, "0"); rect_t(t, 14, 0, 1, 16, "7"); rect_t(t, 13, 0, 1, 16, "3")
            for py in (1, 13):
                put_px(t, 14, py, "8"); put_px(t, 14, py + 1, "4"); put_px(t, 13, py, "5")
        if n_end:
            for x in range(x0, x1): t[0][x] = "4"
        if s_end:
            for x in range(x0, x1): t[15][x] = "4"
        return t

    # Row 29 (cols 8..13): Wooden bridge H 1-tall + wide top/bot/mid
    wb_h1 = [wood_deck_h(True, True, True, False), wood_deck_h(True, True, False, False),
             wood_deck_h(True, True, False, True), wood_deck_h(True, True, False, False, True),
             wood_deck_h(False, False, False, False), wood_deck_v(False, False, False, False)]
    # Row 30 (cols 8..13): Wooden bridge H wide top (3) + wide bot (3)
    wb_hw = [wood_deck_h(True, False, True, False), wood_deck_h(True, False, False, False), wood_deck_h(True, False, False, True),
             wood_deck_h(False, True, True, False), wood_deck_h(False, True, False, False, True), wood_deck_h(False, True, False, True)]
    # Row 31 (cols 8..13): Wooden bridge V 1-wide (N, M, S) + wide L/R/M
    wb_v = [wood_deck_v(True, True, True, False), wood_deck_v(True, True, False, False), wood_deck_v(True, True, False, True),
            wood_deck_v(True, False, False, False), wood_deck_v(False, True, False, False), wood_deck_v(True, False, True, False)]
    # Row 32 (cols 8..13): Wooden pier/dock + water support pilings
    pier_l = blank_tile("."); rect_t(pier_l, 2, 0, 3, 12, "3"); rect_t(pier_l, 2, 0, 1, 12, "0"); rect_t(pier_l, 4, 0, 1, 12, "0")
    put_stamp(pier_l, 1, 11, ["88888"]); put_stamp(pier_l, 2, 12, ["444"])
    pier_r = flip_h_t(pier_l)
    pier_m = overlay_t(pier_l, pier_r)
    dock_end_s = wood_deck_v(False, False, False, False)
    rect_t(dock_end_s, 0, 11, 16, 5, ".")
    rect_t(dock_end_s, 0, 10, 16, 1, "3"); rect_t(dock_end_s, 0, 11, 16, 1, "0")
    for px_x in (2, 12):
        rect_t(dock_end_s, px_x, 12, 2, 3, "3"); put_stamp(dock_end_s, px_x - 1, 14, ["8888"])
    dock_end_e = wood_deck_h(False, False, False, True)
    dock_post = blank_tile("."); rect_t(dock_post, 6, 4, 4, 8, "4"); rect_t(dock_post, 6, 3, 4, 2, "7")
    rect_t(dock_post, 5, 4, 1, 8, "0"); rect_t(dock_post, 10, 4, 1, 8, "0"); rect_t(dock_post, 6, 2, 4, 1, "0")
    put_stamp(dock_post, 5, 11, ["888888"])
    wb_p = [pier_l, pier_m, pier_r, dock_end_s, dock_end_e, dock_post]
    for r, row_tiles in enumerate([wb_h1, wb_hw, wb_v, wb_p]):
        emit_grid(img, 8, 29 + r, 6, row_tiles)

    # Stone arch bridge (cols 14..19, rows 29..32 = 24 tiles)
    def stone_br_h(top_p: bool, bot_p: bool, arch: bool = False, w_end: bool = False, e_end: bool = False) -> Tile:
        t = blank_tile("7")
        # Chunky paved flagstone bridge deck
        for y in (4, 8): rect_t(t, 0, y, 16, 1, "6")
        for x in (0, 8): rect_t(t, x, 0, 1, 8, "5")
        for x in (4, 12): rect_t(t, x, 8, 1, 8, "5")
        if top_p:
            rect_t(t, 0, 0, 16, 1, "0"); rect_t(t, 0, 1, 16, 2, "8"); rect_t(t, 0, 3, 16, 1, "4")
            for x in (0, 8): put_px(t, x, 1, "5"); put_px(t, x, 2, "5")
        if bot_p:
            rect_t(t, 0, 10, 16, 1, "8"); rect_t(t, 0, 11, 16, 2, "5"); rect_t(t, 0, 13, 16, 2, "4"); rect_t(t, 0, 15, 16, 1, "0")
            for x in (0, 8): put_px(t, x, 10, "5")
        if arch and bot_p:
            # Crisp arched stone opening beneath bridge with voussoir rim
            for x in range(2, 14):
                dx = abs(x - 7.5)
                h = 4 if dx < 2.2 else (3 if dx < 4.0 else 2)
                for y in range(16 - h, 16):
                    t[y][x] = "." if y >= 15 - (h - 2) and dx < 3.5 else "1"
                put_px(t, x, 15 - h, "0")
                if 14 - h >= 11:
                    put_px(t, x, 14 - h, "6")
        if w_end:
            for y in range(16):
                if t[y][0] == "7": t[y][0] = "5"
        if e_end:
            for y in range(16):
                if t[y][15] == "7": t[y][15] = "5"
        return t

    def stone_br_v(l_p: bool, r_p: bool, n_end: bool = False, s_end: bool = False) -> Tile:
        t = blank_tile("7")
        for y in (0, 8): rect_t(t, 0, y, 16, 1, "5")
        if l_p:
            rect_t(t, 0, 0, 1, 16, "0"); rect_t(t, 1, 0, 2, 16, "8"); rect_t(t, 3, 0, 1, 16, "4")
        if r_p:
            rect_t(t, 15, 0, 1, 16, "0"); rect_t(t, 13, 0, 2, 16, "8"); rect_t(t, 12, 0, 1, 16, "4")
        if n_end: rect_t(t, 3 if l_p else 0, 0, 16 - (3 if l_p else 0) - (3 if r_p else 0), 1, "5")
        if s_end: rect_t(t, 3 if l_p else 0, 15, 16 - (3 if l_p else 0) - (3 if r_p else 0), 1, "5")
        return t

    sb_r0 = [stone_br_h(True, True, False, True, False), stone_br_h(True, True, True),
             stone_br_h(True, True, False), stone_br_h(True, True, False, False, True),
             stone_br_h(False, False), stone_br_v(False, False)]
    sb_r1 = [stone_br_h(True, False, False, True, False), stone_br_h(True, False), stone_br_h(True, False, False, False, True),
             stone_br_h(False, True, False, True, False), stone_br_h(False, True, True), stone_br_h(False, True, False, False, True)]
    sb_r2 = [stone_br_v(True, True, True, False), stone_br_v(True, True), stone_br_v(True, True, False, True),
             stone_br_v(True, False), stone_br_v(False, True), stone_br_v(True, False, True, False)]
    # Stone bridge underwater arch pier + pillars (row 32, 14..19)
    sp_l = blank_tile("."); rect_t(sp_l, 0, 0, 5, 13, "4"); rect_t(sp_l, 0, 0, 2, 13, "0"); rect_t(sp_l, 4, 0, 1, 13, "0")
    rect_t(sp_l, 0, 12, 5, 1, "1"); put_stamp(sp_l, 0, 13, ["88888"])
    sp_r = flip_h_t(sp_l)
    sp_m = blank_tile("."); rect_t(sp_m, 5, 0, 6, 13, "5"); rect_t(sp_m, 5, 0, 1, 13, "0"); rect_t(sp_m, 10, 0, 1, 13, "0")
    rect_t(sp_m, 6, 0, 1, 13, "3"); rect_t(sp_m, 9, 0, 1, 13, "7"); rect_t(sp_m, 5, 12, 6, 1, "1"); put_stamp(sp_m, 4, 13, ["88888888"])
    sb_r3 = [sp_l, sp_m, sp_r, stone_br_v(False, True, True, False),
             stone_br_v(True, False, False, True), stone_br_v(False, True, False, True)]
    for r, row_tiles in enumerate([sb_r0, sb_r1, sb_r2, sb_r3]):
        emit_grid(img, 14, 29 + r, 6, row_tiles)

    # ------------------------------------------------------------------
    # BAND 7C (20..25, 29..32): WATERFALLS (3 frames) & FROZEN WATERFALL
    # ------------------------------------------------------------------
    def wf_tile(part: str, frame: int, left: bool, right: bool, frozen: bool = False) -> Tile:
        t = blank_tile("5" if not frozen else "6")
        x0 = 2 if left else 0
        x1 = 14 if right else 16
        if left:
            rect_t(t, 0, 0, 2, 16, ".")
            rect_t(t, 2, 0, 1, 16, "6")
        if right:
            rect_t(t, 14, 0, 2, 16, ".")
            rect_t(t, 13, 0, 1, 16, "6")
        # Bold, smooth vertical flowing ribbon streaks (like Steam fountain waterfall!)
        shift = frame * 5
        for x in range(x0 + (1 if left else 0), x1 - (1 if right else 0)):
            band = x % 4
            for y in range(TILE):
                phase = (y + shift + (x // 4) * 3) % 16
                if band == 0:
                    t[y][x] = "7" if (phase < 10 or frozen) else "6"
                elif band == 1 and phase < 6:
                    t[y][x] = "8"
                elif band == 2 and 7 <= phase < 12:
                    t[y][x] = "6"
                elif band == 3 and phase < 4:
                    t[y][x] = "7"
        if left:
            for y in range(TILE):
                if (y + shift) % 5 < 3 or frozen:
                    t[y][x0] = "7" if not frozen else "8"
        if right:
            for y in range(TILE):
                if (y + shift + 2) % 5 < 3 or frozen:
                    t[y][x1 - 1] = "7" if not frozen else "8"
        if part == "top":
            rect_t(t, x0, 0, x1 - x0, 3, "8")
            for x in range(x0, x1):
                if (x + frame) % 3 == 0:
                    put_px(t, x, 3, "8")
                    put_px(t, x, 4, "7")
                if (x + frame) % 4 == 1:
                    put_px(t, x, 0, "7")
        elif part == "bot":
            rect_t(t, x0, 12, x1 - x0, 4, ".")
            rect_t(t, x0, 10, x1 - x0, 2, "8")
            for x in range(max(0, x0 - 1), min(16, x1 + 1)):
                if (x + frame) % 2 == 0:
                    put_px(t, x, 12, "8")
                    put_px(t, x, 13, "7")
                else:
                    put_px(t, x, 11, "8")
                    put_px(t, x, 12, "7")
        if frozen and part == "bot":
            # Icicle tips at base
            for x in range(x0 + 1, x1 - 1, 3):
                put_px(t, x, 13, "8"); put_px(t, x, 14, "7")
        return t

    # Rows 29..31: cols 20..22 = 1-wide (3 frames), cols 23..25 = wide L, M, R (frame 0)
    # Row 32: cols 20..22 = wide M alt frame 1 (top, mid, bot), cols 23..25 = frozen waterfall (top, mid, bot)
    for r, part in enumerate(["top", "mid", "bot"]):
        for f in range(3):
            put_tile(img, 20 + f, 29 + r, wf_tile(part, f, True, True))
        put_tile(img, 23, 29 + r, wf_tile(part, 0, True, False))
        put_tile(img, 24, 29 + r, wf_tile(part, 0, False, False))
        put_tile(img, 25, 29 + r, wf_tile(part, 0, False, True))
    put_tile(img, 20, 32, wf_tile("top", 1, False, False))
    put_tile(img, 21, 32, wf_tile("mid", 1, False, False))
    put_tile(img, 22, 32, wf_tile("bot", 1, False, False))
    put_tile(img, 23, 32, wf_tile("top", 0, True, True, True))
    put_tile(img, 24, 32, wf_tile("mid", 0, True, True, True))
    put_tile(img, 25, 32, wf_tile("bot", 0, True, True, True))

    # ------------------------------------------------------------------
    # BAND 7D (26..31, 29..32): CLIFF OVERLAYS, SHADOWS & MOSS/SNOW (24)
    # ------------------------------------------------------------------
    # Row 29: Hanging snow-cap over cliff rim (L, M, R) + Hanging icicles (L, M, R)
    sn_m = blank_tile(".")
    rect_t(sn_m, 0, 0, 16, 2, "8"); rect_t(sn_m, 0, 2, 16, 1, "7")
    for x in range(TILE):
        drop = (x * 3) % 4
        for dy in range(drop):
            put_px(sn_m, x, 3 + dy, "7" if dy < drop - 1 else "6")
    sn_l = clone_t(sn_m); rect_t(sn_l, 0, 0, 2, 16, ".")
    sn_r = flip_h_t(sn_l)
    ic_m = blank_tile(".")
    for x, ln in [(1, 4), (4, 6), (7, 3), (10, 7), (13, 5)]:
        for dy in range(ln):
            put_px(ic_m, x, dy, "8" if dy < ln - 1 else "6")
            if dy < ln - 2:
                put_px(ic_m, x + 1, dy, "7")
    ic_l = clone_t(ic_m); rect_t(ic_l, 0, 0, 3, 16, ".")
    ic_r = flip_h_t(ic_l)
    emit_grid(img, 26, 29, 6, [sn_l, sn_m, sn_r, ic_l, ic_m, ic_r])

    # Row 30: Hanging moss over cliff rim (L, M, R) + Climbing vines (3)
    ms_m = remap_t(sn_m, {"8": "7", "7": "6", "6": "4"})
    ms_l = clone_t(ms_m); rect_t(ms_l, 0, 0, 2, 16, ".")
    ms_r = flip_h_t(ms_l)
    v1 = blank_tile(".")
    for y in range(14):
        x = 5 + (1 if (y // 3) % 2 else 0)
        put_px(v1, x, y, "5"); put_px(v1, x + 1, y, "4")
        if y % 3 == 1: put_px(v1, x - 1, y, "6")
        if y % 3 == 2: put_px(v1, x + 2, y, "6")
    v2 = flip_h_t(v1)
    v3 = overlay_t(v1, blank_tile("."))
    for y in range(12):
        put_px(v3, 11, y, "5"); put_px(v3, 10 if y % 2 == 0 else 12, y, "6")
    emit_grid(img, 26, 30, 6, [ms_l, ms_m, ms_r, v1, v2, v3])

    # Row 31: Terrain cast-shadow dither overlays (N, S, W, E, TL, TR)
    sh_top = blank_tile("."); rect_t(sh_top, 0, 0, 16, 2, "0")
    for x in range(TILE):
        if x % 2 == 0: put_px(sh_top, x, 2, "0")
    sh_bot = flip_v_t(sh_top)
    sh_left = blank_tile("."); rect_t(sh_left, 0, 0, 2, 16, "0")
    for y in range(TILE):
        if y % 2 == 0: put_px(sh_left, 2, y, "0")
    sh_right = flip_h_t(sh_left)
    sh_tl = overlay_t(sh_top, sh_left)
    sh_tr = overlay_t(sh_top, sh_right)
    emit_grid(img, 26, 31, 6, [sh_top, sh_bot, sh_left, sh_right, sh_tl, sh_tr])

    # Row 32: Shadow BL, BR, inner corner, checkerboard 50%, 25%, solid black (0)
    sh_bl = overlay_t(sh_bot, sh_left)
    sh_br = overlay_t(sh_bot, sh_right)
    sh_in = blank_tile("."); rect_t(sh_in, 0, 0, 2, 2, "0"); put_px(sh_in, 2, 0, "0"); put_px(sh_in, 0, 2, "0")
    sh_50 = parse_tile(["".join("0" if (x + y) % 2 == 0 else "." for x in range(16)) for y in range(16)])
    sh_25 = parse_tile(["".join("0" if (x % 2 == 0 and y % 2 == 0) else "." for x in range(16)) for y in range(16)])
    sh_solid = blank_tile("0")
    emit_grid(img, 26, 32, 6, [sh_bl, sh_br, sh_in, sh_50, sh_25, sh_solid])

    # ------------------------------------------------------------------
    # BAND 8A (0..15, 33..35): GROUND DETAIL OVERLAYS (48 transparent tiles)
    # ------------------------------------------------------------------
    # Row 33 (0..7): Grass / reed / scrub tuft overlays
    tuft_map = {(0x6e, 0xad, 0x57): "7"}
    t_ov = [
        extract_bn(bn, 0, 3, tuft_map), extract_bn(bn, 1, 3, tuft_map),
        extract_bn(bn, 2, 3, tuft_map), extract_bn(bn, 3, 3, tuft_map),
    ]
    # Tall marsh reeds (2)
    rd1 = blank_tile(".")
    put_stamp(rd1, 3, 4, [".7..7.", ".7..7.", "777.77", "757757", ".5..5."])
    put_stamp(rd1, 10, 8, [".7.", "777", "555"])
    rd2 = blank_tile(".")
    put_stamp(rd2, 2, 7, ["7.7.", "7777", "5555"])
    put_stamp(rd2, 9, 3, [".8.", ".7.", "777", "555"])
    # Dry desert scrub tufts (2)
    sc1 = blank_tile("."); put_stamp(sc1, 4, 6, ["7...7", ".7.7.", "7.7.7", ".555."]); put_stamp(sc1, 10, 11, ["7.7", ".5."])
    sc2 = blank_tile("."); put_stamp(sc2, 2, 4, ["7.7", ".5."]); put_stamp(sc2, 8, 7, [".7.7.", "7.5.7", ".555."])
    emit_grid(img, 0, 33, 8, [*t_ov, rd1, rd2, sc1, sc2])

    # Row 33 (8..15) + Row 34 (0..3): Wildflowers (12 tiles, matching basic_nature 6..7, 5..6!)
    bn_tf_map = {(0xfa, 0xf0, 0xd7): "8", (0x52, 0x8f, 0x86): "4"}
    bn_bf_map = {(0xfa, 0xf0, 0xd7): "8", (0xca, 0x8d, 0x4c): "6", (0xe0, 0x51, 0x3e): "4", (0x52, 0x8f, 0x86): "3"}
    tf1 = extract_bn(bn, 6, 5, bn_tf_map)
    tf2 = extract_bn(bn, 6, 6, bn_tf_map)
    tf3 = flip_h_t(tf1)
    tf4 = blank_tile(".")
    for x, y in [(2, 3), (7, 2), (12, 5), (4, 9), (10, 10), (6, 13)]:
        put_px(tf4, x, y, "8"); put_px(tf4, x, y + 1, "4")
    bf1 = extract_bn(bn, 7, 5, bn_bf_map)
    bf2 = extract_bn(bn, 7, 6, bn_bf_map)
    bf3 = flip_h_t(bf1)
    bf4 = flip_v_t(bf2)
    emit_grid(img, 8, 33, 8, [tf1, tf2, tf3, tf4, bf1, bf2, bf3, bf4])

    # Clover / tiny sprout patches (2) + dense wildflower scatter (2)
    cl1 = blank_tile(".")
    for x, y in [(3, 4), (9, 3), (6, 9), (11, 11)]:
        put_stamp(cl1, x, y, [".7.", "767", ".5."])
    cl2 = blank_tile(".")
    for x, y in [(2, 8), (7, 5), (12, 4), (4, 12), (10, 10)]:
        put_stamp(cl2, x, y, ["7.7", ".5."])
    wf_d1 = overlay_t(tf1, bf2)
    wf_d2 = overlay_t(tf4, flip_h_t(bf2))
    emit_grid(img, 0, 34, 4, [cl1, cl2, wf_d1, wf_d2])

    # Row 34 (4..15) + Row 35 (0..3): Natural ground decals (16 tiles)
    decals: list[Tile] = []
    # Pine needles (2)
    for seed in (0, 1):
        t = blank_tile(".")
        for i in range(6):
            x = (i * 5 + seed * 3) % 13 + 1; y = (i * 7 + seed * 4) % 13 + 1
            put_stamp(t, x, y, ["6.", ".5"] if i % 2 == 0 else [".6", "5."])
        decals.append(t)
    # Fallen autumn leaves (2)
    for seed in (0, 1):
        t = blank_tile(".")
        for i, (x, y) in enumerate([(2, 3), (9, 2), (5, 8), (12, 7), (3, 12), (10, 12)]):
            xx = (x + seed * 2) % 13 + 1
            put_stamp(t, xx, y, ["76", "65"] if i % 2 == 0 else ["87", "5."])
        decals.append(t)
    # Pebbles / gravel (2)
    decals.append(polish_slab_free(bn_peb := extract_bn(bn, 8, 5, {(0xfa,0xf0,0xd7):"7",(0x83,0x8c,0xad):"4"})))
    pb2 = blank_tile(".")
    for x, y in [(3, 3), (8, 5), (12, 4), (5, 10), (10, 11), (2, 12)]:
        put_stamp(pb2, x, y, ["87", "45"])
    decals.append(pb2)
    # Ground cracks (2)
    for st in [
        [(2, 2, ["3....", ".333.", "...33", "....3"]), (10, 10, ["3.", ".33"])],
        [(3, 7, ["33.33", "..3..3", ".3..."])],
    ]:
        t = blank_tile("."); [put_stamp(t, x, y, s) for x, y, s in st]; decals.append(t)
    # Small mud/rain puddles (2)
    for st in [
        [(3, 5, ["..4444..", ".468864.", "46666664", ".455554.", "..4444.."])],
        [(5, 6, [".444.", "46864", ".454."]), (2, 11, ["464"])],
    ]:
        t = blank_tile("."); [put_stamp(t, x, y, s) for x, y, s in st]; decals.append(t)
    # Footprints / tracks (2)
    for pts in [[(4, 2), (7, 5), (4, 9), (7, 12)], [(2, 6), (5, 9), (9, 6), (12, 9)]]:
        t = blank_tile("."); [put_stamp(t, x, y, ["44", "34"]) for x, y in pts]; decals.append(t)
    # Twigs / bones / wasteland specks (2)
    tw1 = blank_tile("."); put_stamp(tw1, 3, 4, ["5....", ".55.5", "...5."]); put_stamp(tw1, 9, 10, ["555."])
    bn_f = blank_tile("."); put_stamp(bn_f, 3, 5, ["8...8", ".888.", "8...8"]); put_stamp(bn_f, 10, 11, ["878"])
    decals.extend([tw1, bn_f])
    # Snow mounds / shells (2)
    sm1 = blank_tile("."); put_stamp(sm1, 2, 5, ["..888.", ".87778", ".6666."]); put_stamp(sm1, 9, 11, [".88.", "8778", ".66."])
    shl = blank_tile("."); put_stamp(shl, 4, 4, [".88.", "8778", ".66."]); put_stamp(shl, 10, 9, ["8.8", ".7.", "8.8"])
    decals.extend([sm1, shl])
    emit_grid(img, 4, 34, 12, decals[:12])
    emit_grid(img, 0, 35, 4, decals[12:])

    # Row 35 (4..15): Flat water & shore details (12 tiles, Steam SS 4 water rocks!)
    wr1 = blank_tile(".")
    put_stamp(wr1, 3, 5, ["..000000..", ".08888870.", "0877777770", "0777777770", "0555555550", ".00000000.", ".22222222.", "..88..88.."])
    wr2 = blank_tile(".")
    put_stamp(wr2, 5, 6, [".0000.", "088870", "077770", "055550", ".0000.", ".2222.", "..88.."])
    lp1 = blank_tile("."); put_stamp(lp1, 4, 5, ["..666..", ".67776.", "677.776", "6777776", ".65556.", "..555.."])
    lp2 = blank_tile("."); put_stamp(lp2, 5, 6, [".666.", "677.6", "67776", ".555."])
    lpb = clone_t(lp1); put_stamp(lpb, 6, 6, [".8.", "868", ".8."])
    lpb2 = clone_t(lp2); put_stamp(lpb2, 6, 7, ["88", "86"])
    w_rd1 = overlay_t(rd1, blank_tile(".")); put_stamp(w_rd1, 2, 9, ["888888"])
    w_rd2 = overlay_t(rd2, blank_tile(".")); put_stamp(w_rd2, 1, 10, ["8888"])
    ford1 = blank_tile(".")
    put_stamp(ford1, 2, 3, [".777.", "76667", ".444."]); put_stamp(ford1, 9, 9, [".777.", "76667", ".444."])
    ford2 = blank_tile(".")
    put_stamp(ford2, 5, 4, [".7777.", "766667", ".4444."]); put_stamp(ford2, 2, 11, ["767"])
    drift = blank_tile("."); put_stamp(drift, 2, 6, [".666666.", "65555556", ".88..88."])
    ripple_ring = blank_tile("."); put_stamp(ripple_ring, 4, 5, ["..888..", ".8...8.", "8..7..8", ".8...8.", "..888.."])
    emit_grid(img, 4, 35, 12, [wr1, wr2, lp1, lp2, lpb, lpb2, w_rd1, w_rd2, ford1, ford2, drift, ripple_ring])

    # ------------------------------------------------------------------
    # BAND 8B (16..23, 33..35): FOG-OF-WAR / VOID SOFT-DITHER MASK (24)
    # ------------------------------------------------------------------
    fog_q = make_sym_quads(
        outer=parse_quad([
            "........",
            ".....0.0",
            "...0.000",
            "..0.0000",
            ".0.00000",
            ".0000000",
            "0.000000",
            "00000000",
        ]),
        top=parse_quad([
            ".0.0.0.0",
            "0.000.00",
            "00000000",
            "00000000",
            "00000000",
            "00000000",
            "00000000",
            "00000000",
        ]),
        left=None,
        inner=parse_quad([
            "....0.00",
            "...0.000",
            "..0.0000",
            ".0.00000",
            ".0000000",
            "0.000000",
            "00000000",
            "00000000",
        ]),
        solid=parse_quad(["00000000"] * 8),
    )
    fog_masks = [
        E|S|SE, E|S|W|SE|SW, S|W|SW, S,       ALL^SE, ALL^SW, N|E|S|W|NW|SE, ALL,
        N|E|S|NE|SE, ALL,    N|S|W|NW|SW, N|S, ALL^NE, ALL^NW, N|E|S|W|NE|SW, 0,
        N|E|NE, N|E|W|NE|NW, N|W|NW, N,       E,      E|W,    W,             N|E|S|W,
    ]
    for i, m in enumerate(fog_masks):
        t = build_blob_tile(fog_q, m)
        if i == 7:  # solid dark explored-fog tint base (V2)
            t = blank_tile("2")
        put_tile(img, 16 + i % 8, 33 + i // 8, t)

    # ------------------------------------------------------------------
    # BAND 8C (24..31, 33..35): BOARDWALK, SANCTUM RUNES & EXTRA TILES (24)
    # ------------------------------------------------------------------
    # Row 33 (24..31): Wooden boardwalk / marsh plank path (H, V, corners, T, +, ends)
    bw_h = wood_deck_h(False, False, False, False)
    rect_t(bw_h, 0, 0, 16, 2, "."); rect_t(bw_h, 0, 14, 16, 2, ".")
    rect_t(bw_h, 0, 2, 16, 1, "3"); rect_t(bw_h, 0, 13, 16, 1, "2")
    bw_v = wood_deck_v(False, False, False, False)
    rect_t(bw_v, 0, 0, 2, 16, "."); rect_t(bw_v, 14, 0, 2, 16, ".")
    rect_t(bw_v, 2, 0, 1, 16, "3"); rect_t(bw_v, 13, 0, 1, 16, "2")
    bw_x = overlay_t(bw_h, bw_v)
    bw_c = blank_tile("."); rect_t(bw_c, 2, 2, 12, 12, "6"); rect_t(bw_c, 2, 2, 12, 1, "7"); rect_t(bw_c, 2, 13, 12, 1, "3")
    for i in (3, 12): put_px(bw_c, i, 3, "2"); put_px(bw_c, i, 12, "2")
    bw_ew = clone_t(bw_h); rect_t(bw_ew, 0, 0, 3, 16, "."); rect_t(bw_ew, 3, 2, 1, 12, "3")
    bw_ee = flip_h_t(bw_ew)
    bw_en = clone_t(bw_v); rect_t(bw_en, 0, 0, 16, 3, "."); rect_t(bw_en, 2, 3, 12, 1, "3")
    bw_es = flip_v_t(bw_en)
    emit_grid(img, 24, 33, 8, [bw_h, bw_v, bw_x, bw_c, bw_ew, bw_ee, bw_en, bw_es])

    # Row 34 (24..31): Carved ancient plaza / sanctum rune medallions (2x2 + 4 singles)
    # 2x2 circular sun/relic medallion (transparent background so it sits on any plaza!)
    # Bold carved 2x2 Radiant Sun / Relic medallion (transparent exterior!)
    med_tl = parse_tile([
        "................",
        "...........33333",
        "........33388888",
        "......3388877778",
        ".....38877777788",
        "....387773333338",
        "...3877335555538",
        "..38773558855538",
        "..38735588855538",
        ".387735588885538",
        ".387735558888533",
        "3877735555888838",
        "3877335555533338",
        "3877333333388888",
        "3878888888887777",
        "3888888888887788",
    ])
    med_tr = flip_h_t(med_tl)
    med_bl = flip_v_t(med_tl)
    med_br = flip_v_t(med_tr)
    # 4 single-tile rune / decorative plaza flagstones
    r1 = clone_t(sq := polish_slab_free(extract_bn(bn, 9, 6, {(0xfa,0xf0,0xd7):"7",(0x83,0x8c,0xad):"4"})))
    put_stamp(r1, 5, 5, ["..88..", ".8338.", "838838", "838838", ".8338.", "..88.."])
    r2 = clone_t(sq); put_stamp(r2, 4, 4, ["..3333..", ".387783.", "38733783", "37388373", "37388373", "38733783", ".387783.", "..3333.."])
    r3 = blank_tile("."); put_stamp(r3, 2, 2, ["..88888888..", ".8333333338.", "837777777738", "837333333738", "837388883738", "837383383738", "837383383738", "837388883738", "837333333738", "837777777738", ".8333333338.", "..88888888.."])
    r4 = blank_tile("7")
    for y in range(1, 15):
        for x in range(1, 15):
            if (x // 7 + y // 7) % 2 == 0:
                r4[y][x] = "6"
    for i in range(16):
        r4[0][i] = "3"; r4[15][i] = "3"; r4[i][0] = "3"; r4[i][15] = "3"
    emit_grid(img, 24, 34, 2, [med_tl, med_tr, med_bl, med_br])
    # 4 boardwalk L-corners (TL, TR, BL, BR) with crisp corner deck & planks
    bw_tl = blank_tile(".")
    rect_t(bw_tl, 2, 2, 11, 11, "6")  # corner landing pad
    rect_t(bw_tl, 3, 3, 9, 1, "7")
    for x in (4, 11): put_px(bw_tl, x, 4, "3"); put_px(bw_tl, x, 11, "3")
    rect_t(bw_tl, 13, 2, 3, 11, "6"); rect_t(bw_tl, 13, 3, 1, 9, "3")  # east arm
    rect_t(bw_tl, 2, 13, 11, 3, "6"); rect_t(bw_tl, 3, 13, 9, 1, "3")  # south arm
    rect_t(bw_tl, 2, 2, 14, 1, "3"); rect_t(bw_tl, 2, 2, 1, 14, "3")
    rect_t(bw_tl, 13, 13, 3, 1, "2"); rect_t(bw_tl, 13, 13, 1, 3, "2")
    emit_grid(img, 26, 34, 2, [bw_tl, flip_h_t(bw_tl), flip_v_t(bw_tl), flip_v_t(flip_h_t(bw_tl))])
    emit_grid(img, 28, 34, 4, [r1, r2, r3, r4])

    # Row 35 (28..31): 4 utility/reference base tiles (moss blotch, scorch mark, puddle pool, 1-tile stone drain/grate)
    mb = blank_tile("."); put_stamp(mb, 3, 4, ["..6.6...", ".67766..", "6777766.", ".67766..", "..555..."])
    sc = blank_tile("."); put_stamp(sc, 3, 4, ["..2.2...", ".21122..", "2100112.", ".21112..", "..222..."])
    gr = blank_tile("4")
    rect_t(gr, 0, 0, 16, 1, "0"); rect_t(gr, 0, 15, 16, 1, "0"); rect_t(gr, 0, 0, 1, 16, "0"); rect_t(gr, 15, 0, 1, 16, "0")
    rect_t(gr, 1, 1, 14, 14, "6")
    for x in (3, 6, 9, 12):
        rect_t(gr, x, 3, 2, 10, "1")
    w_white = blank_tile("8")
    emit_grid(img, 28, 35, 4, [mb, sc, gr, w_white])


def polish_slab_free(t: Tile) -> Tile:
    out = clone_t(t)
    for y in range(1, TILE):
        for x in range(TILE):
            if out[y][x] == "7" and out[y - 1][x] == ".":
                out[y][x] = "8"
    return out


def validate_blobs(blobs: dict[str, dict[int, Tile]]) -> None:
    """Verify every solid 255 tile is fully opaque and all 47 masks exist."""
    for name, table in blobs.items():
        assert len(table) == 47, f"{name}: expected 47 blob tiles, got {len(table)}"
        full = table[ALL]
        for y in range(TILE):
            for x in range(TILE):
                assert full[y][x] != ".", f"{name}: solid tile has hole at ({x},{y})"
        # Check horizontal interior joins (connected E/W edges share identical opacity)
        for m in table:
            if (m & (N | S | E | NE | SE)) == (N | S | E | NE | SE):
                assert all(table[m][y][15] != "." for y in range(TILE)), f"{name}: broken east edge on {m}"
            if (m & (N | S | W | NW | SW)) == (N | S | W | NW | SW):
                assert all(table[m][y][0] != "." for y in range(TILE)), f"{name}: broken west edge on {m}"
            if (m & (E | W | N | NE | NW)) == (E | W | N | NE | NW):
                assert all(table[m][0][x] != "." for x in range(TILE)), f"{name}: broken north edge on {m}"
            if (m & (E | W | S | SE | SW)) == (E | W | S | SE | SW):
                assert all(table[m][15][x] != "." for x in range(TILE)), f"{name}: broken south edge on {m}"


def validate(img: Image.Image) -> None:
    assert img.size == (WIDTH, HEIGHT), f"Bad size: {img.size}"
    assert img.mode == "RGBA", f"Bad mode: {img.mode}"

    # Verify canonical 47-tile blob table covers every valid 8-neighbor mask once.
    expected = set()
    for m in range(256):
        if (m & NE) and not ((m & N) and (m & E)): continue
        if (m & SE) and not ((m & S) and (m & E)): continue
        if (m & SW) and not ((m & S) and (m & W)): continue
        if (m & NW) and not ((m & N) and (m & W)): continue
        expected.add(m)
    assert len(expected) == 47
    present = [m for row in BLOB_47 for m in row if m is not None]
    assert len(present) == 47 and set(present) == expected, f"Blob table mismatch: {len(present)}"

    # Verify every pixel is strictly grayscale (R == G == B), binary alpha {0, 255},
    # transparent pixels normalized to (0,0,0,0), and values lie on MASTER_RAMP.
    px = img.load()
    used: set[int] = set()
    opaque = 0
    for y in range(HEIGHT):
        for x in range(WIDTH):
            r, gr, b, a = px[x, y]
            assert a in (0, 255), f"Semi-transparent pixel at ({x},{y}): a={a}"
            if a == 0:
                assert (r, gr, b) == (0, 0, 0), f"Dirty transparent pixel at ({x},{y})"
            else:
                assert r == gr == b, f"Non-grayscale pixel at ({x},{y}): {(r, gr, b)}"
                assert r in RAMP_SET, f"Off-ramp gray value {r} at ({x},{y})"
                used.add(r)
                opaque += 1
    assert used == RAMP_SET, f"Unused ramp levels: {sorted(RAMP_SET - used)}"
    print(f"Validated {OUTPUT.name}: {WIDTH}x{HEIGHT} ({COLS}x{ROWS} tiles), "
          f"{len(used)} exact grayscale levels {sorted(used)}, {opaque} opaque px")


def main() -> None:
    with Image.open(BASIC_NATURE) as src:
        bn = src.convert("RGBA")
    img = Image.new("RGBA", (WIDTH, HEIGHT), CLEAR)
    blobs = build_ground_and_water(img, bn)
    build_cliffs_and_structures(img, bn)
    validate_blobs(blobs)
    validate(img)
    OUTPUT.parent.mkdir(parents=True, exist_ok=True)
    img.save(OUTPUT, format="PNG", optimize=True)
    print(f"Wrote {OUTPUT} ({OUTPUT.stat().st_size} bytes)")


if __name__ == "__main__":
    main()

