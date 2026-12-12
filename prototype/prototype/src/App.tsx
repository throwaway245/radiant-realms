import { Crown, RotateCcw, Skull, Trophy } from 'lucide-react';
import React, { useEffect, useMemo, useRef, useState } from 'react';
import { BottomCommandHud } from './components/BottomCommandHud';
import { HelpModal } from './components/HelpModal';
import { RelicChoiceModal, RelicTray } from './components/RelicChoiceModal';
import { TechModal } from './components/TechModal';
import { TitleScreen } from './components/TitleScreen';
import { TopResourceBar } from './components/TopResourceBar';
import { RadiantRealmsEngine } from './game/engine';
import { BUILDING_DEFS, CAMPAIGN_REALMS } from './game/realms';
import { sfx } from './game/sound';
import { getSpriteAtlas } from './game/sprites';
import { GameSnapshot, PlayerBuildingKind } from './game/types';

const HOTKEY_BUILDINGS: Record<string, PlayerBuildingKind> = {
  '1': 'cottage',
  '2': 'lumber_camp',
  '3': 'quarry',
  '4': 'windmill',
  '5': 'barracks',
  '6': 'archery_range',
  '7': 'watchtower',
  '8': 'blacksmith',
  '9': 'sun_sanctum',
  '0': 'stone_wall',
};

