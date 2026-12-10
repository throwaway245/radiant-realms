import { FogOfWar } from './fog';
import { FRONTIER_BRIDGE, FRONTIER_BUILDINGS, FRONTIER_CAMP_SITE, FRONTIER_PROPS, frontierRiver } from './frontierLayout';
import { getFrontierProps, paintBridge } from './frontierProps';
import { NavGrid } from './nav';
import { PALETTE } from './palette';
import {
  BUILDING_DEFS,
  BUILDING_VISION,
  CAMPAIGN_REALMS,
  CHUNK_TILES,
  generateRealmMap,
  HIGH_GROUND_DAMAGE_MULT,
  HIGH_GROUND_RANGE_BONUS,
  HIGH_GROUND_VISION_BONUS,
  isBlockingTile,
  PIXEL_SCALE,
  RELIC_CORES,
  TECH_DEFS,
  TILE_SIZE,
  UNIT_DEFS,
  UNIT_VISION,
} from './realms';
import { sfx } from './sound';
import { getSpriteAtlas, SpriteAtlas } from './sprites';
import { getMinimapTileInk, paintTile, pixelHash } from './terrainArt';
import {
  ArmyStance,
  Building,
  BuildingKind,
  CampaignRealmConfig,
  ClimateState,
  Faction,
  FloatingText,
  GameSnapshot,
  GroundEffect,
  Particle,
  PlayerBuildingKind,
  Projectile,
  RelicCoreDef,
  ResourceNode,
  Resources,
  ResourceType,
  TechId,
  TileType,
  Unit,
  UnitKind,
  WorkerRole,
} from './types';

const UNIT_RADIUS = 7; // hitbox half-extent used for collisions with buildings
export const SEASON_DURATION = 180;

export interface RealmSave {
  version: 1;
  realmId: number;
  resources: Resources;
  nodes: ResourceNode[];
  buildings: Building[];
  units: Unit[];
  explored: number[];
  unlockedTechs: TechId[];
  activeRelics: string[];
  pendingRelicChoices: RelicCoreDef[] | null;
  projectiles: Projectile[];
  elapsed: number;
  waveNumber: number;
  waveTimer: number;
  heroReviveTimer: number;
  killed: number;
  campsRazed: number;
  trainedSoldiers: number;
  builtLumberCamp: boolean;
  armyStance: ArmyStance;
  paused: boolean;
  speed: 1 | 2;
  idCounter: number;
  /** Optional so saves made before the climate update remain valid. */
  climate?: ClimateState;
}

const COMPASS = ['east', 'southeast', 'south', 'southwest', 'west', 'northwest', 'north', 'northeast'];
export function compassName(dx: number, dy: number): string {
  const ang = Math.atan2(dy, dx); // screen space: +y is south
  const idx = ((Math.round(ang / (Math.PI / 4)) % 8) + 8) % 8;
  return COMPASS[idx];
}

export class RadiantRealmsEngine {
  public realm: CampaignRealmConfig = CAMPAIGN_REALMS[0];
  public tiles: TileType[][] = [];
  public tileVariants: number[][] = [];
  public elevation: number[][] = [];
  public nodes: ResourceNode[] = [];
  public buildings: Building[] = [];
  public units: Unit[] = [];
  public projectiles: Projectile[] = [];
  public particles: Particle[] = [];
  public floatingTexts: FloatingText[] = [];
  public groundEffects: GroundEffect[] = [];

  // World geometry: a circle inscribed in a (mapSize x mapSize)-tile square.
  public mapSize = 0;
  public worldRadiusTiles = 0;
  public worldCx = 0;
  public worldCy = 0;
  public worldR = 0;

  public fog!: FogOfWar;
  private nav!: NavGrid;
  private navDirty = true;
  private fogTimer = 0;
  private visibleBuildingIds = new Set<string>();

  public resources: Resources = { wood: 240, stone: 150, food: 220, gold: 110 };
  public unlockedTechs = new Set<TechId>();
  public activeRelics: string[] = [];
  public pendingRelicChoices: RelicCoreDef[] | null = null;
  public kills = 0;
  public campsRazed = 0;
  public trainedSoldiers = 0;
  public builtLumberCamp = false;

  public timeElapsed = 0;
  public season: ClimateState['season'] = 'summer';
  public weather: ClimateState['weather'] = 'clear';
  public seasonTimer = SEASON_DURATION;
  public weatherTimer = 60;
  public weatherSeed = 1;
  public paused = false;
  public speed: 1 | 2 = 1;
  public status: 'playing' | 'victory' | 'defeat' = 'playing';

  public waveNumber = 0;
  public waveTimer = 65;
  public heroReviveTimer = 0;

  // Camera & Interaction state
  public camX = 0;
  public camY = 0;
  public home = { x: 0, y: 0 };
  public zoom = 1; // 0.75, 1, 1.25, 1.5
  public selectedBuildingId: string | null = null;
  public selectedUnitIds = new Set<string>();
  public selectedNodeId: string | null = null;
  public placingBuilding: PlayerBuildingKind | null = null;
  public targetingSolarFlare = false;
  public commandMode: 'normal' | 'move' | 'attack' = 'normal';
  public armyStance: ArmyStance = 'defend';

  public hoverWorldX = Number.NaN;
  public hoverWorldY = Number.NaN;
  public dragBox: {
    startX: number;
    startY: number;
    endX: number;
    endY: number;
  } | null = null;

  public eventBanner: {
    text: string;
    tone: 'info' | 'warning' | 'gold';
    timer: number;
  } | null = null;

  private idCounter = 1;
  private atlas: SpriteAtlas | null = null;
  private chunkCache = new Map<number, HTMLCanvasElement>();
  private miniBase: HTMLCanvasElement | null = null;
  private onSnapshot?: (snap: GameSnapshot) => void;
  private snapshotTimer = 0;

  constructor(onSnapshot?: (snap: GameSnapshot) => void) {
    this.onSnapshot = onSnapshot;
  }

  private nextId(prefix: string): string {
    return `${prefix}_${this.idCounter++}`;
  }

  public startRealm(realmId: number): void {
    const cfg =
      CAMPAIGN_REALMS.find((r) => r.id === realmId) || CAMPAIGN_REALMS[0];
    this.realm = cfg;
    this.atlas = getSpriteAtlas();
    this.season = 'summer';
    this.weather = 'clear';
    this.seasonTimer = SEASON_DURATION;
    this.weatherSeed = (cfg.seed ^ 0xa53c9e17) >>> 0;
    this.weatherTimer = 48 + this.nextWeatherRandom() * 30;

    const mapData = generateRealmMap(cfg);
    this.home = mapData.playerKeep;
    this.tiles = mapData.tiles;
    this.tileVariants = mapData.tileVariants;
    this.elevation = mapData.elevation;
    this.nodes = mapData.nodes;
    this.mapSize = mapData.size;
    this.worldRadiusTiles = mapData.radius;
    this.worldCx = (mapData.size * TILE_SIZE) / 2;
    this.worldCy = (mapData.size * TILE_SIZE) / 2;
    this.worldR = mapData.radius * TILE_SIZE;

    this.chunkCache.clear();
    this.buildMiniBase();

    const inWorld = new Uint8Array(mapData.size * mapData.size);
    for (let y = 0; y < mapData.size; y++) {
      for (let x = 0; x < mapData.size; x++) {
        inWorld[y * mapData.size + x] = this.tiles[y][x] === 'void' ? 0 : 1;
      }
    }
    this.fog = new FogOfWar(mapData.size, mapData.size, inWorld);
    this.nav = new NavGrid(mapData.size * TILE_SIZE, (x, y) =>
      this.terrainBlockedAt(x, y)
    );
    this.navDirty = true;
    this.visibleBuildingIds.clear();

    this.buildings = [];
    this.units = [];
    this.projectiles = [];
    this.particles = [];
    this.floatingTexts = [];
    this.groundEffects = [];

    this.resources = { ...cfg.startingResources };
    this.unlockedTechs = new Set<TechId>(cfg.startingTechs);
    this.activeRelics = [];
    this.pendingRelicChoices = null;
    this.kills = 0;
    this.campsRazed = 0;
    this.trainedSoldiers = 0;
    this.builtLumberCamp = false;
    this.idCounter = 1;

    this.timeElapsed = 0;
    this.paused = false;
    this.speed = 1;
    this.status = 'playing';
    this.waveNumber = 0;
    this.waveTimer = cfg.waveInterval;
    this.heroReviveTimer = 0;

    this.selectedBuildingId = null;
    this.selectedUnitIds.clear();
    this.selectedNodeId = null;
    this.placingBuilding = null;
    this.hoverWorldX = Number.NaN;
    this.hoverWorldY = Number.NaN;
    this.targetingSolarFlare = false;
    this.commandMode = 'normal';
    this.armyStance = 'defend';
    this.dragBox = null;
    this.fogTimer = 0;
    this.snapshotTimer = 0;
    this.eventBanner = null;

    // Player Keep + 1 Cottage (positions are continuous world px)
    const keep = this.spawnBuilding(
      'keep',
      'player',
      mapData.playerKeep.x,
      mapData.playerKeep.y,
      true
    );
    if (cfg.id === 1) {
      for (const [kind, x, y] of FRONTIER_BUILDINGS) {
        const b = this.spawnBuilding(kind, 'player', keep.x + x * TILE_SIZE, keep.y + y * TILE_SIZE, true);
        if (kind === 'barracks') {
          b.rallyX = keep.x + TILE_SIZE * 2.05;
          b.rallyY = keep.y + TILE_SIZE * 2.1;
        }
      }
    } else {
      this.spawnBuilding('cottage', 'player', keep.x - TILE_SIZE * 3.5, keep.y + TILE_SIZE * 0.5, true);
    }

    // The opening village is already working, not waiting in a single spawn pile.
    const initialRoles: WorkerRole[] = ['wood', 'wood', 'food', 'stone'];
    const posts = [[-6.18, -0.40], [-7.3, 1.3], [6.52, 0.56], [-1.52, -3.13]];
    initialRoles.forEach((role, idx) => {
      const [x, y] = cfg.id === 1 ? posts[idx] : [-0.92 + idx * 0.64, 1.84];
      const serf = this.spawnUnit('serf', 'player', keep.x + x * TILE_SIZE, keep.y + y * TILE_SIZE);
      serf.workerRole = role;
    });

    this.spawnUnit('warden', 'player', keep.x + 10, keep.y + 108);
    this.spawnUnit('spearman', 'player', keep.x - 70, keep.y + 100);
    this.spawnUnit('spearman', 'player', keep.x + 108, keep.y + 67);

    // Enemy Stronghold, Huts, Towers & initial guards
    for (const es of mapData.enemySpawns) {
      const eb = this.spawnBuilding(es.kind, 'enemy', es.x, es.y, true);
      const below = eb.y + eb.ph / 2;
      if (es.kind === 'enemy_stronghold') {
        this.spawnUnit('orc_brute', 'enemy', eb.x - 45, below + 22);
        this.spawnUnit('orc_brute', 'enemy', eb.x + 45, below + 22);
        this.spawnUnit('shadow_archer', 'enemy', eb.x, below + 36);
      } else if (es.kind === 'enemy_hut') {
        this.spawnUnit('goblin_raider', 'enemy', eb.x - 25, below + 20);
        this.spawnUnit('goblin_raider', 'enemy', eb.x + 25, below + 20);
      }
    }

    this.updateFog();
    this.selectedBuildingId = keep.id;
    this.camX = keep.x - 640;
    this.camY = keep.y - 330;
    this.emitSnapshot();
  }

  public save(): RealmSave {
    return {
      version: 1, realmId: this.realm.id, resources: this.resources, nodes: this.nodes,
      buildings: this.buildings, units: this.units, explored: Array.from(this.fog.explored),
      unlockedTechs: [...this.unlockedTechs], activeRelics: this.activeRelics, pendingRelicChoices: this.pendingRelicChoices,
      projectiles: this.projectiles, elapsed: this.timeElapsed, waveNumber: this.waveNumber,
      waveTimer: this.waveTimer, heroReviveTimer: this.heroReviveTimer, killed: this.kills,
      campsRazed: this.campsRazed, trainedSoldiers: this.trainedSoldiers, builtLumberCamp: this.builtLumberCamp,
      armyStance: this.armyStance, paused: this.paused, speed: this.speed, idCounter: this.idCounter,
      climate: {
        season: this.season,
        weather: this.weather,
        seasonTimer: this.seasonTimer,
        weatherTimer: this.weatherTimer,
        weatherSeed: this.weatherSeed,
      },
    };
  }

  public restore(state: RealmSave): void {
    this.startRealm(state.realmId);
    this.resources = state.resources;
    this.nodes = state.nodes;
    this.buildings = state.buildings;
    this.units = state.units;
    this.projectiles = state.projectiles;
    this.unlockedTechs = new Set(state.unlockedTechs);
    this.activeRelics = state.activeRelics;
    this.pendingRelicChoices = state.pendingRelicChoices;
    this.timeElapsed = state.elapsed;
    this.waveNumber = state.waveNumber;
    this.waveTimer = state.waveTimer;
    this.heroReviveTimer = state.heroReviveTimer;
    this.kills = state.killed;
    this.campsRazed = state.campsRazed;
    this.trainedSoldiers = state.trainedSoldiers;
    this.builtLumberCamp = state.builtLumberCamp;
    this.armyStance = state.armyStance;
    this.paused = state.paused;
    this.speed = state.speed;
    this.idCounter = state.idCounter;
    if (state.climate) {
      this.season = state.climate.season;
      this.weather = state.climate.weather;
      this.seasonTimer = state.climate.seasonTimer;
      this.weatherTimer = state.climate.weatherTimer;
      this.weatherSeed = state.climate.weatherSeed;
    }
    if (this.fog.explored.length === state.explored.length) this.fog.explored.set(state.explored);
    this.selectedBuildingId = this.buildings.find((b) => b.faction === 'player' && b.kind === 'keep')?.id ?? null;
    this.nav.updateTerrain((x, y) => this.terrainBlockedAt(x, y));
    this.navDirty = true;
    this.updateFog();
    this.emitSnapshot();
  }

  public showBanner(
    text: string,
    tone: 'info' | 'warning' | 'gold' = 'info',
    duration = 4.5
  ) {
    this.eventBanner = { text, tone, timer: duration };
  }

  private nextWeatherRandom(): number {
    let value = this.weatherSeed | 0;
    value ^= value << 13;
    value ^= value >>> 17;
    value ^= value << 5;
    this.weatherSeed = value >>> 0;
    return this.weatherSeed / 4294967296;
  }

  public getVisibilityMultiplier(): number {
    return this.weather === 'rain' ? 0.72 : this.weather === 'snow' ? 0.82 : 1;
  }

