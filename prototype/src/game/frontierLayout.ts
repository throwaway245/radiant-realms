import type { PlayerBuildingKind, TileType } from './types';

type Point = readonly [number, number];
type Stroke = readonly Point[];

export const FRONTIER_BUILDINGS: readonly [PlayerBuildingKind, number, number][] = [
  ['cottage', -4.25, -0.85],
  ['cottage', -4.85, 2.13],
  ['windmill', 4.65, -0.7],
  ['barracks', 3.98, 2.38],
];

export const FRONTIER_BRIDGE = { x: 6.0, top: 3.15, bottom: 6.8, halfWidth: 0.54 };
export const FRONTIER_CAMP_SITE = { x: -3.2, y: -3.58 };

const stream: Stroke = [
  [-13.9, -20], [-9.4, -11], [-9.1, -7.3], [-10.4, -4.7],
  [-11.35, -1.32], [-10.8, 1.23], [-8.9, 3.48], [-6.45, 4.65],
  [-3.55, 5.15], [-0.8, 5.0], [2.2, 5.32], [5.0, 5.14],
  [7.7, 4.36], [10.35, 3.24], [13.65, 2.6], [16.8, 2.8], [23, 5.96],
];

const roads: Stroke[] = [
  [[-9.1, 0.75], [-6.7, 0.98], [-4.8, 0.6], [-2.4, 1.13], [-0.65, 1.77], [1.2, 1.63], [3.15, 0.92], [5.3, 1.05], [8.05, 0.75], [9.8, -0.4], [11.22, -2.1], [14.5, -3.2], [19, -4.0]],
  [[-2.8, 1], [-4.15, 1.95], [-4.92, 3.86]],
  [[3.1, 1.0], [4.55, 1.9], [6.0, 3.25], [6.0, 6.63], [7.8, 8.15], [11.0, 9.2], [15.1, 9.5]],
  [[2.7, 1.2], [2.89, -0.9], [3.32, -2.9], [3.58, -6.45], [4.45, -9.5], [7.0, -13.5]],
  [[-4, 0.55], [-4.08, -2.7], [-5.15, -4.55], [-6.33, -6.1], [-6.73, -8.5]],
  [[-0.08, 1.5], [0.1, -0.95]],
];

function sqDistanceToStroke(x: number, y: number, points: Stroke): number {
  let best = Infinity;
  for (let i = 1; i < points.length; i++) {
    const [ax, ay] = points[i - 1];
    const [bx, by] = points[i];
    const dx = bx - ax;
    const dy = by - ay;
    const t = Math.max(0, Math.min(1, ((x - ax) * dx + (y - ay) * dy) / (dx * dx + dy * dy)));
    const ox = x - ax - dx * t;
    const oy = y - ay - dy * t;
    best = Math.min(best, ox * ox + oy * oy);
  }
  return best;
}

export function frontierRiver(x: number, y: number) {
  return Math.sqrt(sqDistanceToStroke(x, y, stream)) - (1.51 + Math.sin(x * 0.48 + y * 0.18) * 0.17);
}

export function frontierRoad(x: number, y: number) {
  let d = Infinity;
  for (const route of roads) d = Math.min(d, sqDistanceToStroke(x, y, route));
  const plaza = Math.hypot(x / 2.27, (y + 0.23) / 1.66) - 1;
  return Math.min(Math.sqrt(d) - 0.32, plaza);
}

export function frontierLedge(x: number) {
  if (x > -8.45 && x < -6.0) return -5.33 + Math.sin(x * 1.16) * 0.36;
  if (x > -5.99 && x < 2.86) return -5.95 + Math.sin(x * 0.66) * 0.53;
  if (x > 4.3 && x < 14.3) return -5.55 + Math.sin(x * 0.56) * 0.66;
  return -Infinity;
}

/** Raised northern terrace directly above the authored Chapter I stone ledge. */
export function isOnFrontierTerrace(x: number, y: number): boolean {
  if (x <= -8.45 || x >= 14.3 || y <= -9.5) return false;
  let ledge = frontierLedge(x);
  if (!Number.isFinite(ledge)) {
    if (x >= -6.0 && x <= -5.99) ledge = -5.56;
    else if (x >= 2.86 && x <= 4.3) ledge = -5.45 + ((x - 2.86) / (4.3 - 2.86)) * 0.34;
    else return false;
  }
  return y < ledge;
}

