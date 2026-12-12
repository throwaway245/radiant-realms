/**
 * Navigation for a continuous world.
 *
 * Positions are never grid-snapped. To let troops walk around buildings and
 * terrain we rasterise obstacles onto a fine (half-tile) walkability grid and
 * run A* over it, then string-pull the result so units still walk in smooth,
 * free-form straight lines.
 */
export const NAV_CELL = 24;

export interface Pt {
  x: number;
  y: number;
}

export interface ObstacleRect {
  left: number;
  top: number;
  right: number;
  bottom: number;
}

export class NavGrid {
  readonly cols: number;
  readonly rows: number;
  private terrain: Uint8Array;
  private blocked: Uint8Array;
  private g: Float32Array;
  private parent: Int32Array;
  private seen: Int32Array;
  private closed: Int32Array;
  private stamp = 0;

  constructor(sizePx: number, terrainBlockedAt: (x: number, y: number) => boolean) {
    this.cols = Math.ceil(sizePx / NAV_CELL);
    this.rows = this.cols;
    const n = this.cols * this.rows;
    this.terrain = new Uint8Array(n);
    this.blocked = new Uint8Array(n);
    this.g = new Float32Array(n);
    this.parent = new Int32Array(n);
    this.seen = new Int32Array(n);
    this.closed = new Int32Array(n);
    this.updateTerrain(terrainBlockedAt);
  }

  /** Recalculate static walkability when frozen water thaws or freezes. */
  updateTerrain(terrainBlockedAt: (x: number, y: number) => boolean): void {
    for (let cy = 0; cy < this.rows; cy++) {
      for (let cx = 0; cx < this.cols; cx++) {
        const x = (cx + 0.5) * NAV_CELL;
        const y = (cy + 0.5) * NAV_CELL;
        const bad =
          terrainBlockedAt(x, y) ||
          terrainBlockedAt(x - 9, y - 9) ||
          terrainBlockedAt(x + 9, y - 9) ||
          terrainBlockedAt(x - 9, y + 9) ||
          terrainBlockedAt(x + 9, y + 9);
        this.terrain[cy * this.cols + cx] = bad ? 1 : 0;
      }
    }
    this.blocked.set(this.terrain);
  }

  /** Re-stamp dynamic obstacles (buildings) on top of the static terrain. */
  rebuild(rects: ObstacleRect[], pad = 4): void {
    this.blocked.set(this.terrain);
    for (const r of rects) {
      const cx0 = Math.max(0, Math.floor((r.left - pad) / NAV_CELL));
      const cx1 = Math.min(this.cols - 1, Math.floor((r.right + pad) / NAV_CELL));
      const cy0 = Math.max(0, Math.floor((r.top - pad) / NAV_CELL));
      const cy1 = Math.min(this.rows - 1, Math.floor((r.bottom + pad) / NAV_CELL));
      for (let cy = cy0; cy <= cy1; cy++) {
        for (let cx = cx0; cx <= cx1; cx++) {
          this.blocked[cy * this.cols + cx] = 1;
        }
      }
    }
  }

  isBlocked(x: number, y: number): boolean {
    const cx = Math.floor(x / NAV_CELL);
    const cy = Math.floor(y / NAV_CELL);
    if (cx < 0 || cy < 0 || cx >= this.cols || cy >= this.rows) return true;
    return this.blocked[cy * this.cols + cx] === 1;
  }

  nearestWalkable(x: number, y: number, maxRadius = 5): Pt | null {
    if (!this.isBlocked(x, y)) return { x, y };
    const index = this.nearestFree(Math.floor(x / NAV_CELL), Math.floor(y / NAV_CELL), maxRadius);
    if (index < 0) return null;
    return { x: (index % this.cols + 0.5) * NAV_CELL, y: (Math.floor(index / this.cols) + 0.5) * NAV_CELL };
  }

  /** True when the straight segment is free of obstacles. */
  los(x0: number, y0: number, x1: number, y1: number): boolean {
    const dx = x1 - x0;
    const dy = y1 - y0;
    const dist = Math.hypot(dx, dy);
    const steps = Math.ceil(dist / 8);
    for (let i = 1; i < steps; i++) {
      const t = i / steps;
      if (this.isBlocked(x0 + dx * t, y0 + dy * t)) return false;
    }
    return true;
  }

  private nearestFree(cx: number, cy: number, maxR: number): number {
    const inb = (x: number, y: number) =>
      x >= 0 && y >= 0 && x < this.cols && y < this.rows;
    if (inb(cx, cy) && !this.blocked[cy * this.cols + cx]) return cy * this.cols + cx;
    for (let r = 1; r <= maxR; r++) {
      let best = -1;
      let bestD = Infinity;
      for (let dy = -r; dy <= r; dy++) {
        for (let dx = -r; dx <= r; dx++) {
          if (Math.max(Math.abs(dx), Math.abs(dy)) !== r) continue;
          const x = cx + dx;
          const y = cy + dy;
          if (!inb(x, y) || this.blocked[y * this.cols + x]) continue;
          const d = dx * dx + dy * dy;
          if (d < bestD) {
            bestD = d;
            best = y * this.cols + x;
          }
        }
      }
      if (best >= 0) return best;
    }
    return -1;
  }

