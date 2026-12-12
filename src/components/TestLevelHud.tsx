import type { ReactNode } from "react";
import {
  BUILDINGS,
  CONTROLS,
  RESEARCH,
  UNITS,
  WORLD,
  type BuildingEntity,
  type BuildingKind,
  type Cost,
  type ResourceNode,
  type Resources,
  type UnitEntity,
  type UnitKind,
} from "../game/data";
import { sfx } from "../utils/sound";
import {
  IconAxe,
  IconBook,
  IconChevron,
  IconClose,
  IconCoin,
  IconCompass,
  IconCrown,
  IconGrid,
  IconHammer,
  IconHome,
  IconInfo,
  IconMap,
  IconPause,
  IconPlay,
  IconShield,
  IconSound,
  IconSoundOff,
  IconSparkles,
  IconStone,
  IconSun,
  IconSwords,
  IconUsers,
  IconWheat,
} from "./PixelIcons";
import { BuildingVisual, UnitVisual, WardenPortrait } from "./PixelSprite";

export type DockTab = "build" | "train" | "army" | "research" | "guide";

export const RESOURCE_ICONS = {
  wood: IconAxe,
  stone: IconStone,
  food: IconWheat,
  gold: IconCoin,
  pop: IconUsers,
} as const;

const RESOURCE_TINT = {
  wood: "#d39a5b",
  stone: "#c3cad9",
  food: "#cede7b",
  gold: "#feae34",
  pop: "#9ed0e8",
} as const;

export function formatTime(totalSeconds: number) {
  const m = Math.floor(totalSeconds / 60)
    .toString()
    .padStart(2, "0");
  const s = Math.floor(totalSeconds % 60)
    .toString()
    .padStart(2, "0");
  return `${m}:${s}`;
}

/* ------------------------------------------------------------------ */
/* Top bar                                                             */
/* ------------------------------------------------------------------ */

export function GameTopBar({
  resources,
  popCap,
  time,
  paused,
  soundOn,
  onPause,
  onToggleSound,
  onGuide,
  onMenu,
}: {
  resources: Resources;
  popCap: number;
  time: number;
  paused: boolean;
  soundOn: boolean;
  onPause: () => void;
  onToggleSound: () => void;
  onGuide: () => void;
  onMenu: () => void;
}) {
  const entries: { key: keyof typeof RESOURCE_ICONS; value: string }[] = [
    { key: "wood", value: String(resources.wood) },
    { key: "stone", value: String(resources.stone) },
    { key: "food", value: String(resources.food) },
    { key: "gold", value: String(resources.gold) },
    { key: "pop", value: `${resources.pop}/${popCap}` },
  ];

  return (
    <div className="pointer-events-none absolute inset-x-0 top-0 z-40 flex items-start gap-1.5 p-1.5 sm:gap-2 sm:p-2.5">
      <div className="hud-panel pointer-events-auto flex shrink-0 items-center gap-1.5 p-1 pr-2.5">
        <button
          onClick={() => {
            sfx.click();
            onMenu();
          }}
          className="hud-slot flex h-9 w-9 items-center justify-center text-gold transition-colors hover:text-cream"
          title="Return to main menu"
          aria-label="Return to main menu"
        >
          <IconHome size={17} />
        </button>
        <div className="hidden pl-1.5 leading-none sm:block">
          <div className="font-pixel text-[9px] uppercase tracking-[0.12em] text-cream">
            Sunlit Meadowlands
          </div>
          <div className="mt-1.5 flex items-center gap-1.5">
            <span className="h-1 w-1 bg-meadow" />
            <span className="font-pixel text-[7px] uppercase tracking-[0.14em] text-white/40">
              Frontier Outpost · Test
            </span>
          </div>
        </div>
      </div>

      <div className="hud-panel pointer-events-auto flex min-w-0 flex-1 items-center justify-between gap-1 overflow-x-auto px-1.5 py-1 no-scrollbar">
        <div className="flex items-center gap-0.5 sm:gap-2">
          {entries.map((entry) => {
            const Icon = RESOURCE_ICONS[entry.key];
            const label = entry.key === "pop" ? "Population" : entry.key;
            return (
              <div
                key={entry.key}
                className="flex shrink-0 items-center gap-1.5 px-1 sm:border-r sm:border-white/10 sm:px-2 sm:last:border-0"
                title={label}
                aria-label={`${label}: ${entry.value}`}
              >
                <Icon size={13} style={{ color: RESOURCE_TINT[entry.key] }} />
                <span className="font-pixel text-[9px] text-white/85 sm:text-[10px]">
                  {entry.value}
                </span>
              </div>
            );
          })}
        </div>
        <div className="flex shrink-0 items-center gap-1.5 pr-1">
          <span className="hidden items-center gap-1.5 border border-white/10 bg-ink/40 px-1.5 py-1 font-pixel text-[8px] text-white/45 sm:flex">
            <span className="h-1 w-1 bg-gold" /> {formatTime(time)}
          </span>
          <button
            onClick={() => {
              sfx.click();
              onPause();
            }}
            className={`hud-slot flex h-8 w-8 items-center justify-center transition-colors ${
              paused ? "text-meadow" : "text-white/70 hover:text-cream"
            }`}
            title={paused ? "Resume (Space)" : "Pause (Space)"}
            aria-label={paused ? "Resume the level" : "Pause the level"}
          >
            <IconPause size={13} />
          </button>
          <button
            onClick={onToggleSound}
            className="hud-slot hidden h-8 w-8 items-center justify-center text-white/60 transition-colors hover:text-cream sm:flex"
            title="Toggle sound"
            aria-label="Toggle sound"
          >
            {soundOn ? <IconSound size={14} /> : <IconSoundOff size={14} />}
          </button>
          <button
            onClick={() => {
              sfx.click();
              onGuide();
            }}
            className="hud-slot flex h-8 w-8 items-center justify-center text-white/60 transition-colors hover:text-cream"
            title="Field guide and controls"
            aria-label="Field guide"
          >
            <IconBook size={14} />
          </button>
        </div>
      </div>
    </div>
  );
}