  private refreshClimateNavigation(): void {
    this.nav.updateTerrain((x, y) => this.terrainBlockedAt(x, y));
    this.navDirty = true;
    for (const unit of this.units) {
      unit.path = null;
      unit.repathTimer = 0;
    }
  }

  private updateClimate(dt: number): void {
    this.seasonTimer -= dt;
    if (this.seasonTimer <= 0) {
      this.season = this.season === 'summer' ? 'winter' : 'summer';
      this.seasonTimer += SEASON_DURATION;
      if (this.season === 'winter' && this.weather === 'rain') this.weather = 'snow';
      if (this.season === 'summer' && this.weather === 'snow') this.weather = 'rain';
      this.refreshClimateNavigation();
      if (this.season === 'summer') {
        // Nobody is left stranded when the ice they were crossing melts.
        this.ensureNav();
        for (const unit of this.units) {
          if (this.tileAt(unit.x, unit.y) !== 'water') continue;
          const shore = this.nav.nearestWalkable(unit.x, unit.y, 16);
          if (!shore) continue;
          unit.x = shore.x;
          unit.y = shore.y;
          unit.path = null;
          unit.repathTimer = 0;
        }
      }
      this.showBanner(
        this.season === 'winter'
          ? 'Winter has arrived. Lakes and rivers freeze into walkable ice.'
          : 'Summer returns. The ice thaws and open water is impassable again.',
        'gold',
        6,
      );
      this.updateFog();
    }

    this.weatherTimer -= dt;
    if (this.weatherTimer <= 0) {
      const precipitation = this.nextWeatherRandom() < 0.34;
      const previous = this.weather;
      this.weather = precipitation ? (this.season === 'winter' ? 'snow' : 'rain') : 'clear';
      this.weatherTimer = precipitation
        ? 28 + this.nextWeatherRandom() * 32
        : 75 + this.nextWeatherRandom() * 80;
      if (previous !== this.weather) {
        this.showBanner(
          this.weather === 'rain'
            ? 'Rain moves across the realm. Unit and building vision is reduced.'
            : this.weather === 'snow'
              ? 'Snow begins to fall, muffling sight across the frontier.'
              : 'The sky clears and full vision is restored.',
          'info',
          5,
        );
        this.updateFog();
      }
    }
  }

  // === WORLD GEOMETRY =====================================================
  public clampToWorld(x: number, y: number, margin = TILE_SIZE * 2): { x: number; y: number } {
    const dx = x - this.worldCx;
    const dy = y - this.worldCy;
    const d = Math.hypot(dx, dy);
    const maxD = this.worldR - margin;
    if (d <= maxD || d === 0) return { x, y };
    return { x: this.worldCx + (dx / d) * maxD, y: this.worldCy + (dy / d) * maxD };
  }

  public clampCamera(viewW: number, viewH: number): void {
    const vw = viewW / this.zoom;
    const vh = viewH / this.zoom;
    const c = this.clampToWorld(this.camX + vw / 2, this.camY + vh / 2, 80);
    this.camX = c.x - vw / 2;
    this.camY = c.y - vh / 2;
  }

  private tileAt(x: number, y: number): TileType | null {
    const tx = Math.floor(x / TILE_SIZE);
    const ty = Math.floor(y / TILE_SIZE);
    if (tx < 0 || ty < 0 || tx >= this.mapSize || ty >= this.mapSize) return null;
    return this.tiles[ty][tx];
  }

  public elevationAt(x: number, y: number): number {
    const tx = Math.floor(x / TILE_SIZE);
    const ty = Math.floor(y / TILE_SIZE);
    return this.elevation[ty]?.[tx] ?? 0;
  }

  public isFootprintLevel(kind: PlayerBuildingKind, x: number, y: number): boolean {
    const def = BUILDING_DEFS[kind];
    const hw = (def.footprintW * TILE_SIZE) / 2;
    const hh = (def.footprintH * TILE_SIZE) / 2;
    const tx0 = Math.floor((x - hw) / TILE_SIZE);
    const tx1 = Math.floor((x + hw - 0.01) / TILE_SIZE);
    const ty0 = Math.floor((y - hh) / TILE_SIZE);
    const ty1 = Math.floor((y + hh - 0.01) / TILE_SIZE);
    const base = this.elevation[ty0]?.[tx0];
    if (base === undefined) return false;
    for (let ty = ty0; ty <= ty1; ty++) {
      for (let tx = tx0; tx <= tx1; tx++) {
        if (this.elevation[ty]?.[tx] !== base) return false;
      }
    }
    return true;
  }

  public getUnitAttackRange(u: Unit): number {
    const def = UNIT_DEFS[u.kind];
    return def.range + (def.isRanged && this.elevationAt(u.x, u.y) > 0 ? HIGH_GROUND_RANGE_BONUS : 0);
  }

  public getBuildingAttackRange(kind: BuildingKind, x: number, y: number): number {
    const base = BUILDING_DEFS[kind].attackRange || 0;
    if (!base) return 0;
    return base + (this.elevationAt(x, y) > 0 ? HIGH_GROUND_RANGE_BONUS : 0);
  }

  public terrainBlockedAt(x: number, y: number): boolean {
    const t = this.tileAt(x, y);
    if (!t) return true;
    if (t === 'water' && this.season === 'winter') {
      return Math.hypot(x - this.worldCx, y - this.worldCy) > this.worldR - 30;
    }
    if (isBlockingTile(t)) return true;
    return Math.hypot(x - this.worldCx, y - this.worldCy) > this.worldR - 30;
  }

  /** Is the point inside any building hitbox (grown by `pad`)? */
  private insideBuilding(x: number, y: number, pad: number): boolean {
    for (const b of this.buildings) {
      if (
        x > b.x - b.pw / 2 - pad &&
        x < b.x + b.pw / 2 + pad &&
        y > b.y - b.ph / 2 - pad &&
        y < b.y + b.ph / 2 + pad
      ) {
        return true;
      }
    }
    return false;
  }

  // === FOG OF WAR =========================================================
  private updateFog(): void {
    const fog = this.fog;
    fog.beginFrame();
    for (const b of this.buildings) {
      if (b.faction !== 'player') continue;
      let r = BUILDING_VISION[b.kind] + (b.kind === 'keep' ? (this.realm.id === 1 ? 9 : 3) + (b.tier >= 2 ? 2 : 0) : 0);
      if (!b.constructed) r = Math.min(r, 3);
      else if (this.elevationAt(b.x, b.y) > 0) r += HIGH_GROUND_VISION_BONUS;
      fog.reveal(b.x, b.y, r * TILE_SIZE * this.getVisibilityMultiplier());
    }
    for (const u of this.units) {
      if (u.faction !== 'player') continue;
      const r = UNIT_VISION[u.kind] + (this.elevationAt(u.x, u.y) > 0 ? HIGH_GROUND_VISION_BONUS : 0);
      fog.reveal(u.x, u.y, r * TILE_SIZE * this.getVisibilityMultiplier());
    }
    fog.commit();

    this.visibleBuildingIds.clear();
    for (const b of this.buildings) {
      const hw = b.pw / 2 - 3;
      const hh = b.ph / 2 - 3;
      const seen =
        b.faction === 'player' ||
        fog.isVisible(b.x, b.y) ||
        fog.isVisible(b.x - hw, b.y - hh) ||
        fog.isVisible(b.x + hw, b.y - hh) ||
        fog.isVisible(b.x - hw, b.y + hh) ||
        fog.isVisible(b.x + hw, b.y + hh);
      if (seen) {
        this.visibleBuildingIds.add(b.id);
        b.discovered = true;
      }
    }
  }

  public isBuildingSeen(b: Building): boolean {
    return b.faction === 'player' || this.visibleBuildingIds.has(b.id);
  }

  // === TERRAIN (lazily baked 16x16-tile chunks) ===========================
  private getChunk(cx: number, cy: number): HTMLCanvasElement {
    const key = cy * 1000 + cx;
    const cached = this.chunkCache.get(key);
    if (cached) return cached;
    const size = CHUNK_TILES * 16;
    const c = document.createElement('canvas');
    c.width = size;
    c.height = size;
    const ctx = c.getContext('2d')!;
    ctx.imageSmoothingEnabled = false;
    const sample = (x: number, y: number): TileType => this.tiles[y]?.[x] ?? 'void';
    const sampleElev = (x: number, y: number): number => this.elevation[y]?.[x] ?? 0;
    const home = this.realm.id === 1 ? { x: this.home.x / TILE_SIZE, y: this.home.y / TILE_SIZE } : null;
    for (let ty = cy * CHUNK_TILES; ty < (cy + 1) * CHUNK_TILES; ty++) {
      for (let tx = cx * CHUNK_TILES; tx < (cx + 1) * CHUNK_TILES; tx++) {
        if (tx >= this.mapSize || ty >= this.mapSize) continue;
        paintTile(ctx, tx, ty, (tx - cx * CHUNK_TILES) * 16, (ty - cy * CHUNK_TILES) * 16, sample, this.realm.biome, home, sampleElev);
      }
    }
    this.chunkCache.set(key, c);
    return c;
  }

  private buildMiniBase(): void {
    const c = document.createElement('canvas');
    c.width = this.mapSize;
    c.height = this.mapSize;
    const ctx = c.getContext('2d')!;
    for (let y = 0; y < this.mapSize; y++) {
      for (let x = 0; x < this.mapSize; x++) {
        ctx.fillStyle = getMinimapTileInk(this.tiles[y][x], this.realm.biome, this.elevation[y][x] > 0);
        ctx.fillRect(x, y, 1, 1);
      }
    }
    for (const n of this.nodes) if (n.kind === 'tree' || n.kind === 'oak') {
      ctx.fillStyle = '#405c4d';
      ctx.fillRect(n.tx, n.ty, 1, 1);
    }
    this.miniBase = c;
  }

  // === SPAWNING ===========================================================
  /** Buildings live at a continuous centre position — no grid snapping. */
  public spawnBuilding(
    kind: BuildingKind,
    faction: Faction,
    x: number,
    y: number,
    constructed: boolean
  ): Building {
    const def = BUILDING_DEFS[kind];
    const w = def.footprintW;
    const h = def.footprintH;
    const pw = w * TILE_SIZE;
    const ph = h * TILE_SIZE;

    const b: Building = {
      id: this.nextId('bld'),
      kind,
      faction,
      w,
      h,
      pw,
      ph,
      x,
      y,
      discovered: faction === 'player',
      hp: constructed ? def.maxHp : Math.round(def.maxHp * 0.25),
      maxHp: def.maxHp,
      constructed,
      buildProgress: constructed ? 1 : 0.05,
      tier: 1,
      attackTimer: 0,
      passiveTimer: 0,
      queue: [],
      rallyX: x,
      rallyY: y + ph / 2 + 34,
      flashTimer: 0,
    };

    this.buildings.push(b);
    this.navDirty = true;
    return b;
  }

  public spawnUnit(
    kind: UnitKind,
    faction: Faction,
    x: number,
    y: number,
    hpMult = 1
  ): Unit {
    const def = UNIT_DEFS[kind];
    const armorBonus =
      faction === 'player' && kind !== 'serf' && this.unlockedTechs.has('plate_armor')
        ? 1.25
        : 1;
    const maxHp = Math.round(def.maxHp * hpMult * armorBonus);

    const u: Unit = {
      id: this.nextId('unit'),
      kind,
      faction,
      x,
      y,
      vx: 0,
      vy: 0,
      hp: maxHp,
      maxHp,
      facing: faction === 'player' ? 1 : -1,
      animTime: Math.random() * 5,
      attackTimer: 0,
      flashTimer: 0,
      path: null,
      pathIdx: 0,
      pathGoalX: x,
      pathGoalY: y,
      repathTimer: Math.random() * 0.5,
      stuckTimer: 0,
      state: 'idle',
      targetX: null,
      targetY: null,
      targetUnitId: null,
      targetBuildingId: null,
      targetNodeId: null,
      attackMove: false,
      stance: this.armyStance,
      workerRole: 'auto',
      gatherTimer: 0,
      carryType: null,
      carryAmount: 0,
      abilityCooldown: 0,
      maxAbilityCooldown: 14,
    };

    this.units.push(u);
    return u;
  }

  public getPopStats(): { current: number; max: number } {
    const current = this.units.filter((u) => u.faction === 'player').length;
    let max = 0;
    for (const b of this.buildings) {
      if (b.faction === 'player' && b.constructed) {
        max += BUILDING_DEFS[b.kind].popBonus || 0;
        if (b.kind === 'keep' && b.tier >= 2) max += 6;
      }
    }
    if (this.activeRelics.includes('hearth_core')) max += 8;
    return { current, max: Math.max(10, max) };
  }

  public canAfford(cost: Partial<Resources>): boolean {
    return (
      (cost.wood || 0) <= this.resources.wood &&
      (cost.stone || 0) <= this.resources.stone &&
      (cost.food || 0) <= this.resources.food &&
      (cost.gold || 0) <= this.resources.gold
    );
  }

  public spendResources(cost: Partial<Resources>): void {
    this.resources.wood -= cost.wood || 0;
    this.resources.stone -= cost.stone || 0;
    this.resources.food -= cost.food || 0;
    this.resources.gold -= cost.gold || 0;
  }

  /**
   * Buildings can go anywhere (continuous position, centred on the cursor) as
   * long as their hitbox is on explored, buildable ground inside the world and
   * does not overlap terrain, resource deposits or other buildings.
   */
  public canPlaceBuildingAt(kind: PlayerBuildingKind, x: number, y: number): boolean {
    const def = BUILDING_DEFS[kind];
    const hw = (def.footprintW * TILE_SIZE) / 2;
    const hh = (def.footprintH * TILE_SIZE) / 2;
    const left = x - hw;
    const right = x + hw;
    const top = y - hh;
    const bottom = y + hh;

    for (const [cx, cy] of [[left, top], [right, top], [left, bottom], [right, bottom]]) {
      if (Math.hypot(cx - this.worldCx, cy - this.worldCy) > this.worldR - TILE_SIZE * 1.6) {
        return false;
      }
    }

    const tx0 = Math.floor(left / TILE_SIZE);
    const tx1 = Math.floor((right - 0.01) / TILE_SIZE);
    const ty0 = Math.floor(top / TILE_SIZE);
    const ty1 = Math.floor((bottom - 0.01) / TILE_SIZE);
    const baseElev = this.elevation[ty0]?.[tx0];
    if (baseElev === undefined) return false;
    for (let ty = ty0; ty <= ty1; ty++) {
      for (let tx = tx0; tx <= tx1; tx++) {
        const t = this.tiles[ty]?.[tx];
        if (!t || isBlockingTile(t) || t === 'corrupted') return false;
        if (this.elevation[ty]?.[tx] !== baseElev) return false;
        if (!this.fog.explored[ty * this.mapSize + tx]) return false;
      }
    }

    for (const b of this.buildings) {
      if (
        left < b.x + b.pw / 2 &&
        right > b.x - b.pw / 2 &&
        top < b.y + b.ph / 2 &&
        bottom > b.y - b.ph / 2
      ) {
        return false;
      }
    }

    for (const n of this.nodes) {
      if (n.amount <= 0) continue;
      const dx = Math.max(left - n.x, 0, n.x - right);
      const dy = Math.max(top - n.y, 0, n.y - bottom);
      if (Math.hypot(dx, dy) < 17) return false;
    }
    return true;
  }

