// Curated small, prominent fantasy color palette inspired by Arclands (Endesga-style punchy hues + thick dark outlines)
export const PALETTE = {
  // Thick dark ink outline & deep shadows
  ink: '#282636',
  shadow: 'rgba(32, 40, 46, 0.26)',
  slateDark: '#262b44',
  slateMid: '#3a4466',
  slateLight: '#5a6988',

  // Stone & Mortar
  stoneDark: '#5a6988',
  stoneMid: '#8b9bb4',
  stoneLight: '#c0cbdc',
  white: '#ffffff',

  // Foliage & Meadow Turf
  grassDeep: '#3e6152',
  grassDark: '#527b55',
  grassMid: '#789d56',
  grassBright: '#b8cc73',

  // Autumn / Amber Crags Biome
  amberGrassDark: '#9e5231',
  amberGrassMid: '#d77643',
  amberGrassBright: '#f2a65e',

  // Obsidian Rift Biome
  ashDark: '#2c2238',
  ashMid: '#433455',
  ashLight: '#5e4b75',

  // Earth, Roads, Timber
  woodDark: '#4c2e22',
  woodMid: '#733e39',
  woodLight: '#a25f3c',
  woodWarm: '#d49257',
  sandDark: '#c28d53',
  sandMid: '#e4a672',
  sandLight: '#ead4aa',

  // Water & Shore
  waterDeep: '#30677e',
  waterMid: '#428d9d',
  waterBright: '#89b9b1',

  // Player Royal Radiant Kingdom (Azure + Sun Gold)
  royalDark: '#294861',
  royalMid: '#3e7b8a',
  royalBright: '#63b0ab',
  cyanGlow: '#a2d8c6',
  goldDark: '#b86f18',
  goldMid: '#e5af60',
  goldBright: '#f1d791',

  // Enemy Dread Horde (Crimson + Void Purple)
  crimsonDark: '#68182c',
  crimsonMid: '#b8253a',
  crimsonBright: '#f04f58',
  voidDark: '#3b1747',
  voidMid: '#6b267d',
  voidBright: '#b550cf',

  // Skin & Cloth accents
  skinWarm: '#f4b48c',
  skinShade: '#cc825e',
  goblinGreen: '#78b833',
  goblinShade: '#497a21',
} as const;

export interface PixelPainter {
  canvas: HTMLCanvasElement;
  ctx: CanvasRenderingContext2D;
  w: number;
  h: number;
  px: (x: number, y: number, color: string) => void;
  rect: (x: number, y: number, w: number, h: number, color: string) => void;
  hline: (x: number, y: number, len: number, color: string) => void;
  vline: (x: number, y: number, len: number, color: string) => void;
  circle: (cx: number, cy: number, r: number, color: string) => void;
}

export function makePixelCanvas(
  w: number,
  h: number,
  drawFn: (p: PixelPainter) => void,
  outline = true
): HTMLCanvasElement {
  const canvas = document.createElement('canvas');
  canvas.width = w;
  canvas.height = h;
  const ctx = canvas.getContext('2d')!;
  ctx.imageSmoothingEnabled = false;

  const painter: PixelPainter = {
    canvas,
    ctx,
    w,
    h,
    px(x, y, color) {
      const ix = Math.round(x);
      const iy = Math.round(y);
      if (ix < 0 || iy < 0 || ix >= w || iy >= h) return;
      ctx.fillStyle = color;
      ctx.fillRect(ix, iy, 1, 1);
    },
    rect(x, y, rw, rh, color) {
      ctx.fillStyle = color;
      ctx.fillRect(Math.round(x), Math.round(y), Math.round(rw), Math.round(rh));
    },
    hline(x, y, len, color) {
      ctx.fillStyle = color;
      ctx.fillRect(Math.round(x), Math.round(y), Math.round(len), 1);
    },
    vline(x, y, len, color) {
      ctx.fillStyle = color;
      ctx.fillRect(Math.round(x), Math.round(y), 1, Math.round(len));
    },
    circle(cx, cy, r, color) {
      ctx.fillStyle = color;
      const icx = Math.round(cx);
      const icy = Math.round(cy);
      const r2 = r * r;
      for (let dy = -Math.ceil(r); dy <= Math.ceil(r); dy++) {
        for (let dx = -Math.ceil(r); dx <= Math.ceil(r); dx++) {
          if (dx * dx + dy * dy <= r2) {
            const px = icx + dx;
            const py = icy + dy;
            if (px >= 0 && py >= 0 && px < w && py < h) {
              ctx.fillRect(px, py, 1, 1);
            }
          }
        }
      }
    },
  };

  drawFn(painter);

  if (outline) {
    applyPixelOutline(canvas, PALETTE.ink);
  }

  return canvas;
}

/**
 * Adds a crisp 1px dark ink outline around all opaque pixels in logical sprite space.
 * When rendered at 3x scale, this creates the signature Arclands thick dark outline!
 */
export function applyPixelOutline(canvas: HTMLCanvasElement, hexColor: string): void {
  const ctx = canvas.getContext('2d')!;
  const { width, height } = canvas;
  const img = ctx.getImageData(0, 0, width, height);
  const src = img.data;
  const out = new Uint8ClampedArray(src);

  const r = parseInt(hexColor.slice(1, 3), 16);
  const g = parseInt(hexColor.slice(3, 5), 16);
  const b = parseInt(hexColor.slice(5, 7), 16);

  const isOpaque = (x: number, y: number) => {
    if (x < 0 || y < 0 || x >= width || y >= height) return false;
    return src[(y * width + x) * 4 + 3] > 128;
  };

  for (let y = 0; y < height; y++) {
    for (let x = 0; x < width; x++) {
      const idx = (y * width + x) * 4;
      if (src[idx + 3] <= 128) {
        if (
          isOpaque(x - 1, y) ||
          isOpaque(x + 1, y) ||
          isOpaque(x, y - 1) ||
          isOpaque(x, y + 1)
        ) {
          out[idx] = r;
          out[idx + 1] = g;
          out[idx + 2] = b;
          out[idx + 3] = 255;
        }
      }
    }
  }

  img.data.set(out);
  ctx.putImageData(img, 0, 0);
}
