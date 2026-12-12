import { makePixelCanvas, PALETTE, type PixelPainter } from './palette';
import type { BuildingKind, ResourceNodeKind } from './types';

type Pair = readonly [number, number];
const ink = PALETTE.ink;
const timber = ['#513745', '#805046', '#aa6d4d', '#d49962', '#ecc48b'];
const slate = ['#534b5e', '#716475', '#998688', '#bca694', '#e0c8a4'];
const roof = ['#62344a', '#8e3d4b', '#b14d44', '#cc6648', '#e6aa64'];
const teal = ['#2b4e63', '#367784', '#50a1a0', '#83c5b0', '#d7dfa9'];

// Scan conversion keeps diagonals on the same integer grid as the roof tiles.
export function pixelPoly(p: PixelPainter, pts: readonly Pair[], col: string) {
  const y0 = Math.floor(Math.min(...pts.map((v) => v[1])));
  const y1 = Math.ceil(Math.max(...pts.map((v) => v[1])));
  for (let y = y0; y < y1; y++) {
    const cuts: number[] = [];
    for (let i = 0; i < pts.length; i++) {
      const [ax, ay] = pts[i];
      const [bx, by] = pts[(i + 1) % pts.length];
      if ((ay > y + 0.5) === (by > y + 0.5)) continue;
      cuts.push(ax + (y + 0.5 - ay) * (bx - ax) / (by - ay));
    }
    cuts.sort((a, b) => a - b);
    for (let j = 0; j < cuts.length; j += 2) {
      const x = Math.round(cuts[j]);
      p.hline(x, y, Math.round(cuts[j + 1]) - x, col);
    }
  }
}

function masonry(p: PixelPainter, x: number, y: number, w: number, h: number, c = slate) {
  p.rect(x, y, w, h, c[1]);
  for (let row = 0; row < h - 1; row += 4) {
    for (let i = row % 8 ? -3 : 0; i < w; i += 7) {
      const edge = Math.max(0, i);
      const length = Math.min(i + 6, w) - edge;
      if (length <= 0) continue;
      p.rect(x + edge, y + row, length, Math.min(3, h - row), (row + i * 5 + x) % 5 > 2 ? c[2] : c[3]);
      if ((i + row) % 3 === 0) p.hline(x + edge, y + row, length, c[4]);
    }
  }
  p.vline(x + w - 1, y, h, c[0]);
  p.hline(x, y + h - 1, w, c[0]);
}

function boards(p: PixelPainter, x: number, y: number, w: number, h: number) {
  p.rect(x, y, w, h, timber[2]);
  p.hline(x, y, w, timber[0]);
  p.hline(x, y + h - 1, w, timber[1]);
  for (let i = 0; i < w; i += 5) {
    p.vline(x + i, y + 1, h - 2, timber[1]);
    p.vline(x + i + 1, y + 2, h - 3, timber[3]);
  }
}

function mainRoof(p: PixelPainter, x: number, y: number, w: number, h: number, c = roof) {
  const ridge = Math.floor(w * 0.39);
  pixelPoly(p, [[x + 5, y], [x + w - 9, y], [x + w, y + h - 3], [x + w - 1, y + h], [x + 1, y + h], [x, y + h - 3]], ink);
  pixelPoly(p, [[x + 6, y + 1], [x + w - 9, y + 1], [x + w - 1, y + h - 3], [x + w - 2, y + h - 1], [x + 2, y + h - 1], [x + 1, y + h - 3]], c[2]);
  pixelPoly(p, [[x + w - 12, y + 1], [x + w - 9, y + 1], [x + w - 1, y + h - 3], [x + w - 2, y + h - 1], [x + w - 11, y + h - 1]], c[1]);
  for (let r = 4; r < h - 3; r += 4) {
    p.hline(x + 5 - Math.floor(r * 4 / h), y + r, w - 12 + Math.floor(r * 8 / h), c[1]);
    for (let i = 7 + ((r % 8) ? 4 : 0); i < w - 9; i += 8) {
      p.px(x + i, y + r + 1, c[3]);
      p.px(x + i, y + r - 1, c[1]);
    }
  }
  p.hline(x + 7, y + 1, w - 16, c[4]);
  p.hline(x + 2, y + h - 3, w - 4, c[3]);
  p.hline(x + 2, y + h - 2, w - 4, c[4]);
  pixelPoly(p, [[x + ridge, y + h - 8], [x + ridge + 8, y + h], [x + ridge + 8, y + h + 2], [x + ridge - 8, y + h + 2], [x + ridge - 8, y + h]], ink);
  pixelPoly(p, [[x + ridge, y + h - 7], [x + ridge + 6, y + h + 1], [x + ridge - 6, y + h + 1]], c[0]);
  pixelPoly(p, [[x + ridge, y + h - 7], [x + ridge + 2, y + h - 7], [x + ridge + 8, y + h], [x + ridge + 6, y + h], [x + ridge, y + h - 5], [x + ridge - 6, y + h], [x + ridge - 8, y + h]], c[4]);
}

