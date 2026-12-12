import oakTree from "../assets/art/oak_tree.png";
import firTree from "../assets/art/fir_tree.png";
import mushroom from "../assets/art/mushroom.png";
import stoneBig from "../assets/art/stone_big.png";
import stoneSmall from "../assets/art/stone_small.png";
import sapling from "../assets/art/sapling.png";
import hovel from "../assets/art/hovel.png";
import sanctuary from "../assets/art/sanctuary.png";
import tent from "../assets/art/tent.png";
import wagon from "../assets/art/wagon.png";
import crate from "../assets/art/crate.png";
import jar from "../assets/art/jar.png";
import spearknightWalk from "../assets/art/spearknight_walk.png";
import citizenWalk from "../assets/art/citizen_walk.png";
import slimeIdle from "../assets/art/slime_idle.png";
import wardenPortrait from "../assets/art/warden_portrait.png";
import heroArt from "../assets/images/hero.jpg";

export const ART = {
  oakTree,
  firTree,
  mushroom,
  stoneBig,
  stoneSmall,
  sapling,
  hovel,
  sanctuary,
  tent,
  wagon,
  crate,
  jar,
  spearknightWalk,
  citizenWalk,
  slimeIdle,
  wardenPortrait,
  heroArt,
};

export type Faction = "player" | "enemy";
export type ResourceKey = "wood" | "stone" | "food" | "gold" | "pop";

export interface Resources {
  wood: number;
  stone: number;
  food: number;
  gold: number;
  pop: number;
}

export type BuildingKind = "lumber" | "quarry" | "farm" | "house" | "tower";
export type UnitKind = "warden" | "spearman" | "archer" | "villager" | "slime";

export interface Cost {
  wood?: number;
  stone?: number;
  food?: number;
  gold?: number;
}

export interface BuildDef {
  id: BuildingKind;
  name: string;
  hotkey: string;
  desc: string;
  yield: string;
  cost: Cost;
  popBonus?: number;
  unique?: boolean;
}

export interface TrainDef {
  id: UnitKind;
  name: string;
  hotkey: string;
  desc: string;
  cost: Cost;
  limit?: number;
  stats: string;
}

export const RESOURCE_META = {
  wood: { label: "Wood", color: "#c58a4a" },
  stone: { label: "Stone", color: "#b9c2d4" },
  food: { label: "Food", color: "#c8d96f" },
  gold: { label: "Gold", color: "#feae34" },
  pop: { label: "Population", color: "#8ecae6" },
} as const;

export const STARTING_RESOURCES: Resources = {
  wood: 180,
  stone: 120,
  food: 140,
  gold: 80,
  pop: 7,
};

export const POP_CAP = 15;

export const BUILDINGS: BuildDef[] = [
  {
    id: "lumber",
    name: "Lumber Camp",
    hotkey: "1",
    desc: "A timber depot stacked with good frontier oak.",
    yield: "+2 wood",
    cost: { wood: 50 },
  },
  {
    id: "quarry",
    name: "Stone Quarry",
    hotkey: "2",
    desc: "Cuts masonry from the grey outcrops nearby.",
    yield: "+1 stone",
    cost: { wood: 45, stone: 25 },
  },
  {
    id: "farm",
    name: "Sunfield Farm",
    hotkey: "3",
    desc: "Golden wheat rows that feed the whole company.",
    yield: "+2 food",
    cost: { wood: 40 },
  },
  {
    id: "house",
    name: "Cottage",
    hotkey: "4",
    desc: "A warm roof and four more beds for your people.",
    yield: "+4 beds",
    popBonus: 4,
    cost: { wood: 35, stone: 10 },
  },
  {
    id: "tower",
    name: "Watchtower",
    hotkey: "5",
    desc: "A scouting perch with a fine view of the frontier.",
    yield: "+vision",
    cost: { wood: 60, stone: 40 },
  },
];