export function onFrontierBridge(x: number, y: number) {
  return Math.abs(x - FRONTIER_BRIDGE.x) <= FRONTIER_BRIDGE.halfWidth + 0.1 && y > FRONTIER_BRIDGE.top && y < FRONTIER_BRIDGE.bottom;
}

export function frontierTile(x: number, y: number, current: TileType): TileType {
  if (current === 'cliff' || current === 'void' || Math.abs(x) > 17.9 || y < -9.9 || y > 10.9) return current;
  const river = frontierRiver(x, y);
  const ledge = frontierLedge(x);
  if (onFrontierBridge(x, y)) return 'cobble';
  if (river < 0.04) return 'water';
  if (river < 0.37) return 'sand';
  if (y > ledge && y <= ledge + 0.84 && frontierRoad(x, y) > 0.23) return 'cliff';
  if (frontierRoad(x, y) < 0.12) return 'dirt';
  return Math.sin(x * 0.62 + y * 0.23) + Math.cos(y * 0.71) > 0.57 ? 'meadow' : 'grass';
}

export type FrontierProp = 'well' | 'barrels' | 'cart' | 'fence' | 'torch' | 'field' | 'reeds' | 'boulder' | 'lilies' | 'small_rock' | 'mushroom' | 'supply';

export const FRONTIER_PROPS: readonly [FrontierProp, number, number][] = [
  ['well', -2.65, 2.75], ['cart', 1.95, 3.04], ['barrels', 2.62, 3.30],
  ['barrels', -5.08, 0.04], ['barrels', 5.55, 0.55], ['barrels', -3.74, 3.74],
  ['field', 6.52, -1.46], ['field', 8.11, -1.46], ['field', 7.39, -2.78],
  ['fence', -6.13, 3.45], ['fence', -7.02, 3.45], ['fence', 5.96, -3.75], ['fence', 6.91, -3.75], ['fence', 7.86, -3.75], ['fence', 8.81, -3.75],
  ['fence', -3.04, -2.27], ['fence', -2.16, -2.27], ['fence', 0.89, -2.27], ['fence', 1.77, -2.27],
  ['torch', -0.94, 1.51], ['torch', 0.97, 1.51], ['torch', 5.42, 3.43], ['torch', 6.64, 3.43],
  ['reeds', -9.5, 2.07], ['reeds', -7.07, 3.78], ['reeds', -6.12, 5.94], ['reeds', 2.56, 4.2],
  ['reeds', 7.86, 5.75], ['reeds', 9.14, 2.72], ['reeds', 13.7, 4.0], ['reeds', -11.96, -3.91],
  ['boulder', -8.14, -4.9], ['boulder', -8.84, -4.66], ['boulder', 0.63, -4.97], ['boulder', 1.69, -4.88],
  ['boulder', 10.24, -4.0], ['boulder', 10.86, -4.39], ['boulder', -8.92, 6.36], ['boulder', 11.42, 4.66],
  ['lilies', -9.34, 3.64], ['lilies', -10.98, -0.5], ['lilies', -4.48, 5.41], ['lilies', 1.46, 5.91], ['lilies', 10.7, 3.63],
  ['small_rock', -7.31, -0.54], ['small_rock', -8.31, 2.17], ['small_rock', -12.26, -2.2], ['small_rock', 8.08, 1.3], ['small_rock', 12.12, -1.11],
  ['mushroom', -6.96, -1.61], ['mushroom', -8.25, -2.14], ['mushroom', -1.08, -6.35], ['mushroom', 2.46, -3.31], ['mushroom', 10.68, -2.92], ['mushroom', 13.54, 0.25],
  ['supply', -5.38, 3.22], ['supply', 4.53, 3.45], ['supply', 6.42, -0.74], ['supply', 1.82, -0.48],
];

export const FRONTIER_GROVES: readonly [number, number, number, number][] = [
  [-14.9, -4.6, 4.4, 5.3], [-14.1, 2.3, 2.9, 4.0], [-7.05, -3.55, 2.15, 2.6],
  [-4.45, -7.02, 4.9, 2.3], [1.1, -7.65, 3.3, 2.25], [7.25, -7.21, 3.15, 2.3],
  [12.66, -5.7, 4.7, 3.4], [13.05, -0.77, 2.4, 1.66], [10.52, -2.16, 2.22, 1.8],
  [-8.5, 7.64, 5.8, 2.3], [-1.35, 8.5, 4.5, 1.9], [10.3, 7, 3.65, 2.65], [15.2, 5.91, 3.55, 2.5],
];