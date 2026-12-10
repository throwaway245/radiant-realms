import type { FrontierProp } from './frontierLayout';
import { artSprite } from './licensedArt';
import { makePixelCanvas, type PixelPainter } from './palette';
import { pixelPoly } from './settlementSprites';

const wood = ['#3a3140', '#685047', '#9d6c4e', '#c69962', '#e0b879'];
const stone = ['#475064', '#686874', '#8e898c', '#aea491', '#d2c19d'];
const leaf = ['#345c56', '#58815f', '#80a058', '#b8b66a'];

let cache: Record<FrontierProp, HTMLCanvasElement[]> | undefined;

function barrel(p: PixelPainter, x: number, y: number) {
  p.rect(x, y + 2, 7, 7, wood[1]);
  p.rect(x + 1, y, 5, 2, wood[3]);
  p.rect(x + 1, y + 2, 5, 6, wood[2]);
  p.hline(x, y + 3, 7, stone[1]);
  p.hline(x, y + 7, 7, stone[1]);
  p.vline(x + 1, y + 4, 3, wood[3]);
  p.px(x + 2, y, wood[4]);
}

export function getFrontierProps() {
  if (cache) return cache;
  cache = {
    barrels: [makePixelCanvas(19, 15, (p) => { barrel(p, 3, 4); barrel(p, 9, 2); })],
    well: [makePixelCanvas(23, 24, (p) => {
      pixelPoly(p, [[2, 13], [6, 10], [16, 10], [21, 13], [21, 18], [17, 21], [6, 21], [2, 18]], stone[1]);
      pixelPoly(p, [[3, 13], [6, 11], [16, 11], [20, 13], [20, 15], [16, 18], [6, 18], [3, 16]], stone[3]);
      p.rect(6, 14, 11, 2, '#397e8f');
      p.hline(9, 14, 7, '#72a9a6');
      p.hline(5, 19, 7, stone[2]);
      p.hline(15, 19, 4, stone[2]);
      p.rect(5, 6, 2, 10, wood[2]);
      p.rect(16, 6, 2, 10, wood[2]);
      p.hline(5, 7, 13, wood[0]);
      p.vline(11, 8, 4, wood[3]);
      p.rect(10, 11, 3, 3, wood[2]);
      pixelPoly(p, [[3, 8], [10, 2], [14, 2], [20, 8], [19, 9], [3, 9]], '#a54d48');
      p.hline(4, 8, 15, '#d09060');
      p.hline(10, 2, 4, '#e5b975');
    })],
    cart: [makePixelCanvas(26, 19, (p) => {
      p.rect(5, 6, 13, 7, wood[2]);
      p.rect(6, 4, 11, 5, wood[3]);
      p.hline(6, 4, 10, wood[4]);
      p.hline(4, 7, 15, wood[1]);
      p.hline(17, 10, 7, wood[3]);
      p.hline(17, 13, 7, wood[1]);
      p.rect(7, 3, 5, 4, '#d3ab60');
      p.rect(12, 2, 4, 4, '#bea256');
      for (const x of [8, 16]) {
        p.circle(x, 12, 3.3, wood[0]);
        p.circle(x, 12, 2.2, wood[3]);
        p.px(x, 12, wood[1]);
      }
    })],
    fence: [makePixelCanvas(18, 11, (p) => {
      for (const x of [1, 14]) {
        p.rect(x, 2, 3, 7, wood[2]);
        p.hline(x, 2, 3, wood[4]);
        p.px(x, 8, wood[1]);
      }
      p.rect(4, 4, 10, 2, wood[2]);
      p.hline(4, 4, 10, wood[3]);
      p.hline(4, 7, 10, wood[1]);
    })],
    torch: [0, 1, 2].map((frame) => makePixelCanvas(9, 17, (p) => {
      p.rect(3, 7, 3, 8, wood[2]);
      p.hline(2, 14, 5, stone[2]);
      p.rect(2, 6, 5, 3, wood[0]);
      p.rect(3, 3 + (frame % 2), 4, 4, '#d66b47');
      p.rect(3 + frame, 1 + (frame % 2), 2, 5, '#ea9558');
      p.rect(4, 4, 2, 2, '#ffe182');
    })),
    field: [0, 1, 2].map((frame) => makePixelCanvas(29, 23, (p) => {
      p.rect(1, 3, 27, 18, '#754d43');
      p.rect(2, 4, 25, 13, '#977050');
      p.hline(2, 20, 25, '#56433f');
      for (let y = 6; y < 20; y += 5) {
        p.hline(3, y + 1, 23, '#68483f');
        p.hline(4, y + 3, 20, '#ad8251');
        for (let x = 5; x < 26; x += 4) {
          p.vline(x, y - 2, 4, '#ad944c');
          p.rect(x - (y % 2), y - 3 + ((x + frame) % 3 === 0 ? 1 : 0), 2, 3, frame === 2 ? '#c8ac62' : '#ddbf66');
          p.px(x, y - 3, '#eed58a');
        }
      }
      for (const x of [2, 25]) for (const y of [3, 19]) {
        p.rect(x, y - 2, 2, 4, wood[2]);
        p.hline(x, y - 2, 2, wood[4]);
      }
    })),
    reeds: [makePixelCanvas(19, 15, (p) => {
      for (const [x, y, h] of [[3, 8, 4], [5, 6, 6], [8, 5, 7], [10, 2, 10], [13, 3, 9], [15, 6, 6]]) {
        p.vline(x, y, h, x % 2 ? leaf[1] : leaf[2]);
        if (y < 6) p.rect(x, y, 2, 3, '#a28657');
      }
      p.hline(2, 12, 15, leaf[0]);
      p.hline(6, 13, 8, leaf[1]);
      p.px(13, 10, leaf[3]);
    })],
    boulder: [makePixelCanvas(23, 17, (p) => {
      pixelPoly(p, [[2, 10], [5, 6], [10, 4], [13, 2], [18, 4], [19, 7], [21, 9], [21, 13], [18, 15], [4, 14]], stone[1]);
      pixelPoly(p, [[3, 10], [6, 6], [11, 4], [14, 3], [18, 5], [17, 9], [14, 11], [7, 12]], stone[3]);
      p.hline(9, 6, 6, stone[4]);
      p.hline(12, 5, 4, stone[4]);
      p.hline(4, 12, 7, leaf[1]);
      p.hline(6, 11, 5, leaf[2]);
      p.hline(16, 12, 4, stone[2]);
    })],
    lilies: [makePixelCanvas(20, 12, (p) => {
      p.rect(2, 7, 5, 3, '#3b766c');
      p.hline(3, 7, 5, '#6c9971');
      p.rect(11, 4, 7, 4, '#4d8776');
      p.hline(11, 5, 6, '#98b885');
      p.rect(12, 3, 4, 2, '#d9c292');
      p.px(13, 2, '#f0d9ac');
    }, false)],
    small_rock: [],
    mushroom: [],
    supply: [],
  };
  const wagon = artSprite('wagon', 0.31);
  if (wagon) cache.cart = [wagon];
  const pebble = artSprite('pebble', 0.54);
  const mushroom = artSprite('mushroom', 0.56);
  const crate = artSprite('crate', 0.65);
  const jar = artSprite('jar', 0.57);
  cache.small_rock = pebble ? [pebble] : cache.boulder;
  cache.mushroom = mushroom ? [mushroom] : cache.reeds;
  cache.supply = [crate, jar].filter((sprite): sprite is HTMLCanvasElement => sprite !== null);
  if (!cache.supply.length) cache.supply = cache.barrels;
  return cache;
}

