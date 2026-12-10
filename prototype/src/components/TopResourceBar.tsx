import {
  BookOpen,
  HelpCircle,
  Map as MapIcon,
  Pause,
  Play,
  ShieldAlert,
  Swords,
  Users,
  Volume2,
  VolumeX,
} from 'lucide-react';
import { TECH_DEFS } from '../game/realms';
import { SpriteAtlas } from '../game/sprites';
import { GameSnapshot, TechId } from '../game/types';

interface TopResourceBarProps {
  snap: GameSnapshot;
  atlas: SpriteAtlas;
  muted: boolean;
  onToggleMute: () => void;
  onTogglePause: () => void;
  onSetSpeed: (speed: 1 | 2) => void;
  onOpenTech: () => void;
  onCallWaveEarly: () => void;
  onSelectAllArmy: () => void;
  onOpenHelp: () => void;
  onExitToMenu: () => void;
}

export function TopResourceBar({
  snap,
  atlas,
  muted,
  onToggleMute,
  onTogglePause,
  onSetSpeed,
  onOpenTech,
  onCallWaveEarly,
  onSelectAllArmy,
  onOpenHelp,
  onExitToMenu,
}: TopResourceBarProps) {
  // Count how many locked techs are currently affordable
  const affordableTechCount = (Object.keys(TECH_DEFS) as TechId[]).filter(
    (id) => {
      if (snap.unlockedTechs.includes(id)) return false;
      const t = TECH_DEFS[id];
      if (t.requiresKeepTier && snap.keepTier < t.requiresKeepTier) return false;
      return (
        (t.cost.wood || 0) <= snap.resources.wood &&
        (t.cost.stone || 0) <= snap.resources.stone &&
        (t.cost.food || 0) <= snap.resources.food &&
        (t.cost.gold || 0) <= snap.resources.gold
      );
    }
  ).length;

  return (
    <header className="pointer-events-auto flex flex-wrap items-center justify-between gap-2 px-3 py-2">
      {/* Left: Stockpiles & Population */}
      <div className="pixel-panel flex flex-wrap items-center gap-3 px-3 py-1.5">
        {(
          [
            ['wood', 'Wood', snap.resources.wood, '#d49257'],
            ['stone', 'Stone', snap.resources.stone, '#c0cbdc'],
            ['food', 'Food', snap.resources.food, '#99e550'],
            ['gold', 'Gold', snap.resources.gold, '#fee761'],
          ] as const
        ).map(([key, label, val, color]) => (
          <div
            key={key}
            className="flex items-center gap-1.5 pr-2 border-r-2 border-[#181425] last:border-r-0 last:pr-0"
            title={label}
          >
            <img
              src={atlas.resourceIcons[key]}
              alt={label}
              className="w-6 h-6 pixelated"
            />
            <div className="leading-tight">
              <div className="text-[10px] uppercase tracking-wider text-slate-300">
                {label}
              </div>
              <div
                className="font-pixel text-sm font-bold"
                style={{ color }}
              >
                {Math.floor(val)}
              </div>
            </div>
          </div>
        ))}

        {/* Population */}
        <div
          className="flex items-center gap-1.5 pl-1 border-l-2 border-[#181425]"
          title="Kingdom Population (Build Timber Cottages to increase)"
        >
          <Users className="w-4 h-4 text-[#73eff7]" />
          <div className="leading-tight">
            <div className="text-[10px] uppercase tracking-wider text-slate-300">
              Pop
            </div>
            <div
              className={`font-pixel text-sm ${
                snap.popCurrent >= snap.popMax
                  ? 'text-[#f04f58]'
                  : 'text-[#73eff7]'
              }`}
            >
              {snap.popCurrent}/{snap.popMax}
            </div>
          </div>
        </div>

        {/* Select All Army button */}
        <button
          onClick={onSelectAllArmy}
          className="pixel-btn bg-[#2868c7] hover:bg-[#367be0] px-2.5 py-1 text-xs font-bold flex items-center gap-1.5 cursor-pointer"
          title="Select all combat units (Hotkey: F)"
        >
          <Swords className="w-3.5 h-3.5 text-[#fee761]" />
          <span>Army: {snap.armyCount}</span>
        </button>
      </div>

      {/* Center: Realm Objective & Raider Wave Timer */}
      <div className="pixel-panel flex items-center gap-3 px-3 py-1.5">
        <div className="flex items-center gap-2 pr-3 border-r-2 border-[#181425]">
          <ShieldAlert className="w-4 h-4 text-[#f04f58]" />
          <div className="leading-tight">
            <div className="text-[10px] uppercase tracking-wider text-slate-300">
              Dread Camps Left
            </div>
            <div className="font-pixel text-xs text-[#f04f58]">
              {snap.enemyBuildingsRemaining} Stronghold/Camps
            </div>
          </div>
        </div>

        <div className="flex items-center gap-2">
          <div className="leading-tight">
            <div className="text-[10px] uppercase tracking-wider text-amber-200/80">
              Wave {snap.waveNumber + 1} In
            </div>
            <div className="font-pixel text-sm text-[#fee761]">
              {snap.waveTimer}s
            </div>
          </div>
          <button
            onClick={onCallWaveEarly}
            className="pixel-btn bg-[#68182c] hover:bg-[#8c203b] text-[#fee761] px-2.5 py-1 text-[11px] font-bold cursor-pointer"
            title="Summon the next Raider Wave immediately and earn +1 Free Reliquary Spin!"
          >
            Call Wave (+1 Spin!)
          </button>
        </div>
      </div>

      {/* Right: Tech Unlocks, Speed, Sound, Menu */}
      <div className="flex items-center gap-2">
        <button
          onClick={onOpenTech}
          className="pixel-btn relative bg-[#feae34] text-[#181425] px-3 py-1.5 text-xs font-bold flex items-center gap-1.5 cursor-pointer"
          title="Unlock new Buildings, Troops & Upgrades (Hotkey: T)"
        >
          <BookOpen className="w-4 h-4" />
          <span className="font-pixel text-[11px]">Royal Codex (T)</span>
          {affordableTechCount > 0 && (
            <span className="ml-1 px-1.5 py-0.2 bg-[#e43b44] text-white font-pixel text-[10px] border border-[#181425]">
              {affordableTechCount}
            </span>
          )}
        </button>

        <div className="pixel-panel flex items-center gap-1 p-1">
          <button
            onClick={onTogglePause}
            className={`pixel-btn px-2 py-1 text-xs cursor-pointer ${
              snap.paused ? 'bg-[#f04f58] text-white' : 'bg-[#3a4466] text-white'
            }`}
            title="Pause / Resume (Space)"
          >
            {snap.paused ? (
              <Play className="w-3.5 h-3.5" />
            ) : (
              <Pause className="w-3.5 h-3.5" />
            )}
          </button>
          <button
            onClick={() => onSetSpeed(snap.speed === 1 ? 2 : 1)}
            className={`pixel-btn px-2 py-1 font-pixel text-[11px] cursor-pointer ${
              snap.speed === 2
                ? 'bg-[#63c74d] text-[#181425]'
                : 'bg-[#3a4466] text-white'
            }`}
            title="Toggle Game Speed 1x / 2x"
          >
            {snap.speed}x
          </button>
          <button
            onClick={onToggleMute}
            className="pixel-btn bg-[#3a4466] px-2 py-1 text-white cursor-pointer"
            title="Mute / Unmute Retro SFX"
          >
            {muted ? (
              <VolumeX className="w-3.5 h-3.5 text-slate-400" />
            ) : (
              <Volume2 className="w-3.5 h-3.5 text-[#73eff7]" />
            )}
          </button>
          <button
            onClick={onOpenHelp}
            className="pixel-btn bg-[#3a4466] px-2 py-1 text-white cursor-pointer"
            title="How to Play & Controls"
          >
            <HelpCircle className="w-3.5 h-3.5 text-[#fee761]" />
          </button>
          <button
            onClick={onExitToMenu}
            className="pixel-btn bg-[#3a4466] px-2.5 py-1 text-xs font-bold text-slate-100 flex items-center gap-1 cursor-pointer"
            title="Return to Campaign Realm Map"
          >
            <MapIcon className="w-3.5 h-3.5 text-[#feae34]" />
            <span className="hidden sm:inline">Realms</span>
          </button>
        </div>
      </div>
    </header>
  );
}