  public tryPlaceBuilding(kind: PlayerBuildingKind, x: number, y: number): boolean {
    const def = BUILDING_DEFS[kind];
    if (def.requiresTech && !this.unlockedTechs.has(def.requiresTech)) {
      this.showBanner('Unlock this blueprint in the Royal Codex first!', 'warning');
      return false;
    }
    if (!this.canAfford(def.cost)) {
      this.showBanner('Not enough resources to construct that building!', 'warning');
      return false;
    }
    if (!this.canPlaceBuildingAt(kind, x, y)) {
      this.showBanner(
        this.isFootprintLevel(kind, x, y)
          ? 'Cannot build here — blocked, out of bounds or still hidden in the fog.'
          : 'Cannot build across a slope or cliff edge — choose level ground.',
        'warning'
      );
      return false;
    }

    this.spendResources(def.cost);
    const b = this.spawnBuilding(kind, 'player', x, y, false);
    this.pushUnitsOutOf(b);
    sfx.playBuildPlace();

    // Send the nearest idle-ish Serf to start building immediately
    let bestSerf: Unit | null = null;
    let bestDist = Infinity;
    for (const s of this.units) {
      if (s.faction !== 'player' || s.kind !== 'serf' || s.state === 'build') continue;
      const d = Math.hypot(s.x - b.x, s.y - b.y);
      if (d < bestDist) {
        bestDist = d;
        bestSerf = s;
      }
    }
    if (bestSerf) {
      bestSerf.state = 'build';
      bestSerf.targetBuildingId = b.id;
      bestSerf.targetNodeId = null;
    }

    this.placingBuilding = null;
    this.selectedBuildingId = b.id;
    this.updateFog();
    this.emitSnapshot();
    return true;
  }

  /** Nudge anyone standing inside a freshly placed hitbox out to its nearest edge. */
  private pushUnitsOutOf(b: Building): void {
    const pad = UNIT_RADIUS + 4;
    for (const u of this.units) {
      const dx = u.x - b.x;
      const dy = u.y - b.y;
      const ox = b.pw / 2 + pad - Math.abs(dx);
      const oy = b.ph / 2 + pad - Math.abs(dy);
      if (ox > 0 && oy > 0) {
        if (ox < oy) u.x += (dx >= 0 ? 1 : -1) * ox;
        else u.y += (dy >= 0 ? 1 : -1) * oy;
        u.path = null;
      }
    }
  }

  public queueUnitTraining(buildingId: string, unitKind: UnitKind): boolean {
    const b = this.buildings.find((x) => x.id === buildingId);
    if (!b || b.faction !== 'player' || !b.constructed) return false;
    if (b.queue.length >= 5) {
      this.showBanner('Training queue is full (max 5)!', 'warning');
      return false;
    }

    const udef = UNIT_DEFS[unitKind];
    if (udef.trainedAt !== b.kind || udef.faction !== 'player') return false;
    if (udef.requiresTech && !this.unlockedTechs.has(udef.requiresTech)) {
      this.showBanner(`Requires ${TECH_DEFS[udef.requiresTech].name}!`, 'warning');
      return false;
    }

    const pop = this.getPopStats();
    const queued = this.buildings.reduce((total, host) => total + (host.faction === 'player' ? host.queue.length : 0), 0);
    if (pop.current + queued >= pop.max) {
      this.showBanner('Population cap reached! Build a Timber Cottage (+6 Pop).', 'warning');
      return false;
    }

    if (!this.canAfford(udef.cost)) {
      this.showBanner('Insufficient resources to train unit!', 'warning');
      return false;
    }

    this.spendResources(udef.cost);
    b.queue.push({
      unitKind,
      progress: 0,
      duration: udef.trainTime,
    });
    sfx.playClick();
    this.emitSnapshot();
    return true;
  }

  public upgradeKeep(): boolean {
    const keep = this.buildings.find(
      (b) => b.faction === 'player' && b.kind === 'keep'
    );
    if (!keep || keep.tier >= 2) return false;
    const cost: Partial<Resources> = { wood: 160, stone: 140, gold: 80 };
    if (!this.canAfford(cost)) {
      this.showBanner('Need 160 Wood, 140 Stone, 80 Gold for Citadel Tier II!', 'warning');
      return false;
    }
    this.spendResources(cost);
    keep.tier = 2;
    keep.maxHp += 600;
    keep.hp += 600;
    sfx.playAscend();
    this.spawnBurst(keep.x, keep.y - 20, PALETTE.goldBright, 22);
    this.showBanner(
      'Radiant Keep upgraded to Citadel Tier II! (+6 Pop, +600 HP, wider vision, Sun Sanctum available)',
      'gold'
    );
    this.emitSnapshot();
    return true;
  }

  public unlockTech(techId: TechId): boolean {
    if (this.unlockedTechs.has(techId)) return false;
    const def = TECH_DEFS[techId];
    const keepTier = this.getKeepTier();
    if (def.requiresKeepTier && keepTier < def.requiresKeepTier) {
      this.showBanner('Upgrade Radiant Keep to Citadel Tier II first!', 'warning');
      return false;
    }
    if (!this.canAfford(def.cost)) {
      this.showBanner('Not enough resources to unlock this technology!', 'warning');
      return false;
    }

    this.spendResources(def.cost);
    this.unlockedTechs.add(techId);
    sfx.playBuildComplete();

    if (techId === 'plate_armor') {
      for (const u of this.units) {
        if (u.faction === 'player' && u.kind !== 'serf') {
          const boost = Math.round(u.maxHp * 0.25);
          u.maxHp += boost;
          u.hp += boost;
        }
      }
    }

    this.showBanner(`Unlocked: ${def.name}!`, 'gold');
    this.emitSnapshot();
    return true;
  }

  public getKeepTier(): number {
    const keep = this.buildings.find(
      (b) => b.faction === 'player' && b.kind === 'keep'
    );
    return keep ? keep.tier : 1;
  }

  // === RELICS: choose-1-of-3 boons for razing camps & slaying bosses =======
  private offerRelicChoices(): void {
    if (this.pendingRelicChoices) return;
    const remaining = RELIC_CORES.filter((c) => !this.activeRelics.includes(c.id));
    if (remaining.length === 0) {
      this.resources.gold += 80;
      return;
    }
    const shuffled = [...remaining].sort(() => Math.random() - 0.5);
    this.pendingRelicChoices = shuffled.slice(0, 3);
    this.emitSnapshot();
  }

  public chooseRelic(relicId: string): void {
    if (!this.pendingRelicChoices) return;
    const chosen = this.pendingRelicChoices.find((c) => c.id === relicId);
    if (!chosen) return;
    this.activeRelics.push(chosen.id);
    this.pendingRelicChoices = null;
    sfx.playAscend();
    this.showBanner(`Relic claimed: ${chosen.name}!`, 'gold');
    this.emitSnapshot();
  }

  // === WORKER ROLE ALLOCATION (Northgard-style 1-click +/-) ===
  public adjustWorkerRole(role: WorkerRole, delta: number): void {
    const serfs = this.units.filter(
      (u) => u.faction === 'player' && u.kind === 'serf'
    );
    if (delta > 0) {
      // Pull from 'auto' first, else another role
      const candidate =
        serfs.find((s) => s.workerRole === 'auto') ||
        serfs.find((s) => s.workerRole !== role);
      if (candidate) {
        candidate.workerRole = role;
        candidate.state = 'idle';
        candidate.targetNodeId = null;
        sfx.playClick();
      }
    } else if (delta < 0) {
      const candidate = serfs.find((s) => s.workerRole === role);
      if (candidate) {
        candidate.workerRole = 'auto';
        candidate.state = 'idle';
        sfx.playClick();
      }
    }
    this.emitSnapshot();
  }

  public setArmyStance(stance: ArmyStance): void {
    this.armyStance = stance;
    for (const u of this.units) {
      if (u.faction === 'player' && u.kind !== 'serf') {
        u.stance = stance;
        if (stance === 'aggressive' && u.state === 'idle') {
          u.targetX = null;
          u.targetY = null;
        }
      }
    }
    sfx.playCommand();
    this.emitSnapshot();
  }

  public selectAllArmy(): void {
    this.selectedBuildingId = null;
    this.selectedNodeId = null;
    this.selectedUnitIds.clear();
    for (const u of this.units) {
      if (u.faction === 'player' && u.kind !== 'serf') {
        this.selectedUnitIds.add(u.id);
      }
    }
    sfx.playClick();
    this.emitSnapshot();
  }

  public castSolarFlareAt(wx: number, wy: number): boolean {
    const warden = this.units.find(
      (u) => u.faction === 'player' && u.kind === 'warden'
    );
    if (!warden || warden.abilityCooldown > 0) return false;

    const cdMult = this.activeRelics.includes('arcane_core') ? 0.65 : 1;
    warden.abilityCooldown = warden.maxAbilityCooldown * cdMult;
    this.targetingSolarFlare = false;

    sfx.playSolarFlare();
    this.groundEffects.push({
      id: this.nextId('fx'),
      kind: 'solar_flare',
      x: wx,
      y: wy,
      radius: 118,
      color: PALETTE.goldBright,
      life: 0.85,
      maxLife: 0.85,
    });
    this.spawnBurst(wx, wy, PALETTE.goldBright, 26);

    for (const u of this.units) {
      const d = Math.hypot(u.x - wx, u.y - wy);
      if (d <= 118) {
        if (u.faction === 'enemy') {
          this.damageUnit(u, 85);
        } else {
          const heal = 55;
          u.hp = Math.min(u.maxHp, u.hp + heal);
          this.addFloatingText(u.x, u.y - 22, `+${heal}`, PALETTE.grassBright);
        }
      }
    }

    for (const b of this.buildings) {
      if (b.faction === 'enemy' && Math.hypot(b.x - wx, b.y - wy) <= 135) {
        this.damageBuilding(b, 65);
      }
    }

    this.emitSnapshot();
    return true;
  }

  public callWaveEarly(): void {
    if (this.status !== 'playing') return;
    this.resources.gold += 60;
    this.triggerEnemyWave();
    this.emitSnapshot();
  }

  private triggerEnemyWave(): void {
    this.waveNumber += 1;
    this.waveTimer = this.realm.waveInterval;

    const spawners = this.buildings.filter(
      (b) =>
        b.faction === 'enemy' &&
        (b.kind === 'enemy_stronghold' || b.kind === 'enemy_hut')
    );
    if (spawners.length === 0) return;

    const origin = spawners[this.waveNumber % spawners.length];
    const keep = this.buildings.find((b) => b.faction === 'player' && b.kind === 'keep');
    const destX = keep ? keep.x : this.worldCx;
    const destY = keep ? keep.y : this.worldCy;

    const raiderCount = 2 + this.waveNumber + (this.realm.id - 1);
    const bruteCount = Math.floor(this.waveNumber / 2);
    const archerCount = this.waveNumber >= 2 ? Math.ceil(this.waveNumber / 2) : 0;
    const isBossWave = this.waveNumber === this.realm.totalJudgementWaves;
    const below = origin.y + origin.ph / 2;

    const spawned: Unit[] = [];
    const add = (kind: UnitKind, spread: number, depth: number, hpMult = 1) => {
      spawned.push(
        this.spawnUnit(
          kind,
          'enemy',
          origin.x + (Math.random() - 0.5) * spread,
          below + depth + Math.random() * 24,
          hpMult
        )
      );
    };
    for (let i = 0; i < raiderCount; i++) add('goblin_raider', 80, 24);
    for (let i = 0; i < bruteCount; i++) add('orc_brute', 70, 36);
    for (let i = 0; i < archerCount; i++) add('shadow_archer', 70, 44);
    if (isBossWave) add('dread_warlord', 10, 54, 1.6);

    for (const u of spawned) {
      u.state = 'move';
      u.attackMove = true;
      u.targetX = destX + (Math.random() - 0.5) * 120;
      u.targetY = destY + 90 + (Math.random() - 0.5) * 60;
    }

    const dir = keep ? compassName(origin.x - keep.x, origin.y - keep.y) : 'the wilds';
    sfx.playWaveHorn();
    this.showBanner(
      isBossWave
        ? `JUDGEMENT BOSS WAVE ${this.waveNumber}: Malakor the Dread Warlord marches from the ${dir}!`
        : `Raider Wave ${this.waveNumber} approaching from the ${dir}!`,
      'warning',
      5.5
    );
  }