function door(p: PixelPainter, x: number, y: number, w = 8, h = 11) {
  p.rect(x + 1, y, w - 2, h, slate[4]);
  p.rect(x, y + 2, w, h - 1, slate[3]);
  p.rect(x + 1, y + 3, w - 2, h - 2, ink);
  p.rect(x + 2, y + 3, w - 4, h - 2, timber[1]);
  p.vline(x + 2, y + 4, h - 4, timber[2]);
  p.vline(x + Math.floor(w / 2), y + 3, h - 3, timber[0]);
  p.hline(x + 2, y + h - 3, w - 4, timber[0]);
  p.px(x + w - 3, y + h - 4, '#edc374');
}

function windowBay(p: PixelPainter, x: number, y: number, w = 4, h = 5) {
  p.rect(x - 1, y - 1, w + 2, h + 2, timber[3]);
  p.rect(x, y, w, h, ink);
  p.hline(x, y + h - 1, w, '#e7ab60');
  p.hline(x - 1, y + h, w + 2, timber[0]);
  if (w > 3) p.vline(x + 2, y + 1, h - 1, timber[2]);
}

function roundTower(p: PixelPainter, x: number, y: number, w: number, h: number, c = roof) {
  // Cylindrical tower, read from the front rather than an isometric face.
  p.rect(x + 2, y + 14, w - 4, h - 16, slate[0]);
  masonry(p, x + 2, y + 16, w - 4, h - 18);
  p.vline(x + w - 4, y + 17, h - 20, slate[1]);
  p.rect(x + 1, y + h - 5, w - 2, 3, slate[2]);
  p.hline(x + 2, y + h - 5, w - 4, slate[4]);
  p.hline(x + 3, y + h - 2, w - 6, slate[0]);
  const cx = Math.round(x + w / 2);
  pixelPoly(p, [[cx - 1, y], [cx + 1, y], [x + w - 1, y + 13], [x + w, y + 16], [x + w - 2, y + 18], [x + 2, y + 18], [x, y + 16], [x + 1, y + 13]], ink);
  pixelPoly(p, [[cx, y + 1], [x + w - 1, y + 15], [x + w - 3, y + 17], [x + 2, y + 17], [x + 1, y + 14]], c[2]);
  pixelPoly(p, [[cx, y + 1], [x + w - 1, y + 15], [x + w - 3, y + 17], [cx + 1, y + 16]], c[1]);
  p.hline(x + 2, y + 15, w - 4, c[3]);
  p.hline(x + 3, y + 16, w - 6, c[4]);
  p.hline(cx - 3, y + 8, 7, c[1]);
  p.hline(cx - 5, y + 12, 10, c[1]);
  p.px(cx, y + 2, c[4]);
  windowBay(p, cx - 2, y + 22, 4, 5);
  if (h > 37) windowBay(p, cx - 2, y + 32, 4, 5);
}