export const UNITS: TrainDef[] = [
  {
    id: "spearman",
    name: "Spearman",
    hotkey: "V",
    desc: "Sturdy front-line infantry with a long reach.",
    cost: { food: 35, gold: 10 },
    stats: "HP 140 · DMG 12",
  },
  {
    id: "archer",
    name: "Sun Archer",
    hotkey: "R",
    desc: "Ranged support that fights best from high ground.",
    cost: { food: 25, gold: 25 },
    stats: "HP 95 · DMG 16",
  },
  {
    id: "villager",
    name: "Villager",
    hotkey: "C",
    desc: "Gathers wood and stone, and builds what you place.",
    cost: { food: 25 },
    stats: "HP 60 · WORKER",
  },
  {
    id: "warden",
    name: "Radiant Warden",
    hotkey: "Q",
    desc: "A hero of the dawn. One may stand per company.",
    cost: { food: 40, gold: 50 },
    stats: "HP 220 · SOLAR FLARE",
    limit: 1,
  },
];

export const RESEARCH = [
  {
    id: "planks",
    name: "Reinforced Planks",
    desc: "Buildings gain +20% hit points.",
    cost: { wood: 60, stone: 20 } as Cost,
    duration: "18s",
  },
  {
    id: "blades",
    name: "Sunsteel Blades",
    desc: "Infantry deal +15% weapon damage.",
    cost: { gold: 70, stone: 25 } as Cost,
    duration: "24s",
  },
  {
    id: "flare",
    name: "Solar Flare II",
    desc: "The Warden's flare scorches a wider ring.",
    cost: { gold: 90, food: 30 } as Cost,
    duration: "30s",
  },
  {
    id: "ledger",
    name: "Frontier Ledger",
    desc: "Gathering buildings work 10% faster.",
    cost: { wood: 50, gold: 30 } as Cost,
    duration: "21s",
  },
];

export interface RealmInfo {
  id: number;
  name: string;
  kicker: string;
  description: string;
  status: "test" | "locked";
  accent: string;
}

export const REALMS: RealmInfo[] = [
  {
    id: 1,
    name: "Sunlit Meadowlands",
    kicker: "Realm I · Test Level",
    description: "Bright brooks, old oaks, and a company waiting for orders.",
    status: "test",
    accent: "#63c74d",
  },
  {
    id: 2,
    name: "Amber Dunes",
    kicker: "Realm II · Locked",
    description: "Heat-shimmered mesas and oases hiding an older fortune.",
    status: "locked",
    accent: "#feae34",
  },
  {
    id: 3,
    name: "Corrupted Wilds",
    kicker: "Realm III · Locked",
    description: "Where the Dread Stronghold bleeds shadow into the soil.",
    status: "locked",
    accent: "#b56bd4",
  },
];

export const CONTROLS = [
  { keys: ["W", "A", "S", "D"], label: "Pan the frontier", note: "Arrow keys work too" },
  { keys: ["Scroll"], label: "Zoom in / out", note: "0.8× to 1.3×" },
  { keys: ["LMB"], label: "Select a unit", note: "Shift-click to add" },
  { keys: ["RMB"], label: "Move & gather", note: "Right-click land or resources" },
  { keys: ["ESC"], label: "Cancel / close", note: "Deselects, stops placing" },
  { keys: ["Space"], label: "Pause the realm", note: "Halt gathering & orders" },
  { keys: ["1", "–", "5"], label: "Choose a building", note: "Then click open ground" },
  { keys: ["V", "R", "C"], label: "Train a unit", note: "Spearman, archer, villager" },
];

/* ------------------------------------------------------------------ */
/* The authored test level: "Frontier Outpost"                         */
/* ------------------------------------------------------------------ */

export const WORLD = { width: 1840, height: 1120 };

export interface BuildingEntity {
  id: string;
  kind: BuildingKind | "keep" | "barracks" | "field";
  name: string;
  x: number;
  y: number;
  scale: number;
  fresh?: boolean;
}

