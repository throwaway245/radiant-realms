import { makePixelCanvas, PALETTE, PixelPainter } from './palette';
import {
  BuildingKind,
  ResourceNodeKind,
  ResourceType,
  SlotSymbol,
  UnitKind,
} from './types';

export interface SpriteAtlas {
  buildings: Record<BuildingKind, HTMLCanvasElement>;
  keepTier2: HTMLCanvasElement;
  scaffolding: HTMLCanvasElement;
  windmillBlades: HTMLCanvasElement[];
  nodes: Record<ResourceNodeKind, HTMLCanvasElement[]>;
  unitsRight: Record<UnitKind, [HTMLCanvasElement, HTMLCanvasElement]>;
  unitsLeft: Record<UnitKind, [HTMLCanvasElement, HTMLCanvasElement]>;
  slotIcons: Record<SlotSymbol, string>;
  resourceIcons: Record<ResourceType, string>;
  buildingIcons: Record<BuildingKind, string>;
  unitIcons: Record<UnitKind, string>;
}

let cachedAtlas: SpriteAtlas | null = null;

function flipHorizontal(src: HTMLCanvasElement): HTMLCanvasElement {
  const c = document.createElement('canvas');
  c.width = src.width;
  c.height = src.height;
  const ctx = c.getContext('2d')!;
  ctx.imageSmoothingEnabled = false;
  ctx.translate(src.width, 0);
  ctx.scale(-1, 1);
  ctx.drawImage(src, 0, 0);
  return c;
}

function toScaledDataUrl(src: HTMLCanvasElement, scale = 3): string {
  const c = document.createElement('canvas');
  c.width = src.width * scale;
  c.height = src.height * scale;
  const ctx = c.getContext('2d')!;
  ctx.imageSmoothingEnabled = false;
  ctx.drawImage(src, 0, 0, c.width, c.height);
  return c.toDataURL();
}

function drawPitchedRoof(
  p: PixelPainter,
  x: number,
  y: number,
  w: number,
  h: number,
  dark: string,
  mid: string,
  bright: string
) {
  for (let row = 0; row < h; row++) {
    const inset = Math.floor(((h - 1 - row) * 3) / Math.max(1, h));
    const rx = x + inset;
    const rw = w - inset * 2;
    const col = row < 2 ? bright : row > h - 3 ? dark : mid;
    p.rect(rx, y + row, rw, 1, col);
    if (row % 2 === 1 && row < h - 1) {
      for (let sx = rx + 2; sx < rx + rw - 2; sx += 4) {
        p.px(sx, y + row, dark);
      }
    }
  }
}

function drawStoneWall(
  p: PixelPainter,
  x: number,
  y: number,
  w: number,
  h: number,
  dark: string = PALETTE.stoneDark,
  mid: string = PALETTE.stoneMid,
  light: string = PALETTE.stoneLight
) {
  p.rect(x, y, w, h, mid);
  p.hline(x, y, w, light);
  p.hline(x, y + h - 1, w, dark);
  for (let ry = y + 3; ry < y + h - 1; ry += 3) {
    p.hline(x, ry, w, dark);
    const offset = ((ry - y) / 3) % 2 === 0 ? 2 : 4;
    for (let rx = x + offset; rx < x + w - 1; rx += 5) {
      p.vline(rx, ry - 2, 2, dark);
    }
  }
}

