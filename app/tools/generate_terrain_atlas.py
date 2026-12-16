#!/usr/bin/env python3
"""Build the neutral, 16px terrain atlas. Requires Pillow >= 9.1."""

from __future__ import annotations

import argparse
import hashlib
import json
import random
from pathlib import Path

from PIL import Image, ImageChops, ImageDraw

APP = Path(__file__).resolve().parents[1]
SOURCE = APP / "assets/arclands/Tiles/basic_nature.png"
OUTPUT = APP / "assets/terrain"
SIZE, COLUMNS = 16, 32
GRAYS = (24, 40, 60, 84, 108, 132, 156, 180, 204, 228, 244)
SURFACES = (
    "grass", "meadow", "dirt", "sand", "cobble", "stone", "gravel",
    "mud", "snow", "ice", "water", "corrupted", "ash", "lava",
)
DIRECTIONS = ("north", "east", "south", "west")


def gray(value: int, alpha: int = 255) -> tuple[int, int, int, int]:
    value = min(GRAYS, key=lambda v: abs(v - value))
    return value, value, value, alpha


def normalized_mask(mask: int) -> int:
    for corner, a, b in ((2, 1, 4), (8, 4, 16), (32, 16, 64), (128, 64, 1)):
        if not (mask & a and mask & b):
            mask &= ~corner
    return mask


BLOB_MASKS = tuple(m for m in range(256) if normalized_mask(m) == m)


def blob_alpha(mask: int) -> Image.Image:
    """Quarter-tile construction keeps opposite connected edges identical."""
    alpha = Image.new("L", (SIZE, SIZE))
    for y in range(SIZE):
        for x in range(SIZE):
            west, north = x < 8, y < 8
            u, v = (x if west else 15 - x), (y if north else 15 - y)
            horizontal = bool(mask & (64 if west else 4))
            vertical = bool(mask & (1 if north else 16))
            diagonal = bool(mask & ((128 if west else 2) if north else (32 if west else 8)))
            if horizontal and vertical:
                inside = diagonal or u * u + v * v >= 9
            elif horizontal:
                inside = v >= 3
            elif vertical:
                inside = u >= 3
            else:
                inside = u >= 3 and v >= 3 and (u - 6) ** 2 + (v - 6) ** 2 <= 16
            if inside:
                alpha.putpixel((x, y), 255)
    return alpha


def source_gray(image: Image.Image, center: int = 156) -> Image.Image:
    luminance = image.convert("L")
    dominant = max(luminance.getcolors(256), key=lambda item: item[0])[1]
    result = Image.new("RGBA", image.size)
    for y in range(image.height):
        for x in range(image.width):
            result.putpixel((x, y), gray(center + (luminance.getpixel((x, y)) - dominant) * 2))
    return result


