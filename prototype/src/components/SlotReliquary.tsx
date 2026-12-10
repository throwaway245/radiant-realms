import { ChevronDown, ChevronUp, Sparkles, Star } from 'lucide-react';
import { useEffect, useRef, useState } from 'react';
import { SpinResult } from '../game/engine';
import { RELIC_CORES, SLOT_SYMBOL_INFO } from '../game/realms';
import { sfx } from '../game/sound';
import { SpriteAtlas } from '../game/sprites';
import { GameSnapshot, SlotSymbol } from '../game/types';

interface SlotReliquaryProps {
  snap: GameSnapshot;
  atlas: SpriteAtlas;
  onSpin: () => SpinResult | null;
  onFuseTroops: () => void;
  onChooseRelic: (id: string) => void;
}

const ALL_SYMBOLS: SlotSymbol[] = [
  'spear',
  'bow',
  'sword',
  'serf',
  'gold',
  'star',
  'sun',
  'prism',
];

export function SlotReliquary({
  snap,
  atlas,
  onSpin,
  onFuseTroops,
  onChooseRelic,
}: SlotReliquaryProps) {
  const [collapsed, setCollapsed] = useState(false);
  const [displayGrid, setDisplayGrid] = useState<SlotSymbol[]>([
    'spear',
    'gold',
    'bow',
    'star',
    'prism',
    'star',
    'bow',
    'sun',
    'spear',
  ]);
  const [spinningCols, setSpinningCols] = useState<[boolean, boolean, boolean]>([
    false,
    false,
    false,
  ]);
  const [matchedCells, setMatchedCells] = useState<Set<number>>(new Set());
  const [lastSummary, setLastSummary] = useState<string>(
    'Match 3 in any row, column, or diagonal to summon squads & jackpots!'
  );
  const timersRef = useRef<number[]>([]);

  useEffect(() => {
    return () => {
      timersRef.current.forEach((id) => window.clearTimeout(id));
    };
  }, []);

  const isSpinning = spinningCols[0] || spinningCols[1] || spinningCols[2];
  const canPay = snap.freeSpins > 0 || snap.resources.gold >= snap.spinCost;

  const handlePullLever = () => {
    if (isSpinning) return;
    const result = onSpin();
    if (!result) return;

    setMatchedCells(new Set());
    setSpinningCols([true, true, true]);
    setLastSummary('Spinning the Radiant Reliquary...');

    const finalGrid = result.grid;
    const lockedCols = [false, false, false];

    const animInterval = window.setInterval(() => {
      setDisplayGrid(
        finalGrid.map((finalSym, idx) => {
          const col = idx % 3;
          if (lockedCols[col]) return finalSym;
          return ALL_SYMBOLS[Math.floor(Math.random() * ALL_SYMBOLS.length)];
        })
      );
    }, 60);

    // Lock col 0 at 220ms, col 1 at 400ms, col 2 at 580ms
    const t1 = window.setTimeout(() => {
      lockedCols[0] = true;
      sfx.playSpinTick(0);
      setSpinningCols([false, true, true]);
    }, 220);

    const t2 = window.setTimeout(() => {
      lockedCols[1] = true;
      sfx.playSpinTick(1);
      setSpinningCols([false, false, true]);
    }, 400);

    const t3 = window.setTimeout(() => {
      lockedCols[2] = true;
      window.clearInterval(animInterval);
      sfx.playSpinTick(2);
      setSpinningCols([false, false, false]);
      setDisplayGrid(finalGrid);

      const hitSet = new Set<number>();
      result.matches.forEach((m) => {
        m.cells.forEach((c) => hitSet.add(c));
      });
      setMatchedCells(hitSet);

      if (result.matches.length > 0) {
        setLastSummary(result.matches.map((m) => m.rewardText).join(' • '));
      } else if (result.consolationText) {
        setLastSummary(result.consolationText);
      }
    }, 580);

    timersRef.current.push(t1, t2, t3, animInterval);
  };

  return (
    <>
      {/* Docked Right-Side Reliquary Panel */}
      <aside className="pointer-events-auto select-none">
        <div className="pixel-panel-warm w-64 p-2.5">
          {/* Header */}
          <div className="flex items-center justify-between gap-2 pb-1.5 border-b-2 border-[#181425]">
            <div className="flex items-center gap-1.5">
              <Sparkles className="w-4 h-4 text-[#fee761]" />
              <span className="font-pixel text-xs text-[#fee761]">
                Radiant Reliquary
              </span>
            </div>
            <button
              onClick={() => setCollapsed((c) => !c)}
              className="pixel-btn bg-[#262b44] px-1.5 py-0.5 text-xs text-slate-200 cursor-pointer"
              title="Collapse / Expand Reliquary"
            >
              {collapsed ? (
                <ChevronDown className="w-3.5 h-3.5" />
              ) : (
                <ChevronUp className="w-3.5 h-3.5" />
              )}
            </button>
          </div>

          {!collapsed && (
            <div className="mt-2 space-y-2">
              {/* 3x3 Slot Grid */}
              <div className="bg-[#181425] p-1.5 border-2 border-[#181425]">
                <div className="grid grid-cols-3 gap-1.5">
                  {displayGrid.map((sym, idx) => {
                    const col = idx % 3;
                    const colSpinning = spinningCols[col];
                    const isMatched = !isSpinning && matchedCells.has(idx);
                    const info = SLOT_SYMBOL_INFO[sym];
                    return (
                      <div
                        key={idx}
                        title={`${info.label}: ${info.rewardDesc}`}
                        className={`h-14 flex flex-col items-center justify-center border-2 transition-all ${
                          isMatched
                            ? 'bg-[#5c3c18] border-[#fee761] shadow-[0_0_10px_#fee761]'
                            : 'bg-[#262b44] border-[#3a4466]'
                        }`}
                      >
                        <img
                          src={atlas.slotIcons[sym]}
                          alt={info.label}
                          className={`w-8 h-8 pixelated ${
                            colSpinning ? 'animate-bounce opacity-80' : ''
                          }`}
                        />
                        <span className="text-[9px] font-bold text-slate-300 leading-none mt-0.5">
                          {info.label.split(' ')[0]}
                        </span>
                      </div>
                    );
                  })}
                </div>
              </div>

              {/* Outcome Readout */}
              <div className="min-h-8 px-2 py-1 bg-[#181425]/80 border border-[#5a6988]/40 text-[11px] leading-tight text-amber-100 text-center flex items-center justify-center">
                {lastSummary}
              </div>

              {/* Pull Lever Button */}
              <button
                onClick={handlePullLever}
                disabled={isSpinning || !canPay}
                className={`pixel-btn w-full py-2 px-3 font-pixel text-xs flex items-center justify-center gap-2 cursor-pointer ${
                  snap.freeSpins > 0
                    ? 'bg-[#63c74d] text-[#181425]'
                    : 'bg-[#feae34] text-[#181425]'
                }`}
              >
                <span>{isSpinning ? 'SPINNING...' : 'SPIN RELIQUARY'}</span>
                <span className="px-1.5 py-0.5 bg-[#181425] text-[#fee761] text-[10px]">
                  {snap.freeSpins > 0
                    ? `FREE (${snap.freeSpins})`
                    : `${snap.spinCost}g`}
                </span>
              </button>

              {/* Next Relic Core Progress + Star Ascension Fusion */}
              <div className="flex items-center justify-between gap-1.5 pt-0.5">
                <div className="text-[10px] text-slate-300">
                  Relic Core:{' '}
                  <span className="font-pixel text-[#73eff7]">
                    {snap.totalSpins % 3}/3
                  </span>
                </div>

                <button
                  onClick={onFuseTroops}
                  disabled={snap.canAscendCount === 0}
                  className={`pixel-btn px-2 py-1 text-[10px] font-bold flex items-center gap-1 cursor-pointer ${
                    snap.canAscendCount > 0
                      ? 'bg-[#6b267d] text-[#fee761] animate-pulse'
                      : 'bg-[#262b44] text-slate-400'
                  }`}
                  title="Slotbound Ascension: Fuse 3 matching troops into a 2★ or 3★ Champion!"
                >
                  <Star className="w-3 h-3 fill-current" />
                  <span>
                    Ascend 3→★+ ({snap.canAscendCount})
                  </span>
                </button>
              </div>

              {/* Active Relic Cores */}
              {snap.activeRelics.length > 0 && (
                <div className="pt-1 border-t border-[#181425] flex flex-wrap gap-1">
                  {snap.activeRelics.map((rId) => {
                    const relic = RELIC_CORES.find((c) => c.id === rId);
                    if (!relic) return null;
                    return (
                      <span
                        key={rId}
                        title={`${relic.name}: ${relic.description}`}
                        className="px-1.5 py-0.5 text-[10px] font-bold bg-[#181425] border border-slate-600 cursor-help"
                        style={{ color: relic.accentColor }}
                      >
                        ◆ {relic.name.replace(' Core', '')}
                      </span>
                    );
                  })}
                </div>
              )}
            </div>
          )}
        </div>
      </aside>

      {/* Relic Core Imprint Choice Modal (Slotbound Roguelite Core Selection!) */}
      {snap.pendingRelicChoices && (
        <div className="pointer-events-auto fixed inset-0 z-50 bg-black/70 flex items-center justify-center p-4">
          <div className="pixel-panel max-w-2xl w-full p-5 space-y-4">
            <div className="text-center space-y-1">
              <div className="inline-block px-2.5 py-0.5 bg-[#feae34] text-[#181425] font-pixel text-[10px]">
                RELIQUARY RESONANCE UNLOCKED
              </div>
              <h2 className="font-pixel text-lg text-[#fee761]">
                Choose a Relic Core Imprint
              </h2>
              <p className="text-xs text-slate-300">
                Bend Reliquary odds and empower your kingdom for the rest of this
                campaign realm!
              </p>
            </div>

            <div className="grid grid-cols-1 sm:grid-cols-3 gap-3">
              {snap.pendingRelicChoices.map((core) => (
                <button
                  key={core.id}
                  onClick={() => onChooseRelic(core.id)}
                  className="pixel-btn bg-[#3a4466] hover:bg-[#495680] p-3.5 text-left flex flex-col justify-between gap-3 cursor-pointer"
                >
                  <div className="space-y-2">
                    <div className="flex items-center justify-between">
                      <span
                        className="font-pixel text-[10px] uppercase px-1.5 py-0.5 bg-[#181425]"
                        style={{ color: core.accentColor }}
                      >
                        {core.rarity}
                      </span>
                      {core.symbolBoost && (
                        <img
                          src={atlas.slotIcons[core.symbolBoost]}
                          alt={core.symbolBoost}
                          className="w-6 h-6 pixelated"
                        />
                      )}
                    </div>
                    <div
                      className="font-pixel text-xs"
                      style={{ color: core.accentColor }}
                    >
                      {core.name}
                    </div>
                    <p className="text-xs text-slate-200 leading-snug">
                      {core.description}
                    </p>
                  </div>
                  <div className="w-full text-center py-1 bg-[#181425] font-pixel text-[10px] text-[#fee761]">
                    IMPRINT CORE
                  </div>
                </button>
              ))}
            </div>
          </div>
        </div>
      )}
    </>
  );
}
