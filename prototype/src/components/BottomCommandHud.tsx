import {
  Crosshair,
  Flame,
  Hammer,
  Home,
  Lock,
  Shield,
  Swords,
  X,
} from 'lucide-react';
import React, { useState } from 'react';
import { RadiantRealmsEngine } from '../game/engine';
import {
  BUILDING_DEFS,
  MAP_H,
  MAP_W,
  TECH_DEFS,
  TILE_SIZE,
  UNIT_DEFS,
} from '../game/realms';
import { SpriteAtlas } from '../game/sprites';
import {
  ArmyStance,
  GameSnapshot,
  PlayerBuildingKind,
  Resources,
  UnitKind,
  WorkerRole,
} from '../game/types';

interface BottomCommandHudProps {
  snap: GameSnapshot;
  engine: RadiantRealmsEngine;
  atlas: SpriteAtlas;
  minimapRef: React.RefObject<HTMLCanvasElement | null>;
  onCenterKeep: () => void;
  onStartPlaceBuilding: (kind: PlayerBuildingKind | null) => void;
  onQueueUnit: (buildingId: string, kind: UnitKind) => void;
  onUpgradeKeep: () => void;
  onAdjustWorker: (role: WorkerRole, delta: number) => void;
  onSetStance: (stance: ArmyStance) => void;
  onTriggerSolarFlare: () => void;
  onToggleAttackMove: () => void;
  onOpenTech: () => void;
  onClearSelection: () => void;
}

const BUILDABLE_LIST: PlayerBuildingKind[] = [
  'cottage',
  'lumber_camp',
  'quarry',
  'windmill',
  'barracks',
  'archery_range',
  'watchtower',
  'blacksmith',
  'sun_sanctum',
];

function CostBadges({
  cost,
  resources,
}: {
  cost: Partial<Resources>;
  resources: Resources;
}) {
  const entries = (
    [
      ['W', cost.wood, resources.wood, '#d49257'],
      ['S', cost.stone, resources.stone, '#c0cbdc'],
      ['F', cost.food, resources.food, '#99e550'],
      ['G', cost.gold, resources.gold, '#fee761'],
    ] as const
  ).filter(([, amt]) => amt && amt > 0);

  return (
    <div className="flex flex-wrap items-center gap-1">
      {entries.map(([short, amt, cur, col]) => {
        const enough = cur >= (amt || 0);
        return (
          <span
            key={short}
            className={`px-1 py-0.2 text-[10px] font-bold bg-[#181425] border ${
              enough
                ? 'border-slate-700'
                : 'border-[#f04f58] text-[#f04f58]'
            }`}
            style={enough ? { color: col } : undefined}
          >
            {amt}
            {short}
          </span>
        );
      })}
    </div>
  );
}

