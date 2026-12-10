import { frontierLedge, frontierRiver, frontierRoad, onFrontierBridge } from './frontierLayout';
import type { CampaignRealmConfig, TileType } from './types';

type Biome = CampaignRealmConfig['biome'];
type Tile = (tx: number, ty: number) => TileType;
type Elevation = (tx: number, ty: number) => number;
type Point = { x: number; y: number };

interface CliffPalette {
  outline: string;
  seam: string;
  overhang: string;
  rim: string;
  upper: readonly [string, string, string];
  upperHi: string;
  lower: readonly [string, string, string];
  lowerBase: string;
  moss: string;
  lipHi: string;
  lipMid: string;
  shadow: string;
  miniTop: string;
  miniCliff: string;
}

const grassTones: Record<Biome, string[]> = {
  meadow: ['#608855', '#6a9454', '#759d56', '#7ca359', '#85a85c'],
  amber: ['#956951', '#a47752', '#ad8255', '#b88c56', '#bc935c'],
  obsidian: ['#3e5261', '#475b66', '#4a6569', '#52706d', '#5a7672'],
};

const cliffPalettes: Record<Biome, CliffPalette> = {
  meadow: {
    outline: '#2f3240', seam: '#525362', overhang: '#5d6070', rim: '#b7b393',
    upper: ['#94918c', '#88858b', '#7e7d87'], upperHi: '#aba89c',
    lower: ['#767682', '#6b6d7a', '#636674'], lowerBase: '#535766',
    moss: '#5c8452', lipHi: '#a1bf6c', lipMid: '#689152', shadow: '#456446',
    miniTop: '#96b866', miniCliff: '#595c6b',
  },
  amber: {
    outline: '#382728', seam: '#5c403a', overhang: '#6c4b41', rim: '#d4ba8d',
    upper: ['#ae8260', '#9f7354', '#92694f'], upperHi: '#c49872',
    lower: ['#875f4a', '#7a5443', '#6e4d3f'], lowerBase: '#5d4137',
    moss: '#99724e', lipHi: '#cfab6c', lipMid: '#a1754e', shadow: '#6f4e3f',
    miniTop: '#cea46a', miniCliff: '#785445',
  },
  obsidian: {
    outline: '#1a1f28', seam: '#2c3340', overhang: '#333b49', rim: '#8d98a2',
    upper: ['#5c6674', '#505a68', '#46505e'], upperHi: '#747f8d',
    lower: ['#424c5a', '#394250', '#313a47'], lowerBase: '#272f3b',
    moss: '#48666a', lipHi: '#708f89', lipMid: '#486366', shadow: '#293844',
    miniTop: '#64837d', miniCliff: '#3a4350',
  },
};

export const TILE_INK: Record<TileType, string> = {
  grass: '#618a55', meadow: '#87a859', dirt: '#b88e53', cobble: '#b2ae87',
  sand: '#b1ad72', water: '#407e91', cliff: '#70717c', corrupted: '#5c475e', void: '#101520',
};

export function getMinimapTileInk(kind: TileType, biome: Biome, elevated: boolean): string {
  const pal = cliffPalettes[biome];
  if (kind === 'cliff') return pal.miniCliff;
  if (elevated && (kind === 'grass' || kind === 'meadow')) return pal.miniTop;
  return TILE_INK[kind];
}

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
const stoneFace = (y: number, ledge: number, gx: number, gy: number, pal: CliffPalette = cliffPalettes.meadow) => {
  const depth = Math.floor((y - ledge) * 16);
  const course = Math.floor(depth / 5);
  const joint = (gx + course * 3 + 2774) % 11;
  const seam = (depth + 20) % 5;
  if (depth < 1) return pal.rim;
  if (depth > 11) return depth === 12 ? pal.outline : pal.shadow;
  if (joint === 0 || seam === 4) return pal.seam;
  if (seam === 0 || joint === 1) return pal.upperHi;
  return pal.upper[pixelHash(Math.floor((gx + course * 3) / 11), Math.floor(gy / 4)) % 3];
};

