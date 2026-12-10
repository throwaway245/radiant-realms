import { TILE_SIZE } from './realms';

/**
 * Two-tier fog of war (see docs/PROJECT.md):
 *  - never seen        -> completely black
 *  - seen, not in view -> dark / grayed out (no dynamic things drawn there)
 *  - currently in view -> fully visible
 *
 * State lives on a 1-cell-per-tile grid. Two tiny canvases (1 px per tile) are
 * kept in sync and drawn scaled-up with smoothing so the fog edge is soft.
 */
export class FogOfWar {
  readonly w: number;
  readonly h: number;
  readonly explored: Uint8Array;
  readonly visible: Uint8Array;
  readonly inWorld: Uint8Array;
  readonly darkCanvas: HTMLCanvasElement;
  readonly grayCanvas: HTMLCanvasElement;
  exploredPct = 0;

  private darkCtx: CanvasRenderingContext2D;
  private grayCtx: CanvasRenderingContext2D;
  private darkImg: ImageData;
  private grayImg: ImageData;
  private playableTiles = 0;

  constructor(w: number, h: number, inWorld: Uint8Array) {
    this.w = w;
    this.h = h;
    this.inWorld = inWorld;
    this.explored = new Uint8Array(w * h);
    this.visible = new Uint8Array(w * h);
    for (let i = 0; i < inWorld.length; i++) this.playableTiles += inWorld[i];

    this.darkCanvas = document.createElement('canvas');
    this.darkCanvas.width = w;
    this.darkCanvas.height = h;
    this.darkCtx = this.darkCanvas.getContext('2d')!;
    this.darkImg = this.darkCtx.createImageData(w, h);

    this.grayCanvas = document.createElement('canvas');
    this.grayCanvas.width = w;
    this.grayCanvas.height = h;
    this.grayCtx = this.grayCanvas.getContext('2d')!;
    this.grayImg = this.grayCtx.createImageData(w, h);

    this.commit();
  }

  beginFrame(): void {
    this.visible.fill(0);
  }

  /** Reveal a disc (world px) — marks tiles as visible AND explored. */
  reveal(wx: number, wy: number, radiusPx: number): void {
    const r = radiusPx / TILE_SIZE;
    const cx = wx / TILE_SIZE;
    const cy = wy / TILE_SIZE;
    const x0 = Math.max(0, Math.floor(cx - r));
    const x1 = Math.min(this.w - 1, Math.ceil(cx + r));
    const y0 = Math.max(0, Math.floor(cy - r));
    const y1 = Math.min(this.h - 1, Math.ceil(cy + r));
    const r2 = r * r;
    for (let ty = y0; ty <= y1; ty++) {
      const dy = ty + 0.5 - cy;
      for (let tx = x0; tx <= x1; tx++) {
        const dx = tx + 0.5 - cx;
        if (dx * dx + dy * dy <= r2) {
          const i = ty * this.w + tx;
          this.visible[i] = 1;
          this.explored[i] = 1;
        }
      }
    }
  }

  /** Rebuild the overlay textures from the current grids. */
  commit(): void {
    const d = this.darkImg.data;
    const g = this.grayImg.data;
    let exploredPlayable = 0;
    for (let i = 0; i < this.w * this.h; i++) {
      const o = i * 4;
      if (!this.inWorld[i]) {
        d[o] = 0;
        d[o + 1] = 0;
        d[o + 2] = 0;
        d[o + 3] = 255;
        g[o + 3] = 0;
      } else if (!this.explored[i]) {
        d[o] = 4;
        d[o + 1] = 3;
        d[o + 2] = 10;
        d[o + 3] = 255;
        g[o + 3] = 0;
      } else if (!this.visible[i]) {
        exploredPlayable++;
        d[o] = 14;
        d[o + 1] = 12;
        d[o + 2] = 30;
        d[o + 3] = 128;
        g[o] = 128;
        g[o + 1] = 128;
        g[o + 2] = 128;
        g[o + 3] = 255;
      } else {
        exploredPlayable++;
        d[o + 3] = 0;
        g[o + 3] = 0;
      }
    }
    this.darkCtx.putImageData(this.darkImg, 0, 0);
    this.grayCtx.putImageData(this.grayImg, 0, 0);
    this.exploredPct = this.playableTiles
      ? Math.round((exploredPlayable / this.playableTiles) * 100)
      : 0;
  }

  private idx(wx: number, wy: number): number {
    const tx = Math.floor(wx / TILE_SIZE);
    const ty = Math.floor(wy / TILE_SIZE);
    if (tx < 0 || ty < 0 || tx >= this.w || ty >= this.h) return -1;
    return ty * this.w + tx;
  }

  isVisible(wx: number, wy: number): boolean {
    const i = this.idx(wx, wy);
    return i >= 0 && this.visible[i] === 1;
  }

  isExplored(wx: number, wy: number): boolean {
    const i = this.idx(wx, wy);
    return i >= 0 && this.explored[i] === 1;
  }
}
