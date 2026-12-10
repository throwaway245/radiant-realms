import { frontierLedge, frontierRiver, frontierRoad, onFrontierBridge } from './frontierLayout';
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
  sand: '#b1ad72', water: '#407e91', cliff: '#70717c', corrupted: '#5c475e', void: '#101520',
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
}