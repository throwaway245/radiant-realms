#!/usr/bin/env python3
"""Build a Radiant Realms villager/citizen sprite sheet.

Art rules (from docs/PROJECT.md):
- Arc Lands style: pixel art, small prominent palette, top-down front view at a
  45 degree vertical angle (NOT isometric).
- Thick dark outline, single colour, ~2px, on all sides except the side that
  touches the ground.
- Entire game palette is Ekko-64 (https://lospec.com/palette-list/ekko-64).

Output (matching app/src/frontend.cpp loader grids):
- villager_idle.png : 11 frames of 19x27  -> 209x27
- villager_walk.png :  8 frames of 32x30  -> 256x30
- villager_mine.png :  8 frames of 51x28  -> 408x28
- villager_spritesheet.png : dark-background preview of all strips.
"""
from PIL import Image, ImageDraw, ImageFont

# ---- Ekko-64 palette (exact hex from lospec) -------------------------------
EKKO64 = [
    "#fffffa","#e5e3e3","#bab2b6","#948690","#6b606e","#504254","#322b3b",
    "#1e1b27","#0d0d0f","#4f4540","#695e57","#9a8d7a","#d5c9ab","#fbf2d0",
    "#b5ae91","#83816c","#5a5c58","#383849","#94a285","#738369","#546851",
    "#374c46","#2a3941","#242832","#c0d9d9","#789aac","#567183","#3e515e",
    "#f5db93","#d9b56f","#bb9256","#9c7444","#795636","#553b2c","#362a29",
    "#262026","#38222d","#542434","#752b39","#96413d","#b56246","#d88e4f",
    "#efc15f","#c2b752","#a0a34b","#7e8940","#5e7745","#3d654d","#517f4e",
    "#719d50","#97bd56","#2d416e","#3b6992","#518da3","#83c5cf","#befbfb",
    "#242849","#372b54","#4d3454","#67455f","#866170","#ad827f","#e7b19e",
    "#f2d3b5",
]
def rgb(hexs):
    h = hexs.lstrip("#")
    return (int(h[0:2],16), int(h[2:4],16), int(h[4:6],16))

# Named colours used by the villager
OUT     = rgb(EKKO64[8])    # #0d0d0f  outline (single dark colour)
HAT     = rgb(EKKO64[30])   # #bb9256  straw hat
HAT_D   = rgb(EKKO64[31])   # #9c7444  hat shadow
HAT_L   = rgb(EKKO64[29])   # #d9b56f  hat light
SKIN    = rgb(EKKO64[62])   # #e7b19e
SKIN_L  = rgb(EKKO64[63])   # #f2d3b5
SKIN_D  = rgb(EKKO64[61])   # #ad827f
HAIR    = rgb(EKKO64[33])   # #553b2c
TUNIC   = rgb(EKKO64[46])   # #5e7745  green tunic
TUNIC_D = rgb(EKKO64[47])   # #3d654d  tunic shadow
TUNIC_L = rgb(EKKO64[49])   # #719d50  tunic light
COLLAR  = rgb(EKKO64[29])   # #d9b56f  gold trim
BELT    = rgb(EKKO64[33])   # #553b2c
BUCKLE  = rgb(EKKO64[28])   # #f5db93
PANTS   = rgb(EKKO64[51])   # #2d416e  blue
PANTS_D = rgb(EKKO64[56])   # #242849  pants shadow
BOOTS   = rgb(EKKO64[34])   # #362a29
TOOL_H  = rgb(EKKO64[31])   # #9c7444  wood handle
TOOL_M  = rgb(EKKO64[26])   # #567183  metal/stone head
TOOL_L  = rgb(EKKO64[25])   # #789aac  metal highlight

# ---- tiny pixel-grid painter -------------------------------------------------
class Grid:
    def __init__(self, w, h):
        self.w, self.h = w, h
        self.px = {}
    def set(self, x, y, c):
        if 0 <= x < self.w and 0 <= y < self.h and c is not None:
            self.px[(x, y)] = c
    def rect(self, x0, y0, x1, y1, c):
        for y in range(y0, y1 + 1):
            for x in range(x0, x1 + 1):
                self.set(x, y, c)
    def horiz(self, y, x0, x1, c):
        for x in range(x0, x1 + 1):
            self.set(x, y, c)
    def vert(self, x, y0, y1, c):
        for y in range(y0, y1 + 1):
            self.set(x, y, c)

def add_outline(g, thickness=2, ground_row=None):
    """Dilate the silhouette by `thickness` px in all directions, painting the
    outline colour, except on the bottom ground row."""
    cur = set(g.px.keys())
    for _ in range(thickness):
        nxt = set(cur)
        for (x, y) in cur:
            for dx in (-1, 0, 1):
                for dy in (-1, 0, 1):
                    nx, ny = x + dx, y + dy
                    if (nx, ny) in g.px:
                        continue
                    if not (0 <= nx < g.w and 0 <= ny < g.h):
                        continue
                    if ground_row is not None and ny == ground_row:
                        continue
                    g.px[(nx, ny)] = OUT
                    nxt.add((nx, ny))
        cur = nxt