def texture(name: str, variant: int, source: Image.Image) -> Image.Image:
    rng = random.Random(1709 + SURFACES.index(name) * 1021 + variant * 67)
    bases = (156, 180, 132, 204, 156, 132, 156, 108, 228, 204, 108, 108, 84, 84)
    base = bases[SURFACES.index(name)]
    tile = Image.new("RGBA", (16, 16), gray(base))
    if name in ("grass", "meadow", "corrupted"):
        column = {"grass": 4, "meadow": 0, "corrupted": 8}[name] + variant % 4
        tile = source_gray(source.crop((column * 16, (3 + variant // 4 % 2) * 16,
                                        (column + 1) * 16, (4 + variant // 4 % 2) * 16)), base)
    d = ImageDraw.Draw(tile)
    if name in ("dirt", "sand", "mud", "gravel", "ash"):
        for _ in range(10 if name == "gravel" else 5):
            x, y = rng.randrange(1, 14), rng.randrange(1, 14)
            d.line((x, y, x + (2 if name == "sand" else 1), y), fill=gray(base - 24))
            if name == "gravel":
                d.point((x, y - 1), fill=gray(base + 24))
        if name == "mud":
            d.line((2, 10, 6, 10), fill=gray(84))
            d.line((3, 11, 7, 11), fill=gray(132))
    elif name in ("cobble", "stone"):
        for row in range(4):
            for col in range(3):
                x, y = col * 7 - 3 + (row % 2) * 3, row * 5 - 2
                d.rounded_rectangle((x, y, x + 5, y + 3), radius=1, fill=gray(108), outline=gray(60))
                d.line((x + 1, y, x + 4, y), fill=gray(180 if name == "cobble" else 156))
                if rng.random() > .55:
                    d.point((x + 2, y + 1), fill=gray(132))
    elif name == "snow":
        for _ in range(4):
            x, y = rng.randrange(2, 13), rng.randrange(2, 13)
            d.line((x, y, x + 2, y), fill=gray(204))
            d.point((x + 2, y - 1), fill=gray(244))
    elif name == "ice":
        d.line(((0, 4), (4, 4), (6, 6), (9, 6), (11, 8), (15, 8)), fill=gray(156))
        d.line(((6, 6), (6, 10), (9, 13), (9, 15)), fill=gray(180))
        d.line((1, 2, 5, 2), fill=gray(244))
    elif name == "water":
        for j in range(3):
            x, y = (j * 7 + variant * 3) % 13, (j * 5 + variant) % 14 + 1
            d.line((x, y, min(15, x + 3), y), fill=gray(156))
            d.point((min(15, x + 4), y - 1), fill=gray(132))
    elif name == "lava":
        d.line(((0, 4), (4, 4), (6, 7), (10, 7), (12, 11), (15, 11)), fill=gray(180), width=3)
        d.line(((0, 4), (4, 4), (6, 7), (10, 7), (12, 11), (15, 11)), fill=gray(244))
        d.line(((6, 7), (4, 11), (4, 15)), fill=gray(204))
    if name in ("grass", "meadow", "corrupted", "ice", "lava"):
        tile = ImageChops.offset(tile, variant // 8 * 3, variant // 8 * 5)
        ImageDraw.Draw(tile).point((2 + variant * 7 % 11, 2 + variant * 3 % 11), fill=gray(base - 24))
    # A common edge color prevents accidental seams between fill variants.
    for p in range(16):
        for xy in ((p, 0), (p, 15), (0, p), (15, p)):
            tile.putpixel(xy, gray(base))
    return tile


def surface_tile(name: str, mask: int, source: Image.Image, variant: int = 0) -> Image.Image:
    tile = texture(name, variant, source)
    alpha = blob_alpha(mask)
    # Do not outline connected tile edges, only the visible material boundary.
    p = alpha.load()
    for y in range(16):
        for x in range(16):
            if p[x, y] and any(0 <= x + dx < 16 and 0 <= y + dy < 16 and not p[x + dx, y + dy]
                                for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1))):
                value = tile.getpixel((x, y))[0]
                if name in ("water", "ice", "snow"):
                    value += 48
                elif name in ("dirt", "sand", "mud", "ash"):
                    value -= 24
                else:
                    value += 24
                tile.putpixel((x, y), gray(value))
    tile.putalpha(alpha)
    return tile


def cliff_tile(style: str, mask: int, source: Image.Image) -> Image.Image:
    base = {"rock": "grass", "earth": "dirt", "mesa": "sand", "frozen": "snow"}[style]
    tile = surface_tile(base, mask, source)
    alpha = tile.getchannel("A")
    for y in range(16):
        for x in range(16):
            if not alpha.getpixel((x, y)):
                continue
            near = any(0 <= x + dx < 16 and 0 <= y + dy < 16 and not alpha.getpixel((x + dx, y + dy))
                       for dx, dy in ((-1, 0), (1, 0), (0, -1), (0, 1), (0, 2)))
            if near:
                tile.putpixel((x, y), gray(40 if y >= 8 else 84))
    return tile


def wall_tile(style: str, variant: int, source: Image.Image) -> Image.Image:
    col, row = variant % 3, 8 if variant < 3 else 9
    tile = source_gray(source.crop((col * 16, row * 16, col * 16 + 16, row * 16 + 16)), 108)
    d = ImageDraw.Draw(tile)
    if style == "mesa":
        for y in (4, 10):
            d.line((0, y, 15, y), fill=gray(180), width=2)
            d.line((0, y + 2, 15, y + 2), fill=gray(84))
    elif style == "earth":
        d.line(((3, 0), (4, 4), (2, 8), (2, 11)), fill=gray(40))
        d.line(((11, 0), (10, 5), (12, 7)), fill=gray(60))
    elif style == "frozen":
        d.polygon(((2, 0), (6, 0), (4, 10)), fill=gray(228))
        d.polygon(((10, 0), (14, 0), (12, 13)), fill=gray(204))
    if variant % 3 == 0:
        d.line((0, 0, 0, 15), fill=gray(24), width=2)
    elif variant % 3 == 2:
        d.line((15, 0, 15, 15), fill=gray(24), width=2)
    if 6 <= variant <= 8:
        d.line((0, 14, 15, 14), fill=gray(60))
        d.line((0, 15, 15, 15), fill=gray(40))
    if variant >= 9:
        x = 3 + variant % 8
        d.line(((x, 3), (x - 1, 6), (x + 1, 8), (x, 12)), fill=gray(40))
    return tile


def ramp_tile(material: str, direction: int, position: int, source: Image.Image) -> Image.Image:
    tile = texture({"earth": "dirt", "stone": "stone", "stairs": "cobble", "snow": "snow"}[material], 0, source)
    d = ImageDraw.Draw(tile)
    for y in range(3, 15, 4):
        d.line((2, y, 13, y), fill=gray(84 if material != "snow" else 180))
        d.line((2, y + 1, 13, y + 1), fill=gray(180 if material != "snow" else 244))
    if position in (0, 1):
        d.line((0, 0, 0, 15), fill=gray(40), width=2)
        d.line((2, 0, 2, 15), fill=gray(180))
    if position in (0, 3):
        d.line((15, 0, 15, 15), fill=gray(40), width=2)
    return tile.rotate(-90 * direction)


def connection_tile(material: str, mask: int, source: Image.Image) -> Image.Image:
    tile = texture({"path": "dirt", "road": "cobble", "bridge": "dirt", "ford": "gravel"}[material], 0, source)
    alpha = Image.new("L", (16, 16))
    d = ImageDraw.Draw(alpha)
    d.rounded_rectangle((3, 3, 12, 12), radius=3, fill=255)
    for bit, box in ((1, (3, 0, 12, 8)), (2, (8, 3, 15, 12)), (4, (3, 8, 12, 15)), (8, (0, 3, 8, 12))):
        if mask & bit:
            d.rectangle(box, fill=255)
    if material == "bridge":
        d = ImageDraw.Draw(tile)
        vertical = bool(mask & 5) or not mask
        for n in range(0, 16, 4):
            d.line((0, n, 15, n) if vertical else (n, 0, n, 15), fill=gray(40))
            d.line((0, n + 1, 15, n + 1) if vertical else (n + 1, 0, n + 1, 15), fill=gray(204))
        for n in (3, 12):
            d.line((n, 0, n, 15) if vertical else (0, n, 15, n), fill=gray(60))
    tile.putalpha(alpha)
    return tile


def effect_tile(kind: str, frame: int) -> Image.Image:
    tile = Image.new("RGBA", (16, 16))
    d = ImageDraw.Draw(tile)
    phase = frame % 4
    if kind == "ripple":
        r = 2 + frame // 2
        d.arc((7 - r, 8 - r // 2, 8 + r, 9 + r // 2), 10, 165, fill=gray(228))
        d.arc((7 - r, 8 - r // 2, 8 + r, 9 + r // 2), 195, 340, fill=gray(180))
    elif kind in ("foam_edge", "foam_corner", "shore_sparkle"):
        for x in range(16):
            y = (x // 3 + phase) % 2 + (3 if kind == "foam_edge" else 6)
            if kind == "foam_corner":
                y = min(15, 14 - x // 2 + phase % 2)
            if kind != "shore_sparkle" or (x + frame) % 4 < 2:
                d.point((x, y), fill=gray(244))
                d.point((x, y + 1), fill=gray(180))
    elif kind in ("waterfall_lip", "waterfall_body", "rapid"):
        d.rectangle((2, 0, 13, 15), fill=gray(132))
        for x in (3, 6, 9, 12):
            y = (x * 3 + frame * 2) % 16
            for offset in range(6):
                d.point((x, (y + offset) % 16), fill=gray(228 if x % 2 else 180))
        if kind == "waterfall_lip":
            d.line((2, 2, 13, 2), fill=gray(244), width=2)
        if kind == "rapid":
            tile = tile.rotate(90)
    else:
        d.arc((1, 4, 14, 13), 0, 180, fill=gray(244), width=2)
        for x in (3, 7, 12):
            y = 2 + (x + frame) % 4
            d.point((x, y), fill=gray(228))
            d.line((x - 1, y + 5, x + 1, y + 5), fill=gray(204))
    return tile


def detail_tile(kind: str, variant: int) -> Image.Image:
    tile = Image.new("RGBA", (16, 16))
    d = ImageDraw.Draw(tile)
    rng = random.Random(911 + variant * 31)
    if kind in ("grass_tuft", "reeds"):
        for i in range(3 + variant % 3):
            x, y = 3 + i * 2, 11 - rng.randrange(3)
            top = y - (5 if kind == "reeds" else 3)
            d.line(((x - 1, top), (x, top + 2), (x, y)), fill=gray(84))
            d.point((x - 1, top), fill=gray(180))
            if kind == "reeds":
                d.line((x - 1, top - 2, x - 1, top), fill=gray(40))
    elif kind in ("flowers", "pebbles"):
        for _ in range(3 + variant % 3):
            x, y = rng.randrange(2, 13), rng.randrange(3, 13)
            d.rectangle((x - 1, y, x + 1, y + 1), fill=gray(84))
            d.line((x - 1, y - 1, x, y - 1), fill=gray(228 if kind == "flowers" else 180))
            d.point((x, y), fill=gray(132))
    elif kind == "cracks":
        x = 4 + variant % 5
        d.line(((x, 1), (x + 2, 4), (x, 7), (x + 3, 10), (x + 2, 14)), fill=gray(60))
        d.line(((x, 7), (x - 3, 9), (x - 4, 12)), fill=gray(84))
    elif kind in ("puddle", "snow_drift"):
        d.ellipse((2, 5, 13, 11 + variant % 3), fill=gray(108 if kind == "puddle" else 204))
        d.line((4, 6, 10, 6), fill=gray(180 if kind == "puddle" else 244))
        d.line((6, 9, 12, 9), fill=gray(132 if kind == "puddle" else 228))
    else:
        d.ellipse((3, 4, 12, 12), fill=gray(40))
        for _ in range(8):
            d.point((rng.randrange(2, 14), rng.randrange(2, 14)), fill=gray(60))
    return tile


def build() -> tuple[Image.Image, dict]:
    source = Image.open(SOURCE).convert("RGBA")
    atlas = Image.new("RGBA", (512, 704))
    tiles, groups = [], []

    def group(name: str, label: str, category: str) -> None:
        groups.append({"id": name, "label": label, "category": category, "start": len(tiles), "count": 64})

    def add(tile: Image.Image, name: str, role: str, **extra) -> None:
        index = len(tiles)
        x, y = index % COLUMNS * SIZE, index // COLUMNS * SIZE
        atlas.paste(tile, (x, y))
        tiles.append({"id": name, "index": index, "group": groups[-1]["id"],
                      "x": x, "y": y, "role": role, **extra})

    for name in SURFACES:
        group(name, name.title(), "ground" if name not in ("water", "ice", "lava") else "water")
        for mask in BLOB_MASKS:
            add(surface_tile(name, mask, source), f"{name}.blob.{mask:02x}", "blob", mask=mask)
        for variant in range(17):
            add(texture(name, variant + 1, source), f"{name}.fill.{variant:02}", "fill", variant=variant)
    for style in ("rock", "earth", "mesa", "frozen"):
        name = f"cliff_{style}"
        group(name, f"{style.title()} cliffs", "cliffs")
        for mask in BLOB_MASKS:
            add(cliff_tile(style, mask, source), f"{name}.rim.{mask:02x}", "rim", mask=mask)
        for variant in range(17):
            add(wall_tile(style, variant, source), f"{name}.face.{variant:02}", "face", variant=variant)
    group("ramps", "Ramps & stairs", "ramps")
    for material in ("earth", "stone", "stairs", "snow"):
        for direction, facing in enumerate(DIRECTIONS):
            for position, label in enumerate(("single", "left", "center", "right")):
                add(ramp_tile(material, direction, position, source),
                    f"ramp.{material}.{facing}.{label}", "ramp", direction=facing, position=label, material=material)
    group("connections", "Paths & crossings", "paths")
    for material in ("path", "road", "bridge", "ford"):
        for mask in range(16):
            add(connection_tile(material, mask, source), f"{material}.connect.{mask:x}", "connection", mask=mask, material=material)
    group("water_fx", "Water & waterfalls", "water")
    effects = ("ripple", "foam_edge", "foam_corner", "waterfall_lip", "waterfall_body", "waterfall_foot", "rapid", "shore_sparkle")
    for effect in effects:
        for frame in range(8):
            add(effect_tile(effect, frame), f"fx.{effect}.{frame}", "animation", animation=effect, frame=frame)
    group("details", "Ground details", "details")
    for kind in ("grass_tuft", "flowers", "pebbles", "cracks", "puddle", "snow_drift", "reeds", "scorch"):
        for variant in range(8):
            add(detail_tile(kind, variant), f"detail.{kind}.{variant}", "detail", variant=variant)
    metadata = {
        "version": 1, "image": "terrain_grayscale.png", "width": atlas.width, "height": atlas.height,
        "tileSize": SIZE, "columns": COLUMNS, "rows": 44, "tileCount": len(tiles), "padding": 0,
        "grays": list(GRAYS), "alpha": [0, 255], "sampling": "nearest", "animationFps": 8,
        "blobBits": {"N": 1, "NE": 2, "E": 4, "SE": 8, "S": 16, "SW": 32, "W": 64, "NW": 128},
        "connectionBits": {"N": 1, "E": 2, "S": 4, "W": 8},
        "blobMasks": list(BLOB_MASKS), "groups": groups, "tiles": tiles,
        "source": {"file": "../arclands/Tiles/basic_nature.png", "author": "Jon Keller",
                   "license": "CC-BY-4.0", "sha256": hashlib.sha256(SOURCE.read_bytes()).hexdigest(),
                   "url": "https://jonkeller.itch.io/arclands-asset-pack-i"},
        "reference": "https://store.steampowered.com/app/1462160/Arclands/",
    }
    assert len(BLOB_MASKS) == 47 and len(tiles) == 1408
    return atlas, metadata


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true", help="Verify checked-in outputs without writing them")
    args = parser.parse_args()
    atlas, metadata = build()
    manifest = json.dumps(metadata, indent=2) + "\n"
    if args.check:
        with Image.open(OUTPUT / metadata["image"]) as saved:
            assert saved.mode == "RGBA" and saved.size == atlas.size
            assert saved.tobytes() == atlas.tobytes(), "Atlas differs from the reproducible source"
        assert (OUTPUT / "terrain_grayscale.json").read_text() == manifest, "Manifest differs"
        print("Terrain atlas is reproducible: 1,408 tiles, 22 groups, 47 blob masks per surface")
        return
    OUTPUT.mkdir(parents=True, exist_ok=True)
    atlas.save(OUTPUT / metadata["image"], optimize=True)
    (OUTPUT / "terrain_grayscale.json").write_text(manifest)
    print(f"Created {OUTPUT / metadata['image']}: {atlas.size}, {len(metadata['tiles'])} tiles")


if __name__ == "__main__":
    main()