  public issueRightClickCommand(wx: number, wy: number): void {
    if (this.selectedUnitIds.size === 0) return;

    const selected = this.units.filter(
      (u) => u.faction === 'player' && this.selectedUnitIds.has(u.id)
    );
    if (selected.length === 0) return;
    const mode = this.commandMode;
    this.commandMode = 'normal';

    // Only things we can actually see can be targeted (fog of war)
    const enemyUnit = mode !== 'move' && this.units.find(
      (e) =>
        e.faction === 'enemy' &&
        Math.hypot(e.x - wx, e.y - 10 - wy) < 28 &&
        this.fog.isVisible(e.x, e.y)
    );
    const enemyBld = mode !== 'move' && this.buildings.find(
      (b) =>
        b.faction === 'enemy' &&
        this.isBuildingSeen(b) &&
        wx >= b.x - b.pw / 2 &&
        wx <= b.x + b.pw / 2 &&
        wy >= b.y - b.ph / 2 - 36 &&
        wy <= b.y + b.ph / 2
    );
    const unfinishedBld = mode !== 'move' && this.buildings.find(
      (b) =>
        b.faction === 'player' &&
        !b.constructed &&
        wx >= b.x - b.pw / 2 - 12 &&
        wx <= b.x + b.pw / 2 + 12 &&
        wy >= b.y - b.ph / 2 - 12 &&
        wy <= b.y + b.ph / 2 + 12
    );
    const node = !unfinishedBld && mode !== 'move' && this.nodes.find(
      (n) =>
        n.amount > 0 &&
        Math.hypot(n.x - wx, n.y - wy) < 28 &&
        this.fog.isExplored(n.x, n.y)
    );

    if (enemyUnit || enemyBld) {
      for (const u of selected) {
        u.state = 'attack';
        u.targetUnitId = enemyUnit ? enemyUnit.id : null;
        u.targetBuildingId = !enemyUnit && enemyBld ? enemyBld.id : null;
        u.targetNodeId = null;
      }
      this.groundEffects.push({
        id: this.nextId('fx'),
        kind: 'attack_ring',
        x: enemyUnit ? enemyUnit.x : enemyBld ? enemyBld.x : wx,
        y: enemyUnit ? enemyUnit.y : enemyBld ? enemyBld.y : wy,
        radius: 24,
        color: PALETTE.crimsonBright,
        life: 0.45,
        maxLife: 0.45,
      });
      sfx.playAttackCommand();
      return;
    }

    const serfs = selected.filter((u) => u.kind === 'serf');
    const soldiers = selected.filter((u) => u.kind !== 'serf');

    if (unfinishedBld && serfs.length > 0) {
      for (const s of serfs) {
        s.state = 'build';
        s.targetBuildingId = unfinishedBld.id;
        s.targetNodeId = null;
      }
      sfx.playCommand();
      if (soldiers.length === 0) return;
    }

    if (node && serfs.length > 0) {
      for (const s of serfs) {
        s.workerRole = node.resource;
        s.state = 'gather';
        s.targetNodeId = node.id;
        s.targetBuildingId = null;
      }
      this.groundEffects.push({
        id: this.nextId('fx'),
        kind: 'move_ring',
        x: node.x,
        y: node.y,
        radius: 22,
        color: PALETTE.goldBright,
        life: 0.4,
        maxLife: 0.4,
      });
      sfx.playCommand();
      if (soldiers.length === 0) {
        this.emitSnapshot();
        return;
      }
    }

    // Free-form formation move (or attack-move) — any point in the world
    const isAttackMove = mode === 'attack';
    const movers = unfinishedBld || node ? soldiers : selected;
    const cols = Math.max(1, Math.ceil(Math.sqrt(movers.length)));
    this.ensureNav();
    movers.forEach((u, idx) => {
      const col = idx % cols;
      const row = Math.floor(idx / cols);
      const ox = (col - (cols - 1) / 2) * 28;
      const oy = row * 26;
      const clamped = this.clampToWorld(wx + ox, wy + oy);
      const dest = this.nav.nearestWalkable(clamped.x, clamped.y);
      if (!dest) return;
      u.state = 'move';
      u.attackMove = isAttackMove;
      u.targetX = dest.x;
      u.targetY = dest.y;
      u.targetUnitId = null;
      u.targetBuildingId = null;
      u.targetNodeId = null;
      u.path = null;
      u.repathTimer = 0;
    });

    this.groundEffects.push({
      id: this.nextId('fx'),
      kind: isAttackMove ? 'attack_ring' : 'move_ring',
      x: wx,
      y: wy,
      radius: 20,
      color: isAttackMove ? PALETTE.crimsonBright : PALETTE.grassBright,
      life: 0.4,
      maxLife: 0.4,
    });
    sfx.playCommand();
  }

  // === MAIN SIMULATION LOOP ===
  public update(rawDt: number): void {
    // The simulation waits while the player is choosing a relic.
    if (this.paused || this.status !== 'playing' || this.pendingRelicChoices) return;

    const dt = Math.max(0, Math.min(0.05, rawDt)) * this.speed;
    this.timeElapsed += dt;
    this.updateClimate(dt);

    if (this.eventBanner) {
      this.eventBanner.timer -= rawDt;
      if (this.eventBanner.timer <= 0) this.eventBanner = null;
    }

    this.waveTimer -= dt;
    if (this.waveTimer <= 0) {
      this.triggerEnemyWave();
    }

    const heroAlive = this.units.some(
      (u) => u.faction === 'player' && u.kind === 'warden'
    );
    if (!heroAlive) {
      if (this.heroReviveTimer <= 0) {
        this.heroReviveTimer = 20;
      } else {
        this.heroReviveTimer -= dt;
        if (this.heroReviveTimer <= 0) {
          this.heroReviveTimer = 0;
          const keep = this.buildings.find(
            (b) => b.faction === 'player' && b.kind === 'keep'
          );
          if (keep) {
            this.spawnUnit('warden', 'player', keep.x, keep.y + keep.ph / 2 + 30);
            this.spawnBurst(keep.x, keep.y + keep.ph / 2 + 20, PALETTE.cyanGlow, 18);
            this.showBanner('Radiant Warden has revived at the Keep!', 'info');
          }
        }
      }
    }

    this.updateBuildings(dt);
    this.updateUnits(dt);
    this.updateProjectiles(dt);
    this.updateParticles(dt);
    if (!this.builtLumberCamp) this.builtLumberCamp = this.buildings.some((b) => b.faction === 'player' && b.constructed && b.kind === 'lumber_camp');

    this.fogTimer += rawDt;
    if (this.fogTimer >= 0.12) {
      this.fogTimer = 0;
      this.updateFog();
    }

    const enemyLeft = this.buildings.filter((b) => b.faction === 'enemy').length;
    if (enemyLeft === 0 && this.status === 'playing') {
      this.status = 'victory';
      sfx.playVictory();
      try {
        const prev = Number(localStorage.getItem('radiant_realms_unlocked') || '1');
        if (this.realm.id + 1 > prev) {
          localStorage.setItem(
            'radiant_realms_unlocked',
            String(Math.min(CAMPAIGN_REALMS.length, this.realm.id + 1))
          );
        }
      } catch {
        // ignore storage errors
      }
      this.emitSnapshot();
      return;
    }

    const keepAlive = this.buildings.some(
      (b) => b.faction === 'player' && b.kind === 'keep'
    );
    if (!keepAlive && this.status === 'playing') {
      this.status = 'defeat';
      this.emitSnapshot();
      return;
    }

    this.snapshotTimer += rawDt;
    if (this.snapshotTimer >= 0.18) {
      this.snapshotTimer = 0;
      this.emitSnapshot();
    }
  }

  private updateBuildings(dt: number): void {
    for (const b of this.buildings) {
      if (b.flashTimer > 0) b.flashTimer -= dt;
      if (!b.constructed) continue;

      const def = BUILDING_DEFS[b.kind];

      // Training queue
      if (b.queue.length > 0) {
        const item = b.queue[0];
        item.progress += dt;
        if (item.progress >= item.duration) {
          b.queue.shift();
          const gateX = b.x;
          const gateY = b.y + b.ph / 2 + 18;
          this.ensureNav();
          const exit = this.nav.nearestWalkable(gateX, gateY) || { x: gateX, y: gateY };
          const u = this.spawnUnit(
            item.unitKind,
            b.faction,
            exit.x,
            exit.y
          );
          if (b.faction === 'player' && item.unitKind !== 'serf') this.trainedSoldiers++;
          const rally = this.nav.nearestWalkable(b.rallyX, b.rallyY);
          if (rally && Math.hypot(rally.x - u.x, rally.y - u.y) > 30) {
            u.state = 'move';
            u.targetX = rally.x;
            u.targetY = rally.y;
          }
          this.spawnBurst(u.x, u.y - 8, PALETTE.royalBright, 8);
        }
      }

      // Passive resource & healing ticks
      b.passiveTimer += dt;
      if (b.faction === 'player') {
        if (b.kind === 'cottage' && b.passiveTimer >= 8) {
          b.passiveTimer = 0;
          this.resources.gold += 2;
          this.addFloatingText(b.x, b.y - 26, '+2g', PALETTE.goldBright);
        } else if (b.kind === 'windmill' && b.passiveTimer >= 5) {
          b.passiveTimer = 0;
          this.resources.food += 7;
          this.addFloatingText(b.x, b.y - 30, '+7 Food', PALETTE.grassBright);
        } else if (b.kind === 'lumber_camp' && b.passiveTimer >= 6) {
          b.passiveTimer = 0;
          this.resources.wood += 4;
        } else if (b.kind === 'quarry' && b.passiveTimer >= 6) {
          b.passiveTimer = 0;
          this.resources.stone += 3;
        } else if (b.kind === 'blacksmith' && b.passiveTimer >= 8) {
          b.passiveTimer = 0;
          this.resources.gold += 2;
        } else if (b.kind === 'sun_sanctum' && b.passiveTimer >= 2.2) {
          b.passiveTimer = 0;
          for (const u of this.units) {
            if (
              u.faction === 'player' &&
              u.hp < u.maxHp &&
              Math.hypot(u.x - b.x, u.y - b.y) <= 230
            ) {
              u.hp = Math.min(u.maxHp, u.hp + 10);
              this.spawnBurst(u.x, u.y - 10, PALETTE.cyanGlow, 3);
            }
          }
        }
      }

      // Enemy camps keep mustering fresh guards so they stay dangerous
      if (
        b.faction === 'enemy' &&
        (b.kind === 'enemy_hut' || b.kind === 'enemy_stronghold') &&
        b.passiveTimer >= 38
      ) {
        b.passiveTimer = 0;
        const guards = this.units.filter(
          (g) =>
            g.faction === 'enemy' &&
            g.state === 'idle' &&
            Math.hypot(g.x - b.x, g.y - b.y) < 280
        ).length;
        if (guards < (b.kind === 'enemy_stronghold' ? 4 : 2)) {
          const kind: UnitKind =
            b.kind === 'enemy_stronghold'
              ? Math.random() < 0.4
                ? 'shadow_archer'
                : 'orc_brute'
              : 'goblin_raider';
          this.spawnUnit(kind, 'enemy', b.x + (Math.random() - 0.5) * 60, b.y + b.ph / 2 + 28);
        }
      }

      // Tower / Keep / Stronghold defensive attacks
      if (def.attackDamage && def.attackRange && def.attackCooldown) {
        b.attackTimer -= dt;
        if (b.attackTimer <= 0) {
          const attackRange = this.getBuildingAttackRange(b.kind, b.x, b.y);
          const target = this.findNearestEnemyUnit(
            b.x,
            b.y,
            b.faction,
            attackRange,
            b.faction === 'player'
          );
          if (target) {
            const speedBoost =
              b.faction === 'player' &&
              this.activeRelics.includes('ranger_core')
                ? 0.8
                : 1;
            b.attackTimer = def.attackCooldown * speedBoost;
            const downhill = this.elevationAt(b.x, b.y) > this.elevationAt(target.x, target.y);
            const dmgMult =
              (b.faction === 'player'
                ? (this.unlockedTechs.has('tempered_blades') ? 1.25 : 1) *
                  (this.activeRelics.includes('prism_core') ? 1.15 : 1)
                : 1) * (downhill ? HIGH_GROUND_DAMAGE_MULT : 1);
            this.projectiles.push({
              id: this.nextId('proj'),
              kind: b.faction === 'player' ? 'tower_bolt' : 'shadow_bolt',
              faction: b.faction,
              startX: b.x,
              startY: b.y - 34,
              x: b.x,
              y: b.y - 34,
              targetX: target.x,
              targetY: target.y - 10,
              targetUnitId: target.id,
              targetBuildingId: null,
              progress: 0,
              duration: 0.28,
              arcHeight: downhill ? 36 : 24,
              damage: Math.round(def.attackDamage * dmgMult),
              splashRadius: 0,
            });
          }
        }
      }
    }
  }

  private updateUnits(dt: number): void {
    for (const n of this.nodes) {
      if (n.shakeTimer > 0) n.shakeTimer -= dt;
    }

    for (const u of this.units) {
      const startX = u.x;
      const startY = u.y;
      u.animTime += dt * 7;
      if (u.flashTimer > 0) u.flashTimer -= dt;
      if (u.attackTimer > 0) u.attackTimer -= dt;
      if (u.abilityCooldown > 0) u.abilityCooldown = Math.max(0, u.abilityCooldown - dt);

      // Lionheart Core melee regen
      if (
        u.faction === 'player' &&
        !UNIT_DEFS[u.kind].isRanged &&
        u.kind !== 'serf' &&
        u.hp < u.maxHp &&
        this.activeRelics.includes('knight_core')
      ) {
        u.hp = Math.min(u.maxHp, u.hp + 3 * dt);
      }

      if (u.kind === 'serf') {
        this.updateSerfAI(u, dt);
      } else {
        this.updateCombatUnitAI(u, dt);
      }
      u.vx = dt > 0 ? (u.x - startX) / dt : 0;
      u.vy = dt > 0 ? (u.y - startY) / dt : 0;
    }

    // Gentle unit separation so armies spread cleanly instead of stacking on 1 pixel
    for (let i = 0; i < this.units.length; i++) {
      const a = this.units[i];
      for (let j = i + 1; j < this.units.length; j++) {
        const b = this.units[j];
        const dx = b.x - a.x;
        const dy = b.y - a.y;
        const d = Math.hypot(dx, dy);
        const minDist = 17;
        if (d > 0.01 && d < minDist) {
          const push = ((minDist - d) / minDist) * 32 * dt;
          const nx = dx / d;
          const ny = dy / d;
          this.tryMovePoint(a, -nx * push, -ny * push);
          this.tryMovePoint(b, nx * push, ny * push);
        } else if (d <= 0.01) {
          this.tryMovePoint(b, 4 * dt, 0);
        }
      }
    }
  }

