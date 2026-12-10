import {
  BuildingDef,
  BuildingKind,
  CampaignRealmConfig,
  RelicCoreDef,
  ResourceNode,
  TechDef,
  TechId,
  TileType,
  UnitDef,
  UnitKind,
} from './types';

import { FRONTIER_BUILDINGS, FRONTIER_CAMP_SITE, FRONTIER_GROVES, FRONTIER_PROPS, frontierTile, isOnFrontierTerrace } from './frontierLayout';

export const PIXEL_SCALE = 3;
export const TILE_SIZE = 48; // 16 logical px * 3
export const CHUNK_TILES = 16; // terrain is baked lazily in 16x16-tile chunks
export const HIGH_GROUND_VISION_BONUS = 2; // extra sight radius in tiles from hilltops
export const HIGH_GROUND_RANGE_BONUS = 42; // extra world px range for ranged troops and towers
export const HIGH_GROUND_DAMAGE_MULT = 1.15; // downhill damage bonus when striking lower ground

export const BUILDING_DEFS: Record<BuildingKind, BuildingDef> = {
  keep: {
    kind: 'keep',
    name: 'Radiant Keep',
    category: 'economy',
    description:
      'Heart of your realm. Trains Serfs, stores all gathered resources, and upgrades to Citadel Tier II.',
    footprintW: 3,
    footprintH: 3,
    maxHp: 1400,
    cost: { wood: 250, stone: 200 },
    buildTime: 20,
    popBonus: 10,
    attackDamage: 16,
    attackRange: 250,
    attackCooldown: 1.3,
  },
  cottage: {
    kind: 'cottage',
    name: 'Timber Cottage',
    category: 'economy',
    description:
      'Houses +6 population and generates steady Royal Tax (+2 Gold every 8s).',
    footprintW: 2,
    footprintH: 2,
    maxHp: 380,
    cost: { wood: 65 },
    buildTime: 8,
    popBonus: 6,
    hotkey: '1',
  },
  lumber_camp: {
    kind: 'lumber_camp',
    name: 'Lumber Camp',
    category: 'economy',
    description:
      'A timber depot for nearby woodcutters. Produces 4 wood every 6 seconds.',
    footprintW: 2,
    footprintH: 2,
    maxHp: 420,
    cost: { wood: 55 },
    buildTime: 8,
    hotkey: '2',
  },
  quarry: {
    kind: 'quarry',
    name: 'Stone Mason',
    category: 'economy',
    description:
      'Drop-off depot for Stone & Gold miners; cuts +3 Stone every 6s.',
    footprintW: 2,
    footprintH: 2,
    maxHp: 480,
    cost: { wood: 75, stone: 25 },
    buildTime: 10,
    hotkey: '3',
  },
  windmill: {
    kind: 'windmill',
    name: 'Windmill Farm',
    category: 'economy',
    description:
      'Cultivates golden grain, producing +7 Food every 5s and serving as a Food depot.',
    footprintW: 2,
    footprintH: 2,
    maxHp: 440,
    cost: { wood: 85, stone: 20 },
    buildTime: 10,
    hotkey: '4',
  },
  barracks: {
    kind: 'barracks',
    name: 'Royal Barracks',
    category: 'military',
    description:
      'Trains sturdy Spearmen and armored Knights to defend your kingdom and storm enemy camps.',
    footprintW: 3,
    footprintH: 2,
    maxHp: 680,
    cost: { wood: 110, stone: 55 },
    buildTime: 12,
    hotkey: '5',
  },
  archery_range: {
    kind: 'archery_range',
    name: 'Archery Range',
    category: 'military',
    description:
      'Trains nimble Sunbow Archers who volley arrows over your frontline.',
    footprintW: 3,
    footprintH: 2,
    maxHp: 580,
    cost: { wood: 115, stone: 45 },
    buildTime: 12,
    requiresTech: 'archery_blueprint',
    hotkey: '6',
  },
  watchtower: {
    kind: 'watchtower',
    name: 'Watchtower',
    category: 'defense',
    description:
      'Fortified stone tower that automatically fires heavy bolts at approaching raiders.',
    footprintW: 2,
    footprintH: 2,
    maxHp: 650,
    cost: { wood: 70, stone: 85 },
    buildTime: 11,
    attackDamage: 22,
    attackRange: 275,
    attackCooldown: 1.15,
    requiresTech: 'watchtower_blueprint',
    hotkey: '7',
  },
  blacksmith: {
    kind: 'blacksmith',
    name: 'Royal Blacksmith',
    category: 'military',
    description:
      'Forges Tempered Blades and Plate Armor upgrades for all troops and generates +2 Gold / 8s.',
    footprintW: 2,
    footprintH: 2,
    maxHp: 560,
    cost: { wood: 95, stone: 80 },
    buildTime: 12,
    requiresTech: 'blacksmith_blueprint',
    hotkey: '8',
  },
  sun_sanctum: {
    kind: 'sun_sanctum',
    name: 'Sun Sanctum',
    category: 'defense',
    description:
      'Arcane altar that trains Sunweaver Mages and Prism Paladins, and slowly mends troops standing nearby.',
    footprintW: 3,
    footprintH: 2,
    maxHp: 720,
    cost: { wood: 120, stone: 110, gold: 60 },
    buildTime: 15,
    requiresTech: 'sanctum_blueprint',
    hotkey: '9',
  },
  stone_wall: {
    kind: 'stone_wall',
    name: 'Stone Wall',
    category: 'defense',
    description:
      'A one-tile-thick stone barrier. Place it anywhere (hold Shift to chain several) — raiders must walk around it or smash through.',
    footprintW: 1,
    footprintH: 1,
    maxHp: 340,
    cost: { stone: 12 },
    buildTime: 3,
    requiresTech: 'watchtower_blueprint',
    hotkey: '0',
  },
  enemy_stronghold: {
    kind: 'enemy_stronghold',
    name: 'Dread Stronghold',
    category: 'enemy',
    description:
      'Seat of enemy power in this realm. Destroy all Enemy Strongholds & Camps to claim victory!',
    footprintW: 3,
    footprintH: 3,
    maxHp: 1650,
    cost: {},
    buildTime: 1,
    attackDamage: 20,
    attackRange: 255,
    attackCooldown: 1.4,
  },
  enemy_hut: {
    kind: 'enemy_hut',
    name: 'Raider War-Hut',
    category: 'enemy',
    description:
      'Forward raider camp that keeps mustering guards. Razing it awards +50 Gold and a Relic of your choice!',
    footprintW: 2,
    footprintH: 2,
    maxHp: 580,
    cost: {},
    buildTime: 1,
  },
  enemy_tower: {
    kind: 'enemy_tower',
    name: 'Dread Watchspire',
    category: 'enemy',
    description: 'Obsidian spire hurling void bolts at nearby intruders.',
    footprintW: 2,
    footprintH: 2,
    maxHp: 520,
    cost: {},
    buildTime: 1,
    attackDamage: 18,
    attackRange: 250,
    attackCooldown: 1.35,
  },
};

