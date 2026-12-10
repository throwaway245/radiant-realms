import { makePixelCanvas, PALETTE, PixelPainter } from './palette';
import { artSprite, autumnTint, crestTint, hearthTint } from './licensedArt';
import { meadowNodes, settlementSprites } from './settlementSprites';
import {
  BuildingKind,
  ResourceNodeKind,
  ResourceType,
  UnitKind,
} from './types';

export interface SpriteAtlas {
  buildings: Record<BuildingKind, HTMLCanvasElement>;
  keepTier2: HTMLCanvasElement;
  scaffolding: HTMLCanvasElement;
  windmillBlades: HTMLCanvasElement[];
  nodes: Record<ResourceNodeKind, HTMLCanvasElement[]>;
  unitsRight: Record<UnitKind, HTMLCanvasElement[]>;
  unitsLeft: Record<UnitKind, HTMLCanvasElement[]>;
  idleRight: Partial<Record<UnitKind, HTMLCanvasElement[]>>;
  idleLeft: Partial<Record<UnitKind, HTMLCanvasElement[]>>;
  villagerAlt: { walk: HTMLCanvasElement[]; idle: HTMLCanvasElement[] } | null;
  villagerAltLeft: { walk: HTMLCanvasElement[]; idle: HTMLCanvasElement[] } | null;
  resourceIcons: Record<ResourceType, string>;
  buildingIcons: Record<BuildingKind, string>;
  keepTier2Icon: string;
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
      // Elite winged champion trained at the Sun Sanctum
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

  const { buildings, keepTier2, scaffolding, windmillBlades } = settlementSprites();
  buildings.cottage = artSprite('cottage', 0.48, undefined, hearthTint) ?? buildings.cottage;
  const nodes = meadowNodes();
  for (const i of [0, 1, 2, 3, 4, 5]) {
    const shade = i === 4 ? autumnTint : i === 1 || i === 5
      ? (r: number, g: number, b: number) => [r * 0.91, g * 0.91, b * 0.96] as const : undefined;
    const scale = [0.50, 0.55, 0.46, 0.61, 0.53, 0.43][i];
    nodes.tree[i] = artSprite('fir', scale, undefined, shade, i % 2 === 0) ?? nodes.tree[i];
    nodes.oak[i] = artSprite('oak', scale, undefined, shade, i % 2 === 1) ?? nodes.oak[i];
  }
  nodes.stone[0] = artSprite('stone', 0.8) ?? nodes.stone[0];
  nodes.stone[1] = artSprite('stone', 0.64, undefined, undefined, true) ?? nodes.stone[1];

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

  const unitsRight = {} as Record<UnitKind, HTMLCanvasElement[]>;
  const unitsLeft = {} as Record<UnitKind, HTMLCanvasElement[]>;
  const unitIcons = {} as Record<UnitKind, string>;
  const idleRight: SpriteAtlas['idleRight'] = {};
  const idleLeft: SpriteAtlas['idleLeft'] = {};

  const workerSet = (alternate: boolean) => {
    const walk = Array.from({ length: 8 }, (_, i) => artSprite(alternate ? 'workerAltWalk' : 'workerWalk', 0.58, [32 * i, 0, 32, 30]));
    const idle = Array.from({ length: 11 }, (_, i) => artSprite(alternate ? 'workerAltIdle' : 'workerIdle', 0.60, [19 * i, 0, 19, 27]));
    if (!walk[0] || !idle[0]) return null;
    return { walk: walk as HTMLCanvasElement[], idle: idle as HTMLCanvasElement[] };
  };
  const workers = workerSet(false);
  const villagerAlt = workerSet(true);
  const villagerAltLeft = villagerAlt && { walk: villagerAlt.walk.map(flipHorizontal), idle: villagerAlt.idle.map(flipHorizontal) };
  const knightWalk = Array.from({ length: 8 }, (_, i) => artSprite('knightWalk', 0.54, [i * 48, 0, 48, 33], crestTint));
  const knightIdle = Array.from({ length: 12 }, (_, i) => artSprite('knightIdle', 0.54, [i * 46, 0, 46, 32], crestTint));

  for (const k of unitKinds) {
    const f0 = drawHumanoidUnit(k, 0);
    const f1 = drawHumanoidUnit(k, 1);
    unitsRight[k] = k === 'serf' && workers ? workers.walk :
      k === 'spearman' && knightWalk[0] ? knightWalk as HTMLCanvasElement[] : [f0, f1];
    if (k === 'serf' && workers) idleRight[k] = workers.idle;
    if (k === 'spearman' && knightIdle[0]) idleRight[k] = knightIdle as HTMLCanvasElement[];
    unitsLeft[k] = unitsRight[k].map(flipHorizontal);
    if (idleRight[k]) idleLeft[k] = idleRight[k].map(flipHorizontal);
    unitIcons[k] = toScaledDataUrl(idleRight[k]?.[0] ?? f0, 3);
  }

  const buildingIcons = {} as Record<BuildingKind, string>;
  for (const k of Object.keys(buildings) as BuildingKind[]) {
    if (k === 'windmill') {
      const withBlades = document.createElement('canvas');
      withBlades.width = 42;
      withBlades.height = 56;
      const ctx = withBlades.getContext('2d')!;
      ctx.drawImage(buildings[k], 2, 7);
      ctx.drawImage(windmillBlades[3], 0, 2);
      buildingIcons[k] = toScaledDataUrl(withBlades, 2);
    } else buildingIcons[k] = toScaledDataUrl(buildings[k], 2);
  }

  cachedAtlas = {
    buildings,
    keepTier2,
    scaffolding,
    windmillBlades,
    nodes,
    unitsRight,
    unitsLeft,
    idleRight,
    idleLeft,
    villagerAlt,
    villagerAltLeft,
    resourceIcons: buildResourceIcons(),
    buildingIcons,
    keepTier2Icon: toScaledDataUrl(keepTier2, 2),
    unitIcons,
  };

  return cachedAtlas;
}