function buildBuildingSprites(): {
  buildings: Record<BuildingKind, HTMLCanvasElement>;
  keepTier2: HTMLCanvasElement;
  scaffolding: HTMLCanvasElement;
  windmillBlades: HTMLCanvasElement[];
} {
  // 1. KEEP (Town Center - 48x46 logical -> 144x138 world)
  const drawKeep = (tier2: boolean) =>
    makePixelCanvas(52, 50, (p) => {
      // Base courtyard & stone keep body
      drawStoneWall(p, 8, 22, 36, 22);
      // Left & right flanking towers (45° 2.5D depth)
      drawStoneWall(p, 3, 18, 11, 28);
      drawStoneWall(p, 38, 18, 11, 28);

      // Pitched royal blue main roof
      drawPitchedRoof(
        p,
        10,
        10,
        32,
        13,
        PALETTE.royalDark,
        PALETTE.royalMid,
        PALETTE.royalBright
      );

      // Tower conical roofs
      const spireColor = tier2 ? PALETTE.goldMid : PALETTE.royalMid;
      const spireBright = tier2 ? PALETTE.goldBright : PALETTE.royalBright;
      const spireDark = tier2 ? PALETTE.goldDark : PALETTE.royalDark;
      for (let i = 0; i < 9; i++) {
        const inset = Math.floor((8 - i) / 2);
        p.rect(3 + inset, 9 + i, 11 - inset * 2, 1, i < 3 ? spireBright : spireColor);
        p.rect(38 + inset, 9 + i, 11 - inset * 2, 1, i < 3 ? spireBright : spireColor);
      }
      p.hline(3, 18, 11, spireDark);
      p.hline(38, 18, 11, spireDark);

      // Central golden sun spire
      if (tier2) {
        drawStoneWall(p, 21, 3, 10, 11);
        p.rect(22, 2, 8, 3, PALETTE.goldMid);
        p.circle(26, 5, 2, PALETTE.goldBright);
      }

      // Sun crest emblem on front facade
      p.circle(26, 21, 4, PALETTE.goldDark);
      p.circle(26, 21, 3, PALETTE.goldMid);
      p.circle(26, 21, 1, PALETTE.goldBright);

      // Grand arched wooden gate
      p.rect(21, 31, 10, 13, PALETTE.ink);
      p.rect(22, 32, 8, 12, PALETTE.woodDark);
      p.vline(26, 32, 12, PALETTE.ink);
      p.hline(22, 36, 8, PALETTE.goldMid);

      // Lit warm windows on towers
      p.rect(7, 24, 3, 4, PALETTE.goldBright);
      p.rect(42, 24, 3, 4, PALETTE.goldBright);
      p.rect(7, 33, 3, 4, PALETTE.goldMid);
      p.rect(42, 33, 3, 4, PALETTE.goldMid);

      // Royal banners
      p.rect(15, 25, 3, 9, PALETTE.royalBright);
      p.hline(15, 32, 3, PALETTE.goldBright);
      p.rect(34, 25, 3, 9, PALETTE.royalBright);
      p.hline(34, 32, 3, PALETTE.goldBright);

      // Flagpoles
      p.vline(8, 3, 6, PALETTE.woodLight);
      p.rect(9, 3, 5, 3, PALETTE.goldBright);
      p.vline(43, 3, 6, PALETTE.woodLight);
      p.rect(44, 3, 5, 3, PALETTE.goldBright);
    });

  const cottage = makePixelCanvas(30, 30, (p) => {
    // Stone chimney
    drawStoneWall(p, 21, 4, 4, 10);
    // Warm amber/wood pitched roof
    drawPitchedRoof(
      p,
      3,
      8,
      24,
      10,
      PALETTE.crimsonDark,
      PALETTE.amberGrassMid,
      PALETTE.amberGrassBright
    );
    // Plaster & timber front wall
    p.rect(5, 18, 20, 10, PALETTE.sandLight);
    p.rect(5, 18, 2, 10, PALETTE.woodDark);
    p.rect(23, 18, 2, 10, PALETTE.woodDark);
    p.hline(5, 18, 20, PALETTE.woodDark);
    p.hline(5, 27, 20, PALETTE.stoneDark);
    // Door
    p.rect(9, 20, 5, 7, PALETTE.woodMid);
    p.px(13, 23, PALETTE.goldBright);
    // Warm lit window with flowerbox
    p.rect(17, 20, 4, 4, PALETTE.goldBright);
    p.hline(16, 24, 6, PALETTE.woodDark);
    p.hline(17, 23, 4, PALETTE.grassMid);
  });

  const lumber_camp = makePixelCanvas(34, 30, (p) => {
    // Green forest roof shed
    drawPitchedRoof(
      p,
      3,
      7,
      22,
      9,
      PALETTE.grassDeep,
      PALETTE.grassDark,
      PALETTE.grassMid
    );
    // Open timber pillars
    p.rect(5, 16, 18, 10, PALETTE.woodDark);
    p.rect(7, 17, 14, 8, PALETTE.ink);
    // Stacked logs inside & beside
    for (let lx = 8; lx <= 16; lx += 4) {
      p.circle(lx, 23, 1.5, PALETTE.woodLight);
      p.px(lx, 23, PALETTE.sandLight);
    }
    p.rect(5, 16, 2, 11, PALETTE.woodLight);
    p.rect(21, 16, 2, 11, PALETTE.woodLight);
    // Chopping stump + axe on right
    p.rect(25, 21, 6, 5, PALETTE.woodMid);
    p.hline(25, 21, 6, PALETTE.sandLight);
    p.vline(28, 16, 5, PALETTE.woodLight);
    p.rect(29, 16, 3, 3, PALETTE.stoneLight);
  });

  const quarry = makePixelCanvas(34, 32, (p) => {
    // Stone mason hut left
    drawStoneWall(p, 4, 15, 16, 13);
    drawPitchedRoof(
      p,
      3,
      8,
      18,
      8,
      PALETTE.slateDark,
      PALETTE.slateMid,
      PALETTE.slateLight
    );
    p.rect(9, 20, 5, 8, PALETTE.woodDark);
    // Wooden crane & stone block on right
    p.vline(24, 6, 21, PALETTE.woodMid);
    p.vline(25, 6, 21, PALETTE.woodLight);
    p.hline(22, 7, 9, PALETTE.woodLight);
    p.vline(29, 8, 8, PALETTE.sandLight);
    // Suspended cut stone block
    p.rect(26, 16, 6, 6, PALETTE.stoneLight);
    p.rect(26, 20, 6, 2, PALETTE.stoneDark);
    // Extra cut blocks
    p.rect(21, 24, 5, 4, PALETTE.stoneMid);
  });

  const windmill = makePixelCanvas(36, 38, (p) => {
    // Golden wheat field base patch
    p.rect(3, 27, 30, 8, PALETTE.woodDark);
    for (let wx = 4; wx < 32; wx += 2) {
      p.vline(wx, 24 + (wx % 3), 6, PALETTE.goldMid);
      p.px(wx, 24 + (wx % 3), PALETTE.goldBright);
    }
    // Tapered stone & whitewashed tower
    drawStoneWall(p, 11, 21, 14, 13);
    p.rect(12, 12, 12, 10, PALETTE.sandLight);
    p.hline(12, 21, 12, PALETTE.woodMid);
    // Blue cap dome
    drawPitchedRoof(
      p,
      10,
      6,
      16,
      7,
      PALETTE.royalDark,
      PALETTE.royalMid,
      PALETTE.royalBright
    );
    p.rect(16, 26, 4, 8, PALETTE.woodDark);
    p.rect(16, 15, 4, 4, PALETTE.goldBright);
  });

  // 4 frames of spinning windmill sails!
  const windmillBlades: HTMLCanvasElement[] = [0, 1, 2, 3].map((frame) =>
    makePixelCanvas(32, 32, (p) => {
      const cx = 16;
      const cy = 16;
      const baseAngle = (frame * Math.PI) / 8;
      for (let b = 0; b < 4; b++) {
        const ang = baseAngle + (b * Math.PI) / 2;
        for (let r = 2; r <= 13; r++) {
          const bx = cx + Math.cos(ang) * r;
          const by = cy + Math.sin(ang) * r;
          p.px(bx, by, PALETTE.woodLight);
          if (r >= 5) {
            const px2 = bx + Math.cos(ang + Math.PI / 2) * 2;
            const py2 = by + Math.sin(ang + Math.PI / 2) * 2;
            const px1 = bx + Math.cos(ang + Math.PI / 2) * 1;
            const py1 = by + Math.sin(ang + Math.PI / 2) * 1;
            p.px(px1, py1, PALETTE.sandLight);
            p.px(px2, py2, PALETTE.white);
          }
        }
      }
      p.circle(cx, cy, 2, PALETTE.goldMid);
    })
  );

  const barracks = makePixelCanvas(40, 36, (p) => {
    drawStoneWall(p, 4, 17, 32, 15);
    drawPitchedRoof(
      p,
      3,
      7,
      34,
      11,
      PALETTE.royalDark,
      PALETTE.royalMid,
      PALETTE.royalBright
    );
    // Gold roof crest
    p.hline(7, 7, 26, PALETTE.goldMid);
    // Double iron-bound doors
    p.rect(15, 22, 10, 10, PALETTE.woodDark);
    p.vline(20, 22, 10, PALETTE.ink);
    // Shield emblem above door
    p.rect(18, 15, 5, 5, PALETTE.goldMid);
    p.rect(19, 16, 3, 3, PALETTE.royalBright);
    // Weapon rack on left
    p.vline(8, 21, 10, PALETTE.stoneLight);
    p.vline(11, 21, 10, PALETTE.stoneLight);
    p.hline(7, 26, 6, PALETTE.woodLight);
    // Training dummy on right
    p.vline(30, 24, 8, PALETTE.woodMid);
    p.hline(28, 26, 5, PALETTE.woodLight);
    p.rect(29, 23, 3, 4, PALETTE.sandMid);
  });

  const archery_range = makePixelCanvas(38, 34, (p) => {
    // Timber base & pavilion
    p.rect(4, 18, 22, 12, PALETTE.woodMid);
    drawPitchedRoof(
      p,
      3,
      8,
      24,
      10,
      PALETTE.grassDeep,
      PALETTE.grassDark,
      PALETTE.grassMid
    );
    p.rect(8, 21, 14, 9, PALETTE.woodDark);
    // Quiver barrel
    p.rect(10, 25, 4, 5, PALETTE.woodLight);
    p.vline(11, 22, 3, PALETTE.white);
    p.vline(13, 22, 3, PALETTE.goldBright);
    // Bullseye target on right!
    p.vline(30, 24, 7, PALETTE.woodMid);
    p.circle(30, 21, 4, PALETTE.white);
    p.circle(30, 21, 2.5, PALETTE.crimsonBright);
    p.px(30, 21, PALETTE.goldBright);
  });

  const watchtower = makePixelCanvas(26, 42, (p) => {
    // Tall stone base + wooden archer platform
    drawStoneWall(p, 6, 20, 14, 19);
    p.rect(4, 13, 18, 8, PALETTE.woodMid);
    p.hline(4, 13, 18, PALETTE.woodWarm);
    // Crenellations & open slits
    p.rect(7, 15, 3, 4, PALETTE.ink);
    p.rect(16, 15, 3, 4, PALETTE.ink);
    drawPitchedRoof(
      p,
      3,
      4,
      20,
      9,
      PALETTE.royalDark,
      PALETTE.royalMid,
      PALETTE.royalBright
    );
    p.vline(13, 1, 3, PALETTE.goldBright);
    p.rect(10, 31, 6, 8, PALETTE.woodDark);
    p.rect(11, 24, 4, 3, PALETTE.goldBright);
  });

  const blacksmith = makePixelCanvas(36, 34, (p) => {
    drawStoneWall(p, 4, 16, 24, 14);
    drawPitchedRoof(
      p,
      3,
      8,
      26,
      9,
      PALETTE.slateDark,
      PALETTE.slateMid,
      PALETTE.stoneMid
    );
    // Chimney with embers
    drawStoneWall(p, 7, 2, 6, 8);
    p.hline(8, 2, 4, PALETTE.crimsonBright);
    // Glowing forge hearth opening
    p.rect(9, 21, 8, 9, PALETTE.ink);
    p.rect(10, 24, 6, 5, PALETTE.crimsonBright);
    p.rect(11, 26, 4, 3, PALETTE.goldBright);
    // Iron anvil outside right
    p.rect(28, 25, 6, 3, PALETTE.slateLight);
    p.rect(29, 28, 4, 3, PALETTE.slateDark);
  });

  const sun_sanctum = makePixelCanvas(38, 38, (p) => {
    // Stepped marble dais (Arclands magic altar!)
    p.rect(4, 28, 30, 6, PALETTE.stoneMid);
    p.rect(7, 24, 24, 5, PALETTE.stoneLight);
    p.hline(7, 24, 24, PALETTE.white);
    // Four rune pillars
    for (const pxX of [8, 27]) {
      p.rect(pxX, 11, 4, 14, PALETTE.stoneLight);
      p.hline(pxX - 1, 10, 6, PALETTE.goldMid);
      p.vline(pxX + 1, 14, 6, PALETTE.cyanGlow);
    }
    // Floating radiant prism crystal in center
    p.circle(19, 15, 5, PALETTE.goldMid);
    p.circle(19, 15, 3, PALETTE.goldBright);
    p.circle(19, 15, 1.5, PALETTE.white);
    p.rect(15, 22, 8, 3, PALETTE.royalBright);
  });

  // ENEMY STRUCTURES
  const enemy_stronghold = makePixelCanvas(52, 50, (p) => {
    drawStoneWall(p, 7, 20, 38, 25, PALETTE.ink, PALETTE.ashDark, PALETTE.ashMid);
    // Horned obsidian towers
    drawStoneWall(p, 3, 14, 11, 31, PALETTE.ink, PALETTE.ashDark, PALETTE.ashLight);
    drawStoneWall(p, 38, 14, 11, 31, PALETTE.ink, PALETTE.ashDark, PALETTE.ashLight);
    // Jagged crimson spikes
    for (let i = 0; i < 8; i++) {
      p.rect(4 + i / 2, 6 + i, 9 - i, 1, PALETTE.crimsonMid);
      p.rect(39 + i / 2, 6 + i, 9 - i, 1, PALETTE.crimsonMid);
    }
    drawPitchedRoof(
      p,
      11,
      9,
      30,
      11,
      PALETTE.crimsonDark,
      PALETTE.crimsonMid,
      PALETTE.crimsonBright
    );
    // Glowing void portal gate
    p.rect(20, 29, 12, 16, PALETTE.voidDark);
    p.rect(22, 31, 8, 14, PALETTE.voidMid);
    p.rect(24, 34, 4, 11, PALETTE.voidBright);
    // Skull / eye sigil
    p.circle(26, 23, 3, PALETTE.crimsonBright);
    p.px(25, 23, PALETTE.goldBright);
    p.px(27, 23, PALETTE.goldBright);
  });

  const enemy_hut = makePixelCanvas(32, 30, (p) => {
    drawPitchedRoof(
      p,
      4,
      8,
      24,
      12,
      PALETTE.woodDark,
      PALETTE.crimsonDark,
      PALETTE.crimsonMid
    );
    p.rect(6, 20, 20, 8, PALETTE.ashMid);
    p.rect(13, 21, 6, 7, PALETTE.ink);
    // Spikes / tusks
    p.vline(7, 5, 5, PALETTE.sandLight);
    p.vline(24, 5, 5, PALETTE.sandLight);
    p.circle(16, 15, 2, PALETTE.sandLight);
  });

  const enemy_tower = makePixelCanvas(26, 40, (p) => {
    drawStoneWall(p, 6, 16, 14, 21, PALETTE.ink, PALETTE.ashDark, PALETTE.ashMid);
    // Jagged spire
    p.vline(7, 9, 8, PALETTE.ashLight);
    p.vline(18, 9, 8, PALETTE.ashLight);
    // Hovering void eye orb
    p.circle(13, 10, 4, PALETTE.voidMid);
    p.circle(13, 10, 2, PALETTE.voidBright);
    p.px(13, 10, PALETTE.crimsonBright);
  });

  const scaffolding = makePixelCanvas(36, 32, (p) => {
    p.rect(4, 24, 28, 5, PALETTE.stoneDark);
    for (const x of [6, 17, 29]) {
      p.vline(x, 8, 18, PALETTE.woodLight);
    }
    for (const y of [11, 17, 23]) {
      p.hline(4, y, 28, PALETTE.woodWarm);
    }
  });

  return {
    buildings: {
      keep: drawKeep(false),
      cottage,
      lumber_camp,
      quarry,
      windmill,
      barracks,
      archery_range,
      watchtower,
      blacksmith,
      sun_sanctum,
      enemy_stronghold,
      enemy_hut,
      enemy_tower,
    },
    keepTier2: drawKeep(true),
    scaffolding,
    windmillBlades,
  };
}