export function paintBridge(ctx: CanvasRenderingContext2D, x: number, top: number, bottom: number, width: number) {
  const y = Math.round(top);
  const h = Math.round(bottom) - y;
  const l = Math.round(x - width / 2);
  const w = Math.round(width);
  ctx.fillStyle = '#316878';
  ctx.fillRect(l + 3, y + 4, w + 7, h);
  ctx.fillStyle = '#423741';
  ctx.fillRect(l, y, w, h);
  for (let i = 3; i < h - 2; i += 8) {
    ctx.fillStyle = ['#a57a54', '#b78b59', '#ad8355'][Math.floor(i / 8) % 3];
    ctx.fillRect(l + 5, y + i, w - 10, 7);
    ctx.fillStyle = '#ceaa6c';
    ctx.fillRect(l + 7, y + i, w - 13, 2);
    ctx.fillStyle = '#94694d';
    ctx.fillRect(l + 10 + (i * 2) % Math.max(6, w - 23), y + i + 5, 7, 1);
  }
  for (const r of [l + 3, l + w - 7]) {
    ctx.fillStyle = '#59413e';
    ctx.fillRect(r, y, 5, h);
    ctx.fillStyle = '#d1a767';
    ctx.fillRect(r + 1, y, 2, h);
    for (let j = 6; j < h; j += 31) {
      ctx.fillStyle = '#493640';
      ctx.fillRect(r - 2, y + j - 3, 9, 9);
      ctx.fillStyle = '#d7b579';
      ctx.fillRect(r - 1, y + j - 3, 6, 4);
    }
  }
}