def to_image(g, bg=None):
    img = Image.new("RGBA", (g.w, g.h), (0, 0, 0, 0) if bg is None else bg)
    px = img.load()
    for (x, y), c in g.px.items():
        px[x, y] = (c[0], c[1], c[2], 255)
    return img

# ---- character parts (drawn into a frame at offset ox,oy) --------------------
def draw_head(g, ox, oy, yoff=0):
    oy = oy + yoff
    # straw hat
    g.rect(ox + 4, oy + 0, ox + 10, oy + 0, HAT_L)   # hat top highlight
    g.rect(ox + 3, oy + 1, ox + 11, oy + 1, HAT)
    g.horiz(oy + 2, ox + 2, ox + 12, HAT_D)          # brim shadow
    g.horiz(oy + 3, ox + 2, ox + 12, HAT_D)
    g.horiz(oy + 2, ox + 4, ox + 10, HAT)           # brim top
    # face
    g.rect(ox + 4, oy + 4, ox + 10, oy + 4, SKIN)
    g.rect(ox + 4, oy + 5, ox + 10, oy + 6, SKIN)
    g.rect(ox + 5, oy + 7, ox + 9, oy + 7, SKIN)
    # sideburns
    g.set(ox + 3, oy + 4, HAIR); g.set(ox + 3, oy + 5, HAIR)
    g.set(ox + 11, oy + 4, HAIR); g.set(ox + 11, oy + 5, HAIR)
    # eye sockets (dark)
    g.set(ox + 5, oy + 5, OUT)
    g.set(ox + 9, oy + 5, OUT)
    # cheeks / nose shadow
    g.set(ox + 7, oy + 6, SKIN_D)

def draw_head_blink(g, ox, oy, yoff=0):
    draw_head(g, ox, oy, yoff)
    # close eyes -> a skin line, no dark dots
    g.set(ox + 5, oy + 5 + yoff, SKIN_D)
    g.set(ox + 9, oy + 5 + yoff, SKIN_D)

def draw_torso(g, ox, oy, yoff=0):
    oy = oy + yoff
    # shoulders + collar
    g.horiz(oy + 8, ox + 3, ox + 11, TUNIC_L)
    g.rect(ox + 5, oy + 8, ox + 9, oy + 8, COLLAR)
    # tunic body
    g.rect(ox + 3, oy + 9, ox + 11, oy + 13, TUNIC)
    g.rect(ox + 9, oy + 9, ox + 11, oy + 13, TUNIC_D)   # right-side shadow
    g.set(ox + 3, oy + 9, TUNIC_L)
    g.rect(ox + 4, oy + 14, ox + 10, oy + 15, TUNIC)    # lower tunic / hips
    # belt
    g.horiz(oy + 14, ox + 3, ox + 11, BELT)
    g.set(ox + 7, oy + 14, BUCKLE)

def draw_arm_left(g, ox, oy, swing=0, yoff=0):
    """character-left arm (viewer right). swing: vertical offset of hand."""
    oy = oy + yoff
    x = ox + 12
    g.rect(x, oy + 9, x, oy + 10, TUNIC)        # sleeve
    g.rect(x, oy + 11, x, oy + 13 + swing, SKIN)  # arm
    g.set(x, oy + 13 + swing, SKIN_L)            # hand

def draw_arm_right(g, ox, oy, swing=0, yoff=0):
    oy = oy + yoff
    x = ox + 2
    g.rect(x, oy + 9, x, oy + 10, TUNIC)
    g.rect(x, oy + 11, x, oy + 13 + swing, SKIN)
    g.set(x, oy + 13 + swing, SKIN_L)

def draw_leg(g, ox, oy, cx, lift=0, fwd=0):
    """one leg centred at column cx, lift raises foot, fwd shifts foot x."""
    top = oy + 16 - lift
    g.rect(cx - 1, top, cx + 1, top + 2, PANTS)
    g.set(cx + 1, top, PANTS_D)
    g.rect(cx - 1 + fwd, top + 3, cx + 1 + fwd, top + 7, BOOTS)  # boot

# ---- full character builders ------------------------------------------------
def build_idle(idx):
    W, H = 19, 27
    g = Grid(W, H)
    ox = 2
    oy = 2                      # feet land on H-2 (ground contact row)
    ub = -1 if (idx % 2 == 0) else 0   # gentle 2-frame body bob
    if idx == 5:
        draw_head_blink(g, ox, oy, ub)
    else:
        draw_head(g, ox, oy, ub)
    draw_torso(g, ox, oy, ub)
    draw_arm_left(g, ox, oy, 0, ub)
    draw_arm_right(g, ox, oy, 0, ub)
    draw_leg(g, ox, oy, cx=ox + 5)   # left leg
    draw_leg(g, ox, oy, cx=ox + 9)   # right leg
    add_outline(g, 2, ground_row=H - 1)
    return to_image(g)

