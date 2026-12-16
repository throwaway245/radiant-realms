#!/usr/bin/env python3
"""Paint the campaign world map (a torn paper sheet) and the wooden table behind it.

Usage: python3 app/tools/generate_campaign_map.py

The paper is painted at half the logical world size used by WorldMap in
app/include/radiant/main_menu.hpp: every art pixel is drawn 2x2 logical pixels,
so the 1240x715 art spans a 2480x1430 world. NODES mirrors the campaign marker
positions (logical coordinates divided by two) so the terrain stays clear of
them. Keep both lists in sync when the campaign route changes.
"""

import math
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parents[1]
MAP_OUT = ROOT / "assets" / "menu" / "world_map.png"
TABLE_OUT = ROOT / "assets" / "menu" / "table_wood.png"

W, H = 1240, 715
CENTER = (640.0, 360.0)
RADII = (620.0, 330.0)

# Campaign markers in art pixels (WorldMap::Levels / 2).
NODES = [(150, 505), (260, 450), (350, 360), (345, 530), (460, 445), (540, 340), (645, 300),
         (565, 530), (710, 410), (800, 310), (800, 520), (900, 415), (1005, 450), (1110, 380)]


def rgba(hex_color):
    return tuple(int(hex_color[i:i + 2], 16) for i in (0, 2, 4)) + (255,)


# Arc Lands palette only; the runtime snaps every loaded colour to it anyway.
INK = rgba("20212a")
DARK_INK = rgba("14181e")
PARCH = rgba("faf0d7")
PARCH_STAIN = rgba("f8ceaf")
BURNT = rgba("ca8d4c")
BROWN = rgba("69432f")
ROOF = rgba("a86756")
ROOF_DARK = rgba("7c2935")
WALL = rgba("faf0d7")
GRASS = rgba("6fa14a")
GRASS_LIGHT = rgba("91cc6a")
GRASS_DARK = rgba("4c9046")
OLIVE = rgba("909436")
FOREST_DARK = rgba("31523a")
SAND = rgba("f8ceaf")
SEA_PALETTE = np.array([rgba("87d8dc"), rgba("47b7c7"), rgba("2c7cdd"), rgba("2b74b9"), rgba("22598f")],
                       dtype=np.uint8)
RIVER = rgba("47b7c7")
ROCK_LIGHT = rgba("b2c7d1")
ROCK = rgba("848492")
ROCK_DARK = rgba("3a4758")
SNOW = rgba("e8e8e4")
RED = rgba("e0513e")

rng = np.random.default_rng(7351)
yy, xx = np.mgrid[0:H, 0:W]


