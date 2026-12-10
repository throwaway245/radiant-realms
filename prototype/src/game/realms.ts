import {
  BuildingDef,
  BuildingKind,
  CampaignRealmConfig,
  RelicCoreDef,
  ResourceNode,
  SlotSymbol,
  TechDef,
  TechId,
  TileType,
  UnitDef,
  UnitKind,
} from './types';

export const PIXEL_SCALE = 3;
export const TILE_SIZE = 48; // 16 logical px * 3
export const MAP_W = 46;
export const MAP_H = 34;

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
      'Drop-off depot for Woodcutters and grants +25% Wood yield passively (+4 Wood / 6s).',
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
      'Arclands arcane altar! Trains Sunweaver Mages, heals nearby troops, and reduces Reliquary Spin cost by 5g.',
    footprintW: 3,
    footprintH: 2,
    maxHp: 720,
    cost: { wood: 120, stone: 110, gold: 60 },
    buildTime: 15,
    requiresTech: 'sanctum_blueprint',
    hotkey: '9',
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
      'Forward raider camp. Razing it awards +50 Gold and a Free Reliquary Spin!',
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
    name: 'Serf',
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
      'Legendary winged warrior summoned by Reliquary Prism Jackpots! Cleaves foes in radiant light.',
    maxHp: 360,
    damage: 34,
    armor: 6,
    speed: 90,
    range: 40,
    attackCooldown: 0.9,
    cost: { gold: 120 },
    trainTime: 10,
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
    description: 'Unlocks defensive Watchtowers to guard your perimeter.',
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
    name: 'Vanguard Core',
    rarity: 'common',
    description:
      '+45% Spear symbol odds on the Reliquary & all Spearmen gain +5 Attack.',
    accentColor: '#4fa4ff',
    symbolBoost: 'spear',
  },
  {
    id: 'ranger_core',
    name: 'Sunfeather Core',
    rarity: 'common',
    description:
      '+45% Bow symbol odds & Archers/Towers gain +20% attack speed.',
    accentColor: '#63c74d',
    symbolBoost: 'bow',
  },
  {
    id: 'bountiful_core',
    name: 'Golden Harvest Core',
    rarity: 'common',
    description:
      'Every Reliquary spin also grants +25 Wood & +25 Food immediately!',
    accentColor: '#feae34',
    symbolBoost: 'gold',
  },
  {
    id: 'ascension_core',
    name: 'Starlight Imprint',
    rarity: 'rare',
    description:
      '+50% Star symbol odds & newly trained/spun troops have a 30% chance to spawn at 2★!',
    accentColor: '#fee761',
    symbolBoost: 'star',
  },
  {
    id: 'knight_core',
    name: 'Lionheart Core',
    rarity: 'rare',
    description:
      '+45% Sword symbol odds & melee troops regenerate 3 HP/sec in combat.',
    accentColor: '#f04f58',
    symbolBoost: 'sword',
  },
  {
    id: 'arcane_core',
    name: 'Arclands Conduit',
    rarity: 'rare',
    description:
      '+50% Sun symbol odds & Radiant Warden Solar Flare cooldown reduced by 35%!',
    accentColor: '#73eff7',
    symbolBoost: 'sun',
  },
  {
    id: 'prism_core',
    name: 'Radiant Prism Core',
    rarity: 'radiant',
    description:
      'Triples Prism Jackpot odds & matching ANY 2+ lines summons an extra 2★ Spearman!',
    accentColor: '#b550cf',
    symbolBoost: 'prism',
  },
];

export const SLOT_PAYLINES: [number, number, number][] = [
  [0, 1, 2], // Top row
  [3, 4, 5], // Middle row
  [6, 7, 8], // Bottom row
  [0, 3, 6], // Left col
  [1, 4, 7], // Mid col
  [2, 5, 8], // Right col
  [0, 4, 8], // Diag TL-BR
  [2, 4, 6], // Diag TR-BL
];

export const SLOT_SYMBOL_INFO: Record<
  SlotSymbol,
  { label: string; rewardDesc: string; weight: number }
