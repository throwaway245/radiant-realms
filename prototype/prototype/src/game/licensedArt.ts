import cottageUrl from './art/hovel.png?inline';
import firUrl from './art/fir_tree.png?inline';
import oakUrl from './art/oak_tree.png?inline';
import stoneUrl from './art/stone_big.png?inline';
import pebbleUrl from './art/stone_small.png?inline';
import mushroomUrl from './art/mushroom.png?inline';
import wagonUrl from './art/wagon.png?inline';
import crateUrl from './art/crate.png?inline';
import jarUrl from './art/jar.png?inline';
import workerIdleUrl from './art/citizen_idle.png?inline';
import workerWalkUrl from './art/citizen_walk.png?inline';
import workerAltIdleUrl from './art/citizen_idle_2.png?inline';
import workerAltWalkUrl from './art/citizen_walk_2.png?inline';
import knightIdleUrl from './art/spearknight_idle.png?inline';
import knightWalkUrl from './art/spearknight_walk.png?inline';

const urls = {
  cottage: cottageUrl, fir: firUrl, oak: oakUrl, stone: stoneUrl, pebble: pebbleUrl, mushroom: mushroomUrl,
  wagon: wagonUrl, crate: crateUrl, jar: jarUrl, workerIdle: workerIdleUrl, workerWalk: workerWalkUrl,
  workerAltIdle: workerAltIdleUrl, workerAltWalk: workerAltWalkUrl, knightIdle: knightIdleUrl, knightWalk: knightWalkUrl,
};

type ArtName = keyof typeof urls;
const images: Partial<Record<ArtName, HTMLImageElement>> = {};
let loading: Promise<void> | undefined;

/** Arclands Asset Pack Teaser I, Jon Keller, CC BY 4.0. See docs/ART-CREDITS.md. */
export function loadArclandsArt() {
  loading ??= Promise.all((Object.keys(urls) as ArtName[]).map(async (name) => {
    const image = new Image();
    image.src = urls[name];
    try {
      await image.decode();
      images[name] = image;
    } catch {
      // The original procedural sprites remain available if decoding fails.
    }
  })).then(() => undefined);
  return loading;
}

type Crop = readonly [number, number, number, number];
type RGB = readonly [number, number, number];
type Tint = (r: number, g: number, b: number) => RGB;

export function artSprite(name: ArtName, scale: number, crop?: Crop, tint?: Tint, flip = false) {
  const image = images[name];
  if (!image) return null;
  const [sx, sy, sw, sh] = crop ?? [0, 0, image.width, image.height];
  const canvas = document.createElement('canvas');
  canvas.width = Math.round(sw * scale);
  canvas.height = Math.round(sh * scale);
  const ctx = canvas.getContext('2d')!;
  ctx.imageSmoothingEnabled = false;
  if (flip) {
    ctx.translate(canvas.width, 0);
    ctx.scale(-1, 1);
  }
  ctx.drawImage(image, sx, sy, sw, sh, 0, 0, canvas.width, canvas.height);
  if (tint) {
    const pixels = ctx.getImageData(0, 0, canvas.width, canvas.height);
    for (let i = 0; i < pixels.data.length; i += 4) {
      if (!pixels.data[i + 3]) continue;
      const mapped = tint(pixels.data[i], pixels.data[i + 1], pixels.data[i + 2]);
      pixels.data[i] = mapped[0];
      pixels.data[i + 1] = mapped[1];
      pixels.data[i + 2] = mapped[2];
    }
    ctx.putImageData(pixels, 0, 0);
  }
  return canvas;
}

export const hearthTint: Tint = (r, g, b) => {
  if (b > r + 37 && g > r + 13 && r < 112) {
    return [r * 0.54 + b * 0.54 + 49, g * 0.65 + 11, b * 0.32 + 16];
  }
  return [r, g, b];
};

export const crestTint: Tint = (r, g, b) => (r > 100 && r > g * 1.56 && g < 100 && b < 110)
  ? [g * 0.82 + 26, r * 0.58 + 22, r * 0.56 + 24] : [r, g, b];

export const autumnTint: Tint = (r, g, b) => g > r * 1.2 && g > b * 1.2 && g > 74
  ? [g + 26, g * 0.82 + 8, b * 0.82 + 7] : [r, g, b];