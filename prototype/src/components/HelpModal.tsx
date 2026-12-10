import { X } from 'lucide-react';

interface HelpModalProps {
  onClose: () => void;
}

export function HelpModal({ onClose }: HelpModalProps) {
  return (
    <div className="pointer-events-auto fixed inset-0 z-50 bg-black/75 flex items-center justify-center p-4">
      <div className="pixel-panel max-w-2xl w-full p-5 space-y-4 max-h-[90vh] overflow-y-auto">
        <div className="flex items-center justify-between border-b-2 border-[#181425] pb-2">
          <h2 className="font-pixel text-lg text-[#fee761]">
            Radiant Realms • Commander’s Field Guide
          </h2>
          <button
            onClick={onClose}
            className="pixel-btn bg-[#3a4466] p-1.5 text-white cursor-pointer"
          >
            <X className="w-4 h-4" />
          </button>
        </div>

        <div className="grid grid-cols-1 sm:grid-cols-2 gap-3 text-xs text-slate-200">
          <div className="bg-[#181425] p-3 border-2 border-[#3a4466] space-y-1.5">
            <div className="font-pixel text-[#73eff7] text-xs">
              1. Kingdom & Economy
            </div>
            <p>
              • Build <strong>Timber Cottages</strong> for +6 Pop & passive Gold
              taxes, <strong>Windmill Farms</strong> for steady Food, and{' '}
              <strong>Lumber / Stone Camps</strong> near deposits.
            </p>
            <p>
              • Assign Serf roles with the <strong>+/- buttons</strong> next to
              the Minimap, or select Serfs and Right-Click any resource!
            </p>
          </div>

          <div className="bg-[#181425] p-3 border-2 border-[#3a4466] space-y-1.5">
            <div className="font-pixel text-[#fee761] text-xs">
              2. Radiant Reliquary (3x3 Spin)
            </div>
            <p>
              • Spend Gold or Free Spins on the <strong>3x3 Reliquary</strong>{' '}
              to summon bonus troops, resources, and Legendary Prism Paladins!
            </p>
            <p>
              • Every 3 spins unlocks a <strong>Relic Core</strong>. Use{' '}
              <strong>Ascend 3→★+</strong> to fuse 3 matching units into giant
              2★ and 3★ Champions!
            </p>
          </div>

          <div className="bg-[#181425] p-3 border-2 border-[#3a4466] space-y-1.5">
            <div className="font-pixel text-[#99e550] text-xs">
              3. Commanding Troops
            </div>
            <p>
              • <strong>Left-Click / Drag</strong> to box-select troops (or
              press <strong>F</strong> to select your whole army).
            </p>
            <p>
              • <strong>Right-Click</strong> anywhere on the open map to Move,
              or Right-Click enemies to attack! Toggle{' '}
              <strong>Storm Enemy!</strong> stance to march on all Dread Camps.
            </p>
          </div>

          <div className="bg-[#181425] p-3 border-2 border-[#3a4466] space-y-1.5">
            <div className="font-pixel text-[#f04f58] text-xs">
              4. Keyboard Shortcuts
            </div>
            <ul className="space-y-0.5">
              <li>
                <strong>WASD / Arrows</strong>: Pan Camera •{' '}
                <strong>Scroll</strong>: Zoom
              </li>
              <li>
                <strong>1–9</strong>: Quick-build Structures
              </li>
              <li>
                <strong>Q</strong>: Hero Solar Flare Spell •{' '}
                <strong>F</strong>: Select All Army
              </li>
              <li>
                <strong>T</strong>: Royal Codex Tech •{' '}
                <strong>Space</strong>: Pause
              </li>
            </ul>
          </div>
        </div>

        <div className="text-right">
          <button
            onClick={onClose}
            className="pixel-btn bg-[#feae34] text-[#181425] px-4 py-1.5 font-pixel text-xs cursor-pointer"
          >
            Back to Battle
          </button>
        </div>
      </div>
    </div>
  );
}