function buildNodeSprites(): Record<ResourceNodeKind, HTMLCanvasElement[]> {
  // Pine trees (Arclands thick-outlined tiered evergreen)
  const tree1 = makePixelCanvas(24, 30, (p) => {
    p.rect(10, 22, 4, 6, PALETTE.woodDark);
    p.vline(11, 22, 6, PALETTE.woodMid);
    // Bottom tier
    p.circle(12, 18, 7, PALETTE.grassDeep);
    p.circle(11, 17, 6, PALETTE.grassDark);
    // Mid tier
    p.circle(12, 12, 6, PALETTE.grassDark);
    p.circle(11, 11, 5, PALETTE.grassMid);
    // Top tier sunlit
    p.circle(12, 7, 4, PALETTE.grassMid);
    p.circle(11, 6, 2.5, PALETTE.grassBright);
  });

  const tree2 = makePixelCanvas(24, 30, (p) => {
    p.rect(10, 22, 4, 6, PALETTE.woodDark);
    for (let row = 0; row < 18; row++) {
      const tier = Math.floor(row / 6);
      const local = row % 6;
      const half = 2 + tier * 2 + Math.floor(local * 0.9);
      const col =
        local < 2
          ? PALETTE.grassBright
          : local < 4
          ? PALETTE.grassMid
          : PALETTE.grassDark;
      p.hline(12 - half, 4 + row, half * 2, col);
    }
  });

  // Oak / Broadleaf trees (including amber variant)
  const oak1 = makePixelCanvas(26, 28, (p) => {
    p.rect(11, 19, 4, 7, PALETTE.woodDark);
    p.vline(12, 19, 7, PALETTE.woodLight);
    p.circle(9, 14, 6, PALETTE.grassDark);
    p.circle(17, 14, 6, PALETTE.grassDark);
    p.circle(13, 10, 7, PALETTE.grassMid);
    p.circle(11, 8, 4, PALETTE.grassBright);
  });

  const oakAmber = makePixelCanvas(26, 28, (p) => {
    p.rect(11, 19, 4, 7, PALETTE.woodDark);
    p.circle(9, 14, 6, PALETTE.amberGrassDark);
    p.circle(17, 14, 6, PALETTE.amberGrassMid);
    p.circle(13, 10, 7, PALETTE.amberGrassMid);
    p.circle(11, 8, 4, PALETTE.goldBright);
  });

  // Stone boulder
  const stone1 = makePixelCanvas(24, 20, (p) => {
    p.circle(9, 12, 5, PALETTE.stoneDark);
    p.circle(15, 11, 6, PALETTE.stoneMid);
    p.rect(6, 12, 13, 5, PALETTE.stoneDark);
    p.rect(10, 6, 7, 4, PALETTE.stoneLight);
    p.hline(11, 6, 5, PALETTE.white);
  });

  // Radiant Gold Crystal Vein
  const gold1 = makePixelCanvas(24, 22, (p) => {
    p.circle(12, 14, 6, PALETTE.slateMid);
    p.rect(6, 14, 12, 4, PALETTE.slateDark);
    // Gleaming amber crystals
    p.rect(10, 5, 4, 10, PALETTE.goldMid);
    p.vline(11, 5, 8, PALETTE.goldBright);
    p.px(11, 5, PALETTE.white);
    p.rect(6, 9, 3, 7, PALETTE.goldDark);
    p.vline(7, 9, 5, PALETTE.goldMid);
    p.rect(15, 8, 3, 8, PALETTE.goldMid);
    p.vline(16, 8, 6, PALETTE.goldBright);
  });

  // Berry Bush
  const berry1 = makePixelCanvas(20, 18, (p) => {
    p.circle(7, 11, 4.5, PALETTE.grassDark);
    p.circle(13, 11, 4.5, PALETTE.grassDark);
    p.circle(10, 8, 5, PALETTE.grassMid);
    p.circle(9, 6, 2.5, PALETTE.grassBright);
    for (const [bx, by] of [
      [7, 9],
      [11, 7],
      [13, 11],
      [9, 12],
      [6, 12],
    ]) {
      p.px(bx, by, PALETTE.crimsonBright);
      p.px(bx, by - 1, PALETTE.goldBright);
    }
  });

  return {
    tree: [tree1, tree2],
    oak: [oak1, oakAmber],
    stone: [stone1],
    gold: [gold1],
    berry: [berry1],
  };
}