export const UNIT_DEFS: Record<UnitKind, UnitDef> = {
  serf: {
    kind: 'serf',
    name: 'Villager',
    faction: 'player',
    description:
      'Diligent villager who constructs buildings and harvests Wood, Stone, Food, and Gold.',
    maxHp: 75,
    damage: 6,
    armor: 0,
    speed: 78,
    range: 28,
    attackCooldown: 1.1,
    cost: { food: 40 },
    trainTime: 5,
    trainedAt: 'keep',
  },
  warden: {
    kind: 'warden',
    name: 'Radiant Warden',
    faction: 'player',
    description:
      'Hero Commander! Wields a Sun-Halberd and casts Solar Flare (Q) to smite enemies & heal allies.',
    maxHp: 340,
    damage: 26,
    armor: 4,
    speed: 88,
    range: 38,
    attackCooldown: 0.95,
    cost: {},
    trainTime: 12,
    isHero: true,
  },
  spearman: {
    kind: 'spearman',
    name: 'Royal Spearman',
    faction: 'player',
    description:
      'Dependable frontline soldier with shield & spear. Quick to muster in numbers.',
    maxHp: 135,
    damage: 15,
    armor: 2,
    speed: 80,
    range: 34,
    attackCooldown: 1.0,
    cost: { food: 45, wood: 25 },
    trainTime: 6,
    trainedAt: 'barracks',
  },
  swordsman: {
    kind: 'swordsman',
    name: 'Vanguard Knight',
    faction: 'player',
    description:
      'Heavily plated melee champion with high armor and sweeping broadsword strikes.',
    maxHp: 215,
    damage: 23,
    armor: 5,
    speed: 74,
    range: 34,
    attackCooldown: 1.05,
    cost: { food: 65, gold: 30 },
    trainTime: 8,
    trainedAt: 'barracks',
    requiresTech: 'knight_training',
  },
  archer: {
    kind: 'archer',
    name: 'Sunbow Archer',
    faction: 'player',
    description:
      'Long-range marksman who rains feathered arrows down on raiders from safety.',
    maxHp: 95,
    damage: 17,
    armor: 1,
    speed: 84,
    range: 195,
    attackCooldown: 1.15,
    cost: { food: 45, wood: 35 },
    trainTime: 6.5,
    trainedAt: 'archery_range',
    requiresTech: 'archery_blueprint',
    isRanged: true,
  },
  sunweaver: {
    kind: 'sunweaver',
    name: 'Sunweaver Mage',
    faction: 'player',
    description:
      'Arcane spellcaster whose radiant orbs splash enemies AND mend nearby friendly soldiers!',
    maxHp: 120,
    damage: 22,
    armor: 2,
    speed: 78,
    range: 205,
    attackCooldown: 1.35,
    cost: { food: 55, gold: 45 },
    trainTime: 9,
    trainedAt: 'sun_sanctum',
    requiresTech: 'sanctum_blueprint',
    isRanged: true,
    isHealer: true,
  },
  prism_paladin: {
    kind: 'prism_paladin',
    name: 'Prism Paladin',
    faction: 'player',
    description:
      'Elite winged champion trained at the Sun Sanctum. Cleaves foes in radiant light.',
    maxHp: 360,
    damage: 34,
    armor: 6,
    speed: 90,
    range: 40,
    attackCooldown: 0.9,
    cost: { gold: 120, food: 60 },
    trainTime: 12,
    trainedAt: 'sun_sanctum',
    requiresTech: 'prismatic_rites',
  },
  goblin_raider: {
    kind: 'goblin_raider',
    name: 'Goblin Raider',
    faction: 'enemy',
    description: 'Fast, vicious pillager armed with a jagged cleaver.',
    maxHp: 95,
    damage: 11,
    armor: 1,
    speed: 82,
    range: 30,
    attackCooldown: 1.05,
    cost: {},
    trainTime: 5,
  },
  orc_brute: {
    kind: 'orc_brute',
    name: 'Orc War-Brute',
    faction: 'enemy',
    description: 'Towering shock trooper swinging a heavy iron war-axe.',
    maxHp: 210,
    damage: 20,
    armor: 3,
    speed: 68,
    range: 34,
    attackCooldown: 1.2,
    cost: {},
    trainTime: 8,
  },
  shadow_archer: {
    kind: 'shadow_archer',
    name: 'Shadow Cultist',
    faction: 'enemy',
    description: 'Ranged void archer firing cursed bolts from behind brutes.',
    maxHp: 85,
    damage: 14,
    armor: 0,
    speed: 78,
    range: 180,
    attackCooldown: 1.3,
    cost: {},
    trainTime: 6,
    isRanged: true,
  },
  dread_warlord: {
    kind: 'dread_warlord',
    name: 'Malakor, Dread Warlord',
    faction: 'enemy',
    description:
      'Judgement Boss! Armored obsidian warlord commanding the Dread Horde.',
    maxHp: 680,
    damage: 32,
    armor: 5,
    speed: 66,
    range: 42,
    attackCooldown: 1.1,
    cost: {},
    trainTime: 15,
  },
};