/* ------------------------------------------------------------------ */
/* Objectives                                                          */
/* ------------------------------------------------------------------ */

export interface Objective {
  id: string;
  label: string;
  detail: string;
  done: boolean;
}

export function ObjectivePanel({
  objectives,
  waveIn,
  onGuide,
}: {
  objectives: Objective[];
  waveIn: number;
  onGuide: () => void;
}) {
  const done = objectives.filter((o) => o.done).length;
  const pct = Math.round((done / objectives.length) * 100);

  return (
    <div className="pointer-events-auto absolute left-1.5 top-[54px] z-30 hidden w-[236px] sm:left-2.5 sm:top-[66px] sm:block sm:w-[250px]">
      <div className="hud-panel pixel-checker overflow-hidden">
        <div className="flex items-center justify-between border-b border-ink/70 bg-[#1d2339] px-2.5 py-2">
          <div className="flex items-center gap-1.5">
            <IconCompass size={13} className="text-gold" />
            <span className="font-pixel text-[8px] uppercase tracking-[0.14em] text-cream">
              Objectives
            </span>
          </div>
          <span className="font-pixel text-[8px] text-white/45">
            {done}/{objectives.length}
          </span>
        </div>
        <div className="px-2.5 py-2">
          <div className="h-1.5 w-full border border-ink bg-black/40">
            <div
              className="h-full bg-[linear-gradient(90deg,#63c74d,#fee761)] transition-[width] duration-500"
              style={{ width: `${pct}%` }}
            />
          </div>
          <ul className="mt-2 space-y-1.5">
            {objectives.map((objective) => (
              <li
                key={objective.id}
                className={`flex items-start gap-2 ${objective.done ? "opacity-70" : ""}`}
              >
                <span
                  className={`mt-0.5 flex h-3 w-3 shrink-0 items-center justify-center border ${
                    objective.done
                      ? "border-meadow/70 bg-meadow/25 text-[#b9f39b]"
                      : "border-white/20 bg-white/[0.04] text-white/20"
                  }`}
                >
                  {objective.done ? (
                    <svg viewBox="0 0 10 10" width="7" height="7" fill="none" stroke="currentColor" strokeWidth="2">
                      <path d="M1 5l2.5 2.5L9 1.5" />
                    </svg>
                  ) : null}
                </span>
                <div className="min-w-0">
                  <div
                    className={`text-[11px] leading-tight ${
                      objective.done ? "text-white/45 line-through decoration-white/25" : "text-white/80"
                    }`}
                  >
                    {objective.label}
                  </div>
                  <div className="mt-0.5 hidden text-[9px] leading-tight text-white/30 sm:block">
                    {objective.detail}
                  </div>
                </div>
              </li>
            ))}
          </ul>
        </div>
        <div className="flex items-center justify-between border-t border-ink/70 bg-[#1a2034] px-2.5 py-1.5">
          <span className="flex items-center gap-1.5 font-pixel text-[7px] uppercase tracking-[0.08em] text-white/35">
            <IconSwords size={10} className="text-ember/80" />
            Dread scouts in {formatTime(waveIn)}
          </span>
          <button
            onClick={onGuide}
            className="font-pixel text-[7px] uppercase tracking-[0.08em] text-gold/70 transition-colors hover:text-cream"
          >
            Guide
          </button>
        </div>
      </div>
    </div>
  );
}

/* ------------------------------------------------------------------ */
/* Minimap                                                             */
/* ------------------------------------------------------------------ */

