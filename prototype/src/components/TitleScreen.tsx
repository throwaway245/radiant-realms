import { Crown, Play, Shield, Sparkles, Swords } from 'lucide-react';
import { useState } from 'react';
import { CAMPAIGN_REALMS } from '../game/realms';
import { getSpriteAtlas } from '../game/sprites';

interface TitleScreenProps {
  onStartRealm: (realmId: number) => void;
}

export function TitleScreen({ onStartRealm }: TitleScreenProps) {
  const atlas = getSpriteAtlas();
  const [selectedId, setSelectedId] = useState<number>(1);
  const highestUnlocked = (() => {
    try {
      return Number(localStorage.getItem('radiant_realms_unlocked') || '1');
    } catch {
      return 1;
    }
  })();

  const selectedRealm =
    CAMPAIGN_REALMS.find((r) => r.id === selectedId) || CAMPAIGN_REALMS[0];

  return (
    <div className="min-h-screen w-full bg-[#181425] text-white flex flex-col items-center justify-center p-4 overflow-y-auto relative">
      {/* Subtle pixel starfield / grid backdrop */}
      <div
        className="pointer-events-none fixed inset-0 opacity-20"
        style={{
          backgroundImage:
            'radial-gradient(#feae34 1.5px, transparent 1.5px), radial-gradient(#73eff7 1px, transparent 1px)',
          backgroundSize: '48px 48px',
          backgroundPosition: '0 0, 24px 24px',
        }}
      />

      <div className="relative z-10 max-w-5xl w-full space-y-5 my-4">
        {/* Hero Pixel Diorama Header */}
        <div className="pixel-panel overflow-hidden">
          <div className="bg-gradient-to-b from-[#193d73] via-[#2868c7] to-[#63c74d] pt-6 pb-3 px-6 relative border-b-4 border-[#181425]">
            <div className="flex flex-col items-center text-center space-y-2">
              <span className="px-3 py-0.5 bg-[#181425] text-[#fee761] font-pixel text-[10px] tracking-wider border border-[#feae34]">
                EARLY PROTOTYPE v0.1 • CAMPAIGN RTS & RELIQUARY BUILDER
              </span>
              <h1 className="font-pixel text-3xl sm:text-5xl text-[#fee761] drop-shadow-[0_4px_0_#181425]">
                RADIANT REALMS
              </h1>
              <p className="max-w-2xl text-xs sm:text-sm font-medium text-white drop-shadow-[0_2px_0_#181425]">
                Build a bustling 2.5D pixel-art kingdom on an open frontier,
                gather resources, spin the 3×3 Radiant Reliquary to ascend ★
                Champions, and raze the Dread Stronghold!
              </p>
            </div>

            {/* Pixel Sprite Showcase Strip */}
            <div className="mt-5 flex items-end justify-center gap-4 sm:gap-7 pt-2">
              <img
                src={atlas.buildingIcons.windmill}
                alt="Windmill"
                className="w-12 h-12 sm:w-14 sm:h-14 pixelated"
              />
              <img
                src={atlas.unitIcons.serf}
                alt="Serf"
                className="w-9 h-9 pixelated"
              />
              <img
                src={atlas.buildingIcons.keep}
                alt="Radiant Keep"
                className="w-16 h-16 sm:w-20 sm:h-20 pixelated"
              />
              <img
                src={atlas.unitIcons.warden}
                alt="Radiant Warden"
                className="w-11 h-11 pixelated"
              />
              <img
                src={atlas.unitIcons.prism_paladin}
                alt="Prism Paladin"
                className="w-12 h-12 pixelated"
              />
              <img
                src={atlas.unitIcons.sunweaver}
                alt="Sunweaver"
                className="w-10 h-10 pixelated hidden sm:block"
              />
              <img
                src={atlas.buildingIcons.enemy_stronghold}
                alt="Dread Stronghold"
                className="w-16 h-16 sm:w-20 sm:h-20 pixelated"
              />
            </div>
          </div>

          {/* 4 Pillar Highlights */}
          <div className="grid grid-cols-2 sm:grid-cols-4 gap-2 p-3 bg-[#1f243a] text-xs">
            <div className="bg-[#181425] p-2.5 border border-[#3a4466] flex items-start gap-2">
              <Crown className="w-4 h-4 text-[#feae34] shrink-0 mt-0.5" />
              <div>
                <div className="font-pixel text-[10px] text-[#fee761]">
                  Open Kingdom RTS
                </div>
                <div className="text-[11px] text-slate-300">
                  Settlers & Northgard economy—no locked region borders!
                </div>
              </div>
            </div>
            <div className="bg-[#181425] p-2.5 border border-[#3a4466] flex items-start gap-2">
              <Sparkles className="w-4 h-4 text-[#73eff7] shrink-0 mt-0.5" />
              <div>
                <div className="font-pixel text-[10px] text-[#73eff7]">
                  3×3 Slot Reliquary
                </div>
                <div className="text-[11px] text-slate-300">
                  Slotbound spins, Relic Cores & 1★→3★ troop fusion!
                </div>
              </div>
            </div>
            <div className="bg-[#181425] p-2.5 border border-[#3a4466] flex items-start gap-2">
              <Shield className="w-4 h-4 text-[#99e550] shrink-0 mt-0.5" />
              <div>
                <div className="font-pixel text-[10px] text-[#99e550]">
                  Arclands 2.5D Art
                </div>
                <div className="text-[11px] text-slate-300">
                  45° front-facing pixel art with thick dark outlines.
                </div>
              </div>
            </div>
            <div className="bg-[#181425] p-2.5 border border-[#3a4466] flex items-start gap-2">
              <Swords className="w-4 h-4 text-[#f04f58] shrink-0 mt-0.5" />
              <div>
                <div className="font-pixel text-[10px] text-[#f04f58]">
                  Defend & Conquer
                </div>
                <div className="text-[11px] text-slate-300">
                  Repel Raider Waves, unlock tech & siege enemy holds.
                </div>
              </div>
            </div>
          </div>
        </div>

        {/* Campaign Realm Selector */}
        <div className="grid grid-cols-1 lg:grid-cols-3 gap-4">
          <div className="lg:col-span-2 pixel-panel p-4 space-y-3">
            <div className="flex items-center justify-between">
              <h2 className="font-pixel text-sm text-[#fee761]">
                Select Campaign Realm
              </h2>
              <span className="text-xs text-slate-300">
                All 3 Realms Playable in Early Access
              </span>
            </div>

            <div className="grid grid-cols-1 sm:grid-cols-3 gap-2.5">
              {CAMPAIGN_REALMS.map((r) => {
                const active = r.id === selectedId;
                const cleared = r.id < highestUnlocked;
                const biomeBg =
                  r.biome === 'meadow'
                    ? '#265c42'
                    : r.biome === 'amber'
                    ? '#733e39'
                    : '#3b1747';

                return (
                  <button
                    key={r.id}
                    onClick={() => setSelectedId(r.id)}
                    style={active ? { backgroundColor: biomeBg } : undefined}
                    className={`pixel-btn p-3 text-left flex flex-col justify-between gap-2 cursor-pointer ${
                      active
                        ? 'ring-2 ring-[#fee761] text-white'
                        : 'bg-[#1f243a] hover:bg-[#2c3352] text-slate-200'
                    }`}
                  >
                    <div className="space-y-1">
                      <div className="flex items-center justify-between text-[10px]">
                        <span className="font-pixel text-[#fee761]">
                          REALM {r.id}
                        </span>
                        <span
                          className={`px-1.5 py-0.2 bg-[#181425] font-bold ${
                            r.difficulty === 'Normal'
                              ? 'text-[#99e550]'
                              : r.difficulty === 'Challenging'
                              ? 'text-[#feae34]'
                              : 'text-[#f04f58]'
                          }`}
                        >
                          {r.difficulty}
                        </span>
                      </div>
                      <div className="font-pixel text-xs text-white">
                        {r.name}
                      </div>
                      <div className="text-[11px] text-slate-300">
                        {r.subtitle}
                      </div>
                    </div>

                    <div className="text-[10px] font-pixel text-[#73eff7]">
                      {cleared ? '★ CLEARED' : 'READY TO LAUNCH'}
                    </div>
                  </button>
                );
              })}
            </div>

            {/* Selected Realm Details */}
            <div className="bg-[#181425] border-2 border-[#3a4466] p-3.5 space-y-2">
              <div className="flex flex-wrap items-center justify-between gap-2">
                <div>
                  <span className="font-pixel text-sm text-[#fee761]">
                    {selectedRealm.name}
                  </span>
                  <span className="ml-2 text-xs text-slate-400">
                    {selectedRealm.subtitle}
                  </span>
                </div>
                <span className="text-xs text-[#73eff7] font-semibold">
                  {selectedRealm.unlockDescription}
                </span>
              </div>
              <p className="text-xs text-slate-200 leading-relaxed">
                {selectedRealm.description}
              </p>
            </div>
          </div>

          {/* Launch & Quick Controls Card */}
          <div className="pixel-panel p-4 flex flex-col justify-between gap-4">
            <div className="space-y-2.5">
              <h3 className="font-pixel text-sm text-[#73eff7]">
                Quick Controls
              </h3>
              <ul className="space-y-1.5 text-xs text-slate-200">
                <li className="flex justify-between border-b border-[#181425] pb-1">
                  <span className="text-slate-400">Select / Box-Select</span>
                  <span className="font-bold text-white">Left-Click / Drag</span>
                </li>
                <li className="flex justify-between border-b border-[#181425] pb-1">
                  <span className="text-slate-400">Move / Gather / Attack</span>
                  <span className="font-bold text-[#99e550]">Right-Click</span>
                </li>
                <li className="flex justify-between border-b border-[#181425] pb-1">
                  <span className="text-slate-400">Pan & Zoom Camera</span>
                  <span className="font-bold text-white">WASD / Scroll</span>
                </li>
                <li className="flex justify-between border-b border-[#181425] pb-1">
                  <span className="text-slate-400">Hero Solar Flare</span>
                  <span className="font-bold text-[#fee761]">Key [Q]</span>
                </li>
                <li className="flex justify-between">
                  <span className="text-slate-400">Royal Codex Tech</span>
                  <span className="font-bold text-[#feae34]">Key [T]</span>
                </li>
              </ul>
            </div>

            <button
              onClick={() => onStartRealm(selectedRealm.id)}
              className="pixel-btn w-full py-3.5 px-4 bg-[#63c74d] hover:bg-[#75da5e] text-[#181425] font-pixel text-sm flex items-center justify-center gap-2 cursor-pointer"
            >
              <Play className="w-4 h-4 fill-current" />
              <span>ENTER {selectedRealm.name.toUpperCase()}</span>
            </button>
          </div>
        </div>
      </div>
    </div>
  );
}
