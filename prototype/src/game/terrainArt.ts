import { frontierLedge, frontierRiver, frontierRoad, onFrontierBridge } from './frontierLayout';
import { HILL_FACE_ROWS, isRaisedTile } from './realms';
import type { CampaignRealmConfig, TileType } from './types';

type Biome = CampaignRealmConfig['biome'];
type Tile = (tx: number, ty: number) => TileType;
type Point = { x: number; y: number };

const grassTones: Record<Biome, string[]> = {
  meadow: ['#608855', '#6a9454', '#759d56', '#7ca359', '#85a85c'],
  amber: ['#956951', '#a47752', '#ad8255', '#b88c56', '#bc935c'],
  obsidian: ['#3e5261', '#475b66', '#4a6569', '#52706d', '#5a7672'],
};

export const TILE_INK: Record<TileType, string> = {
  grass: '#618a55', meadow: '#87a859', dirt: '#b88e53', cobble: '#b2ae87',
  sand: '#b1ad72', water: '#407e91', cliff: '#70717c', hill: '#97b86c', ramp: '#b7a56c',
  corrupted: '#5c475e', void: '#101520',
};

export function pixelHash(x: number, y: number) {
  let h = Math.imul(x + 373, 0x1f123bb5) ^ Math.imul(y + 419, 0x5f356495);
  h = Math.imul(h ^ (h >>> 15), 0x85ebca6b);
  return (h ^ (h >>> 13)) >>> 0;
}

function coverage(tile: Tile, x: number, y: number, test: (t: TileType) => boolean) {
  const gx = Math.floor(x - 0.5);
  const gy = Math.floor(y - 0.5);
  const dx = x - gx - 0.5;
  const dy = y - gy - 0.5;
  return (test(tile(gx, gy)) ? (1 - dx) * (1 - dy) : 0) +
    (test(tile(gx + 1, gy)) ? dx * (1 - dy) : 0) +
    (test(tile(gx, gy + 1)) ? (1 - dx) * dy : 0) +
    (test(tile(gx + 1, gy + 1)) ? dx * dy : 0);
}

const wet = (t: TileType) => t === 'water';
const dusty = (t: TileType) => t === 'dirt' || t === 'cobble';
const stoneFace = (y: number, ledge: number, gx: number, gy: number) => {
  const depth = Math.floor((y - ledge) * 16);
  const course = Math.floor(depth / 5);
  const joint = (gx + course * 3 + 2774) % 11;
  const seam = (depth + 20) % 5;
  if (depth < 1) return '#b7b393';
  if (depth > 11) return depth === 12 ? '#414b52' : '#4e6357';
  if (joint === 0 || seam === 4) return '#5e5d69';
  if (seam === 0 || joint === 1) return '#9d9b91';
  return ['#89858a', '#7c7b84', '#93908c'][pixelHash(Math.floor((gx + course * 3) / 11), Math.floor(gy / 4)) % 3];
};

// === HILLS =================================================================
const HILL_INK = '#282636';
const hillRock: Record<Biome, { light: string; body: string[]; seam: string; deep: string; base: string }> = {
  meadow: { light: '#9d978f', body: ['#7e7882', '#736e7a', '#88828a'], seam: '#55525f', deep: '#615d6b', base: '#363d47' },
  amber: { light: '#c39062', body: ['#a26d4d', '#966348', '#ab7753'], seam: '#6f4439', deep: '#7e5040', base: '#432f37' },
  obsidian: { light: '#6b7283', body: ['#474c5c', '#404454', '#4f5465'], seam: '#2b2e39', deep: '#343845', base: '#1b1e26' },
};
const trailDirt: Record<Biome, string[]> = {
  meadow: ['#b39a62', '#c2a96f', '#a68c59'],
  amber: ['#c9a06a', '#d6b07a', '#b98d5c'],
  obsidian: ['#7d7f86', '#8c8f95', '#6f7178'],
};

/** Row (0..HILL_FACE_ROWS-1) of a hill's south cliff face, or -1 for anything else. */
export function hillFaceRow(tile: Tile, tx: number, ty: number): number {
  if (tile(tx, ty) !== 'cliff') return -1;
  for (let k = 1; k <= HILL_FACE_ROWS; k++) {
    const above = tile(tx, ty - k);
    if (isRaisedTile(above)) return k - 1;
    if (above !== 'cliff') return -1;
  }
  return -1;
}