  private updateSerfAI(u: Unit, dt: number): void {
    const toolBoost = this.unlockedTechs.has('forester_axes') ? 1.35 : 1;
    const speedBoost = this.unlockedTechs.has('forester_axes') ? 1.15 : 1;
    const moveSpeed = UNIT_DEFS.serf.speed * speedBoost;

    // 1. Building construction priority
    if (u.state === 'build' && u.targetBuildingId) {
      const b = this.buildings.find((x) => x.id === u.targetBuildingId);
      if (!b || b.constructed) {
        u.state = 'idle';
        u.targetBuildingId = null;
        return;
      }
      const dist = Math.hypot(u.x - b.x, u.y - b.y);
      const reach = Math.max(b.w, b.h) * (TILE_SIZE * 0.62) + 22;
      if (dist > reach) {
        this.moveTowards(u, b.x, b.y, moveSpeed, dt);
      } else {
        const def = BUILDING_DEFS[b.kind];
        const rate = (1 / def.buildTime) * toolBoost * dt;
        b.buildProgress = Math.min(1, b.buildProgress + rate);
        b.hp = Math.min(b.maxHp, b.hp + def.maxHp * rate * 0.8);
        if (Math.random() < 0.2) {
          this.spawnBurst(
            b.x + (Math.random() - 0.5) * 30,
            b.y,
            PALETTE.sandLight,
            2
          );
        }
        if (b.buildProgress >= 1) {
          b.constructed = true;
          b.hp = b.maxHp;
          sfx.playBuildComplete();
          this.spawnBurst(b.x, b.y - 16, PALETTE.goldBright, 14);
          u.state = 'idle';
          u.targetBuildingId = null;
        }
      }
      return;
    }

    // 2. Returning cargo to depot
    if (u.state === 'return_cargo' && u.carryType && u.carryAmount > 0) {
      const depot = this.findNearestDepot(u.x, u.y, u.carryType);
      if (!depot) {
        u.state = 'idle';
        return;
      }
      const reach = Math.max(depot.w, depot.h) * (TILE_SIZE * 0.6) + 22;
      if (Math.hypot(u.x - depot.x, u.y - depot.y) > reach) {
        this.moveTowards(u, depot.x, depot.y, moveSpeed, dt);
      } else {
        this.resources[u.carryType] += u.carryAmount;
        const col =
          u.carryType === 'gold'
            ? PALETTE.goldBright
            : u.carryType === 'food'
            ? PALETTE.grassBright
            : PALETTE.white;
        this.addFloatingText(
          depot.x,
          depot.y - 26,
          `+${u.carryAmount}`,
          col
        );
        u.carryAmount = 0;
        u.carryType = null;
        if (u.targetNodeId) {
          u.state = 'gather';
        } else {
          u.state = 'idle';
        }
      }
      return;
    }

    // 3. Gathering at a Resource Node
    if (u.state === 'gather' && u.targetNodeId) {
      const node = this.nodes.find((n) => n.id === u.targetNodeId);
      if (!node || node.amount <= 0) {
        u.targetNodeId = null;
        u.state = 'idle';
        return;
      }
      if (Math.hypot(u.x - node.x, u.y - node.y) > 30) {
        this.moveTowards(u, node.x, node.y, moveSpeed, dt);
      } else {
        u.facing = node.x >= u.x ? 1 : -1;
        u.gatherTimer += dt * toolBoost;
        if (u.gatherTimer >= 1.65) {
          u.gatherTimer = 0;
          node.shakeTimer = 0.22;
          let yieldAmt = 9;
          if (
            node.resource === 'wood' &&
            this.buildings.some(
              (b) =>
                b.faction === 'player' &&
                b.kind === 'lumber_camp' &&
                b.constructed
            )
          ) {
            yieldAmt = 12;
          }
          if (
            (node.resource === 'stone' || node.resource === 'gold') &&
            this.buildings.some(
              (b) =>
                b.faction === 'player' && b.kind === 'quarry' && b.constructed
            )
          ) {
            yieldAmt = 12;
          }
          if (this.activeRelics.includes('bountiful_core')) {
            yieldAmt = Math.round(yieldAmt * 1.25);
          }
          const taken = Math.min(node.amount, yieldAmt);
          node.amount -= taken;
          u.carryType = node.resource;
          u.carryAmount = taken;
          const pColor =
            node.resource === 'wood'
              ? PALETTE.woodWarm
              : node.resource === 'gold'
              ? PALETTE.goldBright
              : node.resource === 'food'
              ? PALETTE.crimsonBright
              : PALETTE.stoneLight;
          this.spawnBurst(node.x, node.y - 8, pColor, 5);
          if (node.amount <= 0) {
            this.nodes = this.nodes.filter((n) => n.id !== node.id);
          }
          u.state = 'return_cargo';
        }
      }
      return;
    }

    // 4. Manual move
    if (u.state === 'move' && u.targetX !== null && u.targetY !== null) {
      if (Math.hypot(u.x - u.targetX, u.y - u.targetY) > 10) {
        this.moveTowards(u, u.targetX, u.targetY, moveSpeed, dt);
      } else {
        u.state = 'idle';
        u.targetX = null;
        u.targetY = null;
      }
      return;
    }

    // 5. Idle Serf Auto-Decision (Northgard + Settlers smart worker!)
    const unfinished = this.buildings.find(
      (b) => b.faction === 'player' && !b.constructed
    );
    if (
      unfinished &&
      (u.workerRole === 'build' || u.workerRole === 'auto')
    ) {
      u.state = 'build';
      u.targetBuildingId = unfinished.id;
      return;
    }

    let desiredRes: ResourceType | null = null;
    if (
      u.workerRole === 'wood' ||
      u.workerRole === 'stone' ||
      u.workerRole === 'gold' ||
      u.workerRole === 'food'
    ) {
      desiredRes = u.workerRole;
    } else {
      // 'auto': pick lowest stockpile resource that still has nodes on map!
      const types: ResourceType[] = ['wood', 'food', 'stone', 'gold'];
      types.sort((a, b) => this.resources[a] - this.resources[b]);
      desiredRes =
        types.find((t) => this.nodes.some((n) => n.resource === t && n.amount > 0)) ||
        null;
    }

    if (desiredRes) {
      const node = this.findNearestNode(u.x, u.y, desiredRes);
      if (node) {
        u.state = 'gather';
        u.targetNodeId = node.id;
      }
    }
  }

  private updateCombatUnitAI(u: Unit, dt: number): void {
    const def = UNIT_DEFS[u.kind];
    const attackRange = this.getUnitAttackRange(u);

    // Pure Move order (when not attackMove)
    if (
      u.state === 'move' &&
      !u.attackMove &&
      u.targetX !== null &&
      u.targetY !== null
    ) {
      if (Math.hypot(u.x - u.targetX, u.y - u.targetY) > 12) {
        this.moveTowards(u, u.targetX, u.targetY, def.speed, dt);
        return;
      } else {
        u.state = 'idle';
        u.targetX = null;
        u.targetY = null;
      }
    }

    // Validate explicit target unit / building
    let targetUnit = u.targetUnitId
      ? this.units.find((e) => e.id === u.targetUnitId) || null
      : null;
    let targetBld = u.targetBuildingId
      ? this.buildings.find((b) => b.id === u.targetBuildingId) || null
      : null;

    if (!targetUnit && !targetBld) {
      u.targetUnitId = null;
      u.targetBuildingId = null;

      // Scan aggro radius
      const scanRange =
        u.faction === 'enemy'
          ? 270
          : u.stance === 'aggressive'
          ? 360
          : u.stance === 'hold'
          ? attackRange + 40
          : 260;

      // Player troops can only acquire what they can actually see (fog of war)
      const isPlayerUnit = u.faction === 'player';
      targetUnit = this.findNearestEnemyUnit(u.x, u.y, u.faction, scanRange, isPlayerUnit);
      if (!targetUnit) {
        targetBld = this.findNearestEnemyBuilding(
          u.x,
          u.y,
          u.faction,
          scanRange,
          isPlayerUnit ? 'visible' : 'any'
        );
      }
    }

    if (targetUnit) {
      const dist = Math.hypot(u.x - targetUnit.x, u.y - targetUnit.y);
      if (dist > attackRange) {
        if (u.stance !== 'hold' || u.targetUnitId) {
          this.moveTowards(u, targetUnit.x, targetUnit.y, def.speed, dt);
        }
      } else {
        u.facing = targetUnit.x >= u.x ? 1 : -1;
        if (u.attackTimer <= 0) {
          this.performUnitAttack(u, targetUnit, null);
        }
      }
      return;
    }

    if (targetBld) {
      const reach =
        attackRange + Math.max(targetBld.w, targetBld.h) * (TILE_SIZE * 0.45);
      const dist = Math.hypot(u.x - targetBld.x, u.y - targetBld.y);
      if (dist > reach) {
        if (u.stance !== 'hold' || u.targetBuildingId) {
          this.moveTowards(u, targetBld.x, targetBld.y, def.speed, dt);
        }
      } else {
        u.facing = targetBld.x >= u.x ? 1 : -1;
        if (u.attackTimer <= 0) {
          this.performUnitAttack(u, null, targetBld);
        }
      }
      return;
    }

    // Attack-move continuation
    if (u.state === 'move' && u.targetX !== null && u.targetY !== null) {
      if (Math.hypot(u.x - u.targetX, u.y - u.targetY) > 16) {
        this.moveTowards(u, u.targetX, u.targetY, def.speed, dt);
      } else {
        u.state = 'idle';
        u.targetX = null;
        u.targetY = null;
      }
      return;
    }

    // Aggressive stance: march toward nearest enemy building across the open map!
    if (u.faction === 'player' && u.stance === 'aggressive') {
      const anyEnemyBld = this.findNearestEnemyBuilding(
        u.x,
        u.y,
        'player',
        9999,
        'discovered'
      );
      if (anyEnemyBld) {
        this.moveTowards(u, anyEnemyBld.x, anyEnemyBld.y, def.speed, dt);
      }
    }
  }

  private performUnitAttack(
    attacker: Unit,
    targetUnit: Unit | null,
    targetBld: Building | null
  ): void {
    const def = UNIT_DEFS[attacker.kind];
    const speedBoost =
      attacker.faction === 'player' &&
      def.isRanged &&
      this.activeRelics.includes('ranger_core')
        ? 0.8
        : 1;
    attacker.attackTimer = def.attackCooldown * speedBoost;

    let dmg = def.damage;

    if (attacker.faction === 'player') {
      if (
        (attacker.kind === 'spearman' || attacker.kind === 'swordsman') &&
        this.activeRelics.includes('spearhead_core')
      ) {
        dmg += 5;
      }
      if (this.unlockedTechs.has('tempered_blades')) {
        dmg = Math.round(dmg * 1.25);
      }
      if (this.activeRelics.includes('prism_core')) {
        dmg = Math.round(dmg * 1.15);
      }
    }
    const targetGroundX = targetUnit ? targetUnit.x : targetBld ? targetBld.x : attacker.x;
    const targetGroundY = targetUnit ? targetUnit.y : targetBld ? targetBld.y : attacker.y;
    const downhill = this.elevationAt(attacker.x, attacker.y) > this.elevationAt(targetGroundX, targetGroundY);
    if (downhill) dmg = Math.round(dmg * HIGH_GROUND_DAMAGE_MULT);

    if (def.isRanged) {
      const tx = targetUnit ? targetUnit.x : targetBld!.x;
      const ty = targetUnit ? targetUnit.y - 8 : targetBld!.y - 10;
      sfx.playBow();
      this.projectiles.push({
        id: this.nextId('proj'),
        kind:
          attacker.kind === 'sunweaver'
            ? 'sun_orb'
            : attacker.faction === 'enemy'
            ? 'shadow_bolt'
            : 'arrow',
        faction: attacker.faction,
        startX: attacker.x,
        startY: attacker.y - 14,
        x: attacker.x,
        y: attacker.y - 14,
        targetX: tx,
        targetY: ty,
        targetUnitId: targetUnit ? targetUnit.id : null,
        targetBuildingId: targetBld ? targetBld.id : null,
        progress: 0,
        duration: 0.3,
        arcHeight: (attacker.kind === 'sunweaver' ? 14 : 28) + (downhill ? 12 : 0),
        damage: dmg,
        splashRadius: attacker.kind === 'sunweaver' ? 48 : 0,
        healFriendly: attacker.kind === 'sunweaver' ? 14 : 0,
      });
    } else {
      sfx.playHit();
      if (targetUnit) {
        this.damageUnit(targetUnit, dmg);
        // Prism Paladin radiant cleave!
        if (attacker.kind === 'prism_paladin') {
          this.spawnBurst(targetUnit.x, targetUnit.y - 10, PALETTE.cyanGlow, 8);
          for (const extra of this.units) {
            if (
              extra.faction !== attacker.faction &&
              extra.id !== targetUnit.id &&
              Math.hypot(extra.x - targetUnit.x, extra.y - targetUnit.y) < 46
            ) {
              this.damageUnit(extra, Math.round(dmg * 0.5));
            }
          }
        }
      } else if (targetBld) {
        this.damageBuilding(targetBld, dmg);
      }
    }
  }

  private damageUnit(u: Unit, rawDamage: number): void {
    const def = UNIT_DEFS[u.kind];
    const armorBonus =
      u.faction === 'player' &&
      u.kind !== 'serf' &&
      this.unlockedTechs.has('plate_armor')
        ? 3
        : 0;
    const actual = Math.max(2, rawDamage - (def.armor + armorBonus));
    u.hp -= actual;
    u.flashTimer = 0.12;
    this.spawnBurst(
      u.x,
      u.y - 10,
      u.faction === 'enemy' ? PALETTE.crimsonBright : PALETTE.goldBright,
      3
    );

    if (u.hp <= 0) {
      this.units = this.units.filter((x) => x.id !== u.id);
      this.selectedUnitIds.delete(u.id);
      this.spawnBurst(
        u.x,
        u.y - 8,
        u.faction === 'enemy' ? PALETTE.crimsonBright : PALETTE.royalBright,
        12
      );

      if (u.faction === 'enemy') {
        const bounty =
          u.kind === 'dread_warlord'
            ? 90
            : u.kind === 'orc_brute'
            ? 14
            : 7;
        this.resources.gold += bounty;
        this.kills += 1;
        this.addFloatingText(u.x, u.y - 20, `+${bounty}g`, PALETTE.goldBright);
        if (u.kind === 'dread_warlord') {
          this.offerRelicChoices();
          this.showBanner(
            'Malakor defeated! +90 Gold & a Relic of your choice!',
            'gold'
          );
        }
      }
    }
  }

  private damageBuilding(b: Building, rawDamage: number): void {
    b.hp -= rawDamage;
    b.flashTimer = 0.12;
    this.spawnBurst(
      b.x + (Math.random() - 0.5) * 28,
      b.y - 12,
      PALETTE.stoneLight,
      4
    );

    if (b.hp <= 0) {
      this.buildings = this.buildings.filter((x) => x.id !== b.id);
      this.navDirty = true;
      if (this.selectedBuildingId === b.id) this.selectedBuildingId = null;
      this.spawnBurst(b.x, b.y - 12, PALETTE.crimsonBright, 24);

      if (b.faction === 'enemy') {
        const goldReward =
          b.kind === 'enemy_stronghold' ? 150 : b.kind === 'enemy_hut' ? 50 : 25;
        this.resources.gold += goldReward;
        this.addFloatingText(b.x, b.y - 34, `+${goldReward}g`, PALETTE.goldBright);
        sfx.playAscend();
        if (b.kind === 'enemy_hut' || b.kind === 'enemy_stronghold') {
          this.campsRazed += 1;
          if (this.buildings.some((e) => e.faction === 'enemy')) {
            this.showBanner(
              b.kind === 'enemy_hut'
                ? 'Raider War-Hut razed! +50 Gold — choose a Relic!'
                : 'Dread Stronghold falls! +150 Gold — choose a Relic!',
              'gold'
            );
            this.offerRelicChoices();
          }
        }
      }
    }
  }