> = {
  spear: {
    label: 'Spearman',
    rewardDesc: 'Summons 2 Royal Spearmen',
    weight: 22,
  },
  bow: {
    label: 'Sunbow',
    rewardDesc: 'Summons 2 Sunbow Archers',
    weight: 19,
  },
  sword: {
    label: 'Knight',
    rewardDesc: 'Summons 1★/2★ Vanguard Knight',
    weight: 16,
  },
  serf: {
    label: 'Prosperity',
    rewardDesc: '+1 Serf & +45 Wood/Stone/Food',
    weight: 14,
  },
  gold: {
    label: 'Royal Coffer',
    rewardDesc: '+85 Gold & +1 Free Spin',
    weight: 12,
  },
  star: {
    label: 'Star Ascend',
    rewardDesc: 'Promotes 2 troops to higher ★ Rank!',
    weight: 13,
  },
  sun: {
    label: 'Sunweaver',
    rewardDesc: 'Summons Sunweaver Mage & Heals Army',
    weight: 10,
  },
  prism: {
    label: 'PRISM JACKPOT',
    rewardDesc: 'Summons Legendary Prism Paladin!',
    weight: 6,
  },
};

export const CAMPAIGN_REALMS: CampaignRealmConfig[] = [
  {
    id: 1,
    name: 'Sunlit Meadowlands',
    subtitle: 'Chapter I • The Banished Banner',
    difficulty: 'Normal',
    biome: 'meadow',
    description:
      'Establish a thriving frontier settlement beside the Azure Ford, gather timber and stone, spin the Radiant Reliquary, and raze the Goblin Dread-Hold in the northeast.',
    startingResources: { wood: 240, stone: 150, food: 220, gold: 110 },
    waveInterval: 68,
    totalJudgementWaves: 4,
    unlockDescription: 'Starts with Fletching Guild ready to research; unlocks Chapter II!',
    startingTechs: [],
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
    seed: 2089,
  },
  {
    id: 3,
    name: 'Obsidian Rift',
    subtitle: 'Chapter III • The Ash-King’s Citadel',
    difficulty: 'Heroic',
    biome: 'obsidian',
    description:
      'Storm the volcanic borderlands where Malakor the Dread Warlord marshals heavy Judgement Waves. Ascend 3★ Champions and Sunweavers to shatter his Stronghold!',
    startingResources: { wood: 300, stone: 230, food: 260, gold: 160 },
    waveInterval: 54,
    totalJudgementWaves: 6,
    unlockDescription: 'Starts with Archery, Watchtowers & Royal Ironworks unlocked!',
    startingTechs: [
      'archery_blueprint',
      'watchtower_blueprint',
      'blacksmith_blueprint',
    ],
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
  tiles: TileType[][];
  tileVariants: number[][];
  nodes: ResourceNode[];
  enemySpawns: { kind: 'enemy_stronghold' | 'enemy_hut' | 'enemy_tower'; tx: number; ty: number }[];
  playerKeepTile: { tx: number; ty: number };
}

/**
 * Generates an open, continuous Settlers-style map (no Northgard region gates!)
 * with river + wide walkable sand/cobble crossing, forests, stone quarries,
 * gold veins, berry groves, and enemy camps in the northeast.
 */
export function generateRealmMap(config: CampaignRealmConfig): GeneratedMapData {
  const rand = mulberry32(config.seed);
  const tiles: TileType[][] = [];
  const tileVariants: number[][] = [];

  for (let y = 0; y < MAP_H; y++) {
    const row: TileType[] = [];
    const vrow: number[] = [];
    for (let x = 0; x < MAP_W; x++) {
      row.push(rand() < 0.28 ? 'meadow' : 'grass');
      vrow.push(Math.floor(rand() * 4));
    }
    tiles.push(row);
    tileVariants.push(vrow);
  }

  // Border cliffs & water edges on very outer 1-tile rim for clean world framing
  for (let x = 0; x < MAP_W; x++) {
    tiles[0][x] = 'cliff';
    tiles[MAP_H - 1][x] = 'water';
  }
  for (let y = 0; y < MAP_H; y++) {
    tiles[y][0] = 'cliff';
    tiles[y][MAP_W - 1] = 'cliff';
  }

  // Scenic diagonal stream in middle-southeast with wide open crossings so armies never bottleneck
  for (let t = 0; t < MAP_H; t++) {
    const rx = Math.floor(24 + Math.sin(t * 0.24) * 3 - t * 0.22);
    if (rx > 3 && rx < MAP_W - 4 && t > 2 && t < MAP_H - 2) {
      // Leave wide 7-tile ford crossings in upper-middle & lower-middle!
      const isFord = (t >= 11 && t <= 18) || (t >= 24 && t <= 28);
      if (isFord) {
        for (let dx = -1; dx <= 1; dx++) {
          tiles[t][rx + dx] = 'cobble';
        }
      } else {
        tiles[t][rx] = 'water';
        tiles[t][rx + 1] = 'water';
        if (tiles[t][rx - 1] === 'grass') tiles[t][rx - 1] = 'sand';
        if (tiles[t][rx + 2] === 'grass') tiles[t][rx + 2] = 'sand';
      }
    }
  }

  const playerKeepTile = { tx: 7, ty: MAP_H - 9 };
  const strongholdTile = { tx: MAP_W - 9, ty: 5 };

  // Paint corrupted ground around Enemy Stronghold & camps
  const paintCircle = (cx: number, cy: number, r: number, type: TileType) => {
    for (let y = Math.max(1, cy - r); y <= Math.min(MAP_H - 2, cy + r); y++) {
      for (let x = Math.max(1, cx - r); x <= Math.min(MAP_W - 2, cx + r); x++) {
        if ((x - cx) * (x - cx) + (y - cy) * (y - cy) <= r * r) {
          tiles[y][x] = type;
        }
      }
    }
  };

  paintCircle(playerKeepTile.tx + 1, playerKeepTile.ty + 1, 4, 'cobble');
  paintCircle(strongholdTile.tx + 1, strongholdTile.ty + 1, 6, 'corrupted');

  // Winding dirt road from Player Keep toward center ford & Enemy Stronghold
  let roadX = playerKeepTile.tx + 2;
  let roadY = playerKeepTile.ty + 1;
  const targetX = strongholdTile.tx;
  const targetY = strongholdTile.ty + 2;
  let safety = 0;
  while ((Math.abs(roadX - targetX) > 1 || Math.abs(roadY - targetY) > 1) && safety < 140) {
    safety++;
    if (tiles[roadY][roadX] !== 'cobble' && tiles[roadY][roadX] !== 'corrupted') {
      tiles[roadY][roadX] = 'dirt';
      if (roadY + 1 < MAP_H - 2 && tiles[roadY + 1][roadX] === 'grass') {
        tiles[roadY + 1][roadX] = 'dirt';
      }
    }
    if (rand() < 0.58 && roadX !== targetX) {
      roadX += roadX < targetX ? 1 : -1;
    } else if (roadY !== targetY) {
      roadY += roadY < targetY ? 1 : -1;
    } else {
      roadX += roadX < targetX ? 1 : -1;
    }
  }

  // Enemy buildings per campaign difficulty
  const enemySpawns: GeneratedMapData['enemySpawns'] = [
    { kind: 'enemy_stronghold', tx: strongholdTile.tx, ty: strongholdTile.ty },
    { kind: 'enemy_hut', tx: strongholdTile.tx - 6, ty: strongholdTile.ty + 4 },
    { kind: 'enemy_tower', tx: strongholdTile.tx - 3, ty: strongholdTile.ty + 4 },
  ];

  paintCircle(strongholdTile.tx - 5, strongholdTile.ty + 5, 3, 'corrupted');

  if (config.id >= 2) {
    enemySpawns.push(
      { kind: 'enemy_hut', tx: 27, ty: 8 },
      { kind: 'enemy_tower', tx: strongholdTile.tx + 1, ty: strongholdTile.ty + 5 }
    );
    paintCircle(28, 9, 3, 'corrupted');
  }
  if (config.id >= 3) {
    enemySpawns.push(
      { kind: 'enemy_hut', tx: 33, ty: 17 },
      { kind: 'enemy_tower', tx: 31, ty: 15 }
    );
    paintCircle(33, 17, 3, 'corrupted');
  }

  const occupied = new Set<string>();
  const markArea = (tx: number, ty: number, w: number, h: number, pad = 1) => {
    for (let y = ty - pad; y < ty + h + pad; y++) {
      for (let x = tx - pad; x < tx + w + pad; x++) {
        occupied.add(`${x},${y}`);
      }
    }
  };

  // Keep generous buildable clearing around player Keep
  markArea(playerKeepTile.tx - 3, playerKeepTile.ty - 3, 10, 9, 0);
  for (const es of enemySpawns) {
    const def = BUILDING_DEFS[es.kind];
    markArea(es.tx, es.ty, def.footprintW, def.footprintH, 2);
  }

  const nodes: ResourceNode[] = [];
  let nodeSeq = 1;

  const tryAddNode = (
    kind: ResourceNode['kind'],
    tx: number,
    ty: number,
    amount: number
  ) => {
    if (tx < 2 || ty < 2 || tx >= MAP_W - 2 || ty >= MAP_H - 2) return;
    const key = `${tx},${ty}`;
    if (occupied.has(key)) return;
    const t = tiles[ty][tx];
    if (t === 'water' || t === 'cliff' || t === 'dirt' || t === 'cobble') return;

    occupied.add(key);
    const resourceMap = {
      tree: 'wood',
      oak: 'wood',
      stone: 'stone',
      gold: 'gold',
      berry: 'food',
    } as const;

    nodes.push({
      id: `node_${nodeSeq++}`,
      kind,
      resource: resourceMap[kind],
      tx,
      ty,
      x: tx * TILE_SIZE + TILE_SIZE / 2,
      y: ty * TILE_SIZE + TILE_SIZE / 2,
      amount,
      maxAmount: amount,
      shakeTimer: 0,
      variant:
        config.biome === 'amber' && kind === 'oak'
          ? 1
          : Math.floor(rand() * 2),
    });
  };

  // Guaranteed rich starting clusters near Player Keep for smooth early-game economy!
  // 1) Starting Wood Grove (west & northwest of Keep)
  for (const [dx, dy] of [
    [-5, -2], [-6, -1], [-5, 0], [-6, 1], [-4, -4], [-5, -5], [-3, -5],
    [6, 3], [7, 3], [8, 2],
  ]) {
    tryAddNode(
      rand() < 0.5 ? 'tree' : 'oak',
      playerKeepTile.tx + dx,
      playerKeepTile.ty + dy,
      180
    );
  }

  // 2) Starting Berry Patch (south/east of Keep)
  for (const [dx, dy] of [
    [-3, 5], [-2, 5], [-1, 6], [4, 5], [5, 5],
  ]) {
    tryAddNode('berry', playerKeepTile.tx + dx, playerKeepTile.ty + dy, 160);
  }

  // 3) Starting Stone Outcrop & Gold Vein (north/east of Keep)
  for (const [dx, dy] of [
    [-4, -7], [-3, -7], [-2, -8], [7, -2], [8, -2],
  ]) {
    tryAddNode('stone', playerKeepTile.tx + dx, playerKeepTile.ty + dy, 220);
  }
  for (const [dx, dy] of [
    [7, -5], [8, -5], [9, -4],
  ]) {
    tryAddNode('gold', playerKeepTile.tx + dx, playerKeepTile.ty + dy, 240);
  }

  // Rich mid-map expansion Gold & Stone veins (Settlers / Arclands exploration incentive!)
  const midClusters: { cx: number; cy: number; kind: ResourceNode['kind']; count: number; amt: number }[] = [
    { cx: 19, cy: 14, kind: 'gold', count: 5, amt: 280 },
    { cx: 28, cy: 23, kind: 'gold', count: 5, amt: 280 },
    { cx: 15, cy: 8, kind: 'stone', count: 6, amt: 250 },
    { cx: 34, cy: 25, kind: 'stone', count: 5, amt: 250 },
    { cx: 21, cy: 22, kind: 'berry', count: 5, amt: 180 },
    { cx: 12, cy: 14, kind: 'tree', count: 12, amt: 190 },
    { cx: 24, cy: 6, kind: 'oak', count: 10, amt: 190 },
    { cx: 37, cy: 21, kind: 'tree', count: 11, amt: 190 },
    { cx: 6, cy: 7, kind: 'oak', count: 12, amt: 190 },
  ];

  for (const cl of midClusters) {
    for (let i = 0; i < cl.count; i++) {
      const ox = Math.round((rand() - 0.5) * 5);
      const oy = Math.round((rand() - 0.5) * 4);
      const actualKind =
        cl.kind === 'tree' && rand() < 0.35 ? 'oak' : cl.kind;
      tryAddNode(actualKind, cl.cx + ox, cl.cy + oy, cl.amt);
    }
  }

  return {
    tiles,
    tileVariants,
    nodes,
    enemySpawns,
    playerKeepTile,
  };
}