def value_noise(cell):
    grid = rng.random((H // cell + 2, W // cell + 2))
    fy_all = np.arange(H) / cell
    fx_all = np.arange(W) / cell
    y0 = fy_all.astype(int)
    x0 = fx_all.astype(int)
    fy = fy_all - y0
    fx = fx_all - x0
    fy = fy * fy * (3 - 2 * fy)
    fx = fx * fx * (3 - 2 * fx)
    g00 = grid[np.ix_(y0, x0)]
    g01 = grid[np.ix_(y0, x0 + 1)]
    g10 = grid[np.ix_(y0 + 1, x0)]
    g11 = grid[np.ix_(y0 + 1, x0 + 1)]
    top = g00 + (g01 - g00) * fx[None, :]
    bottom = g10 + (g11 - g10) * fx[None, :]
    return top + (bottom - top) * fy[:, None]


def fbm(base, octaves=4):
    total = np.zeros((H, W))
    amp, norm = 1.0, 0.0
    for octave in range(octaves):
        total += amp * value_noise(max(2, base >> octave))
        norm += amp
        amp *= .5
    total /= norm
    return (total - total.min()) / (total.max() - total.min())


def erode(mask):
    e = mask.copy()
    e[1:, :] &= mask[:-1, :]
    e[:-1, :] &= mask[1:, :]
    e[:, 1:] &= mask[:, :-1]
    e[:, :-1] &= mask[:, 1:]
    return e


def torn(n, amp):
    smooth = np.convolve(rng.random(n), np.ones(9) / 9, mode="same")
    smooth = (smooth - smooth.min()) / np.ptp(smooth)
    return np.round((0.7 * smooth + 0.3 * rng.random(n)) * amp).astype(int)


# ---- Continent: an irregular ellipse that stays inside the sheet, with coast noise.
dist = np.sqrt(((xx - CENTER[0]) / RADII[0]) ** 2 + ((yy - CENTER[1]) / RADII[1]) ** 2)
coast = 0.9 - (dist + 0.36 * (fbm(160) - 0.5))
for nx, ny in NODES:
    near_node = (xx - nx) ** 2 + (yy - ny) ** 2 < 55 ** 2
    coast = np.where(near_node, np.maximum(coast, 0.06), coast)
cv = coast
land = cv > 0
node_near = np.zeros((H, W), dtype=bool)
for nx, ny in NODES:
    node_near |= (xx - nx) ** 2 + (yy - ny) ** 2 < 32 ** 2

# ---- Torn paper sheet: deckled outer edge, slightly inset painted map.
top = 8 + torn(W, 5)
bottom = H - 9 - torn(W, 5)
left = 8 + torn(H, 5)
right = W - 9 - torn(H, 5)
outer = (yy >= top[xx]) & (yy <= bottom[xx]) & (xx >= left[yy]) & (xx <= right[yy])
it, ib, il, ir = torn(W, 3), torn(W, 3), torn(H, 3), torn(H, 3)
inner = ((yy >= top[xx] + 10 + it[xx]) & (yy <= bottom[xx] - 10 - ib[xx]) &
         (xx >= left[yy] + 10 + il[yy]) & (xx <= right[yy] - 10 - ir[yy]))

img = np.zeros((H, W, 4), dtype=np.uint8)
img[:] = PARCH
img[fbm(60) > .72] = PARCH_STAIN
shadow_src = np.zeros_like(outer)
shadow_src[5:, 4:] = outer[:-5, :-4]
shadow = shadow_src & ~outer
img[~outer & ~shadow] = (0, 0, 0, 0)
img[shadow] = (DARK_INK[0], DARK_INK[1], DARK_INK[2], 150)
edge1 = outer & ~erode(outer)
edge2 = erode(outer) & ~erode(erode(outer))
img[outer & edge1] = BROWN
img[edge2] = BURNT
img[edge1 & outer] = BROWN

# ---- Sea and land inside the painted sheet.
tier = np.zeros((H, W), dtype=np.uint8)
tier[cv <= -.04] = 1
tier[cv <= -.12] = 2
tier[cv <= -.24] = 3
tier[cv <= -.36] = 4
sea_mask = inner & ~land
img[sea_mask] = SEA_PALETTE[tier[sea_mask]]

n_colour = fbm(70)
n_dry = fbm(110)
n_forest = fbm(56)
land_in = inner & land
img[land_in] = GRASS
img[land_in & (n_colour > .62)] = GRASS_LIGHT
img[land_in & (n_colour < .32)] = GRASS_DARK
img[land_in & (n_dry > .7)] = OLIVE
img[inner & land & (cv < .035)] = SAND

im = Image.fromarray(img, "RGBA")
draw = ImageDraw.Draw(im)


def trace_river(start):
    x, y = start
    angle = math.atan2(y - CENTER[1], x - CENTER[0])
    points = [(x, y)]
    for _ in range(900):
        angle += rng.normal(0, .1)
        x += 1.6 * math.cos(angle)
        y += 1.6 * math.sin(angle)
        ix, iy = int(x), int(y)
        if not (0 <= ix < W and 0 <= iy < H) or cv[iy, ix] < -.02 or not inner[iy, ix]:
            break
        points.append((x, y))
    return points


for start in [(760, 175), (240, 250), (960, 560), (470, 600), (930, 250)]:
    if cv[start[1], start[0]] > .05:
        path = trace_river(start)
        if len(path) > 3:
            draw.line(path, fill=RIVER, width=2)

for cx, cy in [(430, 220), (880, 470), (230, 520)]:
    if cv[cy, cx] > .1 and not node_near[cy, cx]:
        draw.ellipse((cx - 8, cy - 4, cx + 8, cy + 4), fill=RIVER, outline=rgba("2b74b9"))


def mountain(cx, cy, s):
    w = int(12 + 8 * s)
    h = int(9 + 9 * s)
    left_pt, right_pt, peak = (cx - w / 2, cy), (cx + w / 2, cy), (cx, cy - h)
    draw.polygon([left_pt, peak, (cx, cy)], fill=ROCK_LIGHT)
    draw.polygon([peak, right_pt, (cx, cy)], fill=ROCK_DARK)
    if h > 15:
        draw.polygon([(cx - w * .14, cy - h * .6), peak, (cx + w * .14, cy - h * .6)], fill=SNOW)
    draw.line([left_pt, peak, right_pt], fill=INK)
    draw.line([left_pt, right_pt], fill=INK)


mountain_anchors = [(820, 150), (890, 200), (760, 205), (930, 130), (1000, 260), (560, 190),
                    (260, 215), (330, 250), (190, 300)]
peaks = []
for ax, ay in mountain_anchors:
    for _ in range(int(rng.integers(3, 6))):
        px = ax + int(rng.integers(-26, 27))
        py = ay + int(rng.integers(-10, 11))
        if 0 <= px < W and 0 <= py < H and cv[py, px] > .03 and not node_near[py, px]:
            peaks.append((px, py, float(rng.uniform(.8, 1.5))))
for px, py, s in sorted(peaks, key=lambda p: p[1]):
    mountain(px, py, s)

# Forest clusters.
cand_x = rng.integers(10, W - 10, 9000)
cand_y = rng.integers(10, H - 10, 9000)
ok = inner[cand_y, cand_x] & (cv[cand_y, cand_x] > .07) & (n_forest[cand_y, cand_x] > .56) & \
    ~node_near[cand_y, cand_x]
trees = sorted(zip(cand_y[ok][:650], cand_x[ok][:650]))
for ty, tx in trees:
    r = int(rng.integers(3, 6))
    x, y = int(tx), int(ty)
    draw.ellipse((x - r - 1, y - 2 * r - 1, x + r + 1, y + 1), fill=INK)
    draw.ellipse((x - r, y - 2 * r, x + r, y), fill=GRASS_DARK)
    draw.point((x - r + 2, y - 2 * r + 2), fill=GRASS_LIGHT)
    draw.point((x - r + 3, y - 2 * r + 2), fill=GRASS_LIGHT)
    draw.point((x - r + 2, y - 2 * r + 3), fill=FOREST_DARK)
    draw.line([(x, y), (x, y + 2)], fill=BROWN)


def house(x, y):
    draw.polygon([(x - 4, y), (x, y - 4), (x + 4, y)], fill=ROOF, outline=INK)
    draw.rectangle((x - 3, y, x + 3, y + 3), fill=WALL, outline=INK)
    draw.rectangle((x - 1, y + 1, x, y + 3), fill=BROWN)


village_candidates = np.argwhere(inner & (cv > .08) & ~node_near)
for index in rng.choice(len(village_candidates), size=9, replace=False):
    vy, vx = village_candidates[index]
    for dx, dy in [(0, 0), (9, 3), (-7, 5)][: int(rng.integers(1, 4))]:
        house(int(vx) + dx, int(vy) + dy)

# Compass rose set on the sea, lower right.
cx, cy = 1085, 600
draw.ellipse((cx - 36, cy - 36, cx + 36, cy + 36), fill=PARCH, outline=INK, width=2)
for dx, dy in [(-1, -1), (1, -1), (1, 1), (-1, 1)]:
    draw.polygon([(cx + dx * 15, cy + dy * 15), (cx, cy), (cx + dx * 0, cy + dy * 0)], fill=ROCK)
draw.polygon([(cx, cy - 30), (cx - 7, cy), (cx + 7, cy)], fill=RED, outline=INK)
draw.polygon([(cx, cy + 30), (cx - 7, cy), (cx + 7, cy)], fill=ROOF_DARK, outline=INK)
draw.polygon([(cx + 30, cy), (cx, cy - 7), (cx, cy + 7)], fill=ROCK_DARK, outline=INK)
draw.polygon([(cx - 30, cy), (cx, cy - 7), (cx, cy + 7)], fill=ROOF, outline=INK)
draw.ellipse((cx - 2, cy - 2, cx + 2, cy + 2), fill=INK)

# Torn-paper frame: dark inner map border.
final = np.array(im)
inner_edge = inner & ~erode(inner)
final[inner_edge] = BROWN
Image.fromarray(final, "RGBA").save(MAP_OUT, optimize=True)


def paint_table():
    t = np.zeros((64, 64, 4), dtype=np.uint8)
    planks = [rgba("aa6f37"), rgba("9d6532"), rgba("a86756")]
    for plank in range(4):
        y0 = 16 * plank
        t[y0:y0 + 16] = planks[int(rng.integers(0, len(planks)))]
        t[y0] = BROWN
        for _ in range(int(rng.integers(3, 6))):
            gy = y0 + int(rng.integers(2, 15))
            gx = int(rng.integers(0, 64))
            for i in range(int(rng.integers(10, 34))):
                t[gy, (gx + i) % 64] = BROWN if rng.random() < .6 else BURNT
        kx = int(rng.integers(4, 60))
        ky = y0 + int(rng.integers(4, 12))
        t[ky, kx] = BROWN
        t[ky, (kx + 1) % 64] = BROWN
        t[ky + 1, kx] = BROWN
    specks = rng.random((64, 64)) < .03
    t[specks] = BURNT
    Image.fromarray(t, "RGBA").save(TABLE_OUT, optimize=True)


paint_table()
print("wrote", MAP_OUT.name, final.shape[1], "x", final.shape[0], "and", TABLE_OUT.name)