export const TECH_DEFS: Record<TechId, TechDef> = {
  archery_blueprint: {
    id: 'archery_blueprint',
    name: 'Fletching Guild',
    category: 'buildings',
    description: 'Unlocks the Archery Range and Sunbow Archers.',
    cost: { wood: 80, food: 40 },
    iconSymbol: '🏹',
  },
  watchtower_blueprint: {
    id: 'watchtower_blueprint',
    name: 'Masonry Fortifications',
    category: 'buildings',
    description: 'Unlocks defensive Watchtowers and Stone Walls to guard your perimeter.',
    cost: { wood: 70, stone: 60 },
    iconSymbol: '🗼',
  },
  blacksmith_blueprint: {
    id: 'blacksmith_blueprint',
    name: 'Royal Ironworks',
    category: 'buildings',
    description: 'Unlocks the Royal Blacksmith for weapon & armor upgrades.',
    cost: { wood: 85, stone: 70 },
    iconSymbol: '⚒️',
  },
  knight_training: {
    id: 'knight_training',
    name: 'Chivalric Order',
    category: 'troops',
    description: 'Unlocks heavily armored Vanguard Knights at the Barracks.',
    cost: { food: 80, gold: 45 },
    iconSymbol: '⚔️',
  },
  sanctum_blueprint: {
    id: 'sanctum_blueprint',
    name: 'Arcane Sanctification',
    category: 'buildings',
    description:
      'Unlocks the Sun Sanctum & Sunweaver Mages (Requires Keep Tier II).',
    cost: { stone: 90, gold: 65 },
    requiresKeepTier: 2,
    iconSymbol: '☀️',
  },
  prismatic_rites: {
    id: 'prismatic_rites',
    name: 'Prismatic Rites',
    category: 'troops',
    description:
      'Unlocks Prism Paladins at the Sun Sanctum (Requires Keep Tier II).',
    cost: { stone: 110, gold: 110 },
    requiresKeepTier: 2,
    iconSymbol: '💎',
  },
  tempered_blades: {
    id: 'tempered_blades',
    name: 'Tempered Sun-Steel',
    category: 'upgrades',
    description: 'All player military units & towers deal +25% Attack Damage!',
    cost: { wood: 60, gold: 60 },
    iconSymbol: '🗡️',
  },
  plate_armor: {
    id: 'plate_armor',
    name: 'Radiant Plate Mail',
    category: 'upgrades',
    description: 'All player troops gain +3 Armor and +25% Max HP!',
    cost: { stone: 75, gold: 60 },
    iconSymbol: '🛡️',
  },
  forester_axes: {
    id: 'forester_axes',
    name: 'Gilded Steel Tools',
    category: 'upgrades',
    description: 'Serfs harvest all resources +35% faster and move +15% faster!',
    cost: { wood: 65, stone: 45 },
    iconSymbol: '🪓',
  },
};