export function MinimapPanel({
  camera,
  viewport,
  zoom,
  units,
  buildings,
  nodes,
  onJump,
  onZoom,
  onCenterKeep,
}: {
  camera: { x: number; y: number };
  viewport: { w: number; h: number };
  zoom: number;
  units: UnitEntity[];
  buildings: BuildingEntity[];
  nodes: ResourceNode[];
  onJump: (x: number, y: number) => void;
  onZoom: (delta: number) => void;
  onCenterKeep: () => void;
}) {
  const viewW = Math.min(100, (viewport.w / zoom / WORLD.width) * 100);
  const viewH = Math.min(100, (viewport.h / zoom / WORLD.height) * 100);
  const viewX = Math.min(100 - viewW, (camera.x / WORLD.width) * 100);
  const viewY = Math.min(100 - viewH, (camera.y / WORLD.height) * 100);

  return (
    <div className="hud-panel pointer-events-auto w-[198px] p-1.5">
      <div className="mb-1.5 flex items-center justify-between px-0.5">
        <div className="flex items-center gap-1.5">
          <IconMap size={11} className="text-gold" />
          <span className="font-pixel text-[7px] uppercase tracking-[0.12em] text-white/55">
            Realm map
          </span>
        </div>
        <span className="flex items-center gap-1 font-pixel text-[7px] text-meadow/80">
          <IconSun size={9} /> Day
        </span>
      </div>
      <div
        role="button"
        tabIndex={0}
        aria-label="Jump the camera on the realm map"
        onClick={(event) => {
          const rect = event.currentTarget.getBoundingClientRect();
          const px = (event.clientX - rect.left) / rect.width;
          const py = (event.clientY - rect.top) / rect.height;
          onJump(px * WORLD.width, py * WORLD.height);
        }}
        onKeyDown={(event) => {
          if (event.key === "Enter") onCenterKeep();
        }}
        className="relative h-[108px] w-full cursor-crosshair overflow-hidden border-2 border-ink bg-[#4a8143] shadow-[inset_0_0_0_2px_rgba(255,255,255,0.08)]"
      >
        <div className="absolute inset-0 meadow-ground opacity-80" />
        <div className="absolute inset-0 bg-[radial-gradient(circle_at_18%_52%,rgba(29,51,38,0.65),transparent_38%),radial-gradient(circle_at_80%_30%,rgba(29,51,38,0.6),transparent_42%),radial-gradient(circle_at_88%_82%,rgba(29,51,38,0.62),transparent_40%)]" />
        <div className="absolute inset-y-0 left-[60%] w-[8%] rotate-[4deg] bg-[#5aa9c4]" />
        <div className="absolute left-0 top-[63%] h-[7%] w-[72%] -rotate-[8deg] bg-[#c4a066]" />
        {nodes.map((node) => (
          <span
            key={node.id}
            className="absolute h-1 w-1"
            style={{
              left: `${(node.x / WORLD.width) * 100}%`,
              top: `${(node.y / WORLD.height) * 100}%`,
              background: node.kind === "wood" ? "#2f6b34" : node.kind === "stone" ? "#c3cad9" : "#e07a88",
            }}
          />
        ))}
        {buildings.map((building) => (
          <span
            key={building.id}
            className="absolute h-1.5 w-1.5 border border-ink bg-cream"
            style={{
              left: `${(building.x / WORLD.width) * 100}%`,
              top: `${(building.y / WORLD.height) * 100}%`,
            }}
          />
        ))}
        {units.map((unit) => (
          <span
            key={unit.id}
            className="absolute h-1 w-1"
            style={{
              left: `${(unit.x / WORLD.width) * 100}%`,
              top: `${(unit.y / WORLD.height) * 100}%`,
              background: unit.faction === "enemy" ? "#e43b44" : "#f2f7c8",
            }}
          />
        ))}
        <span
          className="pointer-events-none absolute border border-cream/90 shadow-[0_0_0_1px_rgba(24,20,37,0.7)]"
          style={{
            left: `${viewX}%`,
            top: `${viewY}%`,
            width: `${viewW}%`,
            height: `${viewH}%`,
          }}
        />
      </div>
      <div className="mt-1.5 flex items-center justify-between">
        <button
          onClick={onCenterKeep}
          className="hud-slot flex items-center gap-1 px-1.5 py-1 font-pixel text-[7px] uppercase tracking-[0.06em] text-white/50 hover:text-cream"
        >
          <IconCrown size={9} /> Keep
        </button>
        <div className="flex gap-1">
          <button
            onClick={() => onZoom(-0.1)}
            className="hud-slot flex h-5 w-5 items-center justify-center text-white/60 hover:text-cream"
            aria-label="Zoom out"
          >
            −
          </button>
          <button
            onClick={() => onZoom(0.1)}
            className="hud-slot flex h-5 w-5 items-center justify-center text-white/60 hover:text-cream"
            aria-label="Zoom in"
          >
            +
          </button>
        </div>
      </div>
    </div>
  );
}

/* ------------------------------------------------------------------ */
/* Company / selection panel                                           */
/* ------------------------------------------------------------------ */

export function CompanyPanel({
  selected,
  onDeselect,
  onSelectAll,
  onHold,
  orderMode,
  onToggleOrderMode,
}: {
  selected: UnitEntity[];
  onDeselect: () => void;
  onSelectAll: () => void;
  onHold: () => void;
  orderMode: boolean;
  onToggleOrderMode: () => void;
}) {
  const lead = selected[0];
  const avgHp = selected.length
    ? Math.round((selected.reduce((sum, u) => sum + u.hp / u.maxHp, 0) / selected.length) * 100)
    : 0;

  if (!selected.length) {
    return (
      <div className="hud-panel pointer-events-auto flex items-center gap-2.5 p-2.5">
        <div className="hud-slot flex h-12 w-12 shrink-0 items-center justify-center text-white/25">
          <IconCrown size={22} />
        </div>
        <div className="min-w-0">
          <div className="font-pixel text-[8px] uppercase tracking-[0.12em] text-white/40">
            No company selected
          </div>
          <p className="mt-1 text-[10px] leading-tight text-white/30">
            Click a villager or spearman to give orders.
          </p>
          <button
            onClick={onSelectAll}
            className="mt-1 font-pixel text-[7px] uppercase tracking-[0.08em] text-gold/75 hover:text-cream"
          >
            Select all · F
          </button>
        </div>
      </div>
    );
  }

  return (
    <div className="hud-panel pointer-events-auto overflow-hidden">
      <div className="flex items-center justify-between border-b border-ink/70 bg-[#1d2339] px-2 py-1.5">
        <span className="font-pixel text-[7px] uppercase tracking-[0.14em] text-white/45">
          {selected.length > 1 ? `Company · ${selected.length}` : "Selected"}
        </span>
        <button
          onClick={onDeselect}
          className="text-white/35 hover:text-cream"
          aria-label="Deselect units"
        >
          <IconClose size={11} />
        </button>
      </div>
      <div className="flex items-center gap-2 p-2">
        <div className="relative flex h-14 w-14 shrink-0 items-center justify-center overflow-hidden border-2 border-ink bg-[radial-gradient(circle_at_50%_30%,#43587b,#212a42)]">
          {lead.kind === "warden" ? (
            <WardenPortrait size={54} />
          ) : (
            <div className="flex h-full items-end justify-center pb-1">
              <UnitVisual kind={lead.kind} scale={lead.kind === "villager" ? 1.15 : 1.15} />
            </div>
          )}
          {selected.length > 1 ? (
            <span className="absolute bottom-0 right-0 border-t border-l border-ink bg-gold px-1 font-pixel text-[8px] text-ink">
              ×{selected.length}
            </span>
          ) : null}
        </div>
        <div className="min-w-0 flex-1">
          <div className="truncate font-pixel text-[9px] uppercase tracking-[0.04em] text-cream">
            {selected.length > 1 ? `${lead.name.split(" ")[0]} & company` : lead.name}
          </div>
          <div className="mt-1 flex items-center gap-1.5">
            <span className="font-pixel text-[7px] text-white/35">HP</span>
            <span className="h-1.5 flex-1 border border-ink bg-black/40">
              <span
                className="block h-full bg-[linear-gradient(90deg,#63c74d,#b8e56a)]"
                style={{ width: `${avgHp}%` }}
              />
            </span>
            <span className="font-pixel text-[7px] text-white/45">{avgHp}%</span>
          </div>
          <div className="mt-1.5 flex flex-wrap gap-1">
            <button
              onClick={onHold}
              className="hud-slot px-1.5 py-0.5 font-pixel text-[7px] uppercase tracking-[0.06em] text-white/55 hover:text-cream"
            >
              Hold
            </button>
            <button
              onClick={onToggleOrderMode}
              className={`${orderMode ? "hud-slot-active" : "hud-slot"} px-1.5 py-0.5 font-pixel text-[7px] uppercase tracking-[0.06em]`}
            >
              {orderMode ? "Tap to move" : "Move mode"}
            </button>
            <button
              onClick={onSelectAll}
              className="hud-slot px-1.5 py-0.5 font-pixel text-[7px] uppercase tracking-[0.06em] text-white/55 hover:text-cream"
            >
              All
            </button>
          </div>
        </div>
      </div>
      {orderMode ? (
        <div className="border-t border-gold/30 bg-gold/10 px-2 py-1 font-pixel text-[7px] uppercase tracking-[0.06em] text-cream/80">
          Tap the ground to issue a move order
        </div>
      ) : null}
    </div>
  );
}