export function BottomCommandHud({
  snap,
  engine,
  atlas,
  minimapRef,
  onCenterKeep,
  onStartPlaceBuilding,
  onQueueUnit,
  onUpgradeKeep,
  onAdjustWorker,
  onSetStance,
  onTriggerSolarFlare,
  onToggleAttackMove,
  onOpenTech,
  onClearSelection,
}: BottomCommandHudProps) {
  const [buildFilter, setBuildFilter] = useState<'all' | 'economy' | 'war'>(
    'all'
  );

  const selectedBuilding = snap.selectedBuildingId
    ? engine.buildings.find((b) => b.id === snap.selectedBuildingId) || null
    : null;

  const selectedNode = snap.selectedNodeId
    ? engine.nodes.find((n) => n.id === snap.selectedNodeId) || null
    : null;

  const selectedUnits =
    snap.selectedUnitIds.length > 0
      ? engine.units.filter((u) => snap.selectedUnitIds.includes(u.id))
      : [];

  const handleMinimapJump = (e: React.MouseEvent<HTMLCanvasElement>) => {
    const canvas = minimapRef.current;
    if (!canvas) return;
    const rect = canvas.getBoundingClientRect();
    const rx = (e.clientX - rect.left) / rect.width;
    const ry = (e.clientY - rect.top) / rect.height;
    const worldX = rx * MAP_W * TILE_SIZE;
    const worldY = ry * MAP_H * TILE_SIZE;
    engine.camX = Math.max(
      0,
      Math.min(MAP_W * TILE_SIZE - 400, worldX - window.innerWidth / (2 * engine.zoom))
    );
    engine.camY = Math.max(
      0,
      Math.min(MAP_H * TILE_SIZE - 300, worldY - window.innerHeight / (2 * engine.zoom))
    );
  };

  // Determine trainable units for selected player building
  const trainableUnits: UnitKind[] = selectedBuilding
    ? ((Object.keys(UNIT_DEFS) as UnitKind[]).filter(
        (uk) => UNIT_DEFS[uk].trainedAt === selectedBuilding.kind
      ))
    : [];

  const filteredBuildings = BUILDABLE_LIST.filter((k) => {
    if (buildFilter === 'all') return true;
    const cat = BUILDING_DEFS[k].category;
    if (buildFilter === 'economy') return cat === 'economy';
    return cat === 'military' || cat === 'defense';
  });

  return (
    <footer className="pointer-events-none flex items-end justify-between gap-2.5 px-3 pb-2.5">
      {/* LEFT: Live Minimap + Serf Worker Role Allocator */}
      <div className="pointer-events-auto pixel-panel p-2 flex items-center gap-2.5">
        <div className="relative">
          <canvas
            ref={minimapRef}
            width={168}
            height={124}
            onMouseDown={handleMinimapJump}
            onMouseMove={(e) => {
              if (e.buttons === 1) handleMinimapJump(e);
            }}
            className="block border-2 border-[#181425] cursor-crosshair pixelated bg-[#181425]"
          />
          <button
            onClick={onCenterKeep}
            className="pixel-btn absolute bottom-1.5 right-1.5 bg-[#262b44] px-1.5 py-0.5 text-[10px] text-[#fee761] flex items-center gap-1 cursor-pointer"
            title="Center Camera on Radiant Keep (H)"
          >
            <Home className="w-3 h-3" />
          </button>
        </div>

        {/* Northgard-style Serf Allocator */}
        <div className="w-40 space-y-1">
          <div className="flex items-center justify-between border-b border-[#181425] pb-0.5">
            <span className="font-pixel text-[10px] text-[#73eff7]">
              Serfs ({snap.serfCount})
            </span>
            <span className="text-[10px] text-slate-300">
              Auto: {snap.roleCounts.auto + snap.roleCounts.build}
            </span>
          </div>

          {(
            [
              ['wood', 'Wood', '#d49257'],
              ['food', 'Food', '#99e550'],
              ['stone', 'Stone', '#c0cbdc'],
              ['gold', 'Gold', '#fee761'],
            ] as const
          ).map(([role, label, col]) => (
            <div
              key={role}
              className="flex items-center justify-between text-xs bg-[#181425]/60 px-1.5 py-0.5"
            >
              <div className="flex items-center gap-1">
                <img
                  src={atlas.resourceIcons[role]}
                  alt={label}
                  className="w-3.5 h-3.5 pixelated"
                />
                <span className="text-[11px] font-semibold" style={{ color: col }}>
                  {label}
                </span>
              </div>
              <div className="flex items-center gap-1">
                <button
                  onClick={() => onAdjustWorker(role, -1)}
                  disabled={snap.roleCounts[role] <= 0}
                  className="px-1.5 bg-[#3a4466] hover:bg-[#5a6988] disabled:opacity-40 text-[11px] font-bold border border-[#181425] cursor-pointer"
                >
                  -
                </button>
                <span className="w-4 text-center font-pixel text-[11px]">
                  {snap.roleCounts[role]}
                </span>
                <button
                  onClick={() => onAdjustWorker(role, 1)}
                  disabled={snap.serfCount === 0}
                  className="px-1.5 bg-[#3a4466] hover:bg-[#5a6988] disabled:opacity-40 text-[11px] font-bold border border-[#181425] cursor-pointer"
                >
                  +
                </button>
              </div>
            </div>
          ))}
        </div>
      </div>

      {/* CENTER & RIGHT: Construction Blueprints OR Selected Entity Inspector + Army Stance Bar */}
      <div className="pointer-events-auto flex-1 max-w-4xl flex flex-col gap-1.5">
        {/* Compact Hero & Army Tactical Strip */}
        <div className="pixel-panel px-2.5 py-1.5 flex flex-wrap items-center justify-between gap-2">
          <div className="flex items-center gap-2">
            {/* Hero Solar Flare Button */}
            <button
              onClick={onTriggerSolarFlare}
              disabled={!snap.heroAlive || snap.heroAbilityReadyIn > 0}
              className={`pixel-btn px-2.5 py-1 text-xs font-bold flex items-center gap-1.5 cursor-pointer ${
                snap.targetingSolarFlare
                  ? 'bg-[#fee761] text-[#181425] animate-pulse'
                  : 'bg-[#d77643] text-[#181425]'
              }`}
              title="Hero Spell: Call down a radiant sunbeam dealing 85 AoE damage to foes and healing allies +55 HP! (Hotkey: Q)"
            >
              <Flame className="w-3.5 h-3.5" />
              <span className="font-pixel text-[10px]">
                {!snap.heroAlive
                  ? `Warden Revives (${snap.heroReviveTimer}s)`
                  : snap.heroAbilityReadyIn > 0
                  ? `Solar Flare (${snap.heroAbilityReadyIn}s)`
                  : snap.targetingSolarFlare
                  ? 'Click Target!'
                  : 'Solar Flare (Q)'}
              </span>
            </button>

            {/* Attack-Move Mode Button (great for trackpads & mouse!) */}
            {selectedUnits.length > 0 && (
              <button
                onClick={onToggleAttackMove}
                className={`pixel-btn px-2.5 py-1 text-xs font-bold flex items-center gap-1 cursor-pointer ${
                  snap.commandMode === 'attack'
                    ? 'bg-[#e43b44] text-white'
                    : 'bg-[#3a4466] text-slate-100'
                }`}
                title="Attack-Move (Hotkey: A, then click ground — or Right-Click directly!)"
              >
                <Crosshair className="w-3.5 h-3.5" />
                <span>
                  {snap.commandMode === 'attack'
                    ? 'Click Map to Attack!'
                    : 'Attack-Move (A)'}
                </span>
              </button>
            )}
          </div>

          {/* Global Army Stance */}
          <div className="flex items-center gap-1">
            <span className="text-[10px] uppercase tracking-wider text-slate-300 mr-1">
              Army Stance:
            </span>
            {(
              [
                ['defend', 'Defend', Shield, '#2868c7'],
                ['hold', 'Hold', Hammer, '#5a6988'],
                ['aggressive', 'Storm Enemy!', Swords, '#b8253a'],
              ] as const
            ).map(([st, label, Icon, activeBg]) => {
              const active = snap.armyStance === st;
              return (
                <button
                  key={st}
                  onClick={() => onSetStance(st)}
                  style={active ? { backgroundColor: activeBg } : undefined}
                  className={`pixel-btn px-2 py-0.5 text-[11px] font-bold flex items-center gap-1 cursor-pointer ${
                    active ? 'text-white' : 'bg-[#181425] text-slate-300'
                  }`}
                >
                  <Icon className="w-3 h-3" />
                  <span>{label}</span>
                </button>
              );
            })}
          </div>
        </div>

        {/* Main Context Panel: Selected Building / Selected Units / Build Kingdom Menu */}
        <div className="pixel-panel p-2.5 min-h-[122px]">
          {selectedBuilding ? (
            <div className="flex flex-wrap items-center justify-between gap-3">
              <div className="flex items-center gap-3">
                <div className="w-16 h-16 bg-[#181425] border-2 border-[#3a4466] flex items-center justify-center p-1">
                  <img
                    src={atlas.buildingIcons[selectedBuilding.kind]}
                    alt={selectedBuilding.kind}
                    className="max-w-full max-h-full pixelated"
                  />
                </div>
                <div className="space-y-1 max-w-xs">
                  <div className="flex items-center gap-2">
                    <h3 className="font-pixel text-sm text-[#fee761]">
                      {BUILDING_DEFS[selectedBuilding.kind].name}
                      {selectedBuilding.kind === 'keep' &&
                        ` (Tier ${selectedBuilding.tier})`}
                    </h3>
                    <span className="text-xs font-bold text-[#99e550]">
                      HP {Math.ceil(selectedBuilding.hp)}/{selectedBuilding.maxHp}
                    </span>
                  </div>
                  <p className="text-xs text-slate-300 leading-snug">
                    {!selectedBuilding.constructed
                      ? `Under Construction (${Math.round(
                          selectedBuilding.buildProgress * 100
                        )}%) — Serfs are building!`
                      : BUILDING_DEFS[selectedBuilding.kind].description}
                  </p>
                </div>
              </div>

              {/* Actions on Selected Player Building */}
              <div className="flex flex-wrap items-center gap-2">
                {selectedBuilding.faction === 'player' &&
                  selectedBuilding.constructed && (
                    <>
                      {trainableUnits.map((uk) => {
                        const udef = UNIT_DEFS[uk];
                        const locked =
                          udef.requiresTech &&
                          !snap.unlockedTechs.includes(udef.requiresTech);
                        return (
                          <button
                            key={uk}
                            onClick={() =>
                              locked
                                ? onOpenTech()
                                : onQueueUnit(selectedBuilding.id, uk)
                            }
                            className={`pixel-btn px-2.5 py-1.5 flex items-center gap-2 cursor-pointer ${
                              locked
                                ? 'bg-[#181425] text-slate-400'
                                : 'bg-[#3a4466] hover:bg-[#4c5985] text-white'
                            }`}
                            title={udef.description}
                          >
                            <img
                              src={atlas.unitIcons[uk]}
                              alt={udef.name}
                              className="w-8 h-8 pixelated"
                            />
                            <div className="text-left">
                              <div className="text-xs font-bold flex items-center gap-1">
                                {locked && <Lock className="w-3 h-3 text-[#feae34]" />}
                                <span>{udef.name}</span>
                              </div>
                              {locked && udef.requiresTech ? (
                                <span className="text-[10px] text-[#feae34]">
                                  Unlock in Codex
                                </span>
                              ) : (
                                <CostBadges
                                  cost={udef.cost}
                                  resources={snap.resources}
                                />
                              )}
                            </div>
                          </button>
                        );
                      })}

                      {/* Keep Tier II Upgrade */}
                      {selectedBuilding.kind === 'keep' &&
                        selectedBuilding.tier < 2 && (
                          <button
                            onClick={onUpgradeKeep}
                            className="pixel-btn bg-[#feae34] text-[#181425] px-3 py-1.5 text-left cursor-pointer"
                          >
                            <div className="font-pixel text-[11px]">
                              Upgrade Citadel II
                            </div>
                            <CostBadges
                              cost={{ wood: 160, stone: 140, gold: 80 }}
                              resources={snap.resources}
                            />
                          </button>
                        )}

                      {/* Blacksmith shortcut to Codex upgrades */}
                      {selectedBuilding.kind === 'blacksmith' && (
                        <button
                          onClick={onOpenTech}
                          className="pixel-btn bg-[#feae34] text-[#181425] px-3 py-2 font-pixel text-xs cursor-pointer"
                        >
                          Forge Weapons & Armor
                        </button>
                      )}
                    </>
                  )}

                {/* Queue Indicator */}
                {selectedBuilding.queue.length > 0 && (
                  <div className="px-2.5 py-1 bg-[#181425] border border-[#5a6988] text-xs">
                    <div className="text-[10px] text-[#73eff7] font-pixel">
                      Training ({selectedBuilding.queue.length}/5)
                    </div>
                    <div className="text-xs font-bold">
                      {UNIT_DEFS[selectedBuilding.queue[0].unitKind].name}{' '}
                      {Math.round(
                        (selectedBuilding.queue[0].progress /
                          selectedBuilding.queue[0].duration) *
                          100
                      )}
                      %
                    </div>
                  </div>
                )}

                <button
                  onClick={onClearSelection}
                  className="pixel-btn bg-[#181425] px-2.5 py-1.5 text-xs text-slate-300 flex items-center gap-1 cursor-pointer"
                >
                  <Hammer className="w-3.5 h-3.5 text-[#feae34]" />
                  <span>Build Menu</span>
                </button>
              </div>
            </div>
          ) : selectedUnits.length > 0 ? (
            <div className="flex flex-wrap items-center justify-between gap-3">
              <div className="space-y-1">
                <div className="flex items-center gap-2">
                  <span className="font-pixel text-xs text-[#fee761]">
                    Selected Company ({selectedUnits.length})
                  </span>
                  <span className="text-xs text-slate-300">
                    Right-click map to Move/Gather/Attack!
                  </span>
                </div>
                <div className="flex flex-wrap gap-1.5 max-h-14 overflow-y-auto">
                  {selectedUnits.slice(0, 14).map((u) => (
                    <div
                      key={u.id}
                      className="flex items-center gap-1 bg-[#181425] border border-[#3a4466] px-1.5 py-0.5"
                      title={`${UNIT_DEFS[u.kind].name} (${Math.ceil(u.hp)}/${u.maxHp} HP)`}
                    >
                      <img
                        src={atlas.unitIcons[u.kind]}
                        alt={u.kind}
                        className="w-5 h-5 pixelated"
                      />
                      <span className="text-[10px] font-bold text-[#fee761]">
                        {'★'.repeat(u.stars)}
                      </span>
                    </div>
                  ))}
                  {selectedUnits.length > 14 && (
                    <span className="text-xs text-slate-300 self-center">
                      +{selectedUnits.length - 14} more
                    </span>
                  )}
                </div>
              </div>

              <button
                onClick={onClearSelection}
                className="pixel-btn bg-[#feae34] text-[#181425] px-3 py-1.5 font-pixel text-[11px] flex items-center gap-1.5 cursor-pointer"
              >
                <Hammer className="w-3.5 h-3.5" />
                <span>Build Structures</span>
              </button>
            </div>
          ) : selectedNode ? (
            <div className="flex items-center justify-between">
              <div className="flex items-center gap-3">
                <img
                  src={atlas.resourceIcons[selectedNode.resource]}
                  alt={selectedNode.resource}
                  className="w-9 h-9 pixelated"
                />
                <div>
                  <div className="font-pixel text-sm text-[#fee761] capitalize">
                    {selectedNode.kind} Deposit ({selectedNode.resource})
                  </div>
                  <div className="text-xs text-slate-300">
                    Remaining Yield:{' '}
                    <span className="font-bold text-white">
                      {selectedNode.amount}/{selectedNode.maxAmount}
                    </span>{' '}
                    • Select Serfs and Right-Click to harvest directly!
                  </div>
                </div>
              </div>
              <button
                onClick={onClearSelection}
                className="pixel-btn bg-[#3a4466] px-2.5 py-1 text-xs cursor-pointer"
              >
                Back to Build
              </button>
            </div>
          ) : (
            /* KINGDOM CONSTRUCTION BAR */
            <div className="space-y-1.5">
              <div className="flex items-center justify-between">
                <div className="flex items-center gap-1.5">
                  <span className="font-pixel text-[11px] text-[#fee761] mr-1">
                    Construct:
                  </span>
                  {(
                    [
                      ['all', 'All'],
                      ['economy', 'Economy'],
                      ['war', 'Military & Defense'],
                    ] as const
                  ).map(([tab, lbl]) => (
                    <button
                      key={tab}
                      onClick={() => setBuildFilter(tab)}
                      className={`px-2 py-0.5 text-[11px] font-bold border border-[#181425] cursor-pointer ${
                        buildFilter === tab
                          ? 'bg-[#feae34] text-[#181425]'
                          : 'bg-[#181425] text-slate-300'
                      }`}
                    >
                      {lbl}
                    </button>
                  ))}
                </div>

                {snap.placingBuilding && (
                  <button
                    onClick={() => onStartPlaceBuilding(null)}
                    className="pixel-btn bg-[#e43b44] text-white px-2 py-0.5 text-[11px] font-bold flex items-center gap-1 cursor-pointer"
                  >
                    <X className="w-3 h-3" />
                    <span>Cancel Placement (Esc)</span>
                  </button>
                )}
              </div>

              <div className="flex items-stretch gap-1.5 overflow-x-auto pb-0.5">
                {filteredBuildings.map((kind) => {
                  const def = BUILDING_DEFS[kind];
                  const locked =
                    def.requiresTech &&
                    !snap.unlockedTechs.includes(def.requiresTech);
                  const active = snap.placingBuilding === kind;

                  return (
                    <button
                      key={kind}
                      onClick={() =>
                        locked
                          ? onOpenTech()
                          : onStartPlaceBuilding(active ? null : kind)
                      }
                      title={`${def.name}: ${def.description}`}
                      className={`pixel-btn shrink-0 w-32 p-1.5 text-left flex flex-col justify-between cursor-pointer ${
                        active
                          ? 'bg-[#2868c7] text-white'
                          : locked
                          ? 'bg-[#1b1f33] text-slate-400'
                          : 'bg-[#3a4466] hover:bg-[#495680] text-white'
                      }`}
                    >
                      <div className="flex items-center gap-1.5">
                        <img
                          src={atlas.buildingIcons[kind]}
                          alt={def.name}
                          className={`w-8 h-8 object-contain pixelated ${
                            locked ? 'grayscale opacity-60' : ''
                          }`}
                        />
                        <div className="min-w-0">
                          <div className="text-[11px] font-bold leading-tight truncate">
                            {def.name}
                          </div>
                          {def.hotkey && (
                            <span className="text-[9px] text-slate-300">
                              Key [{def.hotkey}]
                            </span>
                          )}
                        </div>
                      </div>

                      <div className="mt-1">
                        {locked && def.requiresTech ? (
                          <div className="flex items-center gap-1 text-[10px] text-[#feae34] font-bold">
                            <Lock className="w-3 h-3" />
                            <span className="truncate">
                              {TECH_DEFS[def.requiresTech].name}
                            </span>
                          </div>
                        ) : (
                          <CostBadges cost={def.cost} resources={snap.resources} />
                        )}
                      </div>
                    </button>
                  );
                })}
              </div>
            </div>
          )}
        </div>
      </div>
    </footer>
  );
}