  private updateProjectiles(dt: number): void {
    const alive: Projectile[] = [];
    for (const p of this.projectiles) {
      if (p.targetUnitId) {
        const tu = this.units.find((u) => u.id === p.targetUnitId);
        if (tu) {
          p.targetX = tu.x;
          p.targetY = tu.y - 10;
        }
      }
      p.progress += dt / p.duration;
      if (p.progress >= 1) {
        // Impact!
        if (p.splashRadius > 0) {
          this.spawnBurst(p.targetX, p.targetY, PALETTE.goldBright, 10);
          for (const u of this.units) {
            if (Math.hypot(u.x - p.targetX, u.y - p.targetY) <= p.splashRadius) {
              if (u.faction !== p.faction) {
                this.damageUnit(u, p.damage);
              } else if (p.healFriendly && u.hp < u.maxHp) {
                u.hp = Math.min(u.maxHp, u.hp + p.healFriendly);
                this.addFloatingText(
                  u.x,
                  u.y - 22,
                  `+${p.healFriendly}`,
                  PALETTE.grassBright
                );
              }
            }
          }
          if (p.targetBuildingId) {
            const tb = this.buildings.find((b) => b.id === p.targetBuildingId);
            if (tb) this.damageBuilding(tb, p.damage);
          }
        } else {
          if (p.targetUnitId) {
            const tu = this.units.find((u) => u.id === p.targetUnitId);
            if (tu) this.damageUnit(tu, p.damage);
          } else if (p.targetBuildingId) {
            const tb = this.buildings.find((b) => b.id === p.targetBuildingId);
            if (tb) this.damageBuilding(tb, p.damage);
          }
        }
      } else {
        p.x = p.startX + (p.targetX - p.startX) * p.progress;
        p.y = p.startY + (p.targetY - p.startY) * p.progress;
        alive.push(p);
      }
    }
    this.projectiles = alive;
  }

  private updateParticles(dt: number): void {
    this.particles = this.particles.filter((pt) => {
      pt.life -= dt;
      pt.x += pt.vx * dt;
      pt.y += pt.vy * dt;
      pt.vz -= pt.gravity * dt;
      pt.z = Math.max(0, pt.z + pt.vz * dt);
      return pt.life > 0;
    });

    this.floatingTexts = this.floatingTexts.filter((ft) => {
      ft.life -= dt;
      ft.y -= 22 * dt;
      return ft.life > 0;
    });

    this.groundEffects = this.groundEffects.filter((fx) => {
      fx.life -= dt;
      return fx.life > 0;
    });
  }

  private ensureNav(): void {
    if (!this.navDirty) return;
    this.navDirty = false;
    this.nav.rebuild(
      this.buildings.map((b) => ({
        left: b.x - b.pw / 2,
        right: b.x + b.pw / 2,
        top: b.y - b.ph / 2,
        bottom: b.y + b.ph / 2,
      })),
      4
    );
  }

  /**
   * Free-form movement toward a continuous target. Straight lines when the way
   * is clear, A* waypoints (around buildings, rivers & cliffs) otherwise.
   */
  private moveTowards(u: Unit, tx: number, ty: number, speed: number, dt: number): void {
    const dist = Math.hypot(tx - u.x, ty - u.y);
    if (dist < 1) return;

    u.repathTimer -= dt;
    const goalMoved = Math.hypot(u.pathGoalX - tx, u.pathGoalY - ty) > 48;
    if (u.repathTimer <= 0 || (goalMoved && u.repathTimer < 0.45)) {
      u.repathTimer = 0.7 + Math.random() * 0.3;
      u.pathGoalX = tx;
      u.pathGoalY = ty;
      this.ensureNav();
      if (this.nav.los(u.x, u.y, tx, ty)) {
        u.path = null;
      } else {
        u.path = this.nav.findPath(u.x, u.y, tx, ty);
        u.pathIdx = 0;
      }
    }

    let wx = tx;
    let wy = ty;
    if (u.path && u.path.length > 0) {
      while (
        u.pathIdx < u.path.length - 1 &&
        Math.hypot(u.path[u.pathIdx].x - u.x, u.path[u.pathIdx].y - u.y) < 10
      ) {
        u.pathIdx++;
      }
      const wp = u.path[u.pathIdx];
      if (
        u.pathIdx === u.path.length - 1 &&
        Math.hypot(wp.x - u.x, wp.y - u.y) < 10
      ) {
        u.path = null; // last waypoint reached → approach the real target directly
      } else {
        wx = wp.x;
        wy = wp.y;
      }
    }

    const dx = wx - u.x;
    const dy = wy - u.y;
    const d = Math.hypot(dx, dy);
    if (d < 0.5) return;
    if (Math.abs(dx) > 0.5) u.facing = dx >= 0 ? 1 : -1;

    const step = Math.min(speed * dt, d);
    const nx = dx / d;
    const ny = dy / d;
    let moved =
      this.tryMovePoint(u, nx * step, ny * step) ||
      this.tryMovePoint(u, nx * step, 0) ||
      this.tryMovePoint(u, 0, ny * step);
    if (!moved) {
      const px = -ny * step;
      const py = nx * step;
      moved = this.tryMovePoint(u, px, py) || this.tryMovePoint(u, -px, -py);
    }
    if (!moved) {
      u.stuckTimer += dt;
      if (u.stuckTimer > 0.4) {
        u.stuckTimer = 0;
        u.repathTimer = 0; // force a fresh path next frame
      }
    } else {
      u.stuckTimer = 0;
    }
  }

  /** Units have a small hitbox: they collide with terrain and building hitboxes. */
  private tryMovePoint(u: Unit, dx: number, dy: number): boolean {
    const nx = u.x + dx;
    const ny = u.y + dy;
    if (this.terrainBlockedAt(nx, ny)) return false;
    if (
      this.insideBuilding(nx, ny, UNIT_RADIUS) &&
      !this.insideBuilding(u.x, u.y, UNIT_RADIUS - 1) // already inside? let it escape
    ) {
      return false;
    }
    u.x = nx;
    u.y = ny;
    return true;
  }

  private findNearestDepot(
    x: number,
    y: number,
    res: ResourceType
  ): Building | null {
    let best: Building | null = null;
    let bestDist = Infinity;
    for (const b of this.buildings) {
      if (b.faction !== 'player' || !b.constructed) continue;
      const valid =
        b.kind === 'keep' ||
        (res === 'wood' && b.kind === 'lumber_camp') ||
        ((res === 'stone' || res === 'gold') && b.kind === 'quarry') ||
        (res === 'food' && b.kind === 'windmill');
      if (valid) {
        const d = Math.hypot(b.x - x, b.y - y);
        if (d < bestDist) {
          bestDist = d;
          best = b;
        }
      }
    }
    return best;
  }

  private findNearestNode(
    x: number,
    y: number,
    res: ResourceType
  ): ResourceNode | null {
    let best: ResourceNode | null = null;
    let bestDist = Infinity;
    for (const n of this.nodes) {
      if (n.resource === res && n.amount > 0) {
        const d = Math.hypot(n.x - x, n.y - y);
        if (d < bestDist) {
          bestDist = d;
          best = n;
        }
      }
    }
    return best;
  }

  private findNearestEnemyUnit(
    x: number,
    y: number,
    myFaction: Faction,
    maxRange: number,
    visibleOnly = false
  ): Unit | null {
    let best: Unit | null = null;
    let bestDist = maxRange;
    for (const u of this.units) {
      if (u.faction === myFaction) continue;
      if (visibleOnly && !this.fog.isVisible(u.x, u.y)) continue;
      const d = Math.hypot(u.x - x, u.y - y);
      if (d <= bestDist) {
        bestDist = d;
        best = u;
      }
    }
    return best;
  }

  private findNearestEnemyBuilding(
    x: number,
    y: number,
    myFaction: Faction,
    maxRange: number,
    mode: 'any' | 'visible' | 'discovered' = 'any'
  ): Building | null {
    let best: Building | null = null;
    let bestDist = maxRange;
    for (const b of this.buildings) {
      if (b.faction === myFaction) continue;
      if (mode === 'visible' && !this.visibleBuildingIds.has(b.id)) continue;
      if (mode === 'discovered' && !b.discovered) continue;
      const d = Math.hypot(b.x - x, b.y - y) - Math.max(b.pw, b.ph) / 2;
      if (d <= bestDist) {
        bestDist = d;
        best = b;
      }
    }
    return best;
  }

  private spawnBurst(x: number, y: number, color: string, count: number): void {
    for (let i = 0; i < count; i++) {
      const ang = Math.random() * Math.PI * 2;
      const spd = 25 + Math.random() * 55;
      this.particles.push({
        x,
        y,
        z: 4 + Math.random() * 10,
        vx: Math.cos(ang) * spd,
        vy: Math.sin(ang) * spd * 0.6,
        vz: 45 + Math.random() * 55,
        color,
        size: PIXEL_SCALE * (Math.random() < 0.35 ? 2 : 1),
        life: 0.35 + Math.random() * 0.25,
        maxLife: 0.6,
        gravity: 190,
      });
    }
  }

  private addFloatingText(
    x: number,
    y: number,
    text: string,
    color: string
  ): void {
    this.floatingTexts.push({
      id: this.nextId('ft'),
      x,
      y,
      text,
      color,
      life: 1.0,
      maxLife: 1.0,
    });
  }