/* ------------------------------------------------------------------ */
/* Command dock                                                        */
/* ------------------------------------------------------------------ */

function CostRow({ cost }: { cost: Cost }) {
  const entries = Object.entries(cost).filter(([, v]) => typeof v === "number" && v > 0) as [
    keyof typeof RESOURCE_ICONS,
    number,
  ][];
  return (
    <div className="flex flex-wrap items-center gap-1">
      {entries.map(([key, value]) => {
        const Icon = RESOURCE_ICONS[key] ?? IconCoin;
        return (
          <span key={key} className="flex items-center gap-0.5" title={key}>
            <Icon size={8} style={{ color: RESOURCE_TINT[key] }} />
            <span className="font-pixel text-[7px] text-white/55">{value}</span>
          </span>
        );
      })}
    </div>
  );
}

const DOCK_TABS: { id: DockTab; label: string; icon: typeof IconHammer; key: string }[] = [
  { id: "build", label: "Build", icon: IconHammer, key: "1-5" },
  { id: "train", label: "Company", icon: IconShield, key: "V/R/C" },
  { id: "army", label: "Army", icon: IconSwords, key: "F" },
  { id: "research", label: "Research", icon: IconSparkles, key: "T" },
  { id: "guide", label: "Guide", icon: IconBook, key: "G" },
];