/** Run-length fills one 16x16 tile from a per-pixel colour function. */
function fillTile(ctx: CanvasRenderingContext2D, px: number, py: number, colorAt: (x: number, y: number) => string) {
  for (let y = 0; y < 16; y++) {
    let run = 0;
    let previous = colorAt(0, y);
    for (let x = 1; x <= 16; x++) {
      const color = x < 16 ? colorAt(x, y) : '';
      if (color === previous) continue;
      ctx.fillStyle = previous;
      ctx.fillRect(px + run, py + y, x - run, 1);
      previous = color;
      run = x;
    }
  }
}

function hillGrass(biome: Biome, gx: number, gy: number, lift: number): string {
  const wx = (gx + 0.5) / 16;
  const wy = (gy + 0.5) / 16;
  const wave = Math.sin(wx * 1.01 + wy * 0.38) + Math.sin(wy * 1.2 - wx * 0.48) * 0.63 + Math.sin(wx * 2.52 + wy * 2.35) * 0.17;
  const grass = grassTones[biome];
  const shade = Math.max(0, Math.min(4, Math.round(lift + wave * 0.62)));
  const hash = pixelHash(gx, gy);
  if (hash % 41 === 0) return grass[Math.max(0, shade - 1)];
  if (hash % 59 === 0) return grass[Math.min(4, shade + 1)];
  return grass[shade];
}

/** Plateau tops: sheer rims get an inked lip; a ramp blends in like level ground. */
function paintHillTop(ctx: CanvasRenderingContext2D, tx: number, ty: number, px: number, py: number, tile: Tile, biome: Biome) {
  const ramp = tile(tx, ty) === 'ramp';
  const up = (dx: number, dy: number) => isRaisedTile(tile(tx + dx, ty + dy));
  const dropN = !ramp && !up(0, -1);
  const dropW = !ramp && !up(-1, 0);
  const dropE = !ramp && !up(1, 0);
  const notchW = !ramp && !dropN && !dropW && !up(-1, -1);
  const notchE = !ramp && !dropN && !dropE && !up(1, -1);
  const highlight = grassTones[biome][4];
  // The ramp's trodden path runs across the slope, centred on the whole ramp.
  const across = ramp && up(-1, 0) !== up(1, 0);
  let span = [0, 0];
  if (ramp) {
    const step = across ? [0, 1] : [1, 0];
    let a = 0;
    let b = 0;
    while (a < 3 && tile(tx - step[0] * (a + 1), ty - step[1] * (a + 1)) === 'ramp') a++;
    while (b < 3 && tile(tx + step[0] * (b + 1), ty + step[1] * (b + 1)) === 'ramp') b++;
    span = [a, b];
  }
  const dirt = trailDirt[biome];
  fillTile(ctx, px, py, (x, y) => {
    const gx = tx * 16 + x;
    const gy = ty * 16 + y;
    if (ramp) {
      const along = across ? y + span[0] * 16 : x + span[0] * 16;
      const centre = ((span[0] + span[1] + 1) * 16) / 2;
      const wobble = Math.sin((across ? gx : gy) * 0.45) * 1.4;
      const off = Math.abs(along + 0.5 - centre - wobble);
      // The trail narrows as it runs down onto the plains.
      const fromPlains = across ? (up(-1, 0) ? 15 - x : x) : up(0, 1) ? y : 15 - y;
      const halfWidth = 2.4 + (span[0] + span[1]) * 0.8 + fromPlains * 0.12;
      const hash = pixelHash(gx, gy);
      if (off < halfWidth - 1 || (off < halfWidth + 0.6 && hash % 3 !== 0)) return dirt[hash % 7 === 0 ? 1 : hash % 11 === 0 ? 2 : 0];
      return hillGrass(biome, gx, gy, 3.3);
    }
    const edge = Math.min(dropN ? y : 9, dropW ? x : 9, dropE ? 15 - x : 9);
    if (edge <= 1 || (y <= 1 && ((notchW && x <= 1) || (notchE && x >= 14)))) return HILL_INK;
    if (edge === 2) return highlight;
    return hillGrass(biome, gx, gy, 3.7);
  });
  if (ramp) return;
  for (let i = 0; i < 3; i++) {
    const bit = pixelHash(tx * 31 + i, ty * 17 + 5);
    const x = 3 + (bit % 10);
    const y = 3 + ((bit >>> 5) % 10);
    if (biome === 'meadow' && bit % 5 === 0) {
      ctx.fillStyle = '#577f51';
      ctx.fillRect(px + x, py + y, 1, 2);
      ctx.fillStyle = i === 0 ? '#ebd37d' : '#f0e1af';
      ctx.fillRect(px + x, py + y - 1, 2, 1);
    } else if (bit % 3 !== 0) {
      ctx.fillStyle = grassTones[biome][1];
      ctx.fillRect(px + x, py + y, 2, 1);
      ctx.fillRect(px + x + 2, py + y - 1, 1, 1);
    }
  }
}