function rockColumn(gx: number, rowBand: number) {
  // Varied organic crag pillar widths (6-11 logical px) instead of uniform bricks
  const warped = gx + Math.floor(Math.sin(gx * 0.27 + rowBand * 1.9) * 2.1) + rowBand * 5 + 2048;
  const id = Math.floor(warped / 9);
  const local = warped % 9;
  const h = pixelHash(id, rowBand * 17 + 3);
  return { id, local, h };
}

function paintUpperCliffPixel(x: number, y: number, gx: number, ty: number, pal: CliffPalette, leftEdge: boolean, rightEdge: boolean): string {
  if ((leftEdge && x <= 1) || (rightEdge && x >= 14)) return pal.outline;
  const drip = pixelHash(gx, ty * 13);
  const tuft = drip % 5 === 0 ? 3 : drip % 3 === 0 ? 2 : 0;
  if (y === 0) return tuft >= 3 ? pal.moss : pal.outline;
  if (y < tuft) return y === tuft - 1 ? pal.outline : (drip % 2 === 0 ? pal.lipMid : pal.moss);
  const ledgeWave = Math.floor(Math.sin(gx * 0.34 + ty) * 1.3);
  if (y <= 2 + (drip % 2)) return pal.overhang;
  const splitY = 9 + ledgeWave;
  const band = y < splitY ? 0 : 1;
  const { local, h } = rockColumn(gx, ty * 3 + band);
  if (y === splitY && h % 4 !== 0) return pal.seam;
  if (y === splitY + 1 && local > 0 && local < 8 && h % 3 !== 0) return pal.upperHi;
  if (local === 0) return y > 4 || h % 2 === 0 ? pal.seam : pal.overhang;
  if (local === 1 && band === 0 && y >= 4 && y < splitY - 1 && h % 2 === 0) return pal.upperHi;
  if (local === 7 && h % 3 === 0 && y > 3) return pal.lower[0];
  if (h % 5 === 0 && local === 4 && y >= 5 && y <= 11) return pal.seam;
  if (band === 0 && y <= 4 && local >= 2 && local <= 6 && h % 3 === 0) return pal.rim;
  return pal.upper[h % 3];
}

function paintLowerCliffPixel(x: number, y: number, gx: number, ty: number, pal: CliffPalette, leftEdge: boolean, rightEdge: boolean): string {
  const baseDrop = pixelHash(Math.floor(gx / 3), ty * 29) % 2;
  const baseLine = 12 + baseDrop;
  if (y > baseLine + 1) {
    if ((leftEdge && x === 0) || (rightEdge && x === 15)) return '';
    return pal.shadow;
  }
  if ((leftEdge && x <= 1) || (rightEdge && x >= 14)) {
    return y > baseLine ? '' : pal.outline;
  }
  if (y >= baseLine) return y === baseLine && pixelHash(gx, ty * 23) % 5 === 0 ? pal.lowerBase : pal.outline;
  const ledgeWave = Math.floor(Math.cos(gx * 0.31 + ty) * 1.2);
  const splitY = 5 + ledgeWave;
  const band = y < splitY ? 2 : 3;
  const { local, h } = rockColumn(gx, ty * 3 + band);
  if (y >= baseLine - 2) return local === 0 ? pal.outline : (local === 2 && h % 3 === 0 ? pal.lower[2] : pal.lowerBase);
  if (y === splitY && h % 3 !== 0) return pal.seam;
  if (y === splitY + 1 && local > 1 && local < 7 && h % 2 === 0) return pal.lower[0];
  if (local === 0) return y >= 2 ? pal.seam : pal.lowerBase;
  if (local === 1 && h % 3 === 0 && y !== splitY) return pal.upper[2];
  if (local === 8 && h % 2 === 0) return pal.lowerBase;
  if (h % 6 === 0 && local === 5 && y >= 3 && y <= 9) return pal.seam;
  return pal.lower[h % 3];
}