function drawHumanoidUnit(
  kind: UnitKind,
  stepFrame: 0 | 1
): HTMLCanvasElement {
  const isBoss = kind === 'dread_warlord';
  const isPaladin = kind === 'prism_paladin';
  const w = isBoss || isPaladin ? 24 : 18;
  const h = isBoss || isPaladin ? 24 : 20;

  return makePixelCanvas(w, h, (p) => {
    const cx = Math.floor(w / 2);
    const bob = stepFrame === 1 ? -1 : 0;
    const legOffset = stepFrame === 1 ? 1 : 0;

    if (kind === 'serf') {
      // Legs
      p.rect(cx - 2, 14 - legOffset, 2, 3, PALETTE.woodDark);
      p.rect(cx + 1, 14 + legOffset - 1, 2, 3, PALETTE.woodDark);
      // Tunic
      p.rect(cx - 3, 9 + bob, 7, 5, PALETTE.royalBright);
      p.hline(cx - 3, 12 + bob, 7, PALETTE.woodMid);
      // Head + straw cap
      p.rect(cx - 2, 5 + bob, 5, 4, PALETTE.skinWarm);
      p.px(cx + 2, 7 + bob, PALETTE.ink);
      p.hline(cx - 3, 4 + bob, 7, PALETTE.sandMid);
      p.hline(cx - 2, 3 + bob, 5, PALETTE.goldBright);
      // Small hand axe/pick
      p.vline(cx + 4, 7 + bob, 6, PALETTE.woodLight);
      p.hline(cx + 4, 7 + bob, 2, PALETTE.stoneLight);
      return;
    }

    if (kind === 'spearman') {
      p.rect(cx - 2, 14 - legOffset, 2, 3, PALETTE.slateDark);
      p.rect(cx + 1, 14, 2, 3, PALETTE.slateDark);
      // Surcoat
      p.rect(cx - 3, 9 + bob, 7, 5, PALETTE.royalMid);
      // Round shield
      p.circle(cx - 3, 11 + bob, 2.5, PALETTE.goldMid);
      p.px(cx - 3, 11 + bob, PALETTE.royalBright);
      // Head & steel kettle helm
      p.rect(cx - 2, 5 + bob, 5, 4, PALETTE.skinWarm);
      p.hline(cx - 3, 4 + bob, 7, PALETTE.stoneLight);
      p.rect(cx - 2, 3 + bob, 5, 2, PALETTE.stoneMid);
      // Tall spear
      p.vline(cx + 4, 2 + bob, 14, PALETTE.woodWarm);
      p.vline(cx + 4, 1 + bob, 3, PALETTE.white);
      return;
    }

    if (kind === 'swordsman') {
      p.rect(cx - 2, 14 - legOffset, 2, 3, PALETTE.stoneDark);
      p.rect(cx + 1, 14, 2, 3, PALETTE.stoneDark);
      // Plate armor + royal tabard
      p.rect(cx - 3, 8 + bob, 7, 6, PALETTE.stoneLight);
      p.rect(cx - 1, 9 + bob, 3, 5, PALETTE.royalBright);
      // Kite shield
      p.rect(cx - 5, 9 + bob, 3, 5, PALETTE.royalMid);
      p.hline(cx - 5, 9 + bob, 3, PALETTE.goldBright);
      // Visored knight helm + gold plume
      p.rect(cx - 2, 4 + bob, 5, 4, PALETTE.stoneLight);
      p.hline(cx, 6 + bob, 3, PALETTE.ink);
      p.rect(cx - 2, 2 + bob, 3, 2, PALETTE.goldBright);
      // Broadsword
      p.vline(cx + 5, 4 + bob, 7, PALETTE.white);
      p.hline(cx + 4, 10 + bob, 3, PALETTE.goldMid);
      return;
    }

    if (kind === 'archer') {
      p.rect(cx - 2, 14 - legOffset, 2, 3, PALETTE.woodDark);
      p.rect(cx + 1, 14, 2, 3, PALETTE.woodDark);
      // Ranger cloak & royal tunic
      p.rect(cx - 3, 9 + bob, 6, 5, PALETTE.grassDark);
      p.rect(cx - 1, 10 + bob, 3, 4, PALETTE.royalBright);
      // Hood + face
      p.rect(cx - 2, 4 + bob, 5, 5, PALETTE.grassMid);
      p.rect(cx, 6 + bob, 3, 3, PALETTE.skinWarm);
      // Recurve golden bow
      p.vline(cx + 4, 6 + bob, 7, PALETTE.goldMid);
      p.px(cx + 3, 5 + bob, PALETTE.goldBright);
      p.px(cx + 3, 13 + bob, PALETTE.goldBright);
      return;
    }

    if (kind === 'sunweaver') {
      // Wizard robes & pointed wizard hat (Arclands tribute!)
      p.rect(cx - 3, 10 + bob, 7, 7, PALETTE.royalMid);
      p.vline(cx, 10 + bob, 7, PALETTE.goldBright);
      p.rect(cx - 2, 6 + bob, 5, 4, PALETTE.skinWarm);
      // Wide brim wizard hat
      p.hline(cx - 4, 5 + bob, 9, PALETTE.royalDark);
      p.rect(cx - 2, 3 + bob, 5, 2, PALETTE.royalBright);
      p.rect(cx - 1, 1 + bob, 3, 2, PALETTE.goldMid);
      // Sun staff
      p.vline(cx + 5, 5 + bob, 11, PALETTE.woodLight);
      p.circle(cx + 5, 4 + bob, 2, PALETTE.goldBright);
      p.px(cx + 5, 4 + bob, PALETTE.cyanGlow);
      return;
    }

    if (kind === 'warden') {
      // Hero! Flowing royal-gold cape + crown + radiant sunblade
      p.rect(cx - 5, 9 + bob, 4, 7, PALETTE.crimsonBright);
      p.rect(cx - 2, 14 - legOffset, 2, 3, PALETTE.goldDark);
      p.rect(cx + 1, 14, 2, 3, PALETTE.goldDark);
      p.rect(cx - 3, 8 + bob, 7, 6, PALETTE.royalBright);
      p.rect(cx - 1, 9 + bob, 3, 4, PALETTE.goldBright);
      p.rect(cx - 2, 4 + bob, 5, 4, PALETTE.skinWarm);
      // Golden crown
      p.hline(cx - 2, 3 + bob, 5, PALETTE.goldBright);
      p.px(cx - 2, 2 + bob, PALETTE.goldBright);
      p.px(cx, 2 + bob, PALETTE.cyanGlow);
      p.px(cx + 2, 2 + bob, PALETTE.goldBright);
      // Sun halberd
      p.vline(cx + 5, 2 + bob, 14, PALETTE.goldMid);
      p.rect(cx + 5, 2 + bob, 2, 4, PALETTE.cyanGlow);
      return;
    }

    if (kind === 'prism_paladin') {
      // Legendary winged Slotbound Jackpot unit!
      // Golden wings
      p.rect(cx - 8, 7 + bob, 4, 7, PALETTE.goldBright);
      p.rect(cx - 7, 5 + bob, 3, 3, PALETTE.white);
      // Greaves & radiant plate
      p.rect(cx - 3, 17 - legOffset, 2, 4, PALETTE.goldMid);
      p.rect(cx + 1, 17, 2, 4, PALETTE.goldMid);
      p.rect(cx - 4, 10 + bob, 8, 7, PALETTE.white);
      p.rect(cx - 2, 11 + bob, 4, 5, PALETTE.cyanGlow);
      // Helm + Halo
      p.rect(cx - 3, 5 + bob, 6, 5, PALETTE.goldBright);
      p.hline(cx - 3, 2 + bob, 6, PALETTE.cyanGlow);
      // Prism Greatsword
      p.vline(cx + 6, 3 + bob, 12, PALETTE.cyanGlow);
      p.vline(cx + 5, 4 + bob, 10, PALETTE.white);
      p.hline(cx + 4, 13 + bob, 5, PALETTE.goldMid);
      return;
    }

    // ENEMIES
    if (kind === 'goblin_raider') {
      p.rect(cx - 2, 14 - legOffset, 2, 3, PALETTE.woodDark);
      p.rect(cx + 1, 14, 2, 3, PALETTE.woodDark);
      p.rect(cx - 3, 10 + bob, 6, 4, PALETTE.crimsonMid);
      // Green goblin head & pointy ears
      p.rect(cx - 2, 6 + bob, 5, 4, PALETTE.goblinGreen);
      p.px(cx - 4, 7 + bob, PALETTE.goblinGreen);
      p.px(cx + 2, 7 + bob, PALETTE.crimsonBright);
      // Jagged cleaver
      p.vline(cx + 4, 6 + bob, 6, PALETTE.stoneLight);
      p.px(cx + 5, 7 + bob, PALETTE.stoneLight);
      return;
    }

    if (kind === 'orc_brute') {
      p.rect(cx - 3, 14 - legOffset, 2, 3, PALETTE.ashDark);
      p.rect(cx + 1, 14, 2, 3, PALETTE.ashDark);
      // Broad muscular torso + crimson pauldrons
      p.rect(cx - 4, 8 + bob, 8, 6, PALETTE.goblinShade);
      p.rect(cx - 5, 8 + bob, 3, 3, PALETTE.crimsonBright);
      p.rect(cx + 2, 8 + bob, 3, 3, PALETTE.crimsonBright);
      p.rect(cx - 2, 4 + bob, 5, 4, PALETTE.goblinGreen);
      p.px(cx + 3, 7 + bob, PALETTE.white); // tusk
      // Heavy war-axe
      p.vline(cx + 5, 4 + bob, 11, PALETTE.woodMid);
      p.rect(cx + 4, 4 + bob, 3, 4, PALETTE.stoneLight);
      return;
    }

    if (kind === 'shadow_archer') {
      p.rect(cx - 3, 9 + bob, 6, 8, PALETTE.voidDark);
      p.rect(cx - 2, 4 + bob, 5, 5, PALETTE.voidMid);
      p.px(cx + 1, 6 + bob, PALETTE.crimsonBright);
      p.vline(cx + 4, 6 + bob, 7, PALETTE.voidBright);
      return;
    }

    // dread_warlord (Boss!)
    p.rect(cx - 7, 8 + bob, 5, 11, PALETTE.crimsonDark);
    p.rect(cx - 4, 17 - legOffset, 3, 4, PALETTE.ashDark);
    p.rect(cx + 1, 17, 3, 4, PALETTE.ashDark);
    p.rect(cx - 5, 9 + bob, 10, 8, PALETTE.ashMid);
    p.rect(cx - 2, 11 + bob, 4, 5, PALETTE.crimsonBright);
    // Horned helm
    p.rect(cx - 3, 4 + bob, 6, 5, PALETTE.ashLight);
    p.vline(cx - 4, 2 + bob, 4, PALETTE.white);
    p.vline(cx + 3, 2 + bob, 4, PALETTE.white);
    p.hline(cx - 1, 6 + bob, 3, PALETTE.crimsonBright);
    // Blazing void greatsword
    p.vline(cx + 7, 2 + bob, 14, PALETTE.voidBright);
    p.vline(cx + 6, 3 + bob, 12, PALETTE.crimsonBright);
  });
}