  /** A* from (x0,y0) to (x1,y1). Returns smoothed waypoints or null. */
  findPath(x0: number, y0: number, x1: number, y1: number): Pt[] | null {
    const cols = this.cols;
    const startCell = this.nearestFree(
      Math.floor(x0 / NAV_CELL),
      Math.floor(y0 / NAV_CELL),
      4
    );
    const goalCell = this.nearestFree(
      Math.floor(x1 / NAV_CELL),
      Math.floor(y1 / NAV_CELL),
      10
    );
    if (startCell < 0 || goalCell < 0) return null;
    if (startCell === goalCell) return [{ x: x1, y: y1 }];

    const gx = goalCell % cols;
    const gy = Math.floor(goalCell / cols);
    this.stamp++;
    const st = this.stamp;

    const heapI: number[] = [];
    const heapF: number[] = [];
    const push = (i: number, f: number) => {
      let k = heapI.length;
      heapI.push(i);
      heapF.push(f);
      while (k > 0) {
        const p = (k - 1) >> 1;
        if (heapF[p] <= heapF[k]) break;
        [heapF[p], heapF[k]] = [heapF[k], heapF[p]];
        [heapI[p], heapI[k]] = [heapI[k], heapI[p]];
        k = p;
      }
    };
    const pop = (): number => {
      const top = heapI[0];
      const lastI = heapI.pop()!;
      const lastF = heapF.pop()!;
      if (heapI.length > 0) {
        heapI[0] = lastI;
        heapF[0] = lastF;
        let k = 0;
        const n = heapI.length;
        for (;;) {
          const l = k * 2 + 1;
          const r = l + 1;
          let m = k;
          if (l < n && heapF[l] < heapF[m]) m = l;
          if (r < n && heapF[r] < heapF[m]) m = r;
          if (m === k) break;
          [heapF[m], heapF[k]] = [heapF[k], heapF[m]];
          [heapI[m], heapI[k]] = [heapI[k], heapI[m]];
          k = m;
        }
      }
      return top;
    };

    const h = (i: number) => {
      const dx = Math.abs((i % cols) - gx);
      const dy = Math.abs(Math.floor(i / cols) - gy);
      return Math.max(dx, dy) + 0.414 * Math.min(dx, dy);
    };

    this.g[startCell] = 0;
    this.seen[startCell] = st;
    this.parent[startCell] = -1;
    push(startCell, h(startCell));

    const NB: [number, number, number][] = [
      [1, 0, 1], [-1, 0, 1], [0, 1, 1], [0, -1, 1],
      [1, 1, 1.414], [-1, 1, 1.414], [1, -1, 1.414], [-1, -1, 1.414],
    ];
    let expansions = 0;
    let found = false;
    while (heapI.length > 0 && expansions < 22000) {
      const cur = pop();
      if (this.closed[cur] === st) continue;
      this.closed[cur] = st;
      expansions++;
      if (cur === goalCell) {
        found = true;
        break;
      }
      const cx = cur % cols;
      const cy = Math.floor(cur / cols);
      for (const [dx, dy, cost] of NB) {
        const nx = cx + dx;
        const ny = cy + dy;
        if (nx < 0 || ny < 0 || nx >= cols || ny >= this.rows) continue;
        const ni = ny * cols + nx;
        if (this.blocked[ni] || this.closed[ni] === st) continue;
        if (dx !== 0 && dy !== 0) {
          // no corner cutting
          if (this.blocked[cy * cols + nx] || this.blocked[ny * cols + cx]) continue;
        }
        const ng = this.g[cur] + cost;
        if (this.seen[ni] !== st || ng < this.g[ni]) {
          this.seen[ni] = st;
          this.g[ni] = ng;
          this.parent[ni] = cur;
          push(ni, ng + h(ni));
        }
      }
    }
    if (!found) return null;

    const raw: Pt[] = [];
    for (let c = goalCell; c !== -1 && c !== startCell; c = this.parent[c]) {
      raw.push({
        x: ((c % cols) + 0.5) * NAV_CELL,
        y: (Math.floor(c / cols) + 0.5) * NAV_CELL,
      });
    }
    raw.reverse();
    // Exact goal if it was walkable, otherwise stop at the nearest free cell.
    if (!this.isBlocked(x1, y1)) raw.push({ x: x1, y: y1 });

    // String-pull: keep only the corners we actually need.
    const pts: Pt[] = [{ x: x0, y: y0 }, ...raw];
    const out: Pt[] = [];
    let cur = 0;
    while (cur < pts.length - 1) {
      let nxt = pts.length - 1;
      while (nxt > cur + 1 && !this.los(pts[cur].x, pts[cur].y, pts[nxt].x, pts[nxt].y)) {
        nxt--;
      }
      out.push(pts[nxt]);
      cur = nxt;
    }
    return out;
  }
}