  // === TOP-DOWN, FRONT-FACING 2.5D PIXEL ART RENDERER ===
  public render(ctx: CanvasRenderingContext2D, viewW: number, viewH: number): void {
    if (!this.atlas || this.mapSize === 0) return;
    const T = TILE_SIZE;
    const CH = CHUNK_TILES;

    ctx.imageSmoothingEnabled = false;
    ctx.fillStyle = '#111622';
    ctx.fillRect(0, 0, viewW, viewH);

    ctx.save();
    ctx.scale(this.zoom, this.zoom);
    const camX = Math.round(this.camX);
    const camY = Math.round(this.camY);
    ctx.translate(-camX, -camY);
    const vw = viewW / this.zoom;
    const vh = viewH / this.zoom;
    const tx0 = Math.max(0, Math.floor(camX / T) - 1);
    const ty0 = Math.max(0, Math.floor(camY / T) - 1);
    const tx1 = Math.min(this.mapSize - 1, Math.floor((camX + vw) / T) + 1);
    const ty1 = Math.min(this.mapSize - 1, Math.floor((camY + vh) / T) + 1);

    // 1. Terrain chunks (baked lazily, only what is on screen)
    for (let cy = Math.floor(ty0 / CH); cy <= Math.floor(ty1 / CH); cy++) {
      for (let cx = Math.floor(tx0 / CH); cx <= Math.floor(tx1 / CH); cx++) {
        ctx.drawImage(this.getChunk(cx, cy), cx * CH * T, cy * CH * T, CH * T, CH * T);
      }
    }

    // 2. Animated water shimmer ripples
    const shimmerPhase = Math.floor(this.timeElapsed * 4);
    for (let ty = ty0; ty <= ty1; ty++) {
      for (let tx = tx0; tx <= tx1; tx++) {
        if (this.tiles[ty][tx] !== 'water') continue;
        const seed = pixelHash(tx, ty);
        if (this.season === 'winter') {
          const x = tx * T;
          const y = ty * T;
          ctx.fillStyle = ['#87a6ad', '#91afb3', '#9ab7b9', '#82a2ac'][seed % 4];
          ctx.fillRect(x, y, T, T);
          ctx.fillStyle = '#c6d5ce';
          if (this.tiles[ty - 1]?.[tx] !== 'water') ctx.fillRect(x, y, T, 4);
          if (this.tiles[ty + 1]?.[tx] !== 'water') ctx.fillRect(x, y + T - 4, T, 4);
          if (this.tiles[ty]?.[tx - 1] !== 'water') ctx.fillRect(x, y, 4, T);
          if (this.tiles[ty]?.[tx + 1] !== 'water') ctx.fillRect(x + T - 4, y, 4, T);
          if (seed % 3 !== 0) {
            const ix = x + 9 + seed % 19;
            const iy = y + 8 + (seed >>> 6) % 22;
            ctx.fillStyle = '#6e929f';
            ctx.fillRect(ix, iy, 11, 2);
            ctx.fillRect(ix + 8, iy + 2, 2, 8);
            ctx.fillRect(ix + 10, iy + 8, 9, 2);
            ctx.fillStyle = '#b5cbca';
            ctx.fillRect(ix - 4, iy - 3, 8, 2);
          }
          if (seed % 5 === 0) {
            ctx.fillStyle = '#d0dcd3';
            ctx.fillRect(x + 5 + seed % 21, y + 30, 15, 3);
            ctx.fillRect(x + 11 + seed % 15, y + 27, 9, 3);
          }
          continue;
        }
        if (seed % 7 > 3) continue;
        const step = (seed + shimmerPhase) % 19;
        if (step > 15) continue;
        const dx = tx * T + 6 + (seed % 6 + Math.floor(step * 0.42)) * 3;
        const dy = ty * T + 9 + ((seed >>> 7) % 7) * 3;
        const inside = this.realm.id !== 1 || frontierRiver((dx + 6 - this.home.x) / T, (dy - this.home.y) / T) < -0.28 ||
          (Math.abs(tx + 0.5 - this.home.x / T) > 17 || Math.abs(ty + 0.5 - this.home.y / T) > 9.5);
        if (!inside) continue;
        ctx.fillStyle = step % 8 > 4 ? '#639da8' : '#72aab0';
        ctx.fillRect(dx, dy, (3 + step % 5) * 3, step % 4 === 0 ? 2 : 3);
        if (seed % 4 === 0) {
          ctx.fillStyle = '#5992a2';
          ctx.fillRect(dx + 9, dy + 9, 9, 2);
        }
      }
    }
    if (this.realm.id === 1) {
      const bridge = FRONTIER_BRIDGE;
      paintBridge(ctx, this.home.x + bridge.x * T, this.home.y + bridge.top * T, this.home.y + bridge.bottom * T, bridge.halfWidth * T * 2);
      if (this.placingBuilding === 'lumber_camp' && !this.builtLumberCamp) {
        const x = this.home.x + FRONTIER_CAMP_SITE.x * T;
        const y = this.home.y + FRONTIER_CAMP_SITE.y * T;
        if (this.canPlaceBuildingAt('lumber_camp', x, y)) {
          ctx.save();
          ctx.fillStyle = '#f0d39233';
          ctx.fillRect(x - T, y - T, T * 2, T * 2);
          ctx.setLineDash([7, 5]);
          ctx.strokeStyle = '#f2d597';
          ctx.lineWidth = 2;
          ctx.strokeRect(x - T, y - T, T * 2, T * 2);
          ctx.setLineDash([]);
          ctx.textAlign = 'center';
          ctx.font = '600 15px "Pixelify Sans", monospace';
          ctx.fillStyle = '#232736';
          ctx.fillRect(x - 57, y - T - 25, 114, 19);
          ctx.fillStyle = '#ffe5ad';
          ctx.fillText('Suggested site', x, y - T - 11);
          ctx.restore();
        }
      }
    }

    // 3. Ground effects
    for (const fx of this.groundEffects) {
      const t = 1 - fx.life / fx.maxLife;
      ctx.save();
      ctx.globalAlpha = Math.max(0, fx.life / fx.maxLife);
      if (fx.kind === 'solar_flare') {
        ctx.fillStyle = 'rgba(254, 231, 97, 0.28)';
        ctx.beginPath();
        ctx.arc(fx.x, fx.y, fx.radius, 0, Math.PI * 2);
        ctx.fill();
        ctx.strokeStyle = PALETTE.goldBright;
        ctx.lineWidth = 4;
        ctx.stroke();
        ctx.fillStyle = 'rgba(255, 255, 255, 0.45)';
        ctx.fillRect(fx.x - 24 * (1 - t), fx.y - 260, 48 * (1 - t), 260);
      } else {
        ctx.strokeStyle = fx.color;
        ctx.lineWidth = 3;
        ctx.beginPath();
        ctx.ellipse(fx.x, fx.y, fx.radius * (0.4 + t * 0.7), fx.radius * 0.65 * (0.4 + t * 0.7), 0, 0, Math.PI * 2);
        ctx.stroke();
      }
      ctx.restore();
    }

    // 4. Selected building: hitbox outline (+ attack range)
    if (this.selectedBuildingId) {
      const sb = this.buildings.find((b) => b.id === this.selectedBuildingId);
      if (sb && this.isBuildingSeen(sb)) {
        ctx.fillStyle = sb.faction === 'player' ? '#f8e5a9' : PALETTE.crimsonBright;
        for (const dx of [-1, 1]) for (const dy of [-1, 1]) {
          const x = Math.round(sb.x + dx * (sb.pw / 2 + 5));
          const y = Math.round(sb.y + dy * (sb.ph / 2 + 4));
          ctx.fillRect(x + (dx > 0 ? -15 : 0), y, 16, 2);
          ctx.fillRect(x, y + (dy > 0 ? -11 : 0), 2, 12);
        }
        const def = BUILDING_DEFS[sb.kind];
        if (def.attackRange && sb.kind !== 'keep') {
          const elevated = this.elevationAt(sb.x, sb.y) > 0;
          const radius = this.getBuildingAttackRange(sb.kind, sb.x, sb.y);
          ctx.save();
          ctx.strokeStyle = elevated ? 'rgba(254, 231, 97, 0.58)' : 'rgba(254, 231, 97, 0.35)';
          ctx.setLineDash([6, 6]);
          ctx.beginPath();
          ctx.arc(sb.x, sb.y, radius, 0, Math.PI * 2);
          ctx.stroke();
          ctx.restore();
        } else if (sb.kind === 'sun_sanctum' && sb.constructed) {
          ctx.save();
          ctx.strokeStyle = 'rgba(115, 239, 247, 0.38)';
          ctx.setLineDash([6, 6]);
          ctx.beginPath();
          ctx.arc(sb.x, sb.y, 230, 0, Math.PI * 2);
          ctx.stroke();
          ctx.restore();
        }
      }
    }

    // 5. Y-sorted renderables. Things in the fog are NOT drawn:
    //    unexplored  -> nothing; explored-but-not-in-view -> only static scenery.
    type RenderItem = { sortY: number; draw: () => void };
    const renderList: RenderItem[] = [];
    const atlas = this.atlas;
    const fog = this.fog;
    const pad = 120;
    const inView = (x: number, y: number) =>
      x > camX - pad && x < camX + vw + pad && y > camY - pad && y < camY + vh + pad + 100;

    if (this.realm.id === 1) {
      const props = getFrontierProps();
      for (const [kind, dx, dy] of FRONTIER_PROPS) {
        const x = this.home.x + dx * T;
        const y = this.home.y + dy * T;
        if (!inView(x, y) || !fog.isExplored(x, y) || this.insideBuilding(x, y, 1)) continue;
        const variants = props[kind];
        if (!variants?.length) continue;
        const phase = kind === 'torch' ? Math.floor(this.timeElapsed * 6 + dx) : Math.floor(Math.abs(dx * 5 + dy * 3));
        const spr = variants[((phase % variants.length) + variants.length) % variants.length];
        const w = spr.width * PIXEL_SCALE;
        const h = spr.height * PIXEL_SCALE;
        renderList.push({ sortY: y, draw: () => {
          ctx.drawImage(spr, Math.round(x - w / 2), Math.round(y + 4 - h), w, h);
        } });
      }
    }

    for (const n of this.nodes) {
      if (!inView(n.x, n.y) || !fog.isExplored(n.x, n.y)) continue;
      renderList.push({
        sortY: n.y + 12,
        draw: () => {
          const variants = atlas.nodes[n.kind];
          const spr = variants[n.variant % variants.length];
          const sw = spr.width * PIXEL_SCALE;
          const sh = spr.height * PIXEL_SCALE;
          const shakeX = n.shakeTimer > 0 ? Math.round(Math.sin(this.timeElapsed * 26)) * 2 : 0;
          ctx.fillStyle = PALETTE.shadow;
          ctx.beginPath();
          ctx.ellipse(n.x + 3, n.y + 11, sw * 0.31, 8, 0, 0, Math.PI * 2);
          ctx.fill();
          if (this.selectedNodeId === n.id) {
            ctx.strokeStyle = PALETTE.goldBright;
            ctx.lineWidth = 3;
            ctx.beginPath();
            ctx.ellipse(n.x, n.y + 10, 22, 13, 0, 0, Math.PI * 2);
            ctx.stroke();
          }
          ctx.drawImage(spr, Math.round(n.x - sw / 2 + shakeX), Math.round(n.y + 16 - sh), sw, sh);
          if (n.kind === 'gold' && Math.floor(this.timeElapsed * 4 + n.tx) % 5 === 0) {
            ctx.fillStyle = PALETTE.white;
            ctx.fillRect(n.x - 3, n.y - 18, PIXEL_SCALE * 2, PIXEL_SCALE * 2);
          }
        },
      });
    }

    for (const b of this.buildings) {
      if (!this.isBuildingSeen(b) || !inView(b.x, b.y)) continue;
      const footBottom = b.y + b.ph / 2;
      renderList.push({
        sortY: footBottom - 4,
        draw: () => {
          const spr =
            b.kind === 'keep' && b.tier >= 2
              ? atlas.keepTier2
              : !b.constructed
              ? atlas.scaffolding
              : atlas.buildings[b.kind];
          // Scaffolding is fitted to the building's hitbox (a 1-tile wall != a tower)
          const fit = !b.constructed
            ? Math.max(0.5, Math.min(1.5, (b.pw + 14) / (spr.width * PIXEL_SCALE)))
            : 1;
          const sw = Math.round(spr.width * PIXEL_SCALE * fit);
          const sh = Math.round(spr.height * PIXEL_SCALE * fit);

          ctx.fillStyle = PALETTE.shadow;
          ctx.fillRect(Math.round(b.x - sw * 0.36 + 6), Math.round(footBottom - 15), Math.round(sw * 0.73), 14);

          ctx.save();
          if (b.flashTimer > 0) ctx.filter = 'brightness(1.75)';
          ctx.drawImage(spr, Math.round(b.x - sw / 2), Math.round(footBottom - sh), sw, sh);
          ctx.restore();

          if (b.kind === 'windmill' && b.constructed) {
            const bladeSpr = atlas.windmillBlades[Math.floor(this.timeElapsed * 5) % atlas.windmillBlades.length];
            const bw = bladeSpr.width * PIXEL_SCALE;
            const bh = bladeSpr.height * PIXEL_SCALE;
            ctx.drawImage(bladeSpr, Math.round(b.x - bw / 2), Math.round(footBottom - sh + 16 * PIXEL_SCALE - bh / 2), bw, bh);
          }

          if (b.kind === 'cottage' && b.constructed) {
            for (let i = 0; i < 3; i++) {
              const age = (this.timeElapsed * 0.37 + i / 3 + (b.x % 100) * 0.02) % 1;
              const px = Math.round((b.x + sw * 0.37 + age * 21) / 3) * 3;
              const py = Math.round((footBottom - sh + 18 - age * 43) / 3) * 3;
              ctx.fillStyle = `rgba(240,224,189,${(1 - age) * 0.48})`;
              ctx.fillRect(px, py, 9 + 3 * Math.floor(age * 2), 6);
              ctx.fillRect(px + 3, py - 3, 6, 9);
            }
          }

          if (!b.constructed) {
            this.drawPixelBar(ctx, b.x - 30, footBottom - sh - 12, 60, 7, b.buildProgress, PALETTE.goldBright);
          } else if (b.hp < b.maxHp || b.faction === 'enemy') {
            const bw = Math.min(64, Math.max(34, b.pw));
            this.drawPixelBar(
              ctx,
              b.x - bw / 2,
              footBottom - sh - 10,
              bw,
              7,
              b.hp / b.maxHp,
              b.faction === 'player' ? PALETTE.grassBright : PALETTE.crimsonBright
            );
          }

          if (b.constructed && b.queue.length > 0) {
            const q = b.queue[0];
            this.drawPixelBar(ctx, b.x - 26, footBottom - 4, 52, 5, q.progress / q.duration, PALETTE.cyanGlow);
          }
        },
      });
    }

    for (const u of this.units) {
      if (!inView(u.x, u.y)) continue;
      if (u.faction === 'enemy' && !fog.isVisible(u.x, u.y)) continue;
      renderList.push({
        sortY: u.y,
        draw: () => {
          const isMoving = Math.hypot(u.vx, u.vy) > 5;
          const frames = u.facing >= 0 ? atlas.unitsRight[u.kind] : atlas.unitsLeft[u.kind];
          const idle = u.facing >= 0 ? atlas.idleRight[u.kind] : atlas.idleLeft[u.kind];
          const alt = u.kind === 'serf' && Number(u.id.split('_')[1]) % 2 === 0 ?
            u.facing >= 0 ? atlas.villagerAlt : atlas.villagerAltLeft : null;
          const poses = isMoving ? alt?.walk ?? frames : alt?.idle ?? idle ?? frames.slice(0, 1);
          const spr = poses[Math.floor(u.animTime * (isMoving ? 1.3 : 0.75)) % poses.length];

          const scale = u.kind === 'dread_warlord' ? 1.25 : 1;
          const sw = Math.round(spr.width * PIXEL_SCALE * scale);
          const sh = Math.round(spr.height * PIXEL_SCALE * scale);

          ctx.fillStyle = PALETTE.shadow;
          ctx.beginPath();
          ctx.ellipse(u.x, u.y + 3, 12 * scale, 6, 0, 0, Math.PI * 2);
          ctx.fill();

          if (this.selectedUnitIds.has(u.id)) {
            ctx.strokeStyle = PALETTE.grassBright;
            ctx.lineWidth = 3;
            ctx.beginPath();
            ctx.ellipse(u.x, u.y + 2, 16 * scale, 9, 0, 0, Math.PI * 2);
            ctx.stroke();
          }

          ctx.save();
          if (u.flashTimer > 0) ctx.filter = 'brightness(1.85)';
          ctx.drawImage(spr, Math.round(u.x - sw / 2), Math.round(u.y + 6 - sh), sw, sh);
          ctx.restore();

          if (u.kind === 'serf' && u.carryType) {
            const bundleCol =
              u.carryType === 'wood'
                ? PALETTE.woodWarm
                : u.carryType === 'gold'
                ? PALETTE.goldBright
                : u.carryType === 'food'
                ? PALETTE.crimsonBright
                : PALETTE.stoneLight;
            ctx.fillStyle = PALETTE.ink;
            ctx.fillRect(Math.round(u.x - 6), Math.round(u.y - sh + 2), 12, 9);
            ctx.fillStyle = bundleCol;
            ctx.fillRect(Math.round(u.x - 4), Math.round(u.y - sh + 4), 8, 5);
          }

          if (
            u.hp < u.maxHp ||
            this.selectedUnitIds.has(u.id) ||
            u.kind === 'dread_warlord'
          ) {
            const barW = u.kind === 'dread_warlord' ? 44 : 28;
            this.drawPixelBar(
              ctx,
              u.x - barW / 2,
              u.y - sh - 3,
              barW,
              5,
              u.hp / u.maxHp,
              u.faction === 'player' ? PALETTE.grassBright : PALETTE.crimsonBright
            );
          }
        },
      });
    }

    renderList.sort((a, b) => a.sortY - b.sortY);
    for (const item of renderList) item.draw();

    // 6. Projectiles (only if we can see them)
    for (const p of this.projectiles) {
      if (!fog.isVisible(p.x, p.y)) continue;
      const arc = Math.sin(p.progress * Math.PI) * p.arcHeight;
      const drawY = p.y - arc;
      ctx.fillStyle = PALETTE.shadow;
      ctx.fillRect(Math.round(p.x - 3), Math.round(p.y), 6, 3);
      ctx.fillStyle = PALETTE.ink;
      ctx.fillRect(Math.round(p.x - 5), Math.round(drawY - 5), 10, 10);
      ctx.fillStyle =
        p.kind === 'sun_orb'
          ? PALETTE.goldBright
          : p.kind === 'shadow_bolt'
          ? PALETTE.voidBright
          : p.kind === 'tower_bolt'
          ? PALETTE.cyanGlow
          : PALETTE.white;
      ctx.fillRect(Math.round(p.x - 3), Math.round(drawY - 3), 6, 6);
    }

    // 7. Particles
    for (const pt of this.particles) {
      if (!fog.isVisible(pt.x, pt.y)) continue;
      ctx.fillStyle = PALETTE.ink;
      ctx.fillRect(Math.round(pt.x - 1), Math.round(pt.y - pt.z - 1), pt.size + 2, pt.size + 2);
      ctx.fillStyle = pt.color;
      ctx.fillRect(Math.round(pt.x), Math.round(pt.y - pt.z), pt.size, pt.size);
    }

    // 8. FOG OF WAR — pass 1 grays out remembered terrain, pass 2 darkens it
    //    (and blacks out everything never seen). Drawn 1px-per-tile & smoothed.
    {
      const sw = tx1 - tx0 + 1;
      const sh = ty1 - ty0 + 1;
      ctx.save();
      ctx.imageSmoothingEnabled = true;
      ctx.imageSmoothingQuality = 'low';
      ctx.globalCompositeOperation = 'saturation';
      ctx.drawImage(fog.grayCanvas, tx0, ty0, sw, sh, tx0 * T, ty0 * T, sw * T, sh * T);
      ctx.globalCompositeOperation = 'source-over';
      ctx.drawImage(fog.darkCanvas, tx0, ty0, sw, sh, tx0 * T, ty0 * T, sw * T, sh * T);
      ctx.restore();
    }

    // 9. The world is a circle: everything outside it is pure black
    ctx.fillStyle = '#10151e';
    ctx.beginPath();
    ctx.rect(camX - 40, camY - 40, vw + 80, vh + 80);
    ctx.arc(this.worldCx, this.worldCy, this.worldR, 0, Math.PI * 2, true);
    ctx.fill('evenodd');
    ctx.strokeStyle = PALETTE.ink;
    ctx.lineWidth = 8;
    ctx.beginPath();
    ctx.arc(this.worldCx, this.worldCy, this.worldR, 0, Math.PI * 2);
    ctx.stroke();

    // 10. Building placement ghost — free-form, centred on the cursor
    if (this.placingBuilding && Number.isFinite(this.hoverWorldX)) {
      const def = BUILDING_DEFS[this.placingBuilding];
      const gx = this.hoverWorldX;
      const gy = this.hoverWorldY;
      const valid = this.canPlaceBuildingAt(this.placingBuilding, gx, gy) && this.canAfford(def.cost);
      const spr = atlas.buildings[this.placingBuilding];
      const sw = spr.width * PIXEL_SCALE;
      const sh = spr.height * PIXEL_SCALE;
      const pw = def.footprintW * T;
      const ph = def.footprintH * T;
      const footBottom = gy + ph / 2;

      ctx.fillStyle = valid ? 'rgba(99, 199, 77, 0.35)' : 'rgba(240, 79, 88, 0.42)';
      ctx.fillRect(gx - pw / 2, gy - ph / 2, pw, ph);
      ctx.strokeStyle = valid ? PALETTE.grassBright : PALETTE.crimsonBright;
      ctx.lineWidth = 3;
      ctx.strokeRect(gx - pw / 2, gy - ph / 2, pw, ph);

      const elevated = valid && this.elevationAt(gx, gy) > 0;
      const previewRadius = def.attackRange
        ? this.getBuildingAttackRange(this.placingBuilding, gx, gy)
        : this.placingBuilding === 'sun_sanctum' ? 230 : 0;
      if (previewRadius > 0) {
        ctx.save();
        ctx.strokeStyle = !valid
          ? 'rgba(240, 79, 88, 0.36)'
          : def.attackRange
            ? elevated ? 'rgba(254, 231, 97, 0.68)' : 'rgba(254, 231, 97, 0.38)'
            : 'rgba(115, 239, 247, 0.42)';
        ctx.lineWidth = elevated ? 2 : 1.5;
        ctx.setLineDash([6, 6]);
        ctx.beginPath();
        ctx.arc(gx, gy, previewRadius, 0, Math.PI * 2);
        ctx.stroke();
        ctx.restore();
      }

      ctx.save();
      ctx.globalAlpha = 0.78;
      ctx.drawImage(spr, Math.round(gx - sw / 2), Math.round(footBottom - sh), sw, sh);
      ctx.restore();

      if (elevated) {
        const label = def.attackRange ? 'High ground · +range & vision' : 'High ground · +vision';
        ctx.save();
        ctx.font = '600 13px "Pixelify Sans", monospace';
        const boxW = Math.ceil(ctx.measureText(label).width) + 14;
        const boxY = Math.round(Math.min(gy - ph / 2, footBottom - sh) - 24);
        ctx.fillStyle = '#232736';
        ctx.fillRect(Math.round(gx - boxW / 2), boxY, boxW, 18);
        ctx.strokeStyle = '#d4aa69';
        ctx.lineWidth = 1;
        ctx.strokeRect(Math.round(gx - boxW / 2) + 0.5, boxY + 0.5, boxW - 1, 17);
        ctx.fillStyle = '#ffe5ad';
        ctx.textAlign = 'center';
        ctx.fillText(label, Math.round(gx), boxY + 13);
        ctx.restore();
      }
    }

    // 11. Solar Flare targeting reticle
    if (this.targetingSolarFlare && Number.isFinite(this.hoverWorldX)) {
      ctx.save();
      ctx.fillStyle = 'rgba(254, 231, 97, 0.2)';
      ctx.beginPath();
      ctx.arc(this.hoverWorldX, this.hoverWorldY, 118, 0, Math.PI * 2);
      ctx.fill();
      ctx.strokeStyle = PALETTE.goldBright;
      ctx.lineWidth = 3;
      ctx.stroke();
      ctx.restore();
    }

    // 12. Floating numbers
    ctx.font = 'bold 14px "Pixelify Sans", monospace';
    ctx.textAlign = 'center';
    for (const ft of this.floatingTexts) {
      if (!fog.isVisible(ft.x, ft.y + 20)) continue;
      ctx.fillStyle = PALETTE.ink;
      ctx.fillText(ft.text, Math.round(ft.x) + 2, Math.round(ft.y) + 2);
      ctx.fillStyle = ft.color;
      ctx.fillText(ft.text, Math.round(ft.x), Math.round(ft.y));
    }

    // 13. Drag selection box
    if (this.dragBox) {
      const bx = Math.min(this.dragBox.startX, this.dragBox.endX);
      const by = Math.min(this.dragBox.startY, this.dragBox.endY);
      const bw = Math.abs(this.dragBox.endX - this.dragBox.startX);
      const bh = Math.abs(this.dragBox.endY - this.dragBox.startY);
      ctx.fillStyle = 'rgba(115, 239, 247, 0.16)';
      ctx.fillRect(bx, by, bw, bh);
      ctx.strokeStyle = PALETTE.cyanGlow;
      ctx.lineWidth = 2;
      ctx.strokeRect(bx, by, bw, bh);
    }

    ctx.restore();
    this.drawPrecipitation(ctx, viewW, viewH);
  }