/** The south cliff face: grass overhang, coursed rock darkening to an inked foot. */
function paintHillFace(ctx: CanvasRenderingContext2D, tx: number, ty: number, px: number, py: number, tile: Tile, biome: Biome, row: number) {
  const rock = hillRock[biome];
  const endW = hillFaceRow(tile, tx - 1, ty) < 0;
  const endE = hillFaceRow(tile, tx + 1, ty) < 0;
  const last = HILL_FACE_ROWS * 16 - 1;
  fillTile(ctx, px, py, (x, y) => {
    const gx = tx * 16 + x;
    const depth = row * 16 + y;
    const drip = 2 + (pixelHash(gx >> 1, ty) % 3);
    if (x === 0 && endW) return HILL_INK;
    if (x === 15 && endE) return HILL_INK;
    if (depth < drip) return hillGrass(biome, gx, ty * 16 + y, 3.1);
    if (depth === drip || depth === last) return HILL_INK;
    if (depth === last - 1) return rock.base;
    const d = depth - drip - 1;
    const course = Math.floor(d / 7);
    const band = d - course * 7;
    const joint = (gx + course * 5 + 3) % 9;
    if (band === 6 || joint === 0) return rock.seam;
    if (depth >= last - 6) return rock.deep;
    if (band === 0 || joint === 1 || (x === 1 && endW)) return rock.light;
    if (x === 14 && endE) return rock.deep;
    return rock.body[pixelHash(Math.floor((gx + course * 5 + 3) / 9), course + ty * 3) % 3];
  });
}