export const START_BUILDINGS: BuildingEntity[] = [
  { id: "keep", kind: "keep", name: "Radiant Keep", x: 300, y: 628, scale: 1.5 },
  { id: "barracks", kind: "barracks", name: "Barracks", x: 486, y: 586, scale: 1.03 },
  { id: "cottage-a", kind: "house", name: "Cottage", x: 620, y: 742, scale: 0.95 },
  { id: "field-a", kind: "field", name: "Sunfield", x: 726, y: 664, scale: 1 },
  { id: "camp-a", kind: "lumber", name: "Old Lumber Yard", x: 168, y: 748, scale: 1 },
];

export interface UnitEntity {
  id: string;
  kind: UnitKind;
  name: string;
  faction: Faction;
  x: number;
  y: number;
  hp: number;
  maxHp: number;
}

export const START_UNITS: UnitEntity[] = [
  { id: "u1", kind: "warden", name: "Warden Eldrin", faction: "player", x: 404, y: 700, hp: 220, maxHp: 220 },
  { id: "u2", kind: "spearman", name: "Spearman", faction: "player", x: 440, y: 706, hp: 140, maxHp: 140 },
  { id: "u3", kind: "spearman", name: "Spearman", faction: "player", x: 400, y: 760, hp: 140, maxHp: 140 },
  { id: "u4", kind: "spearman", name: "Spearman", faction: "player", x: 478, y: 716, hp: 140, maxHp: 140 },
  { id: "u5", kind: "villager", name: "Villager Rowan", faction: "player", x: 520, y: 686, hp: 60, maxHp: 60 },
  { id: "u6", kind: "villager", name: "Villager Isla", faction: "player", x: 566, y: 626, hp: 60, maxHp: 60 },
  { id: "u7", kind: "villager", name: "Villager Fen", faction: "player", x: 470, y: 600, hp: 60, maxHp: 60 },
  { id: "e1", kind: "slime", name: "Mire Slime", faction: "enemy", x: 1440, y: 468, hp: 70, maxHp: 70 },
  { id: "e2", kind: "slime", name: "Mire Slime", faction: "enemy", x: 1494, y: 512, hp: 70, maxHp: 70 },
  { id: "e3", kind: "slime", name: "Mire Slime", faction: "enemy", x: 1408, y: 388, hp: 70, maxHp: 70 },
  { id: "e4", kind: "slime", name: "Mire Slime", faction: "enemy", x: 1530, y: 430, hp: 70, maxHp: 70 },
];

export type NodeKind = "wood" | "stone" | "food";

export interface ResourceNode {
  id: string;
  kind: NodeKind;
  name: string;
  x: number;
  y: number;
  remaining: number;
  total: number;
}

export const RESOURCE_NODES: ResourceNode[] = [
  { id: "n1", kind: "wood", name: "Old Oak Grove", x: 632, y: 336, remaining: 240, total: 240 },
  { id: "n2", kind: "wood", name: "Westwood Thicket", x: 118, y: 430, remaining: 180, total: 180 },
  { id: "n3", kind: "wood", name: "Pine Rise", x: 912, y: 936, remaining: 220, total: 220 },
  { id: "n4", kind: "stone", name: "Grey Outcrop", x: 862, y: 512, remaining: 140, total: 140 },
  { id: "n5", kind: "stone", name: "Sunny Ledger", x: 330, y: 334, remaining: 110, total: 110 },
  { id: "n6", kind: "food", name: "Berry Bramble", x: 862, y: 812, remaining: 120, total: 120 },
];

export const PATH_SEGMENTS = [
  { x: -40, y: 828, w: 760, h: 74, rot: -6 },
  { x: 560, y: 748, w: 560, h: 64, rot: -11 },
  { x: 900, y: 610, w: 520, h: 58, rot: -25 },
  { x: 1200, y: 520, w: 300, h: 54, rot: -8 },
  { x: 340, y: 520, w: 310, h: 46, rot: 9 },
];

