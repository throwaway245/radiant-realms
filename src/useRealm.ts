import { useEffect, useRef, useState, type PointerEvent } from 'react';
import { RadiantRealmsEngine, type RealmSave } from '../prototype/src/game/engine';
import { loadArclandsArt } from '../prototype/src/game/licensedArt';
import { BUILDING_DEFS, CAMPAIGN_REALMS, PIXEL_SCALE, TECH_DEFS, TILE_SIZE, UNIT_DEFS } from '../prototype/src/game/realms';
import { sfx } from '../prototype/src/game/sound';
import { getSpriteAtlas } from '../prototype/src/game/sprites';
import type { GameSnapshot, PlayerBuildingKind, ResourceType, TechId, UnitKind } from '../prototype/src/game/types';
import { buildHotkeys, type CommandTab } from './ui/Hud';

const SAVE = 'radiant-realms-frontier-v1';
const SOUND = 'radiant-realms-muted';
const CAM_KEYS = new Set(['w', 'a', 's', 'd', 'arrowup', 'arrowleft', 'arrowdown', 'arrowright']);
type Point = { x: number; y: number };
type Gesture = { id: number; pan: boolean; touch: boolean; moved: boolean; start: Point; last: Point; world: Point };
type Options = { dialog: boolean; openHelp: () => void; openTech: (id: TechId) => void };

export function stored(key: string) {
  try { return localStorage.getItem(key); } catch { return null; }
}

function loadSave(): RealmSave | null {
  const state = JSON.parse(stored(SAVE) || 'null') as RealmSave | null;
  if (state?.version !== 1 || !CAMPAIGN_REALMS.some((r) => r.id === state.realmId) ||
    !Array.isArray(state.buildings) || !Array.isArray(state.units) || !Array.isArray(state.nodes) ||
    !Array.isArray(state.explored) || !Array.isArray(state.unlockedTechs) || !Array.isArray(state.projectiles) || !Array.isArray(state.activeRelics) ||
    !Number.isFinite(state.elapsed) || state.elapsed < 0 || !Number.isFinite(state.waveTimer) || !Number.isInteger(state.idCounter) ||
    !state.buildings.some((b) => b.kind === 'keep' && b.faction === 'player') || !state.resources) return null;
  if (state.climate && (!['summer', 'winter'].includes(state.climate.season) ||
    !['clear', 'rain', 'snow'].includes(state.climate.weather) ||
    ![state.climate.seasonTimer, state.climate.weatherTimer].every((value) => Number.isFinite(value) && value >= 0) ||
    !Number.isInteger(state.climate.weatherSeed) || state.climate.weatherSeed <= 0)) return null;
  return state;
}

const clamp = (v: number, min: number, max: number) => Math.max(min, Math.min(max, v));