export function PlayerDock({
  tab,
  onTab,
  resources,
  canAfford,
  placing,
  onPlace,
  onTrain,
  onResearch,
  researched,
  army,
  selectedIds,
  onSelectAll,
  onClearSelection,
  onHold,
  onGuide,
  trainLimit,
}: {
  tab: DockTab;
  onTab: (tab: DockTab) => void;
  resources: Resources;
  canAfford: (cost: Cost) => boolean;
  placing: string | null;
  onPlace: (id: BuildingKind) => void;
  onTrain: (id: UnitKind) => void;
  onResearch: (id: string) => void;
  researched: string[];
  army: UnitEntity[];
  selectedIds: string[];
  onSelectAll: () => void;
  onClearSelection: () => void;
  onHold: () => void;
  onGuide: () => void;
  trainLimit: number;
}) {
  return (
    <div className="hud-panel pointer-events-auto flex w-full flex-col overflow-hidden">
      <div className="flex items-stretch justify-between gap-1 border-b border-ink bg-[#1c2237] p-1">
        <div className="flex min-w-0 items-center gap-1 overflow-x-auto no-scrollbar" role="tablist" aria-label="Command tabs">
          {DOCK_TABS.map((entry) => {
            const Icon = entry.icon;
            const active = tab === entry.id;
            return (
              <button
                key={entry.id}
                role="tab"
                aria-selected={active}
                onClick={() => {
                  sfx.click();
                  onTab(entry.id);
                }}
                className={`flex shrink-0 items-center gap-1.5 border-2 px-2 py-1.5 font-pixel text-[7px] uppercase tracking-[0.04em] transition-colors sm:px-2.5 sm:text-[8px] ${
                  active
                    ? "border-gold/60 bg-gold/15 text-cream"
                    : "border-transparent text-white/45 hover:border-white/10 hover:bg-white/[0.04] hover:text-white/75"
                }`}
              >
                <Icon size={11} className={active ? "text-gold" : ""} />
                <span className="hidden xs:inline sm:inline">{entry.label}</span>
                <kbd className="ml-0.5 hidden border border-white/10 px-0.5 font-pixel text-[6px] text-white/30 lg:inline">
                  {entry.key}
                </kbd>
              </button>
            );
          })}
        </div>
        <div className="hidden shrink-0 items-center gap-2 px-2 lg:flex">
          <span className="font-pixel text-[7px] uppercase tracking-[0.08em] text-white/30">
            {placing ? "Click ground to place" : `${selectedIds.length} selected`}
          </span>
          {placing ? (
            <button
              onClick={onClearSelection}
              className="flex items-center gap-1 border border-ember/40 bg-ember/10 px-1.5 py-1 font-pixel text-[7px] uppercase text-[#ffb3b6] hover:bg-ember/20"
            >
              <IconClose size={9} /> Cancel
            </button>
          ) : null}
        </div>
      </div>

      <div className="min-h-[94px] flex-1 overflow-x-auto px-1.5 py-1.5 no-scrollbar sm:min-h-[104px]">
        {tab === "build" ? (
          <div className="flex h-full items-stretch gap-1.5">
            {BUILDINGS.map((def, i) => {
              const affordable = canAfford(def.cost);
              const active = placing === def.id;
              return (
                <button
                  key={def.id}
                  onClick={() => {
                    sfx.click();
                    onPlace(def.id);
                  }}
                  onMouseEnter={() => sfx.hover()}
                  className={`group relative flex w-[96px] shrink-0 flex-col items-stretch justify-between overflow-hidden border-2 p-1.5 text-left transition-all sm:w-[108px] ${
                    active
                      ? "border-gold bg-[linear-gradient(180deg,#4c4a45,#332f3b)] shadow-[inset_0_0_0_2px_rgba(254,231,97,0.35)]"
                      : "border-ink bg-[linear-gradient(180deg,#313a5e,#242b45)] hover:-translate-y-0.5 hover:border-gold/60"
                  } ${!affordable ? "opacity-60" : ""}`}
                  title={`${def.name} — ${def.desc}`}
                  data-hotkey={def.hotkey}
                >
                  <span className="absolute left-1 top-1 flex h-3.5 min-w-3.5 items-center justify-center border border-white/20 bg-ink/70 px-0.5 font-pixel text-[7px] text-gold/80">
                    {def.hotkey}
                  </span>
                  <span className="flex h-10 items-center justify-center">
                    <BuildingVisual kind={def.id} scale={0.36} />
                  </span>
                  <span className="mt-0.5">
                    <span className="block truncate font-pixel text-[7.5px] uppercase tracking-[0.02em] text-cream/90">
                      {def.name}
                    </span>
                    <span className="mt-1 flex items-center justify-between gap-1">
                      <CostRow cost={def.cost} />
                      <span className="font-pixel text-[6px] text-meadow/80">+{def.yield.replace("+", "")}</span>
                    </span>
                  </span>
                  {!affordable ? (
                    <span className="absolute inset-x-0 bottom-0 bg-ember/85 py-0.5 text-center font-pixel text-[6px] uppercase tracking-[0.1em] text-white">
                      Need more
                    </span>
                  ) : null}
                  <span className="pointer-events-none absolute right-0.5 top-0.5 font-pixel text-[6px] text-white/20">
                    {String(i + 1).padStart(2, "0")}
                  </span>
                </button>
              );
            })}
            <div className="hidden w-[130px] shrink-0 flex-col justify-center gap-1 border border-dashed border-white/10 p-2 xl:flex">
              <span className="font-pixel text-[7px] uppercase tracking-[0.08em] text-gold/70">
                How to build
              </span>
              <p className="text-[9px] leading-snug text-white/35">
                Pick a building, then click open grass near your frontier.
              </p>
              <span className="flex items-center gap-1 font-pixel text-[6px] uppercase text-white/25">
                <IconGrid size={8} /> road-free ground works best
              </span>
            </div>
          </div>
        ) : null}

        {tab === "train" ? (
          <div className="flex h-full items-stretch gap-1.5">
            {UNITS.map((def) => {
              const affordable = canAfford(def.cost);
              const atLimit =
                def.limit !== undefined &&
                army.filter((unit) => unit.kind === def.id).length >= def.limit;
              const disabled = !affordable || atLimit;
              return (
                <button
                  key={def.id}
                  onClick={() => {
                    sfx.click();
                    onTrain(def.id);
                  }}
                  onMouseEnter={() => sfx.hover()}
                  className={`group relative flex w-[96px] shrink-0 flex-col items-stretch justify-between overflow-hidden border-2 border-ink bg-[linear-gradient(180deg,#313a5e,#242b45)] p-1.5 text-left transition-all hover:-translate-y-0.5 hover:border-gold/60 sm:w-[112px] ${
                    disabled ? "opacity-60" : ""
                  }`}
                  title={`${def.name} — ${def.desc}`}
                >
                  <span className="absolute left-1 top-1 flex h-3.5 min-w-3.5 items-center justify-center border border-white/20 bg-ink/70 px-0.5 font-pixel text-[7px] text-gold/80">
                    {def.hotkey}
                  </span>
                  <span className="flex h-10 items-end justify-center overflow-hidden pb-0.5">
                    <UnitVisual kind={def.id} scale={def.id === "villager" ? 0.9 : 0.8} />
                  </span>
                  <span>
                    <span className="block truncate font-pixel text-[7.5px] uppercase tracking-[0.02em] text-cream/90">
                      {def.name}
                    </span>
                    <span className="mt-1 flex items-center justify-between">
                      <CostRow cost={def.cost} />
                      <span className="font-pixel text-[6px] text-white/25">
                        {def.limit ? "UNIQUE" : `POP ${resources.pop}/${trainLimit}`}
                      </span>
                    </span>
                  </span>
                  {atLimit ? (
                    <span className="absolute inset-x-0 bottom-0 bg-ink/90 py-0.5 text-center font-pixel text-[6px] uppercase tracking-[0.1em] text-white/55">
                      Already joined
                    </span>
                  ) : null}
                </button>
              );
            })}
            <div className="hidden w-[130px] shrink-0 flex-col justify-center gap-1 border border-dashed border-white/10 p-2 xl:flex">
              <span className="font-pixel text-[7px] uppercase tracking-[0.08em] text-gold/70">
                Company limits
              </span>
              <p className="text-[9px] leading-snug text-white/35">
                New recruits muster at the Keep. Cottages add four beds each.
              </p>
              <span className="font-pixel text-[6px] uppercase text-white/25">
                beds {resources.pop}/{trainLimit}
              </span>
            </div>
          </div>
        ) : null}

        {tab === "army" ? (
          <div className="flex h-full flex-col gap-1.5">
            <div className="flex items-center gap-1.5">
              <button
                onClick={() => {
                  sfx.select();
                  onSelectAll();
                }}
                className="hud-slot-active px-2 py-1 font-pixel text-[7px] uppercase tracking-[0.06em]"
              >
                Select all · F
              </button>
              <button
                onClick={onHold}
                className="hud-slot px-2 py-1 font-pixel text-[7px] uppercase tracking-[0.06em] text-white/60 hover:text-cream"
              >
                Hold position · H
              </button>
              <button
                onClick={onClearSelection}
                className="hud-slot px-2 py-1 font-pixel text-[7px] uppercase tracking-[0.06em] text-white/60 hover:text-cream"
              >
                Clear
              </button>
              <span className="ml-auto hidden font-pixel text-[7px] uppercase tracking-[0.08em] text-gold/60 sm:block">
                {army.length} in the company
              </span>
            </div>
            <div className="flex flex-1 gap-1.5 overflow-x-auto pb-0.5 no-scrollbar">
              {army.map((unit) => (
                <div
                  key={unit.id}
                  className={`flex w-[92px] shrink-0 flex-col justify-between border-2 p-1 ${
                    selectedIds.includes(unit.id)
                      ? "border-gold/70 bg-gold/10"
                      : "border-ink bg-[#2a3352]"
                  }`}
                >
                  <div className="flex items-center gap-1">
                    <span className="flex h-5 w-5 items-center justify-center overflow-hidden border border-ink bg-[#1b2135]">
                      <UnitVisual kind={unit.kind} scale={0.3} />
                    </span>
                    <span className="truncate font-pixel text-[6.5px] uppercase tracking-[0.02em] text-white/70">
                      {unit.name}
                    </span>
                  </div>
                  <div className="mt-1 h-1 border border-ink bg-black/40">
                    <div
                      className="h-full bg-meadow"
                      style={{ width: `${Math.round((unit.hp / unit.maxHp) * 100)}%` }}
                    />
                  </div>
                </div>
              ))}
              {!army.length ? (
                <div className="flex items-center justify-center px-3 font-pixel text-[8px] uppercase tracking-[0.08em] text-white/30">
                  Recruit your first soldier in the Company tab
                </div>
              ) : null}
            </div>
          </div>
        ) : null}

        {tab === "research" ? (
          <div className="flex h-full items-stretch gap-1.5">
            {RESEARCH.map((tech) => {
              const done = researched.includes(tech.id);
              const affordable = canAfford(tech.cost);
              return (
                <button
                  key={tech.id}
                  onClick={() => {
                    sfx.click();
                    onResearch(tech.id);
                  }}
                  disabled={done}
                  className={`group relative flex w-[118px] shrink-0 flex-col justify-between overflow-hidden border-2 p-1.5 text-left transition-all sm:w-[132px] ${
                    done
                      ? "border-meadow/40 bg-meadow/10"
                      : "border-ink bg-[linear-gradient(180deg,#313a5e,#242b45)] hover:-translate-y-0.5 hover:border-gold/60"
                  } ${!affordable && !done ? "opacity-60" : ""}`}
                  title={tech.desc}
                >
                  <span className="flex items-center gap-1">
                    <IconSparkles
                      size={11}
                      className={done ? "text-[#a9e88b]" : "text-gold/80"}
                    />
                    <span className="font-pixel text-[7px] uppercase tracking-[0.04em] text-cream/85">
                      {tech.name}
                    </span>
                  </span>
                  <p className="mt-1 text-[8.5px] leading-snug text-white/40">{tech.desc}</p>
                  <span className="mt-1 flex items-center justify-between">
                    <CostRow cost={tech.cost} />
                    <span className={`font-pixel text-[6px] uppercase ${done ? "text-meadow" : "text-white/30"}`}>
                      {done ? "Researched" : tech.duration}
                    </span>
                  </span>
                </button>
              );
            })}
          </div>
        ) : null}

        {tab === "guide" ? (
          <div className="flex h-full items-center gap-3 px-1.5">
            <div className="hidden h-full w-[150px] shrink-0 flex-col justify-center gap-1.5 border border-gold/20 bg-gold/[0.05] p-2 sm:flex">
              <span className="font-pixel text-[7px] uppercase tracking-[0.1em] text-cream">
                Warden&apos;s note
              </span>
              <p className="text-[9px] leading-snug text-white/45">
                Select villagers with a click, then right-click a resource to gather.
                Build near the Keep so everyone stays close.
              </p>
              <button
                onClick={onGuide}
                className="mt-auto flex items-center gap-1 font-pixel text-[6px] uppercase text-gold/70 hover:text-cream"
              >
                Full field guide <IconChevron size={8} />
              </button>
            </div>
            <div className="grid min-w-0 flex-1 grid-cols-2 gap-x-3 gap-y-1.5">
              {CONTROLS.slice(0, 8).map((control) => (
                <div key={control.label} className="flex items-center gap-1.5">
                  <span className="flex shrink-0 gap-0.5">
                    {control.keys.slice(0, 2).map((key) => (
                      <kbd
                        key={key}
                        className="border border-white/15 bg-white/[0.05] px-1 py-0.5 font-pixel text-[6px] text-white/60"
                      >
                        {key}
                      </kbd>
                    ))}
                  </span>
                  <span className="truncate text-[9px] text-white/45">{control.label}</span>
                </div>
              ))}
            </div>
          </div>
        ) : null}
      </div>
    </div>
  );
}