function buildSlotIcons(): Record<SlotSymbol, string> {
  const mk = (fn: (p: PixelPainter) => void) =>
    toScaledDataUrl(makePixelCanvas(16, 16, fn), 3);

  return {
    spear: mk((p) => {
      for (let i = 3; i < 13; i++) {
        p.px(i, 15 - i, PALETTE.woodWarm);
      }
      p.rect(10, 2, 4, 4, PALETTE.stoneLight);
      p.px(13, 2, PALETTE.white);
      p.circle(6, 10, 2.5, PALETTE.royalBright);
    }),
    sword: mk((p) => {
      for (let i = 4; i < 12; i++) {
        p.px(i, 15 - i, PALETTE.white);
        p.px(i + 1, 15 - i, PALETTE.stoneLight);
      }
      p.rect(3, 10, 4, 2, PALETTE.goldBright);
      p.rect(2, 12, 2, 2, PALETTE.woodMid);
    }),
    bow: mk((p) => {
      p.rect(4, 3, 6, 2, PALETTE.goldMid);
      p.rect(10, 5, 2, 6, PALETTE.goldMid);
      p.rect(4, 11, 6, 2, PALETTE.goldMid);
      p.vline(5, 4, 8, PALETTE.white);
      p.hline(3, 8, 10, PALETTE.woodWarm);
      p.px(13, 8, PALETTE.crimsonBright);
    }),
    sun: mk((p) => {
      p.circle(8, 8, 4, PALETTE.goldMid);
      p.circle(8, 8, 2.5, PALETTE.goldBright);
      p.px(8, 2, PALETTE.goldBright);
      p.px(8, 14, PALETTE.goldBright);
      p.px(2, 8, PALETTE.goldBright);
      p.px(14, 8, PALETTE.goldBright);
    }),
    serf: mk((p) => {
      p.rect(5, 9, 6, 5, PALETTE.royalBright);
      p.rect(6, 5, 4, 4, PALETTE.skinWarm);
      p.hline(4, 4, 8, PALETTE.goldBright);
    }),
    gold: mk((p) => {
      p.rect(3, 6, 10, 7, PALETTE.woodMid);
      p.hline(3, 8, 10, PALETTE.goldBright);
      p.rect(7, 7, 2, 3, PALETTE.goldBright);
      p.hline(4, 5, 8, PALETTE.goldMid);
    }),
    star: mk((p) => {
      p.vline(8, 2, 12, PALETTE.goldBright);
      p.hline(2, 8, 12, PALETTE.goldBright);
      p.circle(8, 8, 3, PALETTE.goldMid);
      p.circle(8, 8, 1.5, PALETTE.white);
    }),
    prism: mk((p) => {
      p.circle(8, 8, 5, PALETTE.royalBright);
      p.circle(8, 8, 3.5, PALETTE.cyanGlow);
      p.circle(8, 8, 1.5, PALETTE.white);
      p.px(8, 1, PALETTE.goldBright);
      p.px(8, 15, PALETTE.goldBright);
    }),
  };
}