function banner(p: PixelPainter, x: number, y: number, c = teal) {
  p.hline(x - 1, y, 9, timber[4]);
  p.rect(x, y + 1, 7, 11, c[0]);
  p.rect(x + 1, y + 1, 5, 9, c[1]);
  p.vline(x + 1, y + 2, 8, c[2]);
  p.hline(x + 1, y + 10, 5, '#e7bd71');
  p.hline(x + 2, y + 12, 3, c[0]);
  p.px(x + 3, y + 4, '#fff1bd');
  p.hline(x + 2, y + 5, 3, '#e9c474');
  p.px(x + 3, y + 6, '#e9c474');
}

function keep(upgraded: boolean, hostile = false) {
  const crest = hostile ? ['#482b4e', '#69365b', '#a14865', '#b55a77', '#d78b92'] : upgraded ? teal : roof;
  return makePixelCanvas(64, 65, (p) => {
    masonry(p, 12, 26, 41, 33);
    p.rect(14, 40, 36, 3, slate[0]);
    p.hline(14, 40, 36, slate[3]);
    mainRoof(p, 10, 15, 45, 19, crest);
    roundTower(p, 2, 22, 17, 39, crest);
    roundTower(p, 46, 12, 16, 48, crest);
    roundTower(p, 23, 7, 15, 23, crest);
    p.rect(26, 25, 9, 4, timber[1]);
    p.hline(26, 27, 9, timber[3]);
    p.rect(26, 2, 1, 8, timber[4]);
    pixelPoly(p, [[27, 2], [37, 2], [36, 4], [40, 6], [27, 6]], hostile ? '#a04869' : '#e8bc68');
    p.hline(27, 2, 8, '#ffe0a4');
    door(p, 26, 42, 12, 14);
    p.rect(21, 56, 22, 3, slate[1]);
    p.rect(22, 56, 20, 1, slate[4]);
    p.rect(19, 59, 26, 2, slate[2]);
    p.rect(17, 61, 30, 2, slate[3]);
    p.hline(17, 61, 30, slate[4]);
    banner(p, 17, 42, hostile ? crest : teal);
    banner(p, 39, 42, hostile ? crest : teal);
    p.circle(32, 37, 3.3, timber[0]);
    p.circle(32, 37, 2.3, '#efbd68');
    p.px(32, 36, '#fff1b4');
  });
}

function cottage() {
  return makePixelCanvas(32, 33, (p) => {
    masonry(p, 5, 19, 22, 12);
    boards(p, 5, 17, 22, 10);
    masonry(p, 22, 4, 4, 12);
    p.hline(21, 4, 6, slate[3]);
    mainRoof(p, 2, 7, 28, 13);
    door(p, 10, 22, 7, 8);
    windowBay(p, 20, 22, 4, 4);
    p.hline(9, 30, 9, slate[4]);
  });
}

function stump(p: PixelPainter, x: number, y: number) {
  p.rect(x, y + 2, 6, 5, timber[1]);
  p.rect(x + 1, y, 5, 3, timber[3]);
  p.hline(x + 1, y + 1, 4, timber[4]);
  p.vline(x + 1, y + 3, 3, timber[2]);
}

function shed() {
  return makePixelCanvas(36, 32, (p) => {
    boards(p, 4, 12, 22, 15);
    mainRoof(p, 2, 5, 29, 10);
    p.rect(8, 18, 11, 8, timber[0]);
    p.rect(11, 19, 6, 7, slate[0]);
    for (let i = 0; i < 3; i++) {
      const x = 19 + i * 4;
      const y = 25 - (i % 2) * 4;
      p.rect(x, y, 10, 4, timber[2]);
      p.hline(x, y, 10, timber[3]);
      p.rect(x + 8, y + 1, 3, 3, timber[4]);
      p.px(x + 9, y + 2, timber[2]);
    }
    stump(p, 5, 23);
    p.vline(8, 20, 4, timber[4]);
    p.rect(8, 19, 3, 2, slate[3]);
  });
}