/* ------------------------------------------------------------------ */
/* Population strip                                                    */
/* ------------------------------------------------------------------ */

export function PopulationPanel({ resources, popCap }: { resources: Resources; popCap: number }) {
  const happiness = Math.max(68, Math.min(96, 96 - Math.round((resources.pop / Math.max(1, popCap)) * 20)));
  return (
    <div className="hud-panel pointer-events-auto flex flex-col gap-1.5 p-2">
      <div className="flex items-center justify-between">
        <div className="flex items-center gap-1.5">
          <IconSun size={12} className="text-gold" />
          <span className="font-pixel text-[7px] uppercase tracking-[0.12em] text-white/50">
            Happy settlement
          </span>
        </div>
        <span className="font-pixel text-[8px] text-cream">{happiness}%</span>
      </div>
      <div className="h-1.5 w-full border border-ink bg-black/40">
        <div
          className="h-full bg-[linear-gradient(90deg,#63c74d,#fee761)]"
          style={{ width: `${happiness}%` }}
        />
      </div>
      <div className="flex items-center justify-between font-pixel text-[7px] uppercase tracking-[0.06em] text-white/35">
        <span>Beds {resources.pop}/{popCap}</span>
        <span>Gold flow +3</span>
      </div>
    </div>
  );
}

/* ------------------------------------------------------------------ */
/* Overlays                                                            */
/* ------------------------------------------------------------------ */

