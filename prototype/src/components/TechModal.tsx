import { Check, Lock, X } from 'lucide-react';
import { TECH_DEFS } from '../game/realms';
import { SpriteAtlas } from '../game/sprites';
import { GameSnapshot, TechId } from '../game/types';

interface TechModalProps {
  snap: GameSnapshot;
  atlas: SpriteAtlas;
  onUnlock: (id: TechId) => void;
  onUpgradeKeep: () => void;
  onClose: () => void;
}

export function TechModal({
  snap,
  atlas,
  onUnlock,
  onUpgradeKeep,
  onClose,
}: TechModalProps) {
  const techList = Object.values(TECH_DEFS);

  return (
    <div className="pointer-events-auto fixed inset-0 z-50 bg-black/75 flex items-center justify-center p-4">
      <div className="pixel-panel max-w-3xl w-full p-5 space-y-4 max-h-[90vh] overflow-y-auto">
        <div className="flex items-center justify-between border-b-2 border-[#181425] pb-2.5">
          <div>
            <h2 className="font-pixel text-lg text-[#fee761]">
              Royal Codex • Unlock Buildings, Troops & Forge Tech
            </h2>
            <p className="text-xs text-slate-300">
              Research blueprints and upgrades to expand your settlement and crush
              the Dread Stronghold.
            </p>
          </div>
          <button
            onClick={onClose}
            className="pixel-btn bg-[#3a4466] p-1.5 text-white cursor-pointer"
          >
            <X className="w-4 h-4" />
          </button>
        </div>

        {/* Keep Tier Banner */}
        <div className="bg-[#181425] border-2 border-[#3a4466] p-3 flex flex-wrap items-center justify-between gap-3">
          <div className="flex items-center gap-3">
            <img
              src={atlas.buildingIcons.keep}
              alt="Keep"
              className="w-11 h-11 pixelated"
            />
            <div>
              <div className="font-pixel text-xs text-[#73eff7]">
                Current Seat: Radiant Keep (Tier {snap.keepTier})
              </div>
              <p className="text-xs text-slate-300">
                {snap.keepTier >= 2
                  ? 'Citadel Tier II achieved! All high-tier arcane blueprints are available.'
                  : 'Upgrade to Citadel Tier II (+600 HP, +6 Pop, +1 Free Spin) to unlock the Sun Sanctum!'}
              </p>
            </div>
          </div>
          {snap.keepTier < 2 && (
            <button
              onClick={onUpgradeKeep}
              className="pixel-btn bg-[#feae34] text-[#181425] px-3 py-1.5 font-pixel text-xs cursor-pointer"
            >
              Upgrade Citadel II (160W / 140S / 80G)
            </button>
          )}
        </div>

        {/* Tech Grid */}
        <div className="grid grid-cols-1 sm:grid-cols-2 gap-3">
          {techList.map((t) => {
            const unlocked = snap.unlockedTechs.includes(t.id);
            const tierBlocked =
              Boolean(t.requiresKeepTier) &&
              snap.keepTier < (t.requiresKeepTier || 1);
            const affordable =
              (t.cost.wood || 0) <= snap.resources.wood &&
              (t.cost.stone || 0) <= snap.resources.stone &&
              (t.cost.food || 0) <= snap.resources.food &&
              (t.cost.gold || 0) <= snap.resources.gold;

            return (
              <div
                key={t.id}
                className={`p-3 border-2 flex flex-col justify-between gap-3 ${
                  unlocked
                    ? 'bg-[#1d332c] border-[#63c74d]'
                    : 'bg-[#1f243a] border-[#3a4466]'
                }`}
              >
                <div className="flex items-start gap-2.5">
                  <div className="w-10 h-10 shrink-0 bg-[#181425] border-2 border-[#3a4466] flex items-center justify-center text-lg">
                    {t.iconSymbol}
                  </div>
                  <div className="space-y-1">
                    <div className="flex items-center gap-2">
                      <span className="font-pixel text-xs text-[#fee761]">
                        {t.name}
                      </span>
                      <span className="text-[10px] uppercase px-1.5 py-0.2 bg-[#181425] text-slate-300">
                        {t.category}
                      </span>
                    </div>
                    <p className="text-xs text-slate-300 leading-snug">
                      {t.description}
                    </p>
                  </div>
                </div>

                <div className="flex items-center justify-between pt-1 border-t border-[#181425]">
                  <div className="flex flex-wrap gap-1.5 text-xs">
                    {t.cost.wood && (
                      <span className="text-[#d49257] font-bold">
                        {t.cost.wood} Wood
                      </span>
                    )}
                    {t.cost.stone && (
                      <span className="text-[#c0cbdc] font-bold">
                        {t.cost.stone} Stone
                      </span>
                    )}
                    {t.cost.food && (
                      <span className="text-[#99e550] font-bold">
                        {t.cost.food} Food
                      </span>
                    )}
                    {t.cost.gold && (
                      <span className="text-[#fee761] font-bold">
                        {t.cost.gold} Gold
                      </span>
                    )}
                  </div>

                  {unlocked ? (
                    <span className="inline-flex items-center gap-1 font-pixel text-[11px] text-[#99e550]">
                      <Check className="w-3.5 h-3.5" /> UNLOCKED
                    </span>
                  ) : tierBlocked ? (
                    <span className="inline-flex items-center gap-1 text-[11px] text-amber-300 font-bold">
                      <Lock className="w-3.5 h-3.5" /> Needs Citadel II
                    </span>
                  ) : (
                    <button
                      onClick={() => onUnlock(t.id)}
                      disabled={!affordable}
                      className="pixel-btn bg-[#63c74d] text-[#181425] px-3 py-1 font-pixel text-[11px] cursor-pointer"
                    >
                      Research
                    </button>
                  )}
                </div>
              </div>
            );
          })}
        </div>
      </div>
    </div>
  );
}