export const RIVER_SEGMENTS = [
  { x: 1100, y: -60, w: 190, h: 420, rot: 6 },
  { x: 1130, y: 320, w: 168, h: 330, rot: -7 },
  { x: 1096, y: 600, w: 178, h: 300, rot: 5 },
  { x: 1128, y: 860, w: 154, h: 340, rot: -4 },
];

export const DARK_PATCHES = [
  { x: 150, y: 210, w: 520, h: 320, color: "rgba(31, 92, 74, 0.35)" },
  { x: 780, y: 90, w: 440, h: 300, color: "rgba(31, 92, 74, 0.3)" },
  { x: 1250, y: 620, w: 680, h: 420, color: "rgba(26, 74, 64, 0.36)" },
  { x: 40, y: 780, w: 380, h: 340, color: "rgba(38, 103, 66, 0.28)" },
  { x: 700, y: 860, w: 420, h: 260, color: "rgba(31, 92, 74, 0.24)" },
];

export type PropKind = "oak" | "fir" | "stone" | "mushroom" | "sapling";

export interface WorldProp {
  id: string;
  kind: PropKind;
  x: number;
  y: number;
  scale: number;
}

function mulberry32(seed: number) {
  let a = seed;
  return () => {
    a |= 0;
    a = (a + 0x6d2b79f5) | 0;
    let t = Math.imul(a ^ (a >>> 15), 1 | a);
    t = (t + Math.imul(t ^ (t >>> 7), 61 | t)) ^ t;
    return ((t ^ (t >>> 14)) >>> 0) / 4294967296;
  };
}

function generateProps(): WorldProp[] {
  const rand = mulberry32(0x51_4f_2a);
  const props: WorldProp[] = [];
  const clusters = [
    { x: 20, y: 40, w: 520, h: 380, n: 62, trees: true },
    { x: 560, y: 20, w: 480, h: 280, n: 54, trees: true },
    { x: 860, y: 60, w: 200, h: 400, n: 18, trees: true },
    { x: 1260, y: 40, w: 560, h: 300, n: 46, trees: true },
    { x: 1360, y: 620, w: 470, h: 470, n: 58, trees: true },
    { x: 940, y: 900, w: 360, h: 200, n: 26, trees: true },
    { x: 20, y: 900, w: 400, h: 200, n: 24, trees: true },
    { x: 780, y: 420, w: 180, h: 200, n: 8, trees: false },
  ];
  for (const cluster of clusters) {
    for (let i = 0; i < cluster.n; i += 1) {
      const x = cluster.x + rand() * cluster.w;
      const y = cluster.y + rand() * cluster.h;
      // Keep the settlement clearing and paths readable.
      if (x > 100 && x < 820 && y > 300 && y < 840) continue;
      if (x > 1040 && x < 1290) continue;
      const roll = rand();
      let kind: PropKind = "oak";
      if (cluster.trees) {
        kind = roll > 0.62 ? "fir" : roll > 0.12 ? "oak" : roll > 0.06 ? "mushroom" : "sapling";
      } else {
        kind = roll > 0.5 ? "stone" : roll > 0.28 ? "mushroom" : "sapling";
      }
      props.push({
        id: `p-${cluster.n}-${i}-${Math.round(x)}`,
        kind,
        x,
        y,
        scale: 0.68 + rand() * 0.62,
      });
    }
  }
  return props;
}

export const WORLD_PROPS = generateProps();

export const FLOWERS = (() => {
  const rand = mulberry32(4471);
  return Array.from({ length: 120 }, (_, i) => ({
    id: `f-${i}`,
    x: 40 + rand() * (WORLD.width - 80),
    y: 40 + rand() * (WORLD.height - 80),
    color: ["#fee761", "#fff6d8", "#f3a6c8", "#e4e9ff"][Math.floor(rand() * 4)],
    size: rand() > 0.55 ? 3 : 2,
  }));
})();

export const MINIMAP = {
  trees: WORLD_PROPS.filter((p) => p.kind === "oak" || p.kind === "fir").slice(0, 200),
};