export function PauseOverlay({
  elapsed,
  built,
  army,
  soundOn,
  onToggleSound,
  onResume,
  onRestart,
  onExit,
  onGuide,
}: {
  elapsed: number;
  built: number;
  army: number;
  soundOn: boolean;
  onToggleSound: () => void;
  onResume: () => void;
  onRestart: () => void;
  onExit: () => void;
  onGuide: () => void;
}) {
  return (
    <div className="fixed inset-0 z-[60] flex items-center justify-center bg-[rgba(10,8,18,0.78)] p-4 backdrop-blur-[3px]">
      <div className="anim-pop pixel-panel w-full max-w-[440px] overflow-hidden rounded-[3px]">
        <div className="border-b-2 border-ink bg-[linear-gradient(180deg,#313a5e,#242b46)] px-4 py-4 text-center">
          <div className="mx-auto flex h-11 w-11 items-center justify-center border-2 border-ink bg-gold text-ink">
            <IconPause size={18} />
          </div>
          <h2 className="mt-2.5 font-display text-[32px] leading-none text-cream">Realm paused</h2>
          <p className="mt-1 font-pixel text-[8px] uppercase tracking-[0.16em] text-white/40">
            Sunlit Meadowlands · Frontier Outpost
          </p>
        </div>
        <div className="grid grid-cols-3 gap-2 border-b border-ink px-4 py-3">
          {[
            { k: "Elapsed", v: formatTime(elapsed) },
            { k: "Buildings", v: String(built) },
            { k: "Company", v: String(army) },
          ].map((stat) => (
            <div key={stat.k} className="border border-white/10 bg-ink/40 px-2 py-1.5 text-center">
              <div className="font-pixel text-[7px] uppercase tracking-[0.12em] text-white/35">
                {stat.k}
              </div>
              <div className="mt-1 font-pixel text-[13px] text-cream">{stat.v}</div>
            </div>
          ))}
        </div>
        <div className="space-y-2 p-4">
          <button
            onClick={onResume}
            className="pixel-btn btn-gold flex w-full items-center justify-center gap-2 rounded-[2px] px-4 py-2.5 font-pixel text-[10px] uppercase tracking-[0.1em]"
          >
            <IconPlay size={12} /> Resume
          </button>
          <div className="grid grid-cols-2 gap-2">
            <button
              onClick={onGuide}
              className="pixel-btn btn-stone flex items-center justify-center gap-1.5 rounded-[2px] px-2 py-2 font-pixel text-[9px] uppercase tracking-[0.06em]"
            >
              <IconBook size={12} /> Field guide
            </button>
            <button
              onClick={onToggleSound}
              className="pixel-btn btn-stone flex items-center justify-center gap-1.5 rounded-[2px] px-2 py-2 font-pixel text-[9px] uppercase tracking-[0.06em]"
            >
              {soundOn ? <IconSound size={12} /> : <IconSoundOff size={12} />} Sound {soundOn ? "on" : "off"}
            </button>
          </div>
          <button
            onClick={onRestart}
            className="btn-ghost w-full rounded-[2px] px-3 py-2 font-pixel text-[8px] uppercase tracking-[0.1em]"
          >
            Restart test level
          </button>
          <button
            onClick={onExit}
            className="btn-ghost flex w-full items-center justify-center gap-2 rounded-[2px] px-3 py-2 font-pixel text-[8px] uppercase tracking-[0.1em]"
          >
            <IconHome size={11} /> Return to main menu
          </button>
        </div>
      </div>
    </div>
  );
}

export function VictoryOverlay({
  onContinue,
  onExit,
  elapsed,
}: {
  onContinue: () => void;
  onExit: () => void;
  elapsed: number;
}) {
  return (
    <div className="fixed inset-0 z-[60] flex items-center justify-center bg-[rgba(10,8,18,0.6)] p-4 backdrop-blur-[2px]">
      <div className="anim-pop pixel-panel w-full max-w-[420px] overflow-hidden rounded-[3px] text-center">
        <div className="relative border-b-2 border-ink bg-[radial-gradient(circle_at_50%_20%,#5a4a28,#262b44)] px-4 pb-4 pt-6">
          <div className="anim-glow absolute inset-x-0 top-3 mx-auto h-20 w-40 rounded-full bg-gold/20 blur-2xl" />
          <div className="relative mx-auto flex h-14 w-14 items-center justify-center border-[3px] border-ink bg-[linear-gradient(180deg,#fee761,#feae34)] text-ink shadow-[inset_0_2px_0_rgba(255,255,255,0.6)]">
            <IconSun size={30} />
          </div>
          <h2 className="relative mt-3 font-display text-[32px] leading-none text-cream">
            Frontier secured
          </h2>
          <p className="relative mt-1 font-pixel text-[8px] uppercase tracking-[0.16em] text-gold/80">
            Test level objectives complete
          </p>
        </div>
        <div className="p-4">
          <p className="text-[13px] leading-relaxed text-white/65">
            The camp is standing, the company is mustered, and the Dread scouts have
            been spotted. You have cleared the whole test scenario in {formatTime(elapsed)}.
          </p>
          <div className="mt-3 flex flex-wrap justify-center gap-1.5">
            {["Settlement raised", "Company trained", "Resources gathered", "Realm scouted"].map(
              (tag) => (
                <span
                  key={tag}
                  className="flex items-center gap-1 border border-meadow/30 bg-meadow/10 px-1.5 py-1 font-pixel text-[7px] uppercase tracking-[0.05em] text-[#b9f39b]"
                >
                  <IconSparkles size={8} /> {tag}
                </span>
              ),
            )}
          </div>
          <div className="mt-4 space-y-2">
            <button
              onClick={onContinue}
              className="pixel-btn btn-gold w-full rounded-[2px] px-4 py-2.5 font-pixel text-[10px] uppercase tracking-[0.1em]"
            >
              Keep exploring
            </button>
            <button
              onClick={onExit}
              className="pixel-btn btn-stone flex w-full items-center justify-center gap-2 rounded-[2px] px-4 py-2 font-pixel text-[8px] uppercase tracking-[0.08em]"
            >
              <IconHome size={11} /> Return to main menu
            </button>
          </div>
        </div>
      </div>
    </div>
  );
}