function hall(archery: boolean) {
  return makePixelCanvas(48, 40, (p) => {
    masonry(p, 5, 18, 38, 18);
    boards(p, 6, 21, 35, 8);
    mainRoof(p, 2, 7, 44, 16, archery ? teal : roof);
    banner(p, 27, 24);
    door(p, 15, 24, 9, 12);
    p.hline(12, 36, 15, slate[4]);
    p.hline(12, 37, 15, slate[2]);
    if (archery) {
      p.circle(38, 31, 6, ink);
      p.circle(38, 31, 5, timber[3]);
      p.circle(38, 31, 3, '#eac88e');
      p.circle(38, 31, 1.4, '#b6504c');
    } else {
      windowBay(p, 7, 25, 4, 5);
      windowBay(p, 37, 25, 4, 5);
      p.rect(33, 3, 1, 7, timber[4]);
      p.rect(34, 3, 8, 4, teal[2]);
      p.hline(35, 3, 6, teal[3]);
    }
  });
}

const windmill = () => makePixelCanvas(38, 49, (p) => {
  masonry(p, 9, 18, 20, 27);
  p.rect(11, 22, 16, 10, timber[2]);
  p.rect(12, 24, 14, 7, timber[3]);
  roundTower(p, 6, 7, 26, 39);
  door(p, 15, 34, 8, 11);
  p.hline(13, 45, 13, slate[4]);
  p.hline(11, 46, 17, slate[2]);
});

function bladeFrame(frame: number) {
  return makePixelCanvas(42, 42, (p) => {
    for (let i = 0; i < 4; i++) {
      const a = (frame / 12 + i) * Math.PI / 2 + 0.23;
      const rot = (x: number, y: number): Pair => [21 + x * Math.cos(a) - y * Math.sin(a), 21 + x * Math.sin(a) + y * Math.cos(a)];
      pixelPoly(p, [rot(-1, 0), rot(19, 0), rot(19, 2), rot(-1, 2)], timber[0]);
      pixelPoly(p, [rot(5, -1), rot(20, -1), rot(20, 7), rot(5, 6)], ink);
      pixelPoly(p, [rot(6, 0), rot(19, 0), rot(19, 6), rot(6, 5)], '#ead6ab');
      pixelPoly(p, [rot(6, 4), rot(19, 5), rot(19, 6), rot(6, 5)], '#bba382');
      pixelPoly(p, [rot(12, 0), rot(13, 0), rot(13, 5), rot(12, 5)], '#c9af88');
    }
    p.circle(21, 21, 2.6, timber[1]);
    p.circle(21, 21, 1.5, timber[4]);
  }, false);
}