  private drawPrecipitation(ctx: CanvasRenderingContext2D, viewW: number, viewH: number): void {
    if (this.weather === 'clear') return;
    const snow = this.weather === 'snow';
    const count = Math.min(snow ? 90 : 130, Math.ceil((viewW * viewH) / (snow ? 16000 : 10000)));
    ctx.save();
    ctx.beginPath();
    ctx.arc(
      (this.worldCx - Math.round(this.camX)) * this.zoom,
      (this.worldCy - Math.round(this.camY)) * this.zoom,
      this.worldR * this.zoom,
      0,
      Math.PI * 2,
    );
    ctx.clip();
    ctx.fillStyle = snow ? 'rgba(206,222,218,0.045)' : 'rgba(68,103,124,0.055)';
    ctx.fillRect(0, 0, viewW, viewH);
    if (snow) {
      ctx.fillStyle = 'rgba(236,242,226,0.72)';
      for (let i = 0; i < count; i++) {
        const seed = pixelHash(i, this.realm.seed);
        const speed = 34 + seed % 28;
        const x = ((seed % Math.max(1, viewW + 70)) + Math.sin(this.timeElapsed * 0.8 + i) * 21 + viewW + 35) % (viewW + 70) - 35;
        const y = (((seed >>> 9) % Math.max(1, viewH + 50)) + this.timeElapsed * speed) % (viewH + 50) - 25;
        const size = i % 4 === 0 ? 3 : 2;
        ctx.fillRect(Math.round(x), Math.round(y), size, size);
      }
    } else {
      ctx.strokeStyle = 'rgba(177,207,214,0.43)';
      ctx.lineWidth = 1;
      ctx.beginPath();
      for (let i = 0; i < count; i++) {
        const seed = pixelHash(i, this.realm.seed);
        const x = ((seed % Math.max(1, viewW + 90)) + this.timeElapsed * 92) % (viewW + 90) - 45;
        const y = (((seed >>> 9) % Math.max(1, viewH + 80)) + this.timeElapsed * 390) % (viewH + 80) - 40;
        ctx.moveTo(Math.round(x), Math.round(y));
        ctx.lineTo(Math.round(x - 3), Math.round(y + 12));
      }
      ctx.stroke();
    }
    ctx.restore();
  }

  private drawPixelBar(
    ctx: CanvasRenderingContext2D,
    x: number,
    y: number,
    w: number,
    h: number,
    ratio: number,
    fillColor: string
  ) {
    const rx = Math.round(x);
    const ry = Math.round(y);
    ctx.fillStyle = PALETTE.ink;
    ctx.fillRect(rx - 2, ry - 2, w + 4, h + 4);
    ctx.fillStyle = PALETTE.slateDark;
    ctx.fillRect(rx, ry, w, h);
    const fillW = Math.max(0, Math.min(w, Math.round(w * ratio)));
    if (fillW > 0) {
      ctx.fillStyle = fillColor;
      ctx.fillRect(rx, ry, fillW, h);
    }
  }

  /** Tactical survey. Unexplored terrain is replaced by chart grid lines. */
  public renderMinimap(
    ctx: CanvasRenderingContext2D,
    mmW: number,
    mmH: number,
    viewW: number,
    viewH: number
  ): void {
    if (!this.miniBase || this.mapSize === 0) return;
    const worldPx = this.mapSize * TILE_SIZE;
    const sx = mmW / worldPx;
    const sy = mmH / worldPx;

    ctx.clearRect(0, 0, mmW, mmH);
    ctx.imageSmoothingEnabled = false;
    ctx.drawImage(this.miniBase, 0, 0, mmW, mmH);
    const stepX = mmW / this.mapSize;
    const stepY = mmH / this.mapSize;
    for (let ty = 0; ty < this.mapSize; ty++) for (let tx = 0; tx < this.mapSize; tx++) {
      const idx = ty * this.mapSize + tx;
      const px = Math.round(tx * stepX);
      const py = Math.round(ty * stepY);
      if (this.season === 'winter' && this.tiles[ty][tx] === 'water') {
        ctx.fillStyle = '#a3bcbd';
        ctx.fillRect(px, py, Math.round((tx + 1) * stepX) - px, Math.round((ty + 1) * stepY) - py);
      }
      if (this.fog.visible[idx] && this.fog.inWorld[idx]) continue;
      ctx.fillStyle = this.fog.explored[idx] && this.fog.inWorld[idx] ? 'rgba(24,31,42,.54)' :
        (tx % 8 === 0 || ty % 8 === 0) ? '#262d3a' : '#1b222e';
      ctx.fillRect(px, py, Math.round((tx + 1) * stepX) - px, Math.round((ty + 1) * stepY) - py);
    }

    for (const n of this.nodes) {
      if (!this.fog.isExplored(n.x, n.y)) continue;
      if (n.resource !== 'gold' && n.resource !== 'stone') continue;
      ctx.fillStyle = n.resource === 'gold' ? PALETTE.goldBright : PALETTE.stoneLight;
      ctx.fillRect(Math.round(n.x * sx) - 1, Math.round(n.y * sy) - 1, 2, 2);
    }
    for (const b of this.buildings) {
      if (!this.isBuildingSeen(b)) continue;
      ctx.fillStyle = b.faction === 'player' ? '#edd192' : '#d67b70';
      ctx.fillRect(
        Math.round((b.x - b.pw / 2) * sx) - 1,
        Math.round((b.y - b.ph / 2) * sy) - 1,
        Math.max(3, Math.round(b.pw * sx)),
        Math.max(3, Math.round(b.ph * sy))
      );
    }
    for (const u of this.units) {
      if (u.faction === 'enemy' && !this.fog.isVisible(u.x, u.y)) continue;
      ctx.fillStyle = u.faction === 'player' ? PALETTE.goldBright : '#ff3b4e';
      ctx.fillRect(Math.round(u.x * sx) - 1, Math.round(u.y * sy) - 1, 2, 2);
    }

    ctx.strokeStyle = '#e0cf9a';
    ctx.lineWidth = 1;
    ctx.strokeRect(
      Math.round(this.camX * sx) + 0.5,
      Math.round(this.camY * sy) + 0.5,
      (viewW / this.zoom) * sx,
      (viewH / this.zoom) * sy
    );
  }

  public emitSnapshot(): void {
    if (!this.onSnapshot) return;
    const pop = this.getPopStats();
    const roleCounts: Record<WorkerRole, number> = {
      auto: 0,
      wood: 0,
      stone: 0,
      gold: 0,
      food: 0,
      build: 0,
    };

    let serfCount = 0;
    let idleSerfCount = 0;
    let armyCount = 0;
    let warden: Unit | undefined;

    for (const u of this.units) {
      if (u.faction === 'player') {
        if (u.kind === 'serf') {
          serfCount++;
          roleCounts[u.workerRole]++;
          if (u.state === 'idle') idleSerfCount++;
        } else {
          armyCount++;
          if (u.kind === 'warden') warden = u;
        }
      }
    }

    this.onSnapshot({
      realmId: this.realm.id,
      realmName: this.realm.name,
      timeElapsed: this.timeElapsed,
      season: this.season,
      weather: this.weather,
      seasonTimer: Math.max(0, Math.ceil(this.seasonTimer)),
      weatherTimer: Math.max(0, Math.ceil(this.weatherTimer)),
      paused: this.paused,
      speed: this.speed,
      status: this.status,
      resources: { ...this.resources },
      popCurrent: pop.current,
      popMax: pop.max,
      serfCount,
      idleSerfCount,
      armyCount,
      trainedSoldiers: this.trainedSoldiers,
      builtLumberCamp: this.builtLumberCamp,
      roleCounts,
      keepTier: this.getKeepTier(),
      unlockedTechs: Array.from(this.unlockedTechs),
      activeRelics: [...this.activeRelics],
      pendingRelicChoices: this.pendingRelicChoices,
      waveNumber: this.waveNumber,
      waveTimer: Math.max(0, Math.ceil(this.waveTimer)),
      enemyBuildingsRemaining: this.buildings.filter((b) => b.faction === 'enemy').length,
      heroAlive: Boolean(warden),
      heroReviveTimer: Math.ceil(this.heroReviveTimer),
      heroAbilityReadyIn: warden ? Math.ceil(warden.abilityCooldown) : 0,
      selectedBuildingId: this.selectedBuildingId,
      selectedUnitIds: Array.from(this.selectedUnitIds),
      selectedNodeId: this.selectedNodeId,
      selectedOnHighGround: (() => {
        if (this.selectedBuildingId) {
          const b = this.buildings.find((item) => item.id === this.selectedBuildingId);
          return Boolean(b && this.isBuildingSeen(b) && this.elevationAt(b.x, b.y) > 0);
        }
        if (this.selectedUnitIds.size === 0) return false;
        const selectedUnits = this.units.filter((u) => this.selectedUnitIds.has(u.id));
        return selectedUnits.length > 0 && selectedUnits.every((u) => this.elevationAt(u.x, u.y) > 0);
      })(),
      placingBuilding: this.placingBuilding,
      targetingSolarFlare: this.targetingSolarFlare,
      commandMode: this.commandMode,
      armyStance: this.armyStance,
      kills: this.kills,
      campsRazed: this.campsRazed,
      exploredPct: this.fog ? this.fog.exploredPct : 0,
      worldRadiusTiles: this.worldRadiusTiles,
      eventBanner: this.eventBanner
        ? { text: this.eventBanner.text, tone: this.eventBanner.tone }
        : null,
    });
  }
}