export function GuideOverlay({ onClose }: { onClose: () => void }) {
  return (
    <div className="fixed inset-0 z-[60] flex items-center justify-center bg-[rgba(10,8,18,0.75)] p-3 backdrop-blur-[2px]">
      <div className="anim-pop pixel-panel w-full max-w-[560px] overflow-hidden rounded-[3px]">
        <div className="flex items-center justify-between border-b-2 border-ink bg-[#242b46] px-3 py-2.5">
          <div className="flex items-center gap-2">
            <span className="flex h-7 w-7 items-center justify-center border-2 border-ink bg-gold text-ink">
              <IconBook size={14} />
            </span>
            <div>
              <div className="font-pixel text-[7px] uppercase tracking-[0.16em] text-gold/80">
                Field notes
              </div>
              <div className="font-display text-xl leading-none text-cream">Frontier guide</div>
            </div>
          </div>
          <button
            onClick={onClose}
            className="hud-slot flex h-7 w-7 items-center justify-center text-white/60 hover:text-cream"
            aria-label="Close guide"
          >
            <IconClose size={13} />
          </button>
        </div>
        <div className="max-h-[70vh] overflow-y-auto p-3">
          <div className="grid gap-x-4 gap-y-1.5 sm:grid-cols-2">
            {CONTROLS.map((control) => (
              <div
                key={control.label}
                className="flex items-center justify-between gap-2 border-b border-white/[0.06] py-1.5"
              >
                <div className="flex items-center gap-1">
                  {control.keys.map((key) => (
                    <kbd
                      key={key}
                      className="border border-white/20 bg-white/[0.06] px-1 py-0.5 font-pixel text-[7px] text-white/70"
                    >
                      {key}
                    </kbd>
                  ))}
                  <span className="ml-1 text-[10px] text-white/65">{control.label}</span>
                </div>
              </div>
            ))}
          </div>
          <div className="mt-3 grid gap-2 sm:grid-cols-3">
            {[
              { icon: <IconAxe size={13} />, title: "Gather", body: "Right-click oaks, stone or berries with villagers selected." },
              { icon: <IconHammer size={13} />, title: "Build", body: "Pick a card, then click clear ground. Costs are listed." },
              { icon: <IconEyeLike />, title: "Scout", body: "March a spearman north-east to find the Dread camp." },
            ].map((tip) => (
              <div key={tip.title} className="border border-white/10 bg-ink/40 p-2">
                <span className="flex items-center gap-1.5 font-pixel text-[7px] uppercase tracking-[0.08em] text-cream/80">
                  <span className="text-gold">{tip.icon}</span> {tip.title}
                </span>
                <p className="mt-1 text-[9px] leading-snug text-white/40">{tip.body}</p>
              </div>
            ))}
          </div>
          <div className="mt-3 flex items-center gap-2 border border-gold/20 bg-gold/[0.06] px-2 py-1.5">
            <IconInfo size={12} className="shrink-0 text-gold/80" />
            <span className="text-[10px] leading-snug text-white/55">
              This test level is a playground, not a full campaign. There is no defeat
              state — take your time and try every panel.
            </span>
          </div>
        </div>
      </div>
    </div>
  );
}

function IconEyeLike() {
  return <IconCompass size={13} />;
}

export function ToastStack({
  toasts,
}: {
  toasts: { id: number; message: string; tone: "info" | "success" | "error" }[];
}) {
  return (
    <div className="pointer-events-none absolute inset-x-0 top-[56px] z-50 flex flex-col items-center gap-1.5 px-3 sm:top-[68px]">
      {toasts.map((toast) => (
        <div
          key={toast.id}
          className={`flex max-w-[92vw] items-center gap-2 border-2 border-ink px-3 py-2 shadow-[0_3px_0_rgba(0,0,0,0.5)] ${
            toast.tone === "success"
              ? "bg-[#2b4b33] text-[#d6f5c1]"
              : toast.tone === "error"
                ? "bg-[#4b2830] text-[#ffd2d4]"
                : "bg-[#2a3352] text-white/85"
          }`}
          style={{ animation: "toast-in 3.4s ease forwards" }}
        >
          {toast.tone === "success" ? (
            <IconSun size={12} className="shrink-0 text-gold" />
          ) : toast.tone === "error" ? (
            <IconInfo size={12} className="shrink-0 text-[#ff9da2]" />
          ) : (
            <IconCrown size={12} className="shrink-0 text-gold/80" />
          )}
          <span className="font-pixel text-[9px] uppercase tracking-[0.04em]">{toast.message}</span>
        </div>
      ))}
    </div>
  );
}

export function SmallStat({ children }: { children: ReactNode }) {
  return <span className="font-pixel text-[7px] uppercase tracking-[0.08em] text-white/35">{children}</span>;
}