export function settlementSprites() {
  const scaffolding = makePixelCanvas(42, 28, (p) => {
    p.rect(4, 20, 34, 5, slate[2]);
    p.hline(3, 23, 36, slate[1]);
    for (let i = 6; i <= 36; i += 10) {
      p.rect(i, 4, 2, 20, timber[2]);
      p.vline(i, 4, 20, timber[3]);
      pixelPoly(p, [[i - 1, 7], [i + 1, 7], [i + 10, 20], [i + 8, 20]], timber[1]);
    }
    p.rect(3, 8, 36, 2, timber[4]);
    p.rect(3, 17, 36, 2, timber[3]);
    p.rect(13, 11, 7, 3, '#d29052');
  });
  const buildings: Record<BuildingKind, HTMLCanvasElement> = {
    keep: keep(false), cottage: cottage(), lumber_camp: shed(), barracks: hall(false), archery_range: hall(true), windmill: windmill(),
    quarry: makePixelCanvas(36, 29, (p) => {
      masonry(p, 4, 11, 28, 16);
      masonry(p, 17, 5, 12, 17);
      masonry(p, 7, 8, 9, 9);
      p.rect(6, 20, 21, 3, timber[1]);
      p.rect(9, 17, 17, 2, timber[3]);
      p.rect(10, 17, 2, 9, timber[2]);
      p.rect(23, 17, 2, 9, timber[2]);
      pixelPoly(p, [[29, 25], [27, 20], [31, 17], [34, 22], [33, 25]], slate[3]);
      p.hline(5, 25, 12, slate[3]);
    }),
    watchtower: makePixelCanvas(25, 40, (p) => {
      roundTower(p, 3, 4, 19, 34, teal);
      p.rect(12, 2, 1, 5, timber[4]);
      p.rect(13, 2, 7, 3, '#e6bf76');
      door(p, 10, 29, 5, 7);
    }),
    blacksmith: makePixelCanvas(38, 37, (p) => {
      masonry(p, 4, 18, 30, 16);
      masonry(p, 23, 3, 6, 18);
      p.hline(22, 3, 8, slate[3]);
      mainRoof(p, 2, 8, 31, 14, roof);
      p.rect(17, 24, 11, 8, timber[0]);
      p.rect(18, 27, 9, 3, '#cd6446');
      p.hline(19, 28, 6, '#f6c473');
      p.hline(4, 30, 10, slate[0]);
      p.hline(7, 31, 5, slate[2]);
      stump(p, 7, 29);
    }),
    sun_sanctum: makePixelCanvas(44, 44, (p) => {
      masonry(p, 4, 32, 36, 10);
      masonry(p, 9, 24, 26, 9);
      for (const x of [6, 31]) {
        masonry(p, x, 17, 7, 19);
        p.hline(x - 1, 17, 9, slate[4]);
      }
      p.rect(18, 24, 8, 13, slate[1]);
      pixelPoly(p, [[22, 3], [32, 14], [22, 24], [12, 14]], teal[0]);
      pixelPoly(p, [[22, 5], [22, 22], [14, 14]], teal[3]);
      pixelPoly(p, [[22, 5], [30, 14], [22, 22]], teal[2]);
      p.hline(17, 14, 10, teal[4]);
      p.vline(22, 8, 12, teal[4]);
    }),
    stone_wall: makePixelCanvas(18, 24, (p) => {
      masonry(p, 2, 8, 14, 13);
      p.hline(2, 8, 14, slate[4]);
      p.rect(2, 4, 4, 5, slate[3]);
      p.rect(12, 4, 4, 5, slate[3]);
      p.hline(2, 4, 4, slate[4]);
      p.hline(12, 4, 4, slate[4]);
    }),
    enemy_stronghold: keep(false, true),
    enemy_hut: makePixelCanvas(36, 33, (p) => {
      boards(p, 6, 13, 24, 16);
      mainRoof(p, 3, 6, 30, 13, ['#492b48', '#684258', '#9c4b64', '#b35e71', '#d58d83']);
      door(p, 12, 22, 8, 7);
      p.rect(6, 27, 2, 4, '#b88c74');
      p.rect(28, 27, 2, 4, '#b88c74');
    }),
    enemy_tower: makePixelCanvas(26, 42, (p) => {
      roundTower(p, 3, 4, 20, 36, ['#492b48', '#684258', '#9c4b64', '#b35e71', '#d58d83']);
      banner(p, 10, 26, ['#492b48', '#684258', '#9c4b64']);
    }),
  };

  return { buildings, keepTier2: keep(true), scaffolding, windmillBlades: Array.from({ length: 12 }, (_, i) => bladeFrame(i)) };
}

const crowns = [
  ['#405752', '#507659', '#6e9451', '#93b25a'], ['#3f505b', '#536c5e', '#719454', '#86aa5c'],
  ['#52614c', '#6f8754', '#8ba751', '#a8bd65'], ['#394d56', '#4a7061', '#608863', '#85a662'],
  ['#5d564d', '#8f734a', '#b68d4d', '#c8a761'], ['#40555e', '#567760', '#73965a', '#a0b565'],
];

function broadleaf(i: number) {
  const colors = crowns[i];
  return makePixelCanvas(29, 33, (p) => {
    p.rect(12, 20, 5, 10, timber[1]);
    p.rect(12, 22, 2, 7, timber[3]);
    p.hline(10, 30, 9, timber[0]);
    pixelPoly(p, [[3, 11], [7, 6], [12, 4], [19, 5], [25, 10], [27, 15], [27, 20], [23, 25], [15, 27], [7, 25], [3, 21], [2, 16]], colors[0]);
    pixelPoly(p, [[4, 10], [8, 5], [11, 5], [11, 3], [17, 3], [17, 5], [22, 6], [25, 10], [25, 16], [22, 20], [15, 22], [8, 20], [4, 17]], colors[1]);
    pixelPoly(p, [[5, 11], [8, 7], [10, 6], [10, 4], [14, 4], [15, 2], [18, 3], [18, 5], [22, 8], [23, 11], [22, 15], [19, 17], [12, 18], [7, 16]], colors[2]);
    pixelPoly(p, [[7, 10], [10, 7], [13, 7], [13, 5], [17, 4], [18, 6], [20, 7], [21, 10], [19, 11], [12, 12], [8, 12]], colors[3]);
    p.hline(9, 19, 6, colors[2]);
    p.hline(11, 24, 7, colors[1]);
  });
}

