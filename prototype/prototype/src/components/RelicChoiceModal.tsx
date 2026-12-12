import {
  Compass,
  Crosshair,
  Flag,
  Flame,
  Gem,
  Heart,
  Sun,
  Wheat,
  type LucideIcon,
} from 'lucide-react';
import { RELIC_CORES } from '../game/realms';
import { GameSnapshot, RelicCoreDef } from '../game/types';

const RELIC_ICONS: Record<string, LucideIcon> = {
  spearhead_core: Flag,
  ranger_core: Crosshair,
  bountiful_core: Wheat,
  hearth_core: Flame,
  knight_core: Heart,
  arcane_core: Sun,
  prism_core: Gem,
};

function RelicIcon({ id, color, size = 22 }: { id: string; color: string; size?: number }) {
  const Icon = RELIC_ICONS[id] || Gem;
  return <Icon size={size} color={color} strokeWidth={2.5} />;
}

const RARITY_STYLE = {
  common: { label: 'Common', color: '#c0cbdc' },
  rare: { label: 'Rare', color: '#4fa4ff' },
  radiant: { label: 'Radiant', color: '#fee761' },
} as const;

interface RelicChoiceModalProps {
  choices: RelicCoreDef[];
  onChoose: (id: string) => void;
}

/** Choose-1-of-3 permanent boon, earned by razing a raider camp or slaying a boss. */
export function RelicChoiceModal({ choices, onChoose }: RelicChoiceModalProps) {
  return (
    <div className="pointer-events-auto fixed inset-0 z-40 bg-black/70 flex items-center justify-center p-4">
      <div className="pixel-panel max-w-3xl w-full p-5 space-y-4">
        <div className="text-center space-y-1">
          <div className="flex items-center justify-center gap-2">
            <Gem className="w-5 h-5 text-[#fee761]" />
            <h2 className="font-pixel text-lg text-[#fee761]">Claim a Relic</h2>
          </div>
          <p className="text-xs text-slate-300">
            The camp’s hoard yields a relic. Choose one — its power lasts for the
            rest of the realm. The battle waits while you decide.
          </p>
        </div>

        <div className="grid grid-cols-1 sm:grid-cols-3 gap-3">
          {choices.map((r) => {
            const rarity = RARITY_STYLE[r.rarity];
            return (
              <button
                key={r.id}
                onClick={() => onChoose(r.id)}
                className="pixel-btn bg-[#181425] hover:bg-[#232042] p-3 text-left flex flex-col gap-2 cursor-pointer"
                style={{ borderColor: '#181425', outline: `2px solid ${r.accentColor}55` }}
              >
                <div className="flex items-center gap-2">
                  <div
                    className="w-11 h-11 flex items-center justify-center border-2 border-[#181425]"
                    style={{ backgroundColor: `${r.accentColor}33` }}
                  >
                    <RelicIcon id={r.id} color={r.accentColor} />
                  </div>
                  <div>
                    <div className="font-pixel text-[11px] text-white leading-tight">{r.name}</div>
                    <div
                      className="text-[10px] font-bold uppercase tracking-wider"
                      style={{ color: rarity.color }}
                    >
                      {rarity.label}
                    </div>
                  </div>
                </div>
                <p className="text-xs text-slate-300 leading-snug">{r.description}</p>
                <span
                  className="mt-auto font-pixel text-[10px] text-center py-1 text-[#181425]"
                  style={{ backgroundColor: r.accentColor }}
                >
                  Claim Relic
                </span>
              </button>
            );
          })}
        </div>
      </div>
    </div>
  );
}

/** Small HUD cluster: realm exploration progress + claimed relics. */
export function RelicTray({ snap }: { snap: GameSnapshot }) {
  const owned = RELIC_CORES.filter((r) => snap.activeRelics.includes(r.id));
  return (
    <div className="pointer-events-auto pixel-panel px-2 py-1.5 flex items-center gap-2 shrink-0">
      <div
        className="flex items-center gap-1 pr-2 border-r-2 border-[#181425]"
        title="How much of this circular realm you have uncovered"
      >
        <Compass className="w-3.5 h-3.5 text-[#73eff7]" />
        <span className="font-pixel text-[10px] text-[#73eff7]">{snap.exploredPct}% explored</span>
      </div>
      {owned.length === 0 ? (
        <span className="text-[10px] text-slate-400">Raze camps to claim Relics</span>
      ) : (
        owned.map((r) => (
          <div
            key={r.id}
            title={`${r.name}: ${r.description}`}
            className="w-7 h-7 flex items-center justify-center border-2 border-[#181425]"
            style={{ backgroundColor: `${r.accentColor}44` }}
          >
            <RelicIcon id={r.id} color={r.accentColor} size={16} />
          </div>
        ))
      )}
    </div>
  );
}
