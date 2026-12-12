export type Faction = 'player' | 'enemy';

export type Season = 'summer' | 'winter';
export type Weather = 'clear' | 'rain' | 'snow';

export interface ClimateState {
  season: Season;
  weather: Weather;
  seasonTimer: number;
  weatherTimer: number;
  weatherSeed: number;
}

export type ResourceType = 'wood' | 'stone' | 'food' | 'gold';

export interface Resources {
  wood: number;
  stone: number;
  food: number;
  gold: number;
}

export type TileType =
  | 'grass'
  | 'meadow'
  | 'dirt'
  | 'cobble'
  | 'sand'
  | 'water'
  | 'cliff'
  | 'hill' // plateau top, one height level above the plains
  | 'ramp' // the flat side of a hill: walkable slope between both levels
  | 'corrupted'
  | 'void'; // outside the circular world (rendered black)

export type ResourceNodeKind = 'tree' | 'oak' | 'stone' | 'gold' | 'berry';

export interface ResourceNode {
  id: string;
  kind: ResourceNodeKind;
  resource: ResourceType;
  tx: number; // tile x
  ty: number; // tile y
  x: number; // world pixel x
  y: number; // world pixel y
  amount: number;
  maxAmount: number;
  shakeTimer: number;
  variant: number;
}

export type PlayerBuildingKind =
  | 'keep'
  | 'cottage'
  | 'lumber_camp'
  | 'quarry'
  | 'windmill'
  | 'barracks'
  | 'archery_range'
  | 'watchtower'
  | 'blacksmith'
  | 'sun_sanctum'
  | 'stone_wall';

export type EnemyBuildingKind =
  | 'enemy_stronghold'
  | 'enemy_hut'
  | 'enemy_tower';

export type BuildingKind = PlayerBuildingKind | EnemyBuildingKind;

export interface BuildingDef {
  kind: BuildingKind;
  name: string;
  category: 'economy' | 'military' | 'defense' | 'enemy';
  description: string;
  footprintW: number; // in tiles
  footprintH: number; // in tiles
  maxHp: number;
  cost: Partial<Resources>;
  buildTime: number; // seconds
  popBonus?: number;
  attackDamage?: number;
  attackRange?: number;
  attackCooldown?: number;
  requiresTech?: TechId;
  requiresKeepTier?: number;
  hotkey?: string;
}

export interface TrainingQueueItem {
  unitKind: UnitKind;
  progress: number;
  duration: number;
}

export interface Building {
  id: string;
  kind: BuildingKind;
  faction: Faction;
  w: number; // footprint width in tiles
  h: number; // footprint height in tiles
  pw: number; // hitbox width in world px
  ph: number; // hitbox height in world px
  x: number; // hitbox centre, world px (continuous – never grid snapped)
  y: number;
  discovered: boolean; // has ever been seen through the fog
  hp: number;
  maxHp: number;
  constructed: boolean;
  buildProgress: number; // 0..1
  tier: number;
  attackTimer: number;
  passiveTimer: number;
  queue: TrainingQueueItem[];
  rallyX: number;
  rallyY: number;
  flashTimer: number;
}

export type PlayerUnitKind =
  | 'serf'
  | 'warden'
  | 'spearman'
  | 'swordsman'
  | 'archer'
  | 'sunweaver'
  | 'prism_paladin';

export type EnemyUnitKind =
  | 'goblin_raider'
  | 'orc_brute'
  | 'shadow_archer'
  | 'dread_warlord';

export type UnitKind = PlayerUnitKind | EnemyUnitKind;

export type WorkerRole = 'auto' | 'wood' | 'stone' | 'gold' | 'food' | 'build';

export type ArmyStance = 'defend' | 'hold' | 'aggressive';

export interface UnitDef {
  kind: UnitKind;
  name: string;
  faction: Faction;
  description: string;
  maxHp: number;
  damage: number;
  armor: number;
  speed: number; // world px / sec
  range: number; // world px
  attackCooldown: number;
  cost: Partial<Resources>;
  trainTime: number;
  trainedAt?: PlayerBuildingKind;
  requiresTech?: TechId;
  isRanged?: boolean;
  isHealer?: boolean;
  isHero?: boolean;
}

export interface Unit {
  id: string;
  kind: UnitKind;
  faction: Faction;
  x: number;
  y: number;
  vx: number;
  vy: number;
  hp: number;
  maxHp: number;
  facing: -1 | 1;
  animTime: number;
  attackTimer: number;
  flashTimer: number;