export const RELIC_CORES: RelicCoreDef[] = [
  {
    id: 'spearhead_core',
    name: 'Vanguard Banner',
    rarity: 'common',
    description: 'Spearmen and Vanguard Knights deal +5 attack damage.',
    accentColor: '#4fa4ff',
  },
  {
    id: 'ranger_core',
    name: 'Sunfeather Quiver',
    rarity: 'common',
    description: 'Archers, Mages and all towers attack 20% faster.',
    accentColor: '#63c74d',
  },
  {
    id: 'bountiful_core',
    name: 'Golden Harvest',
    rarity: 'common',
    description: 'Serfs gather 25% more with every trip.',
    accentColor: '#feae34',
  },
  {
    id: 'hearth_core',
    name: 'Hearthstone',
    rarity: 'common',
    description: '+8 population capacity for your kingdom.',
    accentColor: '#d77643',
  },
  {
    id: 'knight_core',
    name: 'Lionheart Crest',
    rarity: 'rare',
    description: 'Melee troops regenerate 3 HP every second.',
    accentColor: '#f04f58',
  },
  {
    id: 'arcane_core',
    name: 'Arclands Conduit',
    rarity: 'rare',
    description: 'Radiant Warden’s Solar Flare recharges 35% faster.',
    accentColor: '#73eff7',
  },
  {
    id: 'prism_core',
    name: 'Radiant Prism',
    rarity: 'radiant',
    description: 'All troops and towers deal +15% damage.',
    accentColor: '#b550cf',
  },
];

/** How far each thing sees, in tiles (fog of war). */
export const UNIT_VISION: Record<UnitKind, number> = {
  serf: 5,
  warden: 8,
  spearman: 6,
  swordsman: 6,
  archer: 7,
  sunweaver: 7,
  prism_paladin: 7,
  goblin_raider: 6,
  orc_brute: 6,
  shadow_archer: 7,
  dread_warlord: 7,
};

export const BUILDING_VISION: Record<BuildingKind, number> = {
  keep: 9,
  cottage: 4,
  lumber_camp: 4,
  quarry: 4,
  windmill: 5,
  barracks: 5,
  archery_range: 5,
  watchtower: 10,
  blacksmith: 4,
  sun_sanctum: 6,
  stone_wall: 2,
  enemy_stronghold: 8,
  enemy_hut: 5,
  enemy_tower: 8,
};

export function isBlockingTile(t: TileType): boolean {
  return t === 'water' || t === 'cliff' || t === 'void';
}

export const CAMPAIGN_REALMS: CampaignRealmConfig[] = [
  {
    id: 1,
    name: 'Sunlit Meadowlands',
    subtitle: 'Chapter I • The Banished Banner',
    difficulty: 'Normal',
    biome: 'meadow',
    description:
      'Establish a thriving frontier settlement beside the Azure Ford, gather timber and stone, scout out of the fog, and raze the Goblin Dread-Hold in the northeast.',
    startingResources: { wood: 240, stone: 150, food: 220, gold: 110 },
    waveInterval: 105,
    totalJudgementWaves: 4,
    unlockDescription: 'Starts with Fletching Guild ready to research; unlocks Chapter II!',
    startingTechs: [],
    worldRadius: 36,
    seed: 1042,
  },
  {
    id: 2,
    name: 'Amber Crags',
    subtitle: 'Chapter II • Gold & Iron',
    difficulty: 'Challenging',
    biome: 'amber',
    description:
      'Autumnal canyon rich in gleaming Radiant Gold veins, contested by twin Orc War-Huts and fortified Watchspires. Forge Knights and Watchtowers to hold the pass!',
    startingResources: { wood: 260, stone: 180, food: 230, gold: 130 },
    waveInterval: 60,
    totalJudgementWaves: 5,
    unlockDescription: 'Starts with Fletching Guild & Masonry Fortifications unlocked!',
    startingTechs: ['archery_blueprint', 'watchtower_blueprint'],
    worldRadius: 44,
    seed: 2089,
  },
  {
    id: 3,
    name: 'Obsidian Rift',
    subtitle: 'Chapter III • The Ash-King’s Citadel',
    difficulty: 'Heroic',
    biome: 'obsidian',
    description:
      'Storm the volcanic borderlands where Malakor the Dread Warlord marshals heavy Judgement Waves. Field Prism Paladins and Sunweavers to shatter his Stronghold!',
    startingResources: { wood: 300, stone: 230, food: 260, gold: 160 },
    waveInterval: 54,
    totalJudgementWaves: 6,
    unlockDescription: 'Starts with Archery, Watchtowers & Royal Ironworks unlocked!',
    startingTechs: [
      'archery_blueprint',
      'watchtower_blueprint',
      'blacksmith_blueprint',
    ],
    worldRadius: 52,
    seed: 3317,
  },
];

function mulberry32(seed: number) {
  let a = seed >>> 0;
  return function () {
    a |= 0;
    a = (a + 0x6d2b79f5) | 0;
    let t = Math.imul(a ^ (a >>> 15), 1 | a);
    t = (t + Math.imul(t ^ (t >>> 7), 61 | t)) ^ t;
    return ((t ^ (t >>> 14)) >>> 0) / 4294967296;
  };
}

export interface GeneratedMapData {
  size: number; // tiles per side of the bounding square
  radius: number; // radius of the circular world, in tiles
  tiles: TileType[][];
  tileVariants: number[][];
  elevation: number[][]; // 0 = lowland, 1 = elevated hill plateau
  nodes: ResourceNode[];
  enemySpawns: {
    kind: 'enemy_stronghold' | 'enemy_hut' | 'enemy_tower';
    x: number; // world px (hitbox centre)
    y: number;
  }[];
  playerKeep: { x: number; y: number }; // world px (hitbox centre)
}