export function paintTile(
  ctx: CanvasRenderingContext2D, tx: number, ty: number, px: number, py: number,
  tile: Tile, biome: Biome, home: Point | null,
) {
  const kind = tile(tx, ty);
  if (kind === 'void') {
    ctx.fillStyle = TILE_INK.void;
    ctx.fillRect(px, py, 16, 16);
    return;
  }
  if (isRaisedTile(kind)) {
    paintHillTop(ctx, tx, ty, px, py, tile, biome);
    return;
  }
  const faceRow = hillFaceRow(tile, tx, ty);
  if (faceRow >= 0) {
    paintHillFace(ctx, tx, ty, px, py, tile, biome, faceRow);
    return;
  }

  const hx = tx + 0.5 - (home?.x ?? 0);
  const hy = ty + 0.5 - (home?.y ?? 0);
  const authored = home !== null && Math.abs(hx) < 17.45 && hy > -9.55 && hy < 10.55 &&
    (kind !== 'cliff' || Math.abs(hy - frontierLedge(hx)) < 1.25);
  const riverCenter = authored ? frontierRiver(hx, hy) : Infinity;
  const pathCenter = authored ? frontierRoad(hx, hy) : Infinity;
  const some = (test: (t: TileType) => boolean) => {
    for (let yy = -1; yy <= 1; yy++) for (let xx = -1; xx <= 1; xx++) if (test(tile(tx + xx, ty + yy))) return true;
    return false;
  };
  const nearWet = authored ? riverCenter < 1.25 : some(wet);
  const nearDusty = authored ? pathCenter < 0.8 : some(dusty);
  const dryGrass: boolean[] = [];
  const grass = grassTones[biome];
  for (let y = 0; y < 16; y++) {
    let previous = '';
    let run = 0;
    for (let x = 0; x <= 16; x++) {
      let color = '';
      if (x < 16) {
        const gx = tx * 16 + x;
        const gy = ty * 16 + y;
        const wx = (gx + 0.5) / 16;
        const wy = (gy + 0.5) / 16;
        const dx = wx - (home?.x ?? 0);
        const dy = wy - (home?.y ?? 0);
        const hash = pixelHash(gx, gy);
        const erode = Math.sin(gx * 0.318 + gy * 0.12) * 0.04 + Math.cos(gy * 0.29) * 0.024 + (hash % 5) * 0.007;
        const wave = Math.sin(wx * 1.01 + wy * 0.38) + Math.sin(wy * 1.2 - wx * 0.48) * 0.63 + Math.sin(wx * 2.52 + wy * 2.35) * 0.17;
        const ledge = authored ? frontierLedge(dx) : -Infinity;
        const river = nearWet ? authored ? frontierRiver(dx, dy) + erode
          : 0.53 - coverage(tile, wx, wy, wet) + erode : Infinity;
        const bridge = authored && onFrontierBridge(dx, dy);
        const road = nearDusty ? authored ? frontierRoad(dx, dy) + erode
          : 0.56 - coverage(tile, wx, wy, dusty) + erode : Infinity;
        const cliff = authored && dy >= ledge && dy < ledge + 0.94 && road > 0.18 && river > 0.18;
        const raised = authored && dy < ledge;
        const deep = authored ? -0.83 : -0.34;
        if (river < 0.02 || (bridge && river < 0.15)) {
          color = river > -0.079 ? '#8eb5a0' : river > -0.24 ? '#5d9e9d' : river > deep ? '#41899a' : '#39788e';
          if (hash % 39 === 0) color = river > -0.24 ? '#83b1a5' : '#48899a';
        } else if (river < (authored ? 0.15 : 0.095)) {
          color = river < 0.07 ? '#768a66' : '#acaa72';
        } else if (cliff) {
          color = stoneFace(dy, ledge, gx, gy);
        } else if (kind === 'cliff' && !authored) {
          color = stoneFace(y / 16, -0.02, gx, gy);
        } else if (kind === 'corrupted') {
          color = wave > 0.15 ? '#695163' : '#5c485b';
          if (hash % 37 === 0) color = '#846b72';
        } else if (road < 0 || (!authored && kind === 'sand')) {
          color = road > -0.075 ? '#a89258' : wave > 0.68 ? '#c5a367' : '#bb985d';
          if (hash % 29 === 0) color = '#cfb077';
          if (hash % 46 === 0) color = '#a78355';
          const paving = kind === 'cobble' || (authored && Math.hypot(dx / 1.95, dy / 1.22) < 1 && (Math.floor(gx / 6) + Math.floor(gy / 4)) % 4 !== 0);
          if (paving && (gx + 2 * Math.floor(gy / 4)) % 6 > 0 && gy % 4 > 0) {
            color = hash % 8 === 0 ? '#cebd96' : wave > 0.2 ? '#bfb08c' : '#b2a283';
          }
        } else {
          const shade = Math.max(0, Math.min(4, Math.round((raised ? 1 : 2.65) + wave * 0.83 + (kind === 'meadow' ? 0.33 : 0))));
          color = grass[shade];
          if (hash % 45 === 0) color = grass[Math.max(0, shade - 1)];
          if (hash % 65 === 0) color = grass[Math.min(4, shade + 1)];
          dryGrass[y * 16 + x] = true;
        }
      }
      if (color === previous) continue;
      if (previous) {
        ctx.fillStyle = previous;
        ctx.fillRect(px + run, py + y, x - run, 1);
      }
      previous = color;
      run = x;
    }
  }

  const seed = pixelHash(tx, ty);
  const fleck = (x: number, y: number, color: string, w = 1, h = 1) => {
    ctx.fillStyle = color;
    ctx.fillRect(px + x, py + y, w, h);
  };
  for (let i = 0; i < 5; i++) {
    const bit = pixelHash(seed % 12091, i + ty * 9);
    const x = 1 + bit % 12;
    const y = 2 + ((bit >>> 6) % 12);
    if (!dryGrass[y * 16 + x] || !dryGrass[(y - 1) * 16 + x + 2]) continue;
    if (i > 1 && seed % 7 < 2 && biome === 'meadow') {
      fleck(x, y, '#577f51', 1, 2);
      fleck(x + (i % 2), y - 1, i === 2 ? '#ebd37d' : i === 3 ? '#f0e1af' : '#bb9b8f', 2);
      if (i === 3) fleck(x + 1, y - 2, '#d8b16b');
    } else if (i < 3) {
      fleck(x, y, grass[0], 2);
      fleck(x + 2, y - 1, grass[1]);
      if (bit % 4 === 0) fleck(x + 1, y - 2, grass[4]);
    }
  }

  // Hills cast shadows to the east (light comes from the north-west) ...
  if (isRaisedTile(tile(tx - 1, ty)) || hillFaceRow(tile, tx - 1, ty) >= 0) {
    ctx.fillStyle = 'rgba(24, 28, 40, 0.3)';
    ctx.fillRect(px, py, 3, 16);
    ctx.fillStyle = 'rgba(24, 28, 40, 0.14)';
    ctx.fillRect(px + 3, py, 2, 16);
  }
  // ... and over the ground at the foot of their cliff face.
  if (hillFaceRow(tile, tx, ty - 1) === HILL_FACE_ROWS - 1) {
    ctx.fillStyle = 'rgba(24, 28, 40, 0.34)';
    ctx.fillRect(px, py, 16, 2);
    ctx.fillStyle = 'rgba(24, 28, 40, 0.16)';
    ctx.fillRect(px, py + 2, 16, 2);
  }
}