  // Navigation
  path: { x: number; y: number }[] | null;
  pathIdx: number;
  pathGoalX: number;
  pathGoalY: number;
  repathTimer: number;
  stuckTimer: number;

  // Orders & AI
  state: 'idle' | 'move' | 'gather' | 'return_cargo' | 'build' | 'attack';
  targetX: number | null;
  targetY: number | null;
  targetUnitId: string | null;
  targetBuildingId: string | null;
  targetNodeId: string | null;
  attackMove: boolean;
  stance: ArmyStance;

  // Serf specific
  workerRole: WorkerRole;
  gatherTimer: number;
  carryType: ResourceType | null;
  carryAmount: number;

  // Hero specific
  abilityCooldown: number;
  maxAbilityCooldown: number;
}

export interface Projectile {
  id: string;
  kind: 'arrow' | 'sun_orb' | 'tower_bolt' | 'shadow_bolt';
  faction: Faction;
  startX: number;
  startY: number;
  x: number;
  y: number;
  targetX: number;
  targetY: number;
  targetUnitId: string | null;
  targetBuildingId: string | null;
  progress: number; // 0..1
  duration: number;
  arcHeight: number;
  damage: number;
  splashRadius: number;
  healFriendly?: number;
}

export interface Particle {
  x: number;
  y: number;
  z: number;
  vx: number;
  vy: number;
  vz: number;
  color: string;
  size: number;
  life: number;
  maxLife: number;
  gravity: number;
}

export interface FloatingText {
  id: string;
  x: number;
  y: number;
  text: string;
  color: string;
  life: number;
  maxLife: number;
}

export interface GroundEffect {
  id: string;
  kind: 'solar_flare' | 'move_ring' | 'attack_ring';
  x: number;
  y: number;
  radius: number;
  color: string;
  life: number;
  maxLife: number;
}

export type TechId =
  | 'archery_blueprint'
  | 'watchtower_blueprint'
  | 'blacksmith_blueprint'
  | 'knight_training'
  | 'sanctum_blueprint'
  | 'tempered_blades'
  | 'plate_armor'
  | 'forester_axes'
  | 'prismatic_rites';

export interface TechDef {
  id: TechId;
  name: string;
  category: 'buildings' | 'troops' | 'upgrades';
  description: string;
  cost: Partial<Resources>;
  requiresKeepTier?: number;
  iconSymbol: string;
}

export interface RelicCoreDef {
  id: string;
  name: string;
  rarity: 'common' | 'rare' | 'radiant';
  description: string;
  accentColor: string;
}

export interface CampaignRealmConfig {
  id: number;
  name: string;
  subtitle: string;
  difficulty: 'Normal' | 'Challenging' | 'Heroic';
  biome: 'meadow' | 'amber' | 'obsidian';
  description: string;
  startingResources: Resources;
  waveInterval: number;
  totalJudgementWaves: number;
  unlockDescription: string;
  startingTechs: TechId[];
  worldRadius: number; // radius of the circular world, in tiles
  seed: number;
}

export interface GameSnapshot {
  realmId: number;
  realmName: string;
  timeElapsed: number;
  season: Season;
  weather: Weather;
  seasonTimer: number;
  weatherTimer: number;
  paused: boolean;
  speed: 1 | 2;
  status: 'playing' | 'victory' | 'defeat';
  resources: Resources;
  popCurrent: number;
  popMax: number;
  serfCount: number;
  idleSerfCount: number;
  armyCount: number;
  trainedSoldiers: number;
  builtLumberCamp: boolean;
  roleCounts: Record<WorkerRole, number>;
  keepTier: number;
  unlockedTechs: TechId[];
  activeRelics: string[];
  pendingRelicChoices: RelicCoreDef[] | null;
  waveNumber: number;
  waveTimer: number;
  enemyBuildingsRemaining: number;
  heroAlive: boolean;
  heroReviveTimer: number;
  heroAbilityReadyIn: number;
  selectedBuildingId: string | null;
  selectedUnitIds: string[];
  selectedNodeId: string | null;
  placingBuilding: PlayerBuildingKind | null;
  targetingSolarFlare: boolean;
  commandMode: 'normal' | 'move' | 'attack';
  armyStance: ArmyStance;
  kills: number;
  campsRazed: number;
  exploredPct: number;
  worldRadiusTiles: number;
  eventBanner: { text: string; tone: 'info' | 'warning' | 'gold' } | null;
}