def build_walk(idx):
    W, H = 32, 30
    g = Grid(W, H)
    ox = 8                # torso centred-ish; stride extends within 32px
    oy = H - 25           # = 5, feet on ground row
    draw_head(g, ox, oy)
    draw_torso(g, ox, oy)
    # arm swing opposite to legs
    lswing = 1 if (idx % 2 == 0) else 0
    rswing = 0 if (idx % 2 == 0) else 1
    draw_arm_left(g, ox, oy, lswing)
    draw_arm_right(g, ox, oy, rswing)
    # 8-phase stride
    l_fwd = [0, 1, 2, 2, 1, 0, -1, -1][idx]
    r_fwd = [0, -1, -1, 0, 1, 2, 2, 1][idx]
    l_lift = [0, 0, 0, 1, 0, 0, 0, 0][idx]
    r_lift = [0, 0, 0, 0, 0, 0, 0, 1][idx]
    draw_leg(g, ox, oy, cx=ox + 5, lift=l_lift, fwd=l_fwd)
    draw_leg(g, ox, oy, cx=ox + 9, lift=r_lift, fwd=r_fwd)
    add_outline(g, 2, ground_row=H - 1)
    return to_image(g)

def draw_pickaxe(g, ox, oy, ang):
    """Pickaxe held in the right-side hand (viewer right), swung from raised
    up-right (ang 0) down to a chop near the ground (ang 1)."""
    import math
    hx, hy = ox + 12, oy + 14          # right-side hand
    a = math.radians(40 - ang * 85)    # 40deg up-right -> -45deg down-right
    L = 12
    for t in range(L + 1):
        x = hx + int(round(math.cos(a) * t))
        y = hy + int(round(-math.sin(a) * t))
        g.set(x, y, TOOL_H)
    ex = hx + int(round(math.cos(a) * L))
    ey = hy + int(round(-math.sin(a) * L))
    g.horiz(ey, ex - 2, ex + 2, TOOL_M)          # metal head
    g.set(ex - 2, ey, TOOL_L); g.set(ex + 2, ey, TOOL_L)
    g.set(ex, ey - 1, TOOL_L)

def build_mine(idx):
    W, H = 51, 28
    g = Grid(W, H)
    ang = idx / 7.0            # 0..1 swing
    ox, oy = 2, H - 25         # = 3, feet on ground row
    draw_head(g, ox, oy)
    draw_torso(g, ox, oy)
    draw_arm_right(g, ox, oy, swing=0)   # viewer-left arm at side
    draw_arm_left(g, ox, oy, swing=1)    # viewer-right arm raised to hold tool
    draw_leg(g, ox, oy, cx=ox + 4, fwd=-1)
    draw_leg(g, ox, oy, cx=ox + 10, fwd=1)
    draw_pickaxe(g, ox, oy, ang)
    add_outline(g, 2, ground_row=H - 1)
    return to_image(g)

# ---- assemble strips --------------------------------------------------------
def make_strip(frames, fw, fh):
    strip = Image.new("RGBA", (fw * len(frames), fh), (0, 0, 0, 0))
    for i, f in enumerate(frames):
        strip.paste(f, (i * fw, 0))
    return strip

idle = [build_idle(i) for i in range(11)]
walk = [build_walk(i) for i in range(8)]
mine = [build_mine(i) for i in range(8)]

idle_s = make_strip(idle, 19, 27)
walk_s = make_strip(walk, 32, 30)
mine_s = make_strip(mine, 51, 28)

import os
base = os.path.dirname(os.path.abspath(__file__))
idle_s.save(os.path.join(base, "villager_idle.png"))
walk_s.save(os.path.join(base, "villager_walk.png"))
mine_s.save(os.path.join(base, "villager_mine.png"))

# ---- combined preview sheet (dark background, labelled) ---------------------
def label(img, text):
    d = ImageDraw.Draw(img)
    try:
        fnt = ImageFont.load_default()
    except Exception:
        fnt = None
    d.text((4, 2), text, fill=(230, 230, 230, 255), font=fnt)

pad = 6
label_h = 16
row_w = max(idle_s.width, walk_s.width, mine_s.width)
total_w = row_w + pad * 2
total_h = label_h * 3 + (27 + pad) + (30 + pad) + (28 + pad)
sheet = Image.new("RGBA", (total_w, total_h), rgb(EKKO64[7]) + (255,))  # #1e1b27
sheet.paste(idle_s, (pad, label_h))
sheet.paste(walk_s, (pad, label_h + 27 + pad))
sheet.paste(mine_s, (pad, label_h + 27 + pad + 30 + pad))
label(sheet, "IDLE  (11 x 19x27)")
label(sheet.crop((0, label_h + 27 + pad - label_h, total_w, label_h + 27 + pad)),
      "WALK  (8 x 32x30)")
sheet.save(os.path.join(base, "villager_spritesheet.png"))
print("idle", idle_s.size, "walk", walk_s.size, "mine", mine_s.size)
print("Done.")