export function useRealm(options: Options) {
  const [snap, setSnap] = useState<GameSnapshot | null>(null);
  const [engine] = useState(() => new RadiantRealmsEngine(setSnap));
  const [tab, setTab] = useState<CommandTab>('build');
  const [muted, setMuted] = useState(() => stored(SOUND) === 'true');
  const [saveAvailable, setSaveAvailable] = useState(true);
  const canvas = useRef<HTMLCanvasElement>(null);
  const minimap = useRef<HTMLCanvasElement>(null);
  const current = useRef(options);
  const keys = useRef(new Set<string>());
  const gesture = useRef<Gesture | null>(null);
  const lastSelect = useRef({ kind: '', at: 0 });
  const ready = useRef(false);
  const baseZoom = useRef(1);
  const zoomStep = useRef(0);
  current.current = options;

  function clearModes(emit = true) {
    engine.placingBuilding = null;
    engine.targetingSolarFlare = false;
    engine.commandMode = 'normal';
    engine.hoverWorldX = Number.NaN;
    engine.dragBox = null;
    if (emit) engine.emitSnapshot();
  }

  function clearSelection(emit = true) {
    clearModes(false);
    engine.selectedBuildingId = null;
    engine.selectedNodeId = null;
    engine.selectedUnitIds.clear();
    if (emit) engine.emitSnapshot();
  }

  function centerHome() {
    const game = canvas.current;
    if (!game || !engine.mapSize) return;
    engine.camX = engine.home.x - game.width * 0.51 / engine.zoom;
    engine.camY = engine.home.y - game.height * (game.width < 650 ? 0.43 : 0.455) / engine.zoom;
    clearSelection(false);
    engine.selectedBuildingId = engine.buildings.find((b) => b.kind === 'keep' && b.faction === 'player')?.id ?? null;
    engine.emitSnapshot();
  }

  function save() {
    if (!ready.current || !engine.mapSize) return;
    try {
      if (engine.status === 'playing') localStorage.setItem(SAVE, JSON.stringify(engine.save()));
      else localStorage.removeItem(SAVE);
      setSaveAvailable(true);
    } catch { setSaveAvailable(false); }
  }

  function start(id: number) {
    setTab('build');
    zoomStep.current = 0;
    engine.zoom = baseZoom.current;
    engine.startRealm(id);
    centerHome();
    save();
  }

  useEffect(() => {
    sfx.muted = muted;
    try { localStorage.setItem(SOUND, String(muted)); } catch { /* Storage is optional. */ }
  }, [muted]);

  useEffect(() => { if (options.dialog) keys.current.clear(); }, [options.dialog]);

  useEffect(() => {
    const game = canvas.current!;
    const ctx = game.getContext('2d', { alpha: false })!;
    let disposed = false;
    let frameId = 0;
    let lastTime = performance.now();
    let lastMini = -Infinity;
    let lastSave = lastTime;

    const resize = () => {
      // The world is authored and rendered on the same fixed 960 × 540 pixel
      // canvas on every display. CSS scales this backing image with nearest-
      // neighbour sampling so terrain and sprites never acquire fractional pixels.
      const x = engine.camX + game.width / (2 * engine.zoom);
      const y = engine.camY + game.height / (2 * engine.zoom);
      game.width = 960;
      game.height = 540;
      baseZoom.current = 1;
      engine.zoom = baseZoom.current * Math.pow(1.23, zoomStep.current);
      if (ready.current) {
        engine.camX = x - game.width / (2 * engine.zoom);
        engine.camY = y - game.height / (2 * engine.zoom);
      }
    };

    const frame = (now: number) => {
      const dt = clamp((now - lastTime) / 1000, 0, 0.05);
      lastTime = now;
      if (!current.current.dialog && engine.status === 'playing' && !engine.pendingRelicChoices) {
        const active = keys.current;
        const dx = Number(active.has('d') || active.has('arrowright')) - Number(active.has('a') || active.has('arrowleft'));
        const dy = Number(active.has('s') || active.has('arrowdown')) - Number(active.has('w') || active.has('arrowup'));
        const speed = 490 * dt * (dx && dy ? Math.SQRT1_2 : 1) / engine.zoom;
        engine.camX += dx * speed;
        engine.camY += dy * speed;
        engine.update(dt);
      }
      engine.clampCamera(game.width, game.height);
      engine.render(ctx, game.width, game.height);
      const mini = minimap.current;
      if (mini && now - lastMini > 85) {
        engine.renderMinimap(mini.getContext('2d')!, mini.width, mini.height, game.width, game.height);
        lastMini = now;
      }
      if (now - lastSave > 8500) { save(); lastSave = now; }
      frameId = requestAnimationFrame(frame);
    };

    const observer = new ResizeObserver(resize);
    observer.observe(game);
    const blur = () => keys.current.clear();
    const hide = () => { if (document.visibilityState === 'hidden') save(); };
    window.addEventListener('pagehide', save);
    window.addEventListener('blur', blur);
    document.addEventListener('visibilitychange', hide);
    void loadArclandsArt().then(() => {
      if (disposed) return;
      try { const state = loadSave(); if (state) engine.restore(state); else engine.startRealm(1); }
      catch { engine.startRealm(1); }
      resize();
      ready.current = true;
      centerHome();
      save();
      lastTime = performance.now();
      frameId = requestAnimationFrame(frame);
    });
    return () => {
      disposed = true;
      ready.current = false;
      cancelAnimationFrame(frameId);
      observer.disconnect();
      window.removeEventListener('pagehide', save);
      window.removeEventListener('blur', blur);
      document.removeEventListener('visibilitychange', hide);
    };
  }, [engine]);

  function changeTab(next: CommandTab) {
    setTab(next);
    clearModes();
    sfx.playClick();
  }

  function chooseBuilding(kind: PlayerBuildingKind) {
    const def = BUILDING_DEFS[kind];
    setTab('build');
    if (def.requiresTech && !engine.unlockedTechs.has(def.requiresTech)) { current.current.openTech(def.requiresTech); return; }
    const same = engine.placingBuilding === kind;
    clearModes(false);
    if (!same) engine.placingBuilding = kind;
    sfx.playClick();
    engine.emitSnapshot();
  }

  function train(kind: UnitKind, id?: string) {
    const def = UNIT_DEFS[kind];
    if (def.requiresTech && !engine.unlockedTechs.has(def.requiresTech)) { current.current.openTech(def.requiresTech); return; }
    const host = engine.buildings.find((b) => b.faction === 'player' && b.constructed && b.kind === def.trainedAt && (!id || b.id === id));
    if (!host) engine.showBanner(`Build a ${def.trainedAt ? BUILDING_DEFS[def.trainedAt].name : 'training camp'} first.`, 'warning');
    else {
      clearSelection(false);
      engine.selectedBuildingId = host.id;
      if (engine.queueUnitTraining(host.id, kind)) save();
    }
    engine.emitSnapshot();
  }

  function selectArmy() {
    clearModes(false);
    setTab('army');
    engine.selectAllArmy();
  }

  function command(mode: 'attack' | 'move', rally = false) {
    const next = engine.commandMode === mode ? 'normal' : mode;
    clearModes(false);
    if (!engine.selectedUnitIds.size && !rally) selectArmy();
    engine.commandMode = next;
    engine.emitSnapshot();
  }

  function aimFlare() {
    const warden = engine.units.find((u) => u.kind === 'warden' && u.faction === 'player');
    if (!warden || warden.abilityCooldown > 0) engine.showBanner(warden ? `Solar Flare recharges in ${Math.ceil(warden.abilityCooldown)}s.` : 'The Warden is recovering.', 'warning');
    else { const targeting = !engine.targetingSolarFlare; clearModes(false); engine.targetingSolarFlare = targeting; }
    engine.emitSnapshot();
  }

  function pause() { if (ready.current) { engine.paused = !engine.paused; engine.emitSnapshot(); save(); } }
  function speed() { if (ready.current) { engine.speed = engine.speed === 1 ? 2 : 1; engine.emitSnapshot(); save(); } }

  function zoom(change: number, focus?: Point) {
    const game = canvas.current;
    if (!game) return;
    const p = focus ?? { x: game.width / 2, y: game.height / 2 };
    const before = engine.zoom;
    zoomStep.current = clamp(zoomStep.current + change, -1, 3);
    engine.zoom = baseZoom.current * Math.pow(1.23, zoomStep.current);
    engine.camX += p.x * (1 / before - 1 / engine.zoom);
    engine.camY += p.y * (1 / before - 1 / engine.zoom);
  }

  useEffect(() => {
    const down = (e: KeyboardEvent) => {
      if (!ready.current || e.ctrlKey || e.metaKey || engine.status !== 'playing' || engine.pendingRelicChoices || current.current.dialog) return;
      const k = e.key.toLowerCase();
      if (CAM_KEYS.has(k)) { e.preventDefault(); keys.current.add(k); }
      if (e.repeat) return;
      if (k === ' ' && !(e.target instanceof HTMLButtonElement)) { e.preventDefault(); pause(); }
      else if (k === 'escape') {
        if (engine.placingBuilding || engine.targetingSolarFlare || engine.commandMode !== 'normal') clearModes(); else clearSelection();
      } else if (k === 'h' || k === 'home') { e.preventDefault(); centerHome(); }
      else if (k === 'f') selectArmy();
      else if (k === 'q') aimFlare();
      else if (k === 'x') command('attack');
      else if (k === 'v') train('serf');
      else if (k === 'r') train('spearman');
      else if (k === 'b') changeTab('build');
      else if (k === 't') changeTab('research');
      else if (k === 'j' || k === '?') current.current.openHelp();
      else if (k === 'm') setMuted((v) => !v);
      else if (k === '=' || k === '+') zoom(1);
      else if (k === '-') zoom(-1);
      else if (buildHotkeys[k]) chooseBuilding(buildHotkeys[k]);
    };
    const up = (e: KeyboardEvent) => keys.current.delete(e.key.toLowerCase());
    window.addEventListener('keydown', down);
    window.addEventListener('keyup', up);
    return () => { window.removeEventListener('keydown', down); window.removeEventListener('keyup', up); };
  }, [engine]);

  function screenPoint(clientX: number, clientY: number): Point {
    const rect = canvas.current!.getBoundingClientRect();
    return { x: clientX - rect.left, y: clientY - rect.top };
  }

  const worldPoint = (p: Point) => ({ x: p.x / engine.zoom + Math.round(engine.camX), y: p.y / engine.zoom + Math.round(engine.camY) });

  function orderAt(x: number, y: number) {
    const host = engine.buildings.find((b) => b.id === engine.selectedBuildingId && b.faction === 'player' && b.constructed);
    if (!engine.selectedUnitIds.size && host && Object.values(UNIT_DEFS).some((def) => def.trainedAt === host.kind)) {
      const terrain = engine.tiles[Math.floor(y / TILE_SIZE)]?.[Math.floor(x / TILE_SIZE)];
      if (terrain && !engine.terrainBlockedAt(x, y) && engine.fog.isExplored(x, y)) {
        host.rallyX = x; host.rallyY = y;
        engine.commandMode = 'normal';
        engine.showBanner('Rally point set.', 'gold', 2.4);
        sfx.playCommand();
        save();
      } else engine.showBanner('Set your rally point on explored, walkable ground.', 'warning');
    } else engine.issueRightClickCommand(x, y);
    engine.emitSnapshot();
  }

  function selectAt(x: number, y: number, additive: boolean, touch: boolean) {
    const atlas = getSpriteAtlas();
    const distance = (u: Point) => Math.hypot(u.x - x, u.y - 16 - y);
    const unit = engine.units.filter((u) => u.faction === 'player' && distance(u) < (touch ? 34 : 24)).sort((a, b) => distance(a) - distance(b))[0];
    if (unit) {
      const now = performance.now();
      const double = lastSelect.current.kind === unit.kind && now - lastSelect.current.at < 320;
      lastSelect.current = { kind: unit.kind, at: now };
      if (!additive) engine.selectedUnitIds.clear();
      engine.selectedBuildingId = engine.selectedNodeId = null;
      if (double) for (const u of engine.units) { if (u.faction === 'player' && u.kind === unit.kind) engine.selectedUnitIds.add(u.id); }
      else if (additive && engine.selectedUnitIds.has(unit.id)) engine.selectedUnitIds.delete(unit.id);
      else engine.selectedUnitIds.add(unit.id);
      sfx.playClick();
    } else {
      const b = [...engine.buildings].sort((a, z) => z.y + z.ph / 2 - (a.y + a.ph / 2)).find((bld) => {
        const art = atlas.buildings[bld.kind];
        const bottom = bld.y + bld.ph / 2;
        return engine.isBuildingSeen(bld) && Math.abs(bld.x - x) < Math.max(art.width * PIXEL_SCALE * 0.46, bld.pw / 2) && y <= bottom + 2 && y > bottom - Math.max(bld.ph, art.height * PIXEL_SCALE - 12);
      });
      const n = !b && engine.nodes.find((node) => {
        const frame = atlas.nodes[node.kind][node.variant % atlas.nodes[node.kind].length];
        return Math.abs(node.x - x) < frame.width * 1.15 && y <= node.y + 17 && y >= node.y + 16 - frame.height * PIXEL_SCALE && engine.fog.isExplored(node.x, node.y);
      });
      if (!b && !n && touch && engine.selectedUnitIds.size) { orderAt(x, y); return; }
      clearSelection(false);
      if (b) engine.selectedBuildingId = b.id;
      if (n) engine.selectedNodeId = n.id;
      if (b || n) sfx.playClick();
    }
    engine.emitSnapshot();
  }

  function pointerDown(e: PointerEvent<HTMLCanvasElement>) {
    if (!ready.current || gesture.current || engine.status !== 'playing' || engine.pendingRelicChoices || e.button > 2) return;
    e.preventDefault();
    const p = screenPoint(e.clientX, e.clientY);
    const wp = worldPoint(p);
    if (e.button === 2) { if (engine.placingBuilding || engine.targetingSolarFlare) clearModes(); else orderAt(wp.x, wp.y); return; }
    e.currentTarget.setPointerCapture(e.pointerId);
    const touch = e.pointerType === 'touch';
    gesture.current = { id: e.pointerId, pan: touch || e.button === 1 || e.altKey, touch, moved: false, start: p, last: p, world: wp };
  }

  function pointerMove(e: PointerEvent<HTMLCanvasElement>) {
    const p = screenPoint(e.clientX, e.clientY);
    const active = gesture.current;
    if (active && e.pointerId !== active.id) return;
    if (active) {
      active.moved ||= Math.hypot(p.x - active.start.x, p.y - active.start.y) >= 7;
      if (active.pan && active.moved) { engine.camX -= (p.x - active.last.x) / engine.zoom; engine.camY -= (p.y - active.last.y) / engine.zoom; }
      active.last = p;
    }
    const wp = worldPoint(p);
    engine.hoverWorldX = wp.x; engine.hoverWorldY = wp.y;
    if (active?.moved && !active.pan && !engine.placingBuilding && !engine.targetingSolarFlare && engine.commandMode === 'normal') {
      engine.dragBox = { startX: active.world.x, startY: active.world.y, endX: wp.x, endY: wp.y };
    }
  }

  function pointerUp(e: PointerEvent<HTMLCanvasElement>) {
    const active = gesture.current;
    if (!active || active.id !== e.pointerId) return;
    gesture.current = null;
    const box = engine.dragBox;
    engine.dragBox = null;
    if (active.pan && (active.moved || !active.touch)) return;
    const { x, y } = worldPoint(screenPoint(e.clientX, e.clientY));
    if (engine.placingBuilding) {
      const kind = engine.placingBuilding;
      if (engine.tryPlaceBuilding(kind, x, y)) {
        engine.showBanner(`${BUILDING_DEFS[kind].name} construction started.`, 'gold', 2.8);
        if (e.shiftKey && engine.canAfford(BUILDING_DEFS[kind].cost)) engine.placingBuilding = kind;
        save();
      }
      engine.emitSnapshot();
    } else if (engine.targetingSolarFlare) { if (engine.castSolarFlareAt(x, y)) save(); engine.emitSnapshot(); }
    else if (engine.commandMode !== 'normal') orderAt(x, y);
    else if (box) {
      if (!e.shiftKey) engine.selectedUnitIds.clear();
      engine.selectedBuildingId = engine.selectedNodeId = null;
      for (const u of engine.units) if (u.faction === 'player' && u.x >= Math.min(box.startX, x) && u.x <= Math.max(box.startX, x) &&
          u.y - 12 >= Math.min(box.startY, y) && u.y - 12 <= Math.max(box.startY, y)) engine.selectedUnitIds.add(u.id);
      engine.emitSnapshot();
    } else selectAt(x, y, e.shiftKey, active.touch);
  }

  function pointerCancel() { gesture.current = null; engine.dragBox = null; engine.hoverWorldX = Number.NaN; }
  function pointerLeave() { if (!gesture.current) engine.hoverWorldX = Number.NaN; }

  function panMap(e: PointerEvent<HTMLCanvasElement>) {
    const rect = e.currentTarget.getBoundingClientRect();
    const scale = engine.mapSize * TILE_SIZE;
    engine.camX = clamp((e.clientX - rect.left) / rect.width, 0, 1) * scale - canvas.current!.width / (2 * engine.zoom);
    engine.camY = clamp((e.clientY - rect.top) / rect.height, 0, 1) * scale - canvas.current!.height / (2 * engine.zoom);
  }

  function assignRole(role: ResourceType) {
    for (const u of engine.units) if (engine.selectedUnitIds.has(u.id) && u.kind === 'serf') {
      u.workerRole = role;
      if (!u.carryAmount) { u.state = 'idle'; u.targetNodeId = null; }
    }
    engine.emitSnapshot();
    save();
  }

  function armyTraining() {
    changeTab('army');
    const b = engine.buildings.find((host) => host.kind === 'barracks' && host.faction === 'player' && host.constructed);
    if (!b) chooseBuilding('barracks');
    else { clearSelection(false); engine.selectedBuildingId = b.id; engine.emitSnapshot(); }
  }

  function cycleStance() {
    const stances = ['defend', 'hold', 'aggressive'] as const;
    engine.setArmyStance(stances[(stances.indexOf(engine.armyStance) + 1) % stances.length]);
    engine.emitSnapshot();
  }

  function research(id: TechId) {
    const ok = engine.unlockTech(id);
    if (ok) save();
    else if (!engine.unlockedTechs.has(id)) engine.showBanner(`${TECH_DEFS[id].name} is not available yet.`, 'warning');
    engine.emitSnapshot();
    return ok;
  }

  return { engine, snap, tab, changeTab, canvas, minimap, muted, setMuted, saveAvailable, save, start, clearSelection, clearModes, centerHome,
    chooseBuilding, train, command, selectArmy, armyTraining, aimFlare, assignRole, cycleStance, pause, speed, zoom, research,
    pointerDown, pointerMove, pointerUp, pointerCancel, pointerLeave, panMap, screenPoint };
}