export function paintTile(
  ctx: CanvasRenderingContext2D, tx: number, ty: number, px: number, py: number,
  tile: Tile, biome: Biome, home: Point | null, elev: Elevation = () => 0,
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
  const pal = cliffPalettes[biome];
  const isAuth = (cx: number, cy: number) => home !== null &&
    Math.abs(cx + 0.5 - home.x) < 17.45 && cy + 0.5 - home.y > -9.55 && cy + 0.5 - home.y < 10.55;
  const isHillTop = (cx: number, cy: number) => !isAuth(cx, cy) && elev(cx, cy) > 0 && tile(cx, cy) !== 'cliff';
  const isUpperFront = (cx: number, cy: number) => !isAuth(cx, cy) && tile(cx, cy) === 'cliff' && isHillTop(cx, cy - 1);
  const isLowerFront = (cx: number, cy: number) => !isAuth(cx, cy) && tile(cx, cy) === 'cliff' && !isUpperFront(cx, cy) && isUpperFront(cx, cy - 1);
  const tileHillTop = isHillTop(tx, ty);
  const tileUpper = isUpperFront(tx, ty);
  const tileLower = isLowerFront(tx, ty);
  const flankSide: -1 | 0 | 1 = !authored && kind === 'cliff' && !tileUpper && !tileLower
    ? (isHillTop(tx + 1, ty) || isUpperFront(tx + 1, ty) || isLowerFront(tx + 1, ty)) ? -1
      : (isHillTop(tx - 1, ty) || isUpperFront(tx - 1, ty) || isLowerFront(tx - 1, ty)) ? 1 : 0
    : 0;
  const flankAdjX = tx - flankSide;
  const upperLeftEdge = tileUpper && (tile(tx - 1, ty) !== 'cliff' || isHillTop(tx - 1, ty) || isLowerFront(tx - 1, ty));
  const upperRightEdge = tileUpper && (tile(tx + 1, ty) !== 'cliff' || isHillTop(tx + 1, ty) || isLowerFront(tx + 1, ty));
  const lowerLeftEdge = tileLower && (tile(tx - 1, ty) !== 'cliff' || isHillTop(tx - 1, ty));
  const lowerRightEdge = tileLower && (tile(tx + 1, ty) !== 'cliff' || isHillTop(tx + 1, ty));
  const southCliffRim = tileHillTop && tile(tx, ty + 1) === 'cliff';
  const westCliffRim = tileHillTop && tile(tx - 1, ty) === 'cliff';
  const eastCliffRim = tileHillTop && tile(tx + 1, ty) === 'cliff';
  const northSlopeRim = tileHillTop && elev(tx, ty - 1) === 0 && tile(tx, ty - 1) !== 'cliff';
  const southShadowFull = !authored && elev(tx, ty) === 0 && kind !== 'cliff' && kind !== 'water' && isLowerFront(tx, ty - 1);
  const southShadowWest = !authored && elev(tx, ty) === 0 && kind !== 'cliff' && kind !== 'water' && tile(tx, ty - 1) === 'cliff' && isLowerFront(tx + 1, ty - 1);
  const southShadowEast = !authored && elev(tx, ty) === 0 && kind !== 'cliff' && kind !== 'water' && tile(tx, ty - 1) === 'cliff' && isLowerFront(tx - 1, ty - 1);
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
        } else if (tileUpper) {
          color = paintUpperCliffPixel(x, y, gx, ty, pal, upperLeftEdge, upperRightEdge);
        } else if (tileLower) {
          color = paintLowerCliffPixel(x, y, gx, ty, pal, lowerLeftEdge, lowerRightEdge);
        } else if (flankSide !== 0) {
          const ix = flankSide === -1 ? x : 15 - x;
          const adjTop = isHillTop(flankAdjX, ty);
          const adjUpper = isUpperFront(flankAdjX, ty);
          const adjLower = isLowerFront(flankAdjX, ty);
          const isCap = adjTop && tile(tx, ty - 1) !== 'cliff';
          const isFrontCornerTop = adjTop && isUpperFront(flankAdjX, ty + 1);
          const wobble = Math.round(Math.sin(gy * 0.34 + tx * 2.1) * 0.55);
          const tCap = Math.max(0, Math.min(1, y / 15));
          const edge = isCap
            ? Math.round(15 - tCap * tCap * 10)
            : adjLower && y >= 10 ? 5 + Math.min(3, y - 10) : 5 + wobble;
          const grassCap = isCap ? Math.min(15, edge + 4 + Math.round(tCap * 3)) : 12 + wobble;
          if (ix < edge) {
            const shadowReach = flankSide === 1 && (!isCap || y >= 6) && !(adjLower && y > 13) ? 3 - (hash % 2) : 0;
            if (shadowReach > 0 && ix >= edge - shadowReach) color = pal.shadow;
          } else if (ix === edge && !(adjLower && y >= 13)) {
            color = isCap && y < 3 ? pal.seam : pal.outline;
          } else if (ix > edge) {
            if (adjUpper) {
              if (ix === edge + 1) color = flankSide === -1 ? pal.upperHi : pal.lowerBase;
              else color = paintUpperCliffPixel(x, y, gx, ty, pal, false, false);
            } else if (adjLower) {
              color = y >= 13
                ? (y === 13 && ix >= edge + 1 ? pal.outline : (ix >= edge ? pal.shadow : ''))
                : ix === edge + 1 && y < 12 ? (flankSide === -1 ? pal.upper[2] : pal.lowerBase) : paintLowerCliffPixel(x, y, gx, ty, pal, false, false);
            } else if (adjTop) {
              if (isFrontCornerTop && y >= 12 && ix >= grassCap - 1) {
                color = y === 15 ? pal.outline : y === 12 ? pal.lipHi : pal.lipMid;
              } else if (ix >= grassCap + 2) {
                const topShade = Math.max(0, Math.min(4, Math.round((isCap ? 2.75 + tCap * 0.7 : 3.45) + wave * 0.83)));
                color = grass[topShade];
              } else if (ix === grassCap + 1) {
                color = flankSide === -1 ? pal.lipHi : pal.lipMid;
              } else if (ix === grassCap) {
                color = pal.lipMid;
              } else if (ix === grassCap - 1) {
                color = pal.outline;
              } else {
                const band = Math.floor(gy / 6);
                const fh = pixelHash(tx * 11 + band, ty);
                const seamY = (gy + (flankSide === -1 ? 1 : 3)) % 6 === 0 && fh % 3 !== 0;
                color = seamY ? pal.seam
                  : ix === edge + 1 ? (flankSide === -1 ? pal.upperHi : pal.lowerBase)
                    : ix === grassCap - 2 ? pal.overhang
                      : (flankSide === -1 ? pal.upper : pal.lower)[fh % 3];
              }
            }
          }
        } else if (kind === 'cliff' && !authored) {
          color = stoneFace(y / 16, -0.02, gx, gy, pal);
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
        }
        if (!color) {
          const hillLift = tileHillTop
            ? northSlopeRim ? (y / 15) * 0.82 : 0.82
            : 0;
          const shade = Math.max(0, Math.min(4, Math.round((raised ? 1 : 2.65 + hillLift) + wave * 0.83 + (kind === 'meadow' ? 0.33 : 0))));
          color = grass[shade];
          if (hash % 45 === 0) color = grass[Math.max(0, shade - 1)];
          if (hash % 65 === 0) color = grass[Math.min(4, shade + 1)];
          if (southCliffRim) {
            const lip = 12 + (pixelHash(gx, ty * 5) % 2);
            if (y === 15) color = pixelHash(gx, ty * 7 + 3) % 4 === 0 ? pal.lipMid : pal.outline;
            else if (y >= lip) color = pal.lipMid;
            else if (y === lip - 1) color = pal.lipHi;
          }
          if (westCliffRim && x === 0 && y < 13 && hash % 3 === 0) color = pal.lipHi;
          if (eastCliffRim && x === 15 && y < 13 && hash % 3 === 0) color = pal.lipMid;
          if (
            (southShadowFull || (southShadowWest && x >= 6) || (southShadowEast && x <= 9)) &&
            y < 3 + (pixelHash(Math.floor(gx / 2), ty * 3) % 2)
          ) {
            color = pal.shadow;
          } else if (kind !== 'cliff' && !(southCliffRim && y >= 10)) {
            dryGrass[y * 16 + x] = true;
          }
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