/**
 * Generates one circular world (everything outside the circle is black void).
 * Open Settlers-style land: a winding river with wide fords between the home
 * kingdom (south-west) and the Dread Horde (north-east), ponds, forests, ore,
 * berry groves and outlying raider camps worth scouting.
 */
export function generateRealmMap(config: CampaignRealmConfig): GeneratedMapData {
  const rand = mulberry32(config.seed);
  const R = config.worldRadius;
  const N = R * 2;
  const T = TILE_SIZE;
  const tiles: TileType[][] = [];
  const tileVariants: number[][] = [];

  for (let y = 0; y < N; y++) {
    const row: TileType[] = [];
    const vrow: number[] = [];
    for (let x = 0; x < N; x++) {
      row.push(rand() < 0.28 ? 'meadow' : 'grass');
      vrow.push(Math.floor(rand() * 4));
    }
    tiles.push(row);
    tileVariants.push(vrow);
  }

  // The world is a circle: cliff rim inside, black void outside.
  for (let y = 0; y < N; y++) {
    for (let x = 0; x < N; x++) {
      const dx = x + 0.5 - R;
      const dy = y + 0.5 - R;
      const d = Math.hypot(dx, dy);
      const nearest = Math.hypot(Math.max(Math.abs(dx) - 0.5, 0), Math.max(Math.abs(dy) - 0.5, 0));
      if (nearest >= R) tiles[y][x] = 'void';
      else if (d > R - 1.5) tiles[y][x] = 'cliff';
    }
  }

  const inside = (tx: number, ty: number) => tx >= 0 && ty >= 0 && tx < N && ty < N;
  const polar = (r: number, deg: number) => ({
    x: R + r * R * Math.cos((deg * Math.PI) / 180),
    y: R + r * R * Math.sin((deg * Math.PI) / 180),
  });
  const paintDisc = (
    cx: number,
    cy: number,
    rad: number,
    type: TileType,
    filter?: (t: TileType) => boolean
  ) => {
    for (let ty = Math.floor(cy - rad); ty <= Math.ceil(cy + rad); ty++) {
      for (let tx = Math.floor(cx - rad); tx <= Math.ceil(cx + rad); tx++) {
        if (!inside(tx, ty)) continue;
        const cur = tiles[ty][tx];
        if (cur === 'void' || cur === 'cliff') continue;
        if (Math.hypot(tx + 0.5 - cx, ty + 0.5 - cy) > rad) continue;
        if (filter && !filter(cur)) continue;
        tiles[ty][tx] = type;
      }
    }
  };
  const isGrass = (t: TileType) => t === 'grass' || t === 'meadow';

  // --- Key locations -------------------------------------------------------
  const startPos = polar(config.id === 1 ? 0.42 : 0.58, 135); // south-west
  const strongPos = polar(0.66, -45); // north-east
  const keepTile = { tx: Math.round(startPos.x - 1.5), ty: Math.round(startPos.y - 1.5) };
  const strongTile = { tx: Math.round(strongPos.x - 1.5), ty: Math.round(strongPos.y - 1.5) };
  const keepC = { x: keepTile.tx + 1.5, y: keepTile.ty + 1.5 };
  const strongC = { x: strongTile.tx + 1.5, y: strongTile.ty + 1.5 };

  // --- River with wide fords (so armies never bottleneck) ------------------
  const fords: [number, number][] = [
    [-0.12 * R, 0.12 * R],
    [-0.58 * R, -0.42 * R],
    [0.42 * R, 0.58 * R],
  ];
  const riverPts: { x: number; y: number; ford: boolean }[] = [];
  for (let t = -R; t <= R; t += 0.5) {
    const wob = Math.sin(t * 0.14 + config.seed * 0.01) * R * 0.07;
    riverPts.push({
      x: R + (t + wob) * Math.SQRT1_2,
      y: R + (t - wob) * Math.SQRT1_2,
      ford: fords.some(([a, b]) => t >= a && t <= b),
    });
  }
  for (const p of riverPts) if (!p.ford) paintDisc(p.x, p.y, 2.5, 'sand', isGrass);
  for (const p of riverPts) if (!p.ford) paintDisc(p.x, p.y, 1.35, 'water');
  for (const p of riverPts) if (p.ford) paintDisc(p.x, p.y, 2.4, 'cobble');

  // --- Ponds ---------------------------------------------------------------
  const dist = (a: { x: number; y: number }, b: { x: number; y: number }) =>
    Math.hypot(a.x - b.x, a.y - b.y);
  const pondCount = Math.round(R / 7);
  for (let i = 0; i < pondCount; i++) {
    const p = polar(0.22 + rand() * 0.62, rand() * 360);
    const rad = 2 + rand() * 2;
    if (dist(p, keepC) < 15 || dist(p, strongC) < 15) continue;
    paintDisc(p.x, p.y, rad + 1.3, 'sand', isGrass);
    paintDisc(p.x, p.y, rad, 'water');
  }

  // --- Enemy camps ---------------------------------------------------------
  const enemySpawns: GeneratedMapData['enemySpawns'] = [
    { kind: 'enemy_stronghold', x: strongC.x * T, y: strongC.y * T },
    { kind: 'enemy_hut', x: (strongTile.tx - 5) * T, y: (strongTile.ty + 5) * T },
    { kind: 'enemy_tower', x: (strongTile.tx - 2) * T, y: (strongTile.ty + 5) * T },
  ];
  paintDisc(strongC.x, strongC.y, 6.5, 'corrupted');
  paintDisc(strongTile.tx - 4, strongTile.ty + 5, 3.8, 'corrupted');
  if (config.id >= 2) {
    enemySpawns.push({ kind: 'enemy_tower', x: (strongTile.tx + 2) * T, y: (strongTile.ty + 6) * T });
  }

  const outlying =
    config.id === 1
      ? [{ r: 0.38, a: -100 }]
      : config.id === 2
      ? [{ r: 0.42, a: -105 }, { r: 0.5, a: 20 }, { r: 0.72, a: 75 }]
      : [{ r: 0.38, a: -110 }, { r: 0.5, a: 15 }, { r: 0.56, a: 70 }, { r: 0.74, a: 105 }, { r: 0.3, a: -15 }];
  const campCenters: { x: number; y: number }[] = [strongC];
  for (const c of outlying) {
    const p = polar(c.r, c.a);
    paintDisc(p.x, p.y, 3.8, 'corrupted');
    campCenters.push(p);
    enemySpawns.push({ kind: 'enemy_hut', x: p.x * T, y: p.y * T });
    if (config.id >= 2) {
      enemySpawns.push({ kind: 'enemy_tower', x: (p.x + 2.6) * T, y: (p.y + 0.8) * T });
    }
  }

  // --- Home clearing and the road to the Dread Stronghold ------------------
  paintDisc(keepC.x, keepC.y, 4.4, 'cobble');
  {
    let rx = keepC.x;
    let ry = keepC.y;
    let wander = 0;
    for (let i = 0; i < 1200; i++) {
      const dx = strongC.x - rx;
      const dy = strongC.y - ry;
      if (Math.hypot(dx, dy) < 2) break;
      wander = wander * 0.82 + (rand() - 0.5) * 0.55;
      const ang = Math.atan2(dy, dx) + wander;
      rx += Math.cos(ang);
      ry += Math.sin(ang);
      for (const [ox, oy] of [[0, 0], [0, 1]]) {
        const tx = Math.floor(rx) + ox;
        const ty = Math.floor(ry) + oy;
        if (inside(tx, ty) && (isGrass(tiles[ty][tx]) || tiles[ty][tx] === 'sand')) {
          tiles[ty][tx] = 'dirt';
        }
      }
    }
  }

  if (config.id === 1) {
    for (let y = Math.floor(keepC.y - 10); y <= keepC.y + 11; y++) {
      for (let x = Math.floor(keepC.x - 18); x <= keepC.x + 18; x++) {
        if (inside(x, y)) tiles[y][x] = frontierTile(x + 0.5 - keepC.x, y + 0.5 - keepC.y, tiles[y][x]);
      }
    }
  }

  // --- Elevated hills (south-facing multi-tile cliffs, flat northern slopes) ---
  const elevation: number[][] = Array.from({ length: N }, () => new Array<number>(N).fill(0));
  if (config.id === 1) {
    for (let y = Math.floor(keepC.y - 10); y <= keepC.y + 11; y++) {
      for (let x = Math.floor(keepC.x - 18); x <= keepC.x + 18; x++) {
        if (!inside(x, y) || isBlockingTile(tiles[y][x])) continue;
        if (isOnFrontierTerrace(x + 0.5 - keepC.x, y + 0.5 - keepC.y)) {
          elevation[y][x] = 1;
        }
      }
    }
  }

  const hillCenters: { x: number; y: number; halfW: number; depth: number }[] = [];
  const tryPlaceHill = (cx: number, cy: number, halfW: number, depth: number, promOffset: number | null): boolean => {
    const x0 = cx - halfW;
    const x1 = cx + halfW;
    const hasProm = promOffset !== null && halfW >= 4;
    const promHalf = Math.max(1, Math.min(2, halfW - 2));
    const p0 = hasProm ? Math.max(x0 + 2, Math.min(x1 - 2 - promHalf * 2, cx + promOffset - promHalf)) : 1;
    const p1 = hasProm ? Math.min(x1 - 2, p0 + promHalf * 2) : 0;
    const useProm = hasProm && p1 - p0 >= 2;
    const southPad = depth + (useProm ? 4 : 3);

    for (let ty = cy - 2; ty <= cy + southPad; ty++) {
      for (let tx = x0 - 3; tx <= x1 + 3; tx++) {
        if (!inside(tx, ty)) return false;
        if (Math.hypot(tx + 0.5 - R, ty + 0.5 - R) >= R - 2.6) return false;
        if (!isGrass(tiles[ty][tx]) || elevation[ty][tx] !== 0) return false;
        if (
          config.id === 1 &&
          Math.abs(tx + 0.5 - keepC.x) < 18.2 &&
          ty + 0.5 - keepC.y > -10.2 &&
          ty + 0.5 - keepC.y < 11.2
        ) {
          return false;
        }
      }
    }
    const center = { x: cx + 0.5, y: cy + depth * 0.5 };
    if (dist(center, keepC) < 10 + halfW) return false;
    if (campCenters.some((c) => dist(center, c) < 7.5 + halfW)) return false;

    for (let ty = cy; ty < cy + depth; ty++) {
      for (let tx = x0; tx <= x1; tx++) {
        elevation[ty][tx] = 1;
        tiles[ty][tx] = (tx + ty) % 3 === 0 || rand() < 0.35 ? 'meadow' : 'grass';
      }
    }
    if (useProm) {
      for (let tx = p0; tx <= p1; tx++) {
        elevation[cy + depth][tx] = 1;
        tiles[cy + depth][tx] = rand() < 0.45 ? 'meadow' : 'grass';
      }
    }
    for (let tx = x0; tx <= x1; tx++) {
      const cliffTop = useProm && tx >= p0 && tx <= p1 ? cy + depth + 1 : cy + depth;
      tiles[cliffTop][tx] = 'cliff';
      tiles[cliffTop + 1][tx] = 'cliff';
    }
    for (let ty = cy + 1; ty <= cy + depth + 1; ty++) {
      tiles[ty][x0 - 1] = 'cliff';
      tiles[ty][x1 + 1] = 'cliff';
    }
    hillCenters.push({ x: cx, y: cy + Math.floor(depth / 2), halfW, depth });
    return true;
  };

  const targetHills = config.id === 1 ? 5 : config.id === 2 ? 7 : 9;
  const preferredSectors = [
    { r: 0.46, a: -135 },
    { r: 0.44, a: -72 },
    { r: 0.48, a: -18 },
    { r: 0.5, a: 34 },
    { r: 0.54, a: 84 },
    { r: 0.62, a: -162 },
    { r: 0.64, a: 170 },
    { r: 0.62, a: 112 },
    { r: 0.62, a: 56 },
  ];
  for (let attempt = 0; attempt < targetHills * 42 && hillCenters.length < targetHills; attempt++) {
    const sector = attempt < preferredSectors.length ? preferredSectors[attempt] : null;
    const p = sector
      ? polar(sector.r + (rand() - 0.5) * 0.14, sector.a + (rand() - 0.5) * 18)
      : polar(0.18 + rand() * 0.66, rand() * 360);
    const halfW = attempt > targetHills * 20 ? 3 : 3 + Math.floor(rand() * 2.4);
    const depth = 3 + (rand() < 0.45 ? 1 : 0);
    const promOffset = halfW >= 4 && rand() < 0.72 ? Math.floor(rand() * 3) - 1 : null;
    tryPlaceHill(Math.round(p.x), Math.round(p.y - depth * 0.5), halfW, depth, promOffset);
  }

  // --- Resources -----------------------------------------------------------
  const occupied = new Set<string>();
  const markRect = (x0: number, y0: number, x1: number, y1: number) => {
    for (let y = y0; y <= y1; y++) for (let x = x0; x <= x1; x++) occupied.add(`${x},${y}`);
  };
  const markDisc = (cx: number, cy: number, r: number) => {
    for (let y = Math.floor(cy - r); y <= Math.ceil(cy + r); y++)
      for (let x = Math.floor(cx - r); x <= Math.ceil(cx + r); x++)
        if (Math.hypot(x + 0.5 - cx, y + 0.5 - cy) <= r) occupied.add(`${x},${y}`);
  };
  if (config.id === 1) {
    markDisc(keepC.x, keepC.y, 2.3);
    markDisc(keepC.x + FRONTIER_CAMP_SITE.x, keepC.y + FRONTIER_CAMP_SITE.y, 1.85);
    for (const [kind, dx, dy] of FRONTIER_BUILDINGS) {
      markDisc(keepC.x + dx, keepC.y + dy, BUILDING_DEFS[kind].footprintW * 0.67);
    }
    for (const [, dx, dy] of FRONTIER_PROPS) markDisc(keepC.x + dx, keepC.y + dy, 0.65);
  } else {
    markRect(keepTile.tx - 3, keepTile.ty - 3, keepTile.tx + 6, keepTile.ty + 4);
  }
  for (const c of campCenters) markDisc(c.x, c.y, 5.5);

  const nodes: ResourceNode[] = [];
  let nodeSeq = 1;
  const resourceMap = { tree: 'wood', oak: 'wood', stone: 'stone', gold: 'gold', berry: 'food' } as const;
  const tryAddNode = (kind: ResourceNode['kind'], tx: number, ty: number, amount: number) => {
    if (!inside(tx, ty)) return;
    const key = `${tx},${ty}`;
    if (occupied.has(key)) return;
    const t = tiles[ty][tx];
    if (t === 'water' || t === 'cliff' || t === 'void' || t === 'dirt' || t === 'cobble' || t === 'corrupted') return;
    if (elevation[ty][tx] > 0 && tiles[ty + 1]?.[tx] === 'cliff') return;
    occupied.add(key);
    nodes.push({
      id: `node_${nodeSeq++}`,
      kind,
      resource: resourceMap[kind],
      tx,
      ty,
      x: tx * T + T / 2 + (rand() - 0.5) * 14,
      y: ty * T + T / 2 + (rand() - 0.5) * 12,
      amount,
      maxAmount: amount,
      shakeTimer: 0,
      variant: config.biome === 'amber' && kind === 'oak' ? 1 : Math.floor(rand() * 6),
    });
  };

  if (config.id === 1) {
    const node = (kind: ResourceNode['kind'], dx: number, dy: number, amount: number) =>
      tryAddNode(kind, Math.floor(keepC.x + dx), Math.floor(keepC.y + dy), amount);
    for (const [dx, dy] of [[-6, -1], [-7, 1], [-1.5, 3.25], [7.6, 2.4], [8.9, 1.44], [10.2, -0.27]]) node('berry', dx, dy, 150);
    for (const [dx, dy] of [[-1, -3.9], [-1.75, -4.6], [-0.34, -4.87], [10.3, -3.6], [11.6, -4.04], [-12.3, -4.45]]) node('stone', dx, dy, 215);
    for (const [dx, dy] of [[8.4, -4.4], [7.35, -4.75], [9.7, -4.1]]) node('gold', dx, dy, 235);
    for (const [dx, dy] of [[-6.5, -1.9], [5.28, -3.06], [2.24, -3.38], [-6.98, 2.15], [9.24, 0.4]]) node('oak', dx, dy, 165);

    for (const [cx, cy, rx, ry] of FRONTIER_GROVES) {
      for (let y = Math.ceil(cy - ry); y <= cy + ry; y++) {
        for (let x = Math.ceil(cx - rx); x <= cx + rx; x++) {
          const edge = Math.hypot((x - cx) / rx, (y - cy) / ry);
          if (edge > 1.08 || rand() < edge * 0.51 + 0.05) continue;
          node(rand() < 0.42 ? 'tree' : 'oak', x, y, 175);
        }
      }
    }
  } else {
    const kx = keepTile.tx;
    const ky = keepTile.ty;
    for (const [dx, dy] of [[-5, -2], [-6, -1], [-5, 0], [-6, 1], [-4, -4], [-5, -5], [-3, -5], [7, 3], [8, 3], [8, 2]]) tryAddNode(rand() < 0.5 ? 'tree' : 'oak', kx + dx, ky + dy, 180);
    for (const [dx, dy] of [[-3, 5], [-2, 5], [-1, 6], [4, 5], [5, 5]]) tryAddNode('berry', kx + dx, ky + dy, 160);
    for (const [dx, dy] of [[-4, -7], [-3, -7], [-2, -8], [7, -2], [8, -2]]) tryAddNode('stone', kx + dx, ky + dy, 220);
    for (const [dx, dy] of [[7, -5], [8, -5], [9, -4]]) tryAddNode('gold', kx + dx, ky + dy, 240);
  }

  const AMOUNT = { tree: 190, oak: 190, stone: 250, gold: 270, berry: 175 } as const;
  const addCluster = (cx: number, cy: number, kind: ResourceNode['kind'], count: number, spread = 1) => {
    for (let i = 0; i < count; i++) {
      const ox = Math.round((rand() + rand() - 1) * 3.4 * spread);
      const oy = Math.round((rand() + rand() - 1) * 2.8 * spread);
      const k = kind === 'tree' && rand() < 0.35 ? 'oak' : kind;
      tryAddNode(k, Math.round(cx) + ox, Math.round(cy) + oy, AMOUNT[k]);
    }
  };

  const clusterCount = Math.round(R * 1.15);
  for (let i = 0; i < clusterCount; i++) {
    const p = polar(0.1 + rand() * 0.82, rand() * 360);
    if (config.id === 1 && Math.abs(p.x - keepC.x) < 17 && Math.abs(p.y - keepC.y) < 9.5) continue;
    if (dist(p, keepC) < 7) continue;
    if (campCenters.some((c) => dist(p, c) < 8)) continue;
    const roll = rand();
    if (roll < 0.46) addCluster(p.x, p.y, 'tree', 7 + Math.floor(rand() * 7));
    else if (roll < 0.64) addCluster(p.x, p.y, 'stone', 4 + Math.floor(rand() * 3));
    else if (roll < 0.8) addCluster(p.x, p.y, 'gold', 3 + Math.floor(rand() * 3));
    else addCluster(p.x, p.y, 'berry', 3 + Math.floor(rand() * 3));
  }
  // Raider camps sit on rich ore — a reason to scout & clear them
  for (const c of campCenters.slice(1)) {
    addCluster(c.x + 7.5, c.y + 1, 'gold', 4);
    addCluster(c.x - 7.5, c.y - 1, 'stone', 4);
  }
  // Reward claiming hilltop plateaus with a compact crown vein leaving overlook room
  hillCenters.forEach((h, idx) => {
    if (idx % 2 !== 0) return;
    const vein: ResourceNode['kind'] = idx % 4 === 0 ? 'stone' : 'gold';
    const side = idx % 4 === 0 ? -Math.max(1, h.halfW - 1) : Math.max(1, h.halfW - 1);
    tryAddNode(vein, h.x + side, h.y - 1, AMOUNT[vein]);
    tryAddNode(vein, h.x + side - Math.sign(side), h.y - 1, AMOUNT[vein]);
  });

  return {
    size: N,
    radius: R,
    tiles,
    tileVariants,
    elevation,
    nodes,
    enemySpawns,
    playerKeep: { x: keepC.x * T, y: keepC.y * T },
  };
}