export default function App() {
  const [screen, setScreen] = useState<'title' | 'game'>('title');
  const [snap, setSnap] = useState<GameSnapshot | null>(null);
  const [showTechModal, setShowTechModal] = useState(false);
  const [showHelpModal, setShowHelpModal] = useState(false);
  const [muted, setMuted] = useState(false);

  const canvasRef = useRef<HTMLCanvasElement | null>(null);
  const minimapRef = useRef<HTMLCanvasElement | null>(null);
  const keysHeld = useRef<Set<string>>(new Set());
  const middlePanRef = useRef<{
    active: boolean;
    lastX: number;
    lastY: number;
  }>({ active: false, lastX: 0, lastY: 0 });
  const lastClickRef = useRef<{ time: number; unitKind: string | null }>({
    time: 0,
    unitKind: null,
  });

  const atlas = useMemo(() => getSpriteAtlas(), []);
  const engineRef = useRef<RadiantRealmsEngine | null>(null);

  if (!engineRef.current) {
    engineRef.current = new RadiantRealmsEngine((nextSnap) => {
      setSnap(nextSnap);
    });
  }
  const engine = engineRef.current;

  // Handy for debugging / automated playtests.
  useEffect(() => {
    (window as unknown as { __rr?: RadiantRealmsEngine }).__rr = engine;
  }, [engine]);

  const startCampaignRealm = (realmId: number) => {
    sfx.playClick();
    setShowTechModal(false);
    setShowHelpModal(false);
    engine.startRealm(realmId);
    setScreen('game');
    setTimeout(centerOnKeep, 0);
  };

  const centerOnKeep = () => {
    const keep = engine.buildings.find(
      (b) => b.faction === 'player' && b.kind === 'keep'
    );
    if (!keep) return;
    engine.camX = keep.x - window.innerWidth / (2 * engine.zoom);
    engine.camY = keep.y - window.innerHeight / (2 * engine.zoom) + 70;
  };

  // Main 60fps Game & Render Loop
  useEffect(() => {
    if (screen !== 'game') return;

    let animId = 0;
    let lastTime = performance.now();

    const handleResize = () => {
      if (canvasRef.current) {
        canvasRef.current.width = window.innerWidth;
        canvasRef.current.height = window.innerHeight;
      }
    };
    handleResize();
    window.addEventListener('resize', handleResize);

    const frame = (now: number) => {
      const dt = Math.min(0.05, (now - lastTime) / 1000);
      lastTime = now;

      // Keyboard Camera Panning
      const panSpeed = (460 / engine.zoom) * dt;
      const keys = keysHeld.current;
      if (keys.has('w') || keys.has('arrowup')) engine.camY -= panSpeed;
      if (keys.has('s') || keys.has('arrowdown')) engine.camY += panSpeed;
      if (keys.has('a_pan') || keys.has('arrowleft')) engine.camX -= panSpeed;
      if (keys.has('d') || keys.has('arrowright')) engine.camX += panSpeed;

      // Clamp camera cleanly
      const viewW = canvasRef.current?.width || window.innerWidth;
      const viewH = canvasRef.current?.height || window.innerHeight;
      engine.clampCamera(viewW, viewH);

      engine.update(dt);

      if (canvasRef.current) {
        const ctx = canvasRef.current.getContext('2d');
        if (ctx) {
          engine.render(ctx, viewW, viewH);
        }
      }

      if (minimapRef.current) {
        const mctx = minimapRef.current.getContext('2d');
        if (mctx) {
          engine.renderMinimap(
            mctx,
            minimapRef.current.width,
            minimapRef.current.height,
            viewW,
            viewH
          );
        }
      }

      animId = requestAnimationFrame(frame);
    };

    animId = requestAnimationFrame(frame);
    return () => {
      cancelAnimationFrame(animId);
      window.removeEventListener('resize', handleResize);
    };
  }, [screen, engine]);

  // Keyboard Shortcuts
  useEffect(() => {
    if (screen !== 'game') return;

    const onKeyDown = (e: KeyboardEvent) => {
      const k = e.key.toLowerCase();
      if (k === 'w' || k === 'arrowup') keysHeld.current.add(k);
      if (k === 's' || k === 'arrowdown') keysHeld.current.add(k);
      if (k === 'd' || k === 'arrowright') keysHeld.current.add(k);
      if (k === 'arrowleft') keysHeld.current.add('arrowleft');
      if (k === 'a') {
        // If units are selected & not already holding WASD, allow A pan AND quick A-move via HUD, let's pan with A smoothly!
        keysHeld.current.add('a_pan');
      }

      if (e.repeat) return;

      if (k === 'escape') {
        if (showTechModal) {
          setShowTechModal(false);
          return;
        }
        if (showHelpModal) {
          setShowHelpModal(false);
          return;
        }
        engine.placingBuilding = null;
        engine.targetingSolarFlare = false;
        engine.commandMode = 'normal';
        engine.selectedBuildingId = null;
        engine.selectedNodeId = null;
        engine.selectedUnitIds.clear();
        engine.emitSnapshot();
      } else if (k === ' ') {
        e.preventDefault();
        engine.paused = !engine.paused;
        engine.emitSnapshot();
      } else if (k === 't') {
        setShowTechModal((v) => !v);
      } else if (k === 'f') {
        engine.selectAllArmy();
      } else if (k === 'h') {
        centerOnKeep();
      } else if (k === 'q') {
        const warden = engine.units.find(
          (u) => u.faction === 'player' && u.kind === 'warden'
        );
        if (warden && warden.abilityCooldown <= 0) {
          engine.targetingSolarFlare = !engine.targetingSolarFlare;
          engine.placingBuilding = null;
          engine.emitSnapshot();
        }
      } else if (k === 'x') {
        if (engine.selectedUnitIds.size > 0) {
          engine.commandMode = engine.commandMode === 'attack' ? 'normal' : 'attack';
          engine.emitSnapshot();
        }
      } else if (HOTKEY_BUILDINGS[k]) {
        const bKind = HOTKEY_BUILDINGS[k];
        const def = BUILDING_DEFS[bKind];
        if (!def.requiresTech || engine.unlockedTechs.has(def.requiresTech)) {
          engine.placingBuilding =
            engine.placingBuilding === bKind ? null : bKind;
          engine.targetingSolarFlare = false;
          engine.selectedBuildingId = null;
          engine.selectedUnitIds.clear();
          engine.emitSnapshot();
        } else {
          setShowTechModal(true);
        }
      }
    };

    const onKeyUp = (e: KeyboardEvent) => {
      const k = e.key.toLowerCase();
      keysHeld.current.delete(k);
      if (k === 'a') keysHeld.current.delete('a_pan');
    };

    window.addEventListener('keydown', onKeyDown);
    window.addEventListener('keyup', onKeyUp);
    return () => {
      window.removeEventListener('keydown', onKeyDown);
      window.removeEventListener('keyup', onKeyUp);
      keysHeld.current.clear();
    };
  }, [screen, engine, showTechModal, showHelpModal]);

  const toWorldCoords = (clientX: number, clientY: number) => {
    const rect = canvasRef.current?.getBoundingClientRect();
    const sx = clientX - (rect?.left || 0);
    const sy = clientY - (rect?.top || 0);
    return {
      wx: sx / engine.zoom + engine.camX,
      wy: sy / engine.zoom + engine.camY,
    };
  };

  const handleCanvasMouseDown = (e: React.MouseEvent<HTMLCanvasElement>) => {
    const { wx, wy } = toWorldCoords(e.clientX, e.clientY);
    engine.hoverWorldX = wx;
    engine.hoverWorldY = wy;

    // Middle mouse button or Alt+Left pan
    if (e.button === 1 || (e.button === 0 && e.altKey)) {
      e.preventDefault();
      middlePanRef.current = {
        active: true,
        lastX: e.clientX,
        lastY: e.clientY,
      };
      return;
    }

    // Right-Click
    if (e.button === 2) {
      e.preventDefault();
      if (
        engine.placingBuilding ||
        engine.targetingSolarFlare ||
        engine.commandMode !== 'normal'
      ) {
        engine.placingBuilding = null;
        engine.targetingSolarFlare = false;
        engine.commandMode = 'normal';
        engine.emitSnapshot();
        return;
      }
      engine.issueRightClickCommand(wx, wy);
      return;
    }

    // Left-Click
    if (e.button === 0) {
      if (engine.targetingSolarFlare) {
        engine.castSolarFlareAt(wx, wy);
        return;
      }

      if (engine.placingBuilding) {
        // Buildings go exactly where the cursor is — no grid. Shift = keep placing.
        const kind = engine.placingBuilding;
        const ok = engine.tryPlaceBuilding(kind, wx, wy);
        if (ok && e.shiftKey && engine.canAfford(BUILDING_DEFS[kind].cost)) {
          engine.placingBuilding = kind;
          engine.emitSnapshot();
        }
        return;
      }

      if (engine.commandMode === 'attack' && engine.selectedUnitIds.size > 0) {
        engine.issueRightClickCommand(wx, wy);
        return;
      }

      engine.dragBox = { startX: wx, startY: wy, endX: wx, endY: wy };
    }
  };

  const handleCanvasMouseMove = (e: React.MouseEvent<HTMLCanvasElement>) => {
    if (middlePanRef.current.active) {
      const dx = e.clientX - middlePanRef.current.lastX;
      const dy = e.clientY - middlePanRef.current.lastY;
      middlePanRef.current.lastX = e.clientX;
      middlePanRef.current.lastY = e.clientY;
      engine.camX -= dx / engine.zoom;
      engine.camY -= dy / engine.zoom;
      return;
    }

    const { wx, wy } = toWorldCoords(e.clientX, e.clientY);
    engine.hoverWorldX = wx;
    engine.hoverWorldY = wy;

    if (engine.dragBox) {
      engine.dragBox.endX = wx;
      engine.dragBox.endY = wy;
    }
  };

  const handleCanvasMouseUp = (e: React.MouseEvent<HTMLCanvasElement>) => {
    if (middlePanRef.current.active) {
      middlePanRef.current.active = false;
      return;
    }

    if (e.button !== 0 || !engine.dragBox) return;

    const box = engine.dragBox;
    engine.dragBox = null;

    const bw = Math.abs(box.endX - box.startX);
    const bh = Math.abs(box.endY - box.startY);

    if (bw > 14 || bh > 14) {
      // Box Multi-Selection!
      const minX = Math.min(box.startX, box.endX);
      const maxX = Math.max(box.startX, box.endX);
      const minY = Math.min(box.startY, box.endY);
      const maxY = Math.max(box.startY, box.endY);

      const inBox = engine.units.filter(
        (u) =>
          u.faction === 'player' &&
          u.x >= minX &&
          u.x <= maxX &&
          u.y >= minY &&
          u.y <= maxY
      );
      const combatInBox = inBox.filter((u) => u.kind !== 'serf');
      const finalUnits = combatInBox.length > 0 ? combatInBox : inBox;

      engine.selectedUnitIds = new Set(finalUnits.map((u) => u.id));
      engine.selectedBuildingId = null;
      engine.selectedNodeId = null;
      if (finalUnits.length > 0) sfx.playClick();
      engine.emitSnapshot();
      return;
    }

    // Single Point Click Selection
    const wx = box.endX;
    const wy = box.endY;

    // 1. Player Unit hit?
    const clickedUnit = engine.units.find(
      (u) =>
        u.faction === 'player' && Math.hypot(u.x - wx, u.y - 12 - wy) < 24
    );
    if (clickedUnit) {
      const now = performance.now();
      const isDoubleClick =
        now - lastClickRef.current.time < 320 &&
        lastClickRef.current.unitKind === clickedUnit.kind;
      lastClickRef.current = { time: now, unitKind: clickedUnit.kind };

      engine.selectedBuildingId = null;
      engine.selectedNodeId = null;
      if (isDoubleClick) {
        // Select all friendly units of same kind!
        engine.selectedUnitIds = new Set(
          engine.units
            .filter(
              (u) => u.faction === 'player' && u.kind === clickedUnit.kind
            )
            .map((u) => u.id)
        );
      } else {
        engine.selectedUnitIds = new Set([clickedUnit.id]);
      }
      sfx.playClick();
      engine.emitSnapshot();
      return;
    }

    // 2. Building hit?
    const clickedBld = engine.buildings.find(
      (b) =>
        engine.isBuildingSeen(b) &&
        wx >= b.x - b.pw / 2 &&
        wx <= b.x + b.pw / 2 &&
        wy >= b.y - b.ph / 2 - 30 &&
        wy <= b.y + b.ph / 2
    );
    if (clickedBld) {
      engine.selectedUnitIds.clear();
      engine.selectedNodeId = null;
      engine.selectedBuildingId = clickedBld.id;
      sfx.playClick();
      engine.emitSnapshot();
      return;
    }

    // 3. Resource Node hit?
    const clickedNode = engine.nodes.find(
      (n) => Math.hypot(n.x - wx, n.y - wy) < 26 && engine.fog.isExplored(n.x, n.y)
    );
    if (clickedNode) {
      engine.selectedUnitIds.clear();
      engine.selectedBuildingId = null;
      engine.selectedNodeId = clickedNode.id;
      sfx.playClick();
      engine.emitSnapshot();
      return;
    }

    // Deselect
    engine.selectedUnitIds.clear();
    engine.selectedBuildingId = null;
    engine.selectedNodeId = null;
    engine.emitSnapshot();
  };

  const handleWheel = (e: React.WheelEvent<HTMLCanvasElement>) => {
    const levels = [0.75, 1, 1.25, 1.5];
    const curIdx = levels.reduce(
      (best, val, idx) =>
        Math.abs(val - engine.zoom) < Math.abs(levels[best] - engine.zoom)
          ? idx
          : best,
      1
    );
    const nextIdx =
      e.deltaY < 0
        ? Math.min(levels.length - 1, curIdx + 1)
        : Math.max(0, curIdx - 1);
    if (nextIdx !== curIdx) {
      const before = toWorldCoords(e.clientX, e.clientY);
      engine.zoom = levels[nextIdx];
      const after = toWorldCoords(e.clientX, e.clientY);
      engine.camX += before.wx - after.wx;
      engine.camY += before.wy - after.wy;
    }
  };

  if (screen === 'title') {
    return <TitleScreen onStartRealm={startCampaignRealm} />;
  }

  return (
    <div className="relative w-screen h-screen overflow-hidden bg-[#181425]">
      {/* Full-viewport top-down, front-facing pixel art world canvas */}
      <canvas
        ref={canvasRef}
        onMouseDown={handleCanvasMouseDown}
        onMouseMove={handleCanvasMouseMove}
        onMouseUp={handleCanvasMouseUp}
        onWheel={handleWheel}
        onContextMenu={(e) => e.preventDefault()}
        className={`block w-full h-full pixelated ${
          snap?.targetingSolarFlare || snap?.commandMode === 'attack'
            ? 'cursor-crosshair'
            : snap?.placingBuilding
            ? 'cursor-cell'
            : 'cursor-default'
        }`}
      />

      {/* HUD Overlay Layer */}
      {snap && (
        <div className="pointer-events-none fixed inset-0 flex flex-col justify-between z-20">
          {/* Top Bar + Right Docked Reliquary + Event Banner */}
          <div className="space-y-2">
            <TopResourceBar
              snap={snap}
              atlas={atlas}
              muted={muted}
              onToggleMute={() => {
                sfx.muted = !muted;
                setMuted(!muted);
              }}
              onTogglePause={() => {
                engine.paused = !engine.paused;
                engine.emitSnapshot();
              }}
              onSetSpeed={(spd) => {
                engine.speed = spd;
                engine.emitSnapshot();
              }}
              onOpenTech={() => setShowTechModal(true)}
              onCallWaveEarly={() => engine.callWaveEarly()}
              onSelectAllArmy={() => engine.selectAllArmy()}
              onOpenHelp={() => setShowHelpModal(true)}
              onExitToMenu={() => setScreen('title')}
            />

            <div className="flex items-start justify-between px-3">
              {/* Floating Event Banner */}
              <div className="flex-1 flex justify-center pr-4">
                {snap.eventBanner && (
                  <div
                    className={`pixel-panel px-4 py-1.5 font-pixel text-xs shadow-lg ${
                      snap.eventBanner.tone === 'warning'
                        ? 'bg-[#68182c] text-[#fee761]'
                        : snap.eventBanner.tone === 'gold'
                        ? 'bg-[#262b44] text-[#fee761]'
                        : 'bg-[#262b44] text-[#73eff7]'
                    }`}
                  >
                    {snap.eventBanner.text}
                  </div>
                )}
              </div>

              {/* Realm exploration + claimed Relics */}
              <RelicTray snap={snap} />
            </div>
          </div>

          {/* Bottom Settlers/Northgard Minimap, Worker Roles & Kingdom Build/Command Bar */}
          <BottomCommandHud
            snap={snap}
            engine={engine}
            atlas={atlas}
            minimapRef={minimapRef}
            onCenterKeep={centerOnKeep}
            onStartPlaceBuilding={(kind) => {
              engine.placingBuilding = kind;
              engine.targetingSolarFlare = false;
              engine.selectedBuildingId = null;
              engine.selectedNodeId = null;
              engine.emitSnapshot();
            }}
            onQueueUnit={(bId, uKind) => engine.queueUnitTraining(bId, uKind)}
            onUpgradeKeep={() => engine.upgradeKeep()}
            onAdjustWorker={(role, delta) => engine.adjustWorkerRole(role, delta)}
            onSetStance={(st) => engine.setArmyStance(st)}
            onTriggerSolarFlare={() => {
              engine.targetingSolarFlare = !engine.targetingSolarFlare;
              engine.placingBuilding = null;
              engine.emitSnapshot();
            }}
            onToggleAttackMove={() => {
              engine.commandMode =
                engine.commandMode === 'attack' ? 'normal' : 'attack';
              engine.emitSnapshot();
            }}
            onOpenTech={() => setShowTechModal(true)}
            onClearSelection={() => {
              engine.selectedBuildingId = null;
              engine.selectedNodeId = null;
              engine.selectedUnitIds.clear();
              engine.emitSnapshot();
            }}
          />
        </div>
      )}

      {/* Relic choice (earned by razing camps / slaying bosses) */}
      {snap && snap.pendingRelicChoices && (
        <RelicChoiceModal
          choices={snap.pendingRelicChoices}
          onChoose={(id) => engine.chooseRelic(id)}
        />
      )}

      {/* Royal Codex Tech Modal */}
      {snap && showTechModal && (
        <TechModal
          snap={snap}
          atlas={atlas}
          onUnlock={(id) => engine.unlockTech(id)}
          onUpgradeKeep={() => engine.upgradeKeep()}
          onClose={() => setShowTechModal(false)}
        />
      )}

      {/* Field Guide Help Modal */}
      {showHelpModal && <HelpModal onClose={() => setShowHelpModal(false)} />}

      {/* Campaign Victory / Defeat Modal */}
      {snap && (snap.status === 'victory' || snap.status === 'defeat') && (
        <div className="fixed inset-0 z-50 bg-black/80 flex items-center justify-center p-4">
          <div className="pixel-panel max-w-md w-full p-6 text-center space-y-4">
            <div className="flex justify-center">
              {snap.status === 'victory' ? (
                <div className="w-16 h-16 bg-[#feae34] border-3 border-[#181425] flex items-center justify-center">
                  <Trophy className="w-9 h-9 text-[#181425]" />
                </div>
              ) : (
                <div className="w-16 h-16 bg-[#b8253a] border-3 border-[#181425] flex items-center justify-center">
                  <Skull className="w-9 h-9 text-white" />
                </div>
              )}
            </div>

            <div className="space-y-1">
              <h2 className="font-pixel text-2xl text-[#fee761]">
                {snap.status === 'victory'
                  ? 'REALM CONQUERED!'
                  : 'RADIANT KEEP FALLEN'}
              </h2>
              <p className="text-xs text-slate-300">
                {snap.status === 'victory'
                  ? `You shattered every Dread Stronghold in ${snap.realmName}!`
                  : 'The Dread Horde overwhelmed your citadel. Rebuild and strike back!'}
              </p>
            </div>

            <div className="grid grid-cols-4 gap-2 bg-[#181425] p-3 border-2 border-[#3a4466] text-xs">
              <div>
                <div className="text-slate-400 text-[10px]">Time</div>
                <div className="font-pixel text-white">
                  {Math.floor(snap.timeElapsed / 60)}m{' '}
                  {Math.floor(snap.timeElapsed % 60)}s
                </div>
              </div>
              <div>
                <div className="text-slate-400 text-[10px]">Waves</div>
                <div className="font-pixel text-[#99e550]">
                  {snap.waveNumber}
                </div>
              </div>
              <div>
                <div className="text-slate-400 text-[10px]">Camps</div>
                <div className="font-pixel text-[#fee761]">
                  {snap.campsRazed}
                </div>
              </div>
              <div>
                <div className="text-slate-400 text-[10px]">Foes slain</div>
                <div className="font-pixel text-[#f04f58]">{snap.kills}</div>
              </div>
            </div>

            <div className="flex flex-col sm:flex-row gap-2.5 pt-2">
              {snap.status === 'victory' &&
                snap.realmId < CAMPAIGN_REALMS.length && (
                  <button
                    onClick={() => startCampaignRealm(snap.realmId + 1)}
                    className="pixel-btn flex-1 py-2.5 bg-[#63c74d] text-[#181425] font-pixel text-xs flex items-center justify-center gap-1.5 cursor-pointer"
                  >
                    <Crown className="w-4 h-4" />
                    <span>Next Realm</span>
                  </button>
                )}

              <button
                onClick={() => startCampaignRealm(snap.realmId)}
                className="pixel-btn flex-1 py-2.5 bg-[#feae34] text-[#181425] font-pixel text-xs flex items-center justify-center gap-1.5 cursor-pointer"
              >
                <RotateCcw className="w-4 h-4" />
                <span>Play Again</span>
              </button>

              <button
                onClick={() => setScreen('title')}
                className="pixel-btn flex-1 py-2.5 bg-[#3a4466] text-white font-pixel text-xs cursor-pointer"
              >
                Campaign Map
              </button>
            </div>
          </div>
        </div>
      )}
    </div>
  );
}