function buildResourceIcons(): Record<ResourceType, string> {
  const mk = (fn: (p: PixelPainter) => void) =>
    toScaledDataUrl(makePixelCanvas(14, 14, fn), 3);

  return {
    wood: mk((p) => {
      p.rect(2, 6, 9, 4, PALETTE.woodMid);
      p.hline(2, 6, 9, PALETTE.woodWarm);
      p.circle(10, 8, 2, PALETTE.sandLight);
      p.rect(3, 3, 7, 3, PALETTE.woodDark);
    }),
    stone: mk((p) => {
      p.circle(7, 8, 4, PALETTE.stoneMid);
      p.rect(4, 5, 6, 3, PALETTE.stoneLight);
      p.hline(5, 5, 4, PALETTE.white);
    }),
    food: mk((p) => {
      p.circle(7, 8, 4, PALETTE.crimsonBright);
      p.px(5, 6, PALETTE.white);
      p.rect(7, 2, 2, 3, PALETTE.grassBright);
    }),
    gold: mk((p) => {
      p.circle(7, 7, 4.5, PALETTE.goldMid);
      p.circle(7, 7, 3, PALETTE.goldBright);
      p.vline(7, 5, 5, PALETTE.goldDark);
    }),
  };
}

export function getSpriteAtlas(): SpriteAtlas {
  if (cachedAtlas) return cachedAtlas;

  const { buildings, keepTier2, scaffolding, windmillBlades } =
    buildBuildingSprites();
  const nodes = buildNodeSprites();

  const unitKinds: UnitKind[] = [
    'serf',
    'warden',
    'spearman',
    'swordsman',
    'archer',
    'sunweaver',
    'prism_paladin',
    'goblin_raider',
    'orc_brute',
    'shadow_archer',
    'dread_warlord',
  ];

  const unitsRight = {} as Record<UnitKind, [HTMLCanvasElement, HTMLCanvasElement]>;
  const unitsLeft = {} as Record<UnitKind, [HTMLCanvasElement, HTMLCanvasElement]>;
  const unitIcons = {} as Record<UnitKind, string>;

  for (const k of unitKinds) {
    const f0 = drawHumanoidUnit(k, 0);
    const f1 = drawHumanoidUnit(k, 1);
    unitsRight[k] = [f0, f1];
    unitsLeft[k] = [flipHorizontal(f0), flipHorizontal(f1)];
    unitIcons[k] = toScaledDataUrl(f0, 3);
  }

  const buildingIcons = {} as Record<BuildingKind, string>;
  for (const k of Object.keys(buildings) as BuildingKind[]) {
    buildingIcons[k] = toScaledDataUrl(buildings[k], 2);
  }

  cachedAtlas = {
    buildings,
    keepTier2,
    scaffolding,
    windmillBlades,
    nodes,
    unitsRight,
    unitsLeft,
    slotIcons: buildSlotIcons(),
    resourceIcons: buildResourceIcons(),
    buildingIcons,
    unitIcons,
  };

  return cachedAtlas;
}