function fir(i: number) {
  const colors = crowns[(i + 3) % crowns.length];
  return makePixelCanvas(25, 39, (p) => {
    p.rect(10, 27, 5, 10, timber[1]);
    p.vline(11, 29, 7, timber[3]);
    pixelPoly(p, [[12, 6], [23, 28], [21, 31], [16, 33], [7, 32], [2, 29], [3, 26]], colors[0]);
    pixelPoly(p, [[12, 6], [20, 26], [15, 28], [7, 27], [4, 27]], colors[1]);
    pixelPoly(p, [[12, 3], [14, 4], [21, 22], [18, 24], [14, 23], [10, 25], [5, 23], [4, 21]], ink);
    pixelPoly(p, [[12, 4], [14, 6], [20, 21], [17, 23], [13, 22], [10, 24], [5, 22]], colors[1]);
    pixelPoly(p, [[12, 2], [14, 3], [15, 8], [19, 16], [16, 18], [11, 19], [6, 17], [9, 10]], colors[2]);
    pixelPoly(p, [[12, 3], [13, 4], [13, 8], [15, 12], [12, 14], [9, 14], [10, 9]], colors[3]);
    p.hline(9, 29, 6, colors[1]);
  });
}

export function meadowNodes(): Record<ResourceNodeKind, HTMLCanvasElement[]> {
  const outcrop = (gold: boolean, i: number) => makePixelCanvas(25, 20, (p) => {
    pixelPoly(p, [[2, 13], [5, 9], [8, 8], [11, 3 + i], [16, 2], [19, 5], [22, 8], [23, 14], [19, 17], [7, 18], [2, 16]], '#59606a');
    pixelPoly(p, [[5, 10], [9, 8], [12, 4], [16, 3], [20, 7], [18, 11], [10, 14], [5, 13]], '#9d9c99');
    pixelPoly(p, [[10, 8], [12, 5], [16, 4], [18, 6], [15, 9]], '#c9c2a9');
    p.hline(8, 15, 6, '#76806e');
    p.hline(17, 13, 4, '#817e85');
    p.hline(3, 14, 5, '#849367');
    if (gold) {
      for (const [x, y] of [[9, 10], [15, 6], [18, 10], [13, 13]]) {
        p.rect(x, y, 3, 2, '#c18a48');
        p.px(x + 1, y, '#efc56d');
      }
    }
  });
  return {
    tree: Array.from({ length: 6 }, (_, i) => fir(i)),
    oak: Array.from({ length: 6 }, (_, i) => broadleaf(i)),
    stone: [outcrop(false, 0), outcrop(false, 2)],
    gold: [outcrop(true, 0), outcrop(true, 2)],
    berry: [0, 1, 2].map((i) => makePixelCanvas(18, 13, (p) => {
      pixelPoly(p, [[2, 5], [5, 3], [7, 3], [9, 2], [13, 3], [16, 7], [15, 10], [11, 11], [5, 11], [2, 9]], '#476951');
      pixelPoly(p, [[3, 6], [6, 4], [9, 5], [11, 3], [14, 5], [15, 7], [12, 8], [6, 8]], '#7e9d56');
      for (const [x, y] of [[5, 6], [9, 8], [13, 6], [11, 4]]) {
        p.rect(x, y, 2, 2, i === 1 ? '#bc7760' : '#a05867');
        p.px(x, y, i === 1 ? '#e5ac7f' : '#cf8292');
      }
    })),
  };
}