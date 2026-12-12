import { memo, useCallback, useEffect, useRef, useState } from "react";
import {
  ART,
  BUILDINGS,
  DARK_PATCHES,
  FLOWERS,
  PATH_SEGMENTS,
  RESEARCH,
  RESOURCE_NODES,
  RIVER_SEGMENTS,
  START_BUILDINGS,
  STARTING_RESOURCES as START_RESOURCES,
  START_UNITS,
  UNITS,
  WORLD,
  WORLD_PROPS,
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
  IconClose,
  IconCrown,
  IconSun,
} from "./PixelIcons";
import { BuildingVisual, PropArt, TreeArt, UnitVisual } from "./PixelSprite";
import {
  CompanyPanel,
  GameTopBar,
  GuideOverlay,
  MinimapPanel,
  ObjectivePanel,
  PauseOverlay,
  PlayerDock,
  PopulationPanel,
  RESOURCE_ICONS,
  ToastStack,
  VictoryOverlay,
  type DockTab,
  type Objective,
} from "./TestLevelHud";

interface TestLevelProps {
  onExit: () => void;
  soundOn: boolean;
  onToggleSound: () => void;
}

interface RuntimeUnit extends UnitEntity {
  target?: { x: number; y: number };
  gather?: { nodeId: string; kind: "wood" | "stone" | "food" };
}

type Toast = { id: number; message: string; tone: "info" | "success" | "error" };

const PLAYER_START = START_UNITS.filter((u) => u.faction === "player").length;
const INITIAL_ZOOM = typeof window !== "undefined" && window.innerWidth < 720 ? 0.95 : 1.15;

const HP_BY_KIND: Record<UnitKind, number> = {
  warden: 220,
  spearman: 140,
  archer: 95,
  villager: 60,
  slime: 70,
};

const BUILDING_SCALE: Record<BuildingKind, number> = {
  lumber: 0.95,
  quarry: 0.95,
  farm: 0.85,
  house: 0.9,
  tower: 0.85,
};

const BUILDING_NAMES: Record<BuildingKind, string> = {
  lumber: "Lumber Camp",
  quarry: "Stone Quarry",
  farm: "Sunfield Farm",
  house: "Cottage",
  tower: "Watchtower",
};

const PAN_SPEED = 520; // world px / second
const DREAD_CAMP = { x: 1462, y: 446 };

function initialCamera() {
  if (typeof window === "undefined") return { x: 20, y: 120 };
  const vw = window.innerWidth;
  const vh = window.innerHeight;
  return {
    x: Math.max(0, 470 - vw / INITIAL_ZOOM / 2),
    y: Math.max(0, 640 - vh / INITIAL_ZOOM / 2),
  };
}

/* ------------------------------------------------------------------ */
/* Static terrain & scenery                                            */
/* ------------------------------------------------------------------ */

const StaticTerrain = memo(function StaticTerrain() {
  return (
    <>
      <div className="absolute inset-0 meadow-ground" />

      {DARK_PATCHES.map((patch, i) => (
        <div
          key={i}
          className="absolute"
          style={{
            left: patch.x,
            top: patch.y,
            width: patch.w,
            height: patch.h,
            background: `radial-gradient(closest-side, ${patch.color}, transparent 78%)`,
            zIndex: 1,
          }}
        />
      ))}

      {FLOWERS.map((flower) => (
        <span
          key={flower.id}
          className="absolute"
          style={{
            left: flower.x,
            top: flower.y,
            width: flower.size,
            height: flower.size,
            background: flower.color,
            boxShadow: "0 1px 0 rgba(20,20,15,0.25)",
            zIndex: 2,
          }}
        />
      ))}

      {RIVER_SEGMENTS.map((seg, i) => (
        <div
          key={i}
          className="absolute"
          style={{
            left: seg.x,
            top: seg.y,
            width: seg.w,
            height: seg.h,
            transform: `rotate(${seg.rot}deg)`,
            background:
              "linear-gradient(90deg,#2f6d8f 0%,#4b9ebd 18%,#7cd0d6 42%,#4a9cba 72%,#2b617f 100%)",
            boxShadow:
              "inset 0 0 0 4px rgba(35,80,86,0.55), inset 0 0 18px rgba(255,255,255,0.18)",
            zIndex: 2,
          }}
        >
          <div
            className="absolute inset-2 opacity-60"
            style={{
              backgroundImage:
                "radial-gradient(circle, rgba(255,255,255,0.7) 0 1px, transparent 1.6px)",
              backgroundSize: "18px 14px",
            }}
          />
        </div>
      ))}

      {PATH_SEGMENTS.map((seg, i) => (
        <div
          key={i}
          className="absolute"
          style={{
            left: seg.x,
            top: seg.y,
            width: seg.w,
            height: seg.h,
            transform: `rotate(${seg.rot}deg)`,
            background: "linear-gradient(180deg,#d6b07a,#bd925b 55%,#a67c48)",
            boxShadow:
              "inset 0 3px 0 rgba(250,226,180,0.55), inset 0 -4px 0 rgba(90,60,32,0.42), 0 0 0 2px rgba(120,88,48,0.18)",
            backgroundImage:
              "radial-gradient(circle at 30% 40%, rgba(90,62,34,0.32) 0 1px, transparent 1.6px), radial-gradient(circle at 70% 70%, rgba(255,235,190,0.35) 0 1px, transparent 1.6px)",
            backgroundSize: "16px 12px",
            zIndex: 3,
          }}
        />
      ))}

      {/* Bridge over the ford */}
      <div
        className="absolute"
        style={{ left: 1070, top: 500, width: 250, height: 92, transform: "rotate(-20deg)", zIndex: 4 }}
      >
        <div
          className="absolute inset-x-0 top-1 h-[74px] border-2 border-[#3a271a]"
          style={{
            background:
              "repeating-linear-gradient(90deg,#96653a 0 18px,#7f5330 18px 22px,#a9763f 22px 34px)",
            boxShadow: "inset 0 3px 0 rgba(255,214,160,0.3), inset 0 -4px 0 rgba(48,30,16,0.45)",
          }}
        />
        {[0, 1, 2, 3, 4, 5].map((i) => (
          <span
            key={i}
            className="absolute top-1 h-[74px] w-[3px] bg-[#4a3220]"
            style={{ left: 12 + i * 40 }}
          />
        ))}
        <div className="absolute inset-x-0 top-0 h-1.5 bg-[#c58a4a] shadow-[0_1px_0_rgba(0,0,0,0.4)]" />
        <div className="absolute inset-x-0 bottom-0 h-1.5 bg-[#c58a4a]" />
      </div>

      {/* Settlement courtyard */}
      <div
        className="absolute"
        style={{
          left: 150,
          top: 540,
          width: 620,
          height: 330,
          background:
            "radial-gradient(ellipse at 42% 45%, rgba(197,158,103,0.5), rgba(197,158,103,0.18) 58%, transparent 72%)",
          zIndex: 2,
        }}
      />
      <div
        className="absolute"
        style={{ left: 210, top: 618, width: 190, height: 105, zIndex: 3, transform: "rotate(-4deg)" }}
      >
        <div
          className="h-full w-full border-y-2 border-[#a87c4b]/60"
          style={{
            background:
              "radial-gradient(circle at 30% 40%, rgba(92,62,32,0.3) 0 1px, transparent 1.7px), #c9a471",
            backgroundSize: "13px 12px",
          }}
        />
      </div>

      {/* Enemy camp */}
      <div
        className="absolute"
        style={{
          left: 1290,
          top: 280,
          width: 430,
          height: 340,
          background:
            "radial-gradient(ellipse at 50% 50%, rgba(69,35,52,0.65), rgba(61,37,47,0.25) 60%, transparent 78%)",
          zIndex: 2,
        }}
      />
      {[
        { x: 1360, y: 386, s: 0.9, rot: -4 },
        { x: 1484, y: 338, s: 1.05, rot: 4 },
        { x: 1556, y: 428, s: 0.82, rot: -8 },
      ].map((tentSpot, i) => (
        <img
          key={i}
          src={ART.tent}
          alt=""
          className="pixelated absolute select-none"
          style={{
            left: tentSpot.x,
            top: tentSpot.y,
            width: 76 * tentSpot.s,
            transform: `translate(-50%,-100%) rotate(${tentSpot.rot}deg)`,
            filter: "brightness(0.62) saturate(0.55) hue-rotate(310deg) drop-shadow(0 5px 0 rgba(15,10,8,0.4))",
            zIndex: 300 + i,
          }}
        />
      ))}
      <div
        className="absolute flex items-center justify-center"
        style={{ left: 1432, top: 414, width: 24, height: 24, zIndex: 320 }}
      >
        <span className="anim-glow absolute h-14 w-14 rounded-full bg-[#ff7a2f]/35 blur-md" />
        <span className="relative h-3 w-3 rotate-45 bg-[#e43b44] shadow-[0_0_8px_3px_rgba(228,59,68,0.5)]" />
      </div>
      <div
        className="absolute flex h-16 w-16 items-center justify-center"
        style={{ left: 1512, top: 262, zIndex: 315 }}
      >
        <span className="absolute h-14 w-[3px] bg-[#2b1d13]" />
        <span className="absolute top-0 h-5 w-7 translate-x-3 bg-[#7d2c39] shadow-[inset_0_2px_0_rgba(255,180,180,0.25)]" />
      </div>

      {/* Trees & rocks */}
      {WORLD_PROPS.map((prop) => {
        const isTree = prop.kind === "oak" || prop.kind === "fir";
        return (
          <div
            key={prop.id}
            className="absolute"
            style={{
              left: prop.x,
              top: prop.y,
              transform: "translate(-50%,-100%)",
              zIndex: Math.round(prop.y),
            }}
          >
            {isTree ? (
              <TreeArt kind={prop.kind as "oak" | "fir"} scale={prop.scale} />
            ) : (
              <PropArt kind={prop.kind as "stone" | "mushroom" | "sapling"} scale={prop.scale} />
            )}
          </div>
        );
      })}

      {/* Settlement fences */}
      {[
        { x: 384, y: 806, w: 190 },
        { x: 690, y: 806, w: 120 },
        { x: 760, y: 560, w: 110 },
      ].map((fence, i) => (
        <div key={`fence-${i}`} className="absolute" style={{ left: fence.x, top: fence.y, width: fence.w, height: 8, zIndex: 400 }}>
          <div className="relative h-full w-full">
            <div className="absolute inset-x-0 top-1 h-1 bg-[#c9a06a]" />
            <div className="absolute inset-x-0 top-3 h-1 bg-[#a37b49]" />
            {Array.from({ length: Math.floor(fence.w / 18) }).map((_, post) => (
              <span key={post} className="absolute top-0 h-5 w-1" style={{ left: post * 18, background: "linear-gradient(180deg,#d9b27c,#8f6a40)" }} />
            ))}
          </div>
        </div>
      ))}

      {/* Camp clutter */}
      {[
        { src: ART.crate, x: 372, y: 742, s: 1.1 },
        { src: ART.jar, x: 700, y: 710, s: 1.1 },
        { src: ART.crate, x: 736, y: 596, s: 0.9 },
        { src: ART.jar, x: 276, y: 560, s: 1 },
      ].map((item, i) => (
        <img
          key={i}
          src={item.src}
          alt=""
          className="pixelated absolute select-none"
          style={{
            left: item.x,
            top: item.y,
            width: 16 * item.s,
            transform: "translate(-50%,-100%)",
            filter: "drop-shadow(0 3px 0 rgba(15,10,8,0.3))",
            zIndex: Math.round(item.y),
          }}
        />
      ))}
    </>
  );
});

/* ------------------------------------------------------------------ */
/* Building positions & helper components                              */
/* ------------------------------------------------------------------ */

function BuildingSprite({
  building,
  selected,
}: {
  building: BuildingEntity;
  selected: boolean;
}) {
  return (
    <div
      className="absolute"
      style={{
        left: building.x,
        top: building.y,
        transform: "translate(-50%,-100%)",
        zIndex: Math.round(building.y) + 1,
      }}
    >
      <BuildingVisual kind={building.kind} scale={building.scale} />
      <div className="pointer-events-none absolute -bottom-2 left-1/2 h-3 w-[78%] -translate-x-1/2 rounded-[50%] bg-black/25" />
      {selected ? (
        <div className="pointer-events-none absolute inset-x-0 -bottom-3 h-3 border-2 border-cream/80 bg-cream/15" />
      ) : null}
      <div className="pointer-events-none absolute -top-5 left-1/2 -translate-x-1/2 whitespace-nowrap border border-ink/70 bg-ink/65 px-1 py-0.5 font-pixel text-[6px] uppercase tracking-[0.06em] text-white/60">
        {building.name}
      </div>
    </div>
  );
}

function NodeVisual({
  node,
  onContextMenu,
}: {
  node: ResourceNode;
  onContextMenu: (event: React.MouseEvent, node: ResourceNode) => void;
}) {
  const pct = Math.round((node.remaining / node.total) * 100);
  return (
    <button
      type="button"
      onContextMenu={(event) => onContextMenu(event, node)}
      onPointerDown={(event) => event.stopPropagation()}
      title={`${node.name} · ${node.remaining} ${node.kind} left (right-click with villagers)`}
      className="group absolute -translate-x-1/2 -translate-y-[88%] cursor-pointer text-left focus:outline-none"
      style={{ left: node.x, top: node.y, zIndex: Math.round(node.y) }}
    >
      <span className="relative block min-h-[46px] min-w-[54px]">
        {node.kind === "wood" ? (
          <>
            <img
              src={ART.oakTree}
              alt=""
              className="pixelated absolute -left-4 bottom-0 w-11 drop-shadow-[0_4px_0_rgba(15,10,8,0.3)]"
            />
            <img
              src={ART.firTree}
              alt=""
              className="pixelated absolute bottom-0 left-1 w-10 drop-shadow-[0_4px_0_rgba(15,10,8,0.3)]"
            />
          </>
        ) : node.kind === "stone" ? (
          <>
            <img src={ART.stoneBig} alt="" className="pixelated absolute bottom-0 left-0 w-8" />
            <img src={ART.stoneSmall} alt="" className="pixelated absolute bottom-0 left-6 w-4" />
            <img src={ART.stoneBig} alt="" className="pixelated absolute bottom-2 left-4 w-6 opacity-90" />
          </>
        ) : (
          <>
            <span className="absolute bottom-0 left-0 h-6 w-8 rounded-t-full bg-[#397a43] shadow-[inset_0_3px_0_rgba(255,255,255,0.16),0_3px_0_rgba(15,10,8,0.3)]" />
            {[0, 1, 2, 3].map((i) => (
              <span
                key={i}
                className="absolute h-1.5 w-1.5 rounded-full bg-[#e2607a]"
                style={{ left: 4 + i * 6, bottom: 7 + (i % 2) * 5 }}
              />
            ))}
          </>
        )}
      </span>
      <span className="pointer-events-none absolute -top-1 left-1/2 hidden -translate-x-1/2 whitespace-nowrap border border-gold/40 bg-ink/85 px-1.5 py-0.5 font-pixel text-[6px] uppercase tracking-[0.04em] text-cream/85 group-hover:block">
        {node.name}
      </span>
      <span className="absolute -bottom-1 left-1/2 hidden h-1 w-12 -translate-x-1/2 border border-ink bg-black/60 group-hover:block">
        <span
          className="block h-full bg-[linear-gradient(90deg,#63c74d,#fee761)]"
          style={{ width: `${pct}%` }}
        />
      </span>
      <span className="absolute -right-2 -top-2 hidden border border-gold/40 bg-ink/80 px-1 py-0.5 font-pixel text-[6px] uppercase text-gold/80 group-hover:block">
        gather
      </span>
    </button>
  );
}

/* ------------------------------------------------------------------ */
/* Main level                                                          */
/* ------------------------------------------------------------------ */

export default function TestLevel({ onExit, soundOn, onToggleSound }: TestLevelProps) {
  const [resources, setResources] = useState<Resources>({
    ...START_RESOURCES,
    pop: PLAYER_START,
  });
  const [units, setUnits] = useState<RuntimeUnit[]>(() => START_UNITS.map((u) => ({ ...u })));
  const [buildings, setBuildings] = useState<BuildingEntity[]>(() =>
    START_BUILDINGS.map((b) => ({ ...b })),
  );
  const [nodes, setNodes] = useState<ResourceNode[]>(() => RESOURCE_NODES.map((n) => ({ ...n })));
  const [selectedIds, setSelectedIds] = useState<string[]>([]);
  const [tab, setTab] = useState<DockTab>("build");
  const [placing, setPlacing] = useState<BuildingKind | null>(null);
  const [ghost, setGhost] = useState<{ x: number; y: number } | null>(null);
  const [camera, setCamera] = useState(initialCamera);
  const [zoom, setZoom] = useState(INITIAL_ZOOM);
  const [viewport, setViewport] = useState({ w: 1200, h: 760 });
  const [paused, setPaused] = useState(false);
  const [guideOpen, setGuideOpen] = useState(false);
  const [victoryOpen, setVictoryOpen] = useState(false);
  const [victoryDismissed, setVictoryDismissed] = useState(false);
  const [orderMode, setOrderMode] = useState(false);
  const [orderMarker, setOrderMarker] = useState<{ id: number; x: number; y: number } | null>(null);
  const [toasts, setToasts] = useState<Toast[]>([]);
  const [researched, setResearched] = useState<string[]>([]);
  const [trainedSpearman, setTrainedSpearman] = useState(false);
  const [everGathered, setEverGathered] = useState(false);
  const [scouted, setScouted] = useState(false);
  const [elapsed, setElapsed] = useState(0);
  const [waveIn, setWaveIn] = useState(170);
  const [dragging, setDragging] = useState(false);

  const viewportRef = useRef<HTMLDivElement | null>(null);
  const toastCounter = useRef(0);
  const unitsRef = useRef(units);
  const nodesRef = useRef(nodes);
  const panRef = useRef<{
    id: number;
    startX: number;
    startY: number;
    camX: number;
    camY: number;
    moved: boolean;
  } | null>(null);
  const keysHeld = useRef<Set<string>>(new Set());
  const previousDone = useRef(0);
  const waveHandled = useRef(false);

  unitsRef.current = units;
  nodesRef.current = nodes;

  const popCap = 11 + buildings.filter((b) => b.kind === "house").length * 4;
  const army = units.filter((u) => u.faction === "player");
  const selected = units.filter((u) => selectedIds.includes(u.id) && u.faction === "player");
  const keep = buildings.find((b) => b.kind === "keep") ?? START_BUILDINGS[0];

  /* ---------------------------- toasts ---------------------------- */

  const pushToast = useCallback((message: string, tone: Toast["tone"] = "info") => {
    const id = ++toastCounter.current;
    setToasts((prev) => [...prev, { id, message, tone }].slice(-3));
    window.setTimeout(() => {
      setToasts((prev) => prev.filter((toast) => toast.id !== id));
    }, 3400);
  }, []);

  /* ------------------------- camera helpers ----------------------- */

  const clampCamera = useCallback(
    (x: number, y: number, z: number = zoom) => {
      const vw = viewport.w || 1200;
      const vh = viewport.h || 760;
      const maxX = Math.max(0, WORLD.width - vw / z);
      const maxY = Math.max(0, WORLD.height - vh / z);
      return {
        x: Math.max(0, Math.min(maxX, x)),
        y: Math.max(0, Math.min(maxY, y)),
      };
    },
    [viewport, zoom],
  );

  const centerKeep = useCallback(() => {
    setCamera(
      clampCamera(
        keep.x - viewport.w / zoom / 2,
        keep.y - viewport.h / zoom / 2 + 40,
      ),
    );
    pushToast("Returned to the Radiant Keep.", "info");
  }, [clampCamera, keep.x, keep.y, pushToast, viewport.h, viewport.w, zoom]);

  const changeZoom = useCallback(
    (delta: number) => {
      setZoom((current) => {
        const next = Math.max(0.72, Math.min(1.4, Number((current + delta).toFixed(2))));
        if (next === current) return current;
        const worldCenter = {
          x: camera.x + viewport.w / current / 2,
          y: camera.y + viewport.h / current / 2,
        };
        setCamera(
          clampCamera(
            worldCenter.x - viewport.w / next / 2,
            worldCenter.y - viewport.h / next / 2,
            next,
          ),
        );
        return next;
      });
    },
    [camera.x, camera.y, clampCamera, viewport.h, viewport.w],
  );

  const screenToWorld = useCallback(
    (clientX: number, clientY: number) => {
      const rect = viewportRef.current?.getBoundingClientRect();
      if (!rect) return { x: 0, y: 0 };
      return {
        x: camera.x + (clientX - rect.left) / zoom,
        y: camera.y + (clientY - rect.top) / zoom,
      };
    },
    [camera.x, camera.y, zoom],
  );

  /* --------------------------- viewport --------------------------- */

  useEffect(() => {
    const element = viewportRef.current;
    if (!element) return;
    const update = () => {
      setViewport({ w: element.clientWidth, h: element.clientHeight });
    };
    update();
    const observer = new ResizeObserver(update);
    observer.observe(element);
    window.addEventListener("resize", update);
    return () => {
      observer.disconnect();
      window.removeEventListener("resize", update);
    };
  }, []);

  useEffect(() => {
    setCamera((current) => clampCamera(current.x, current.y));
  }, [viewport, zoom, clampCamera]);

  /* --------------------------- wheel zoom ------------------------- */

  useEffect(() => {
    const element = viewportRef.current;
    if (!element) return;
    const onWheel = (event: WheelEvent) => {
      event.preventDefault();
      const rect = element.getBoundingClientRect();
      const next = Math.max(
        0.72,
        Math.min(1.4, Number((zoom + (event.deltaY > 0 ? -0.08 : 0.08)).toFixed(2))),
      );
      if (next === zoom) return;
      const worldX = camera.x + (event.clientX - rect.left) / zoom;
      const worldY = camera.y + (event.clientY - rect.top) / zoom;
      setZoom(next);
      setCamera(
        clampCamera(
          worldX - (event.clientX - rect.left) / next,
          worldY - (event.clientY - rect.top) / next,
          next,
        ),
      );
    };
    element.addEventListener("wheel", onWheel, { passive: false });
    return () => element.removeEventListener("wheel", onWheel);
  }, [camera.x, camera.y, clampCamera, zoom]);

  /* ------------------------- keyboard panning --------------------- */

  useEffect(() => {
    const onDown = (event: KeyboardEvent) => {
      keysHeld.current.add(event.key.toLowerCase());
    };
    const onUp = (event: KeyboardEvent) => {
      keysHeld.current.delete(event.key.toLowerCase());
    };
    const clear = () => keysHeld.current.clear();
    window.addEventListener("keydown", onDown);
    window.addEventListener("keyup", onUp);
    window.addEventListener("blur", clear);
    return () => {
      window.removeEventListener("keydown", onDown);
      window.removeEventListener("keyup", onUp);
      window.removeEventListener("blur", clear);
    };
  }, []);

  useEffect(() => {
    const interval = window.setInterval(() => {
      if (paused || guideOpen) return;
      const keys = keysHeld.current;
      let dx = 0;
      let dy = 0;
      if (keys.has("w") || keys.has("arrowup")) dy -= 1;
      if (keys.has("s") || keys.has("arrowdown")) dy += 1;
      if (keys.has("a") || keys.has("arrowleft")) dx -= 1;
      if (keys.has("d") || keys.has("arrowright")) dx += 1;
      if (!dx && !dy) return;
      const step = (PAN_SPEED / 30) / zoom;
      setCamera((current) => clampCamera(current.x + dx * step, current.y + dy * step));
    }, 1000 / 30);
    return () => window.clearInterval(interval);
  }, [clampCamera, guideOpen, paused, zoom]);

  /* --------------------------- timers ----------------------------- */

  useEffect(() => {
    if (paused) return;
    const interval = window.setInterval(() => {
      setElapsed((value) => value + 1);
      setWaveIn((value) => (value > 0 ? value - 1 : 0));
    }, 1000);
    return () => window.clearInterval(interval);
  }, [paused]);

  useEffect(() => {
    if (paused || waveIn > 0 || waveHandled.current) return;
    waveHandled.current = true;
    const base = units.length;
    const newcomers: RuntimeUnit[] = Array.from({ length: 2 }, (_, i) => ({
      id: `wave-${Date.now()}-${i}`,
      kind: "slime" as UnitKind,
      name: "Dread Scout",
      faction: "enemy" as const,
      x: 1230 + i * 34,
      y: 700 + i * 26,
      hp: 60,
      maxHp: 60,
      target: { x: 880 + i * 40, y: 700 },
    }));
    setUnits((prev) => [...prev, ...newcomers]);
    pushToast("Dread scouts have crossed the ford!", "error");
    sfx.error();
    setWaveIn(170);
    window.setTimeout(() => {
      waveHandled.current = false;
    }, 4000);
    void base;
  }, [paused, pushToast, units.length, waveIn]);

  /* -------------------------- movement ---------------------------- */

  useEffect(() => {
    if (paused) return;
    const interval = window.setInterval(() => {
      setUnits((prev) => {
        let changed = false;
        const next = prev.map((unit) => {
          if (!unit.target) return unit;
          const dx = unit.target.x - unit.x;
          const dy = unit.target.y - unit.y;
          const distance = Math.hypot(dx, dy);
          if (distance < 4) {
            changed = true;
            return { ...unit, x: unit.target.x, y: unit.target.y, target: undefined };
          }
          changed = true;
          const step = Math.min(distance, 13);
          return {
            ...unit,
            x: unit.x + (dx / distance) * step,
            y: unit.y + (dy / distance) * step,
          };
        });
        return changed ? next : prev;
      });
    }, 110);
    return () => window.clearInterval(interval);
  }, [paused]);

  /* --------------------------- gathering -------------------------- */

  useEffect(() => {
    if (paused) return;
    const interval = window.setInterval(() => {
      const working = unitsRef.current.filter(
        (unit) => unit.faction === "player" && unit.gather && !unit.target,
      );
      const gathers = buildings.filter((building) =>
        ["lumber", "quarry", "farm"].includes(building.kind),
      );
      if (!working.length && !gathers.length) return;

      let wood = gathers.filter((b) => b.kind === "lumber").length * 2;
      let stone = gathers.filter((b) => b.kind === "quarry").length;
      let food = gathers.filter((b) => b.kind === "farm").length * 2;
      for (const worker of working) {
        if (worker.gather?.kind === "wood") wood += 2;
        if (worker.gather?.kind === "stone") stone += 1;
        if (worker.gather?.kind === "food") food += 2;
      }
      setResources((current) => ({
        ...current,
        wood: current.wood + wood,
        stone: current.stone + stone,
        food: current.food + food,
        gold: current.gold + 1,
      }));

      const assignedIds = new Set(working.map((unit) => unit.gather?.nodeId));
      if (assignedIds.size) {
        setNodes((prev) =>
          prev.map((node) =>
            assignedIds.has(node.id)
              ? { ...node, remaining: Math.max(0, node.remaining - 4) }
              : node,
          ),
        );
      }
    }, 2800);
    return () => window.clearInterval(interval);
  }, [buildings, paused]);

  /* ------------------------ scouting check ------------------------ */

  useEffect(() => {
    if (scouted) return;
    const seen = units.some(
      (unit) =>
        unit.faction === "player" &&
        Math.hypot(unit.x - DREAD_CAMP.x, unit.y - DREAD_CAMP.y) < 300,
    );
    if (seen) {
      setScouted(true);
      sfx.complete();
      pushToast("The Dread camp is in sight. Realm scouted!", "success");
    }
  }, [pushToast, scouted, units]);

  /* ------------------------ objective sounds ---------------------- */

  const objectives: Objective[] = [
    {
      id: "build",
      label: "Raise a Lumber Camp",
      detail: "Place a camp on open frontier ground.",
      done: buildings.some((building) => building.kind === "lumber" && building.fresh),
    },
    {
      id: "train",
      label: "Muster a Spearman",
      detail: "Recruit one from the Company dock.",
      done: trainedSpearman,
    },
    {
      id: "gather",
      label: "Put villagers to work",
      detail: "Right-click a resource node with villagers.",
      done: everGathered,
    },
    {
      id: "scout",
      label: "Scout the Dread camp",
      detail: "March a company north-east across the ford.",
      done: scouted,
    },
  ];
  const doneCount = objectives.filter((objective) => objective.done).length;

  useEffect(() => {
    if (doneCount > previousDone.current) {
      previousDone.current = doneCount;
      if (doneCount < objectives.length) {
        sfx.complete();
        pushToast("Objective complete. The frontier is taking shape.", "success");
      }
    }
    if (doneCount === objectives.length && !victoryOpen && !victoryDismissed) {
      setVictoryOpen(true);
    }
  }, [doneCount, objectives.length, pushToast, victoryDismissed, victoryOpen]);

  useEffect(() => {
    if (!orderMarker) return;
    const timeout = window.setTimeout(() => setOrderMarker(null), 1000);
    return () => window.clearTimeout(timeout);
  }, [orderMarker]);

  /* ------------------------- economics ---------------------------- */

  const canAfford = useCallback(
    (cost: Cost) =>
      Object.entries(cost).every(
        ([key, value]) =>
          typeof value !== "number" || resources[key as keyof Resources] >= value,
      ),
    [resources],
  );

  const pay = useCallback((cost: Cost, extraPop = 0) => {
    setResources((current) => {
      const next = { ...current, pop: current.pop + extraPop };
      (Object.keys(cost) as (keyof Cost)[]).forEach((key) => {
        const amount = cost[key];
        if (typeof amount === "number" && key in next) {
          next[key as keyof Resources] = Math.max(0, next[key as keyof Resources] - amount);
        }
      });
      return next;
    });
  }, []);

  const validateSpot = useCallback(
    (x: number, y: number) => {
      if (x < 70 || y < 90 || x > WORLD.width - 70 || y > WORLD.height - 80) return false;
      if (x > 1040 && x < 1310) return false;
      if (buildings.some((building) => Math.hypot(building.x - x, building.y - y) < 100)) {
        return false;
      }
      return true;
    },
    [buildings],
  );

  const beginPlace = useCallback(
    (kind: BuildingKind) => {
      if (placing === kind) {
        setPlacing(null);
        setGhost(null);
        return;
      }
      setPlacing(kind);
      setSelectedIds([]);
      setTab("build");
      setOrderMode(false);
      pushToast(`Choose open ground for the ${BUILDING_NAMES[kind]}.`, "info");
    },
    [placing, pushToast],
  );

  const placeBuilding = useCallback(
    (x: number, y: number) => {
      if (!placing) return;
      const def = BUILDINGS.find((building) => building.id === placing);
      if (!def) return;
      if (!canAfford(def.cost)) {
        sfx.error();
        pushToast("Not enough resources for that building.", "error");
        return;
      }
      if (!validateSpot(x, y)) {
        sfx.error();
        pushToast("That ground is occupied or too close to the water.", "error");
        return;
      }
      pay(def.cost);
      const entity: BuildingEntity = {
        id: `${placing}-${Date.now()}`,
        kind: placing,
        name: BUILDING_NAMES[placing],
        x,
        y,
        scale: BUILDING_SCALE[placing],
        fresh: true,
      };
      setBuildings((prev) => [...prev, entity]);
      setPlacing(null);
      setGhost(null);
      sfx.build();
      pushToast(
        placing === "house" ? "Cottage raised — four more beds made." : `${BUILDING_NAMES[placing]} raised.`,
        "success",
      );
    },
    [canAfford, pay, placing, pushToast, validateSpot],
  );

  /* --------------------------- training --------------------------- */

  const trainUnit = useCallback(
    (kind: UnitKind) => {
      const def = UNITS.find((unit) => unit.id === kind);
      if (!def) return;
      if (!canAfford(def.cost)) {
        sfx.error();
        pushToast("Not enough resources to recruit.", "error");
        return;
      }
      const count = units.filter((unit) => unit.kind === kind && unit.faction === "player").length;
      if (def.limit && count >= def.limit) {
        sfx.error();
        pushToast("A Radiant Warden already leads this company.", "error");
        return;
      }
      if (resources.pop >= popCap) {
        sfx.error();
        pushToast("No free beds. Raise a Cottage first.", "error");
        return;
      }
      pay(def.cost, 1);
      const spawnIndex = army.length;
      const maxHp = HP_BY_KIND[kind];
      const recruit: RuntimeUnit = {
        id: `recruit-${Date.now()}`,
        kind,
        name:
          kind === "warden"
            ? "Warden Ayla"
            : kind === "villager"
              ? `Villager ${["Bram", "Pia", "Took", "Nell"][spawnIndex % 4]}`
              : def.name,
        faction: "player",
        x: keep.x + 30 + (spawnIndex % 3) * 26,
        y: keep.y + 60 + Math.floor(spawnIndex / 3) * 26,
        hp: maxHp,
        maxHp,
      };
      setUnits((prev) => [...prev, recruit]);
      setSelectedIds([recruit.id]);
      if (kind === "spearman") setTrainedSpearman(true);
      sfx.train();
      pushToast(`${def.name} joined your company.`, "success");
    },
    [army.length, canAfford, keep.x, keep.y, pay, popCap, pushToast, resources.pop, units],
  );

  const research = useCallback(
    (id: string) => {
      const tech = RESEARCH.find((entry) => entry.id === id);
      if (!tech || researched.includes(id)) return;
      if (!canAfford(tech.cost)) {
        sfx.error();
        pushToast("The scribes need more resources.", "error");
        return;
      }
      pay(tech.cost);
      setResearched((prev) => [...prev, id]);
      sfx.complete();
      pushToast(`${tech.name} researched.`, "success");
    },
    [canAfford, pay, pushToast, researched],
  );

  /* ---------------------------- orders ---------------------------- */

  const assignGather = useCallback(
    (node: ResourceNode) => {
      const villagers = selected.filter((unit) => unit.kind === "villager");
      if (!villagers.length) return false;
      setUnits((prev) =>
        prev.map((unit) => {
          const index = villagers.findIndex((villager) => villager.id === unit.id);
          if (index < 0) return unit;
          return {
            ...unit,
            gather: { nodeId: node.id, kind: node.kind },
            target: {
              x: node.x - 18 + (index % 2) * 36,
              y: node.y + 20 + Math.floor(index / 2) * 16,
            },
          };
        }),
      );
      setEverGathered(true);
      sfx.order();
      pushToast(`Villagers sent to ${node.name}.`, "success");
      return true;
    },
    [pushToast, selected],
  );

  const commandGroup = useCallback(
    (x: number, y: number) => {
      if (!selected.length) {
        pushToast("Select a unit first — click a villager or spearman.", "info");
        return;
      }
      setUnits((prev) =>
        prev.map((unit) => {
          const index = selected.findIndex((entry) => entry.id === unit.id);
          if (index < 0) return unit;
          const col = index % 3;
          const row = Math.floor(index / 3);
          return {
            ...unit,
            gather: undefined,
            target: {
              x: x + (col - 1) * 30 + (row % 2 === 0 ? 0 : 15),
              y: y + row * 28,
            },
          };
        }),
      );
      setOrderMarker({ id: Date.now(), x, y });
      setOrderMode(false);
      sfx.order();
    },
    [pushToast, selected],
  );

  const issueOrder = useCallback(
    (x: number, y: number) => {
      if (paused) return;
      const closest = nodesRef.current
        .filter((node) => node.remaining > 0)
        .map((node) => ({ node, distance: Math.hypot(node.x - x, node.y - y) }))
        .sort((a, b) => a.distance - b.distance)[0];
      if (closest && closest.distance < 95 && assignGather(closest.node)) return;
      commandGroup(x, y);
    },
    [assignGather, commandGroup, paused],
  );

  const selectAll = useCallback(() => {
    setSelectedIds(army.map((unit) => unit.id));
    setOrderMode(false);
    sfx.select();
  }, [army]);

  const onHold = useCallback(() => {
    if (!selected.length) return;
    setUnits((prev) =>
      prev.map((unit) =>
        selected.some((entry) => entry.id === unit.id) ? { ...unit, target: undefined } : unit,
      ),
    );
    sfx.click();
    pushToast("Company holding position.", "info");
  }, [pushToast, selected]);

  /* --------------------------- shortcuts -------------------------- */

  useEffect(() => {
    const onKey = (event: KeyboardEvent) => {
      const target = event.target as HTMLElement | null;
      if (target && ["INPUT", "TEXTAREA", "SELECT"].includes(target.tagName)) return;

      if (event.key === "Escape") {
        if (guideOpen) {
          setGuideOpen(false);
        } else if (paused) {
          setPaused(false);
        } else if (placing) {
          setPlacing(null);
          setGhost(null);
        } else if (orderMode) {
          setOrderMode(false);
        } else {
          setSelectedIds([]);
        }
        return;
      }

      if (event.key === " ") {
        event.preventDefault();
        if (guideOpen) return;
        setPaused((value) => !value);
        return;
      }

      if (paused || guideOpen) return;

      const key = event.key.toLowerCase();
      if (key === "f") {
        selectAll();
        return;
      }
      if (key === "h") {
        centerKeep();
        return;
      }
      if (key === "g") {
        setGuideOpen(true);
        return;
      }
      if (key === "t") {
        setTab("research");
        return;
      }
      if (key === "=" || key === "+") {
        changeZoom(0.1);
        return;
      }
      if (key === "-" || key === "_") {
        changeZoom(-0.1);
        return;
      }
      const build = BUILDINGS[Number(key) - 1];
      if (build && key >= "1" && key <= "5") {
        setTab("build");
        beginPlace(build.id);
        return;
      }
      if (key === "v" || key === "r" || key === "c") {
        setTab("train");
        trainUnit(key === "v" ? "spearman" : key === "r" ? "archer" : "villager");
      }
    };
    window.addEventListener("keydown", onKey);
    return () => window.removeEventListener("keydown", onKey);
  }, [
    beginPlace,
    centerKeep,
    changeZoom,
    guideOpen,
    orderMode,
    paused,
    placing,
    selectAll,
    trainUnit,
  ]);

  useEffect(() => {
    if (placing) setTab("build");
  }, [placing]);

  /* --------------------------- pointering ------------------------- */

  const onViewportPointerDown = (event: React.PointerEvent<HTMLDivElement>) => {
    if (event.button === 2) {
      event.preventDefault();
      const point = screenToWorld(event.clientX, event.clientY);
      issueOrder(point.x, point.y);
      return;
    }
    if (event.button !== 0) return;
    const point = screenToWorld(event.clientX, event.clientY);
    if (placing) {
      placeBuilding(point.x, point.y);
      return;
    }
    if (orderMode && selected.length) {
      issueOrder(point.x, point.y);
      return;
    }
    panRef.current = {
      id: event.pointerId,
      startX: event.clientX,
      startY: event.clientY,
      camX: camera.x,
      camY: camera.y,
      moved: false,
    };
    setDragging(true);
    if (!event.shiftKey) setSelectedIds([]);
  };

  const onViewportPointerMove = (event: React.PointerEvent<HTMLDivElement>) => {
    if (placing) {
      const point = screenToWorld(event.clientX, event.clientY);
      setGhost({ x: point.x, y: point.y });
    }
    const pan = panRef.current;
    if (!pan) return;
    const dx = event.clientX - pan.startX;
    const dy = event.clientY - pan.startY;
    if (Math.abs(dx) > 3 || Math.abs(dy) > 3) pan.moved = true;
    if (!pan.moved) return;
    setCamera(clampCamera(pan.camX - dx / zoom, pan.camY - dy / zoom));
  };

  const endPan = () => {
    panRef.current = null;
    setDragging(false);
  };

  /* ---------------------------- restart --------------------------- */

  const restart = useCallback(() => {
    setResources({ ...START_RESOURCES, pop: PLAYER_START });
    setUnits(START_UNITS.map((unit) => ({ ...unit })));
    setBuildings(START_BUILDINGS.map((building) => ({ ...building })));
    setNodes(RESOURCE_NODES.map((node) => ({ ...node })));
    setSelectedIds([]);
    setTab("build");
    setPlacing(null);
    setGhost(null);
    setCamera(initialCamera());
    setZoom(INITIAL_ZOOM);
    setPaused(false);
    setGuideOpen(false);
    setVictoryOpen(false);
    setVictoryDismissed(false);
    setOrderMode(false);
    setOrderMarker(null);
    setToasts([]);
    setResearched([]);
    setTrainedSpearman(false);
    setEverGathered(false);
    setScouted(false);
    setElapsed(0);
    setWaveIn(170);
    previousDone.current = 0;
    waveHandled.current = false;
    pushToast("Test level restarted. A fresh frontier.", "info");
  }, [pushToast]);

  const exit = useCallback(() => {
    sfx.click();
    onExit();
  }, [onExit]);

  const placingDef = placing ? BUILDINGS.find((def) => def.id === placing) : null;
  const ghostValid = ghost ? validateSpot(ghost.x, ghost.y) : false;
  const cursorClass = placing
    ? "cursor-crosshair"
    : orderMode
      ? "cursor-crosshair"
      : dragging
        ? "cursor-grabbing"
        : "cursor-grab";

  return (
    <div
      className="relative h-screen w-full select-none overflow-hidden bg-abyss text-white"
      onContextMenu={(event) => event.preventDefault()}
    >
      {/* ------------------------------ world ------------------------------ */}
      <div
        ref={viewportRef}
        className={`absolute inset-0 touch-none overflow-hidden bg-[#4c9145] ${cursorClass}`}
        onPointerDown={onViewportPointerDown}
        onPointerMove={onViewportPointerMove}
        onPointerUp={endPan}
        onPointerCancel={endPan}
        onPointerLeave={() => {
          endPan();
          setGhost(null);
        }}
      >
        <div
          className="absolute left-0 top-0 origin-top-left"
          style={{
            width: WORLD.width,
            height: WORLD.height,
            transform: `translate3d(${-camera.x * zoom}px, ${-camera.y * zoom}px, 0) scale(${zoom})`,
            willChange: "transform",
          }}
        >
          <StaticTerrain />

          {buildings.map((building) => (
            <BuildingSprite key={building.id} building={building} selected={false} />
          ))}

          {nodes
            .filter((node) => node.remaining > 0)
            .map((node) => (
              <NodeVisual
                key={node.id}
                node={node}
                onContextMenu={(event, target) => {
                  event.preventDefault();
                  event.stopPropagation();
                  assignGather(target);
                }}
              />
            ))}

          {units.map((unit) => {
            const isSelected = selectedIds.includes(unit.id);
            const isEnemy = unit.faction === "enemy";
            return (
              <button
                type="button"
                key={unit.id}
                onPointerDown={(event) => {
                  event.stopPropagation();
                  if (event.button !== 0 || paused) return;
                  if (isEnemy) {
                    sfx.click();
                    pushToast(`Mire Slime · ${unit.hp}/${unit.maxHp} HP · hostile`, "error");
                    return;
                  }
                  if (orderMode && selected.length) {
                    issueOrder(unit.x, unit.y);
                    return;
                  }
                  setSelectedIds((prev) => {
                    if (event.shiftKey) {
                      return prev.includes(unit.id)
                        ? prev.filter((id) => id !== unit.id)
                        : [...prev, unit.id];
                    }
                    return [unit.id];
                  });
                  sfx.select();
                }}
                aria-label={`${unit.name}${isEnemy ? ", hostile" : ""}`}
                className="absolute -translate-x-1/2 -translate-y-full cursor-pointer focus:outline-none"
                style={{ left: unit.x, top: unit.y, zIndex: Math.round(unit.y) + 2 }}
              >
                <span className="relative flex flex-col items-center">
                  {isSelected ? (
                    <span className="absolute -top-3 z-10 flex h-3 w-3 items-center justify-center bg-gold text-ink">
                      <IconCrown size={8} />
                    </span>
                  ) : null}
                  {isSelected ? (
                    <span className="absolute -bottom-0.5 h-3 w-12 rounded-[50%] border-2 border-cream bg-cream/25 shadow-[0_0_8px_rgba(254,231,97,0.5)]" />
                  ) : null}
                  <UnitVisual
                    kind={unit.kind}
                    moving={Boolean(unit.target)}
                    scale={
                      unit.kind === "warden" ? 1.9 : unit.kind === "slime" ? 1.5 : unit.kind === "villager" ? 1.35 : 1.55
                    }
                  />
                  {isSelected ? (
                    <span className="absolute -top-4 flex h-1.5 w-10 border border-ink bg-black/60">
                      <span
                        className="block h-full bg-meadow"
                        style={{ width: `${Math.round((unit.hp / unit.maxHp) * 100)}%` }}
                      />
                    </span>
                  ) : null}
                  {unit.gather && !unit.target ? (
                    <span className="absolute -right-3 -top-2 border border-gold/50 bg-ink/80 px-1 font-pixel text-[6px] uppercase text-gold">
                      {unit.gather.kind}
                    </span>
                  ) : null}
                  {isSelected || unit.kind === "warden" ? (
                    <span className="mt-0.5 whitespace-nowrap border border-ink/70 bg-ink/60 px-1 font-pixel text-[6px] uppercase tracking-[0.02em] text-cream/80">
                      {unit.name}
                    </span>
                  ) : null}
                </span>
              </button>
            );
          })}

          {orderMarker ? (
            <span
              key={orderMarker.id}
              className="pointer-events-none absolute -translate-x-1/2 -translate-y-1/2 animate-[pop-in_0.25s_ease-out]"
              style={{ left: orderMarker.x, top: orderMarker.y, zIndex: 900 }}
            >
              <span className="block h-9 w-9 rounded-full border-2 border-cream/80 bg-cream/10" />
              <span className="absolute left-1/2 top-1/2 h-2 w-2 -translate-x-1/2 -translate-y-1/2 rotate-45 bg-gold" />
            </span>
          ) : null}

          {placing && ghost ? (
            <div
              className="pointer-events-none absolute"
              style={{ left: ghost.x, top: ghost.y, zIndex: 2000 }}
            >
              <div className="absolute left-1/2 top-0 -translate-x-1/2">
                <span
                  className={`absolute -left-[78px] -top-[40px] h-[46px] w-[156px] rounded-[50%] border-2 ${
                    ghostValid
                      ? "border-cream/80 bg-meadow/25"
                      : "border-ember bg-ember/25"
                  }`}
                />
                <div
                  className="relative -translate-y-full opacity-80"
                  style={{ transform: `translate(-50%, -100%) scale(0.9)` }}
                >
                  <BuildingVisual kind={placing} scale={BUILDING_SCALE[placing] * 0.85} />
                </div>
              </div>
              <div className="absolute left-1/2 top-4 -translate-x-1/2 whitespace-nowrap border-2 border-ink bg-[#232a44]/95 px-2 py-1 text-center shadow-[0_3px_0_rgba(0,0,0,0.5)]">
                <div className="font-pixel text-[7px] uppercase tracking-[0.06em] text-cream">
                  {placingDef?.name}
                </div>
                <div className="mt-0.5 font-pixel text-[6px] text-white/50">
                  {ghostValid ? "Click to build" : "Blocked ground"}
                </div>
              </div>
            </div>
          ) : null}
        </div>

        {/* Atmospheric overlays */}
        <div className="pointer-events-none absolute inset-x-0 top-0 h-24 bg-[linear-gradient(180deg,rgba(12,10,20,0.55),transparent)]" />
        <div className="pointer-events-none absolute inset-x-0 bottom-0 h-48 bg-[linear-gradient(0deg,rgba(12,10,20,0.55),transparent)]" />
      </div>

      {/* ------------------------------ HUD ------------------------------ */}
      <GameTopBar
        resources={resources}
        popCap={popCap}
        time={elapsed}
        paused={paused}
        soundOn={soundOn}
        onPause={() => {
          sfx.click();
          setPaused(true);
        }}
        onToggleSound={() => {
          onToggleSound();
          if (!soundOn) sfx.click();
        }}
        onGuide={() => {
          sfx.click();
          setGuideOpen(true);
        }}
        onMenu={() => {
          sfx.click();
          setPaused(true);
        }}
      />

      <div className="pointer-events-none absolute inset-0 z-30">
        <ObjectivePanel objectives={objectives} waveIn={waveIn} onGuide={() => setGuideOpen(true)} />

        {/* Mode banner */}
        {placingDef ? (
          <div className="pointer-events-auto absolute left-1/2 top-[54px] z-30 flex -translate-x-1/2 items-center gap-2 border-2 border-ink bg-[#2b3552]/95 px-2.5 py-1.5 shadow-lg sm:top-[66px]">
            <span className="h-2 w-2 bg-gold" />
            <span className="font-pixel text-[7px] uppercase tracking-[0.05em] text-cream">
              Placing {placingDef.name}
            </span>
            <button
              onClick={() => {
                setPlacing(null);
                setGhost(null);
              }}
              className="ml-1 flex h-4 w-4 items-center justify-center border border-white/20 bg-white/5 text-white/60 hover:text-cream"
              aria-label="Cancel placement"
            >
              <IconClose size={9} />
            </button>
          </div>
        ) : null}

        {!placingDef && selected.length ? (
          <div className="absolute left-1/2 top-[54px] hidden -translate-x-1/2 items-center gap-2 border-2 border-ink bg-[#232a44]/90 px-2.5 py-1.5 sm:top-[66px] lg:flex">
            <IconSun size={11} className="text-gold" />
            <span className="font-pixel text-[7px] uppercase tracking-[0.05em] text-white/60">
              Right-click to move {selected.length > 1 ? "the company" : "the unit"} · shift-click to add
            </span>
          </div>
        ) : null}
      </div>

      <ToastStack toasts={toasts} />

      {/* ---------------------------- bottom HUD ---------------------------- */}
      <div className="pointer-events-none absolute inset-x-0 bottom-0 z-40 flex flex-col gap-1.5 p-1.5 sm:p-2.5">
        <div className="mx-auto flex w-full max-w-[1340px] items-end justify-between gap-2">
          <div className="hidden w-[224px] shrink-0 flex-col gap-1.5 xl:flex">
            <CompanyPanel
              selected={selected}
              onDeselect={() => setSelectedIds([])}
              onSelectAll={selectAll}
              onHold={onHold}
              orderMode={orderMode}
              onToggleOrderMode={() => setOrderMode((value) => !value)}
            />
            <PopulationPanel resources={resources} popCap={popCap} />
          </div>

          <div className="pointer-events-auto min-w-0 flex-1">
            {selected.length ? (
              <div className="mb-1.5 w-[224px] xl:hidden">
                <CompanyPanel
                  selected={selected}
                  onDeselect={() => setSelectedIds([])}
                  onSelectAll={selectAll}
                  onHold={onHold}
                  orderMode={orderMode}
                  onToggleOrderMode={() => setOrderMode((value) => !value)}
                />
              </div>
            ) : null}
            <PlayerDock
              tab={tab}
              onTab={setTab}
              resources={resources}
              canAfford={canAfford}
              placing={placing}
              onPlace={beginPlace}
              onTrain={trainUnit}
              onResearch={research}
              researched={researched}
              army={army}
              selectedIds={selectedIds}
              onSelectAll={selectAll}
              onClearSelection={() => {
                setSelectedIds([]);
                setPlacing(null);
                setGhost(null);
              }}
              onHold={onHold}
              onGuide={() => setGuideOpen(true)}
              trainLimit={popCap}
            />
          </div>

          <div className="hidden w-[198px] shrink-0 lg:block">
            <MinimapPanel
              camera={camera}
              viewport={viewport}
              zoom={zoom}
              units={units}
              buildings={buildings}
              nodes={nodes}
              onJump={(x, y) =>
                setCamera(
                  clampCamera(x - viewport.w / zoom / 2, y - viewport.h / zoom / 2),
                )
              }
              onZoom={changeZoom}
              onCenterKeep={centerKeep}
            />
          </div>
        </div>
      </div>

      {/* Resource ticker for mobile since the minimap is hidden */}
      <div className="pointer-events-auto absolute bottom-[148px] right-1.5 z-40 flex flex-col gap-1 lg:hidden">
        <button
          onClick={() => changeZoom(0.1)}
          className="hud-slot flex h-7 w-7 items-center justify-center text-white/60 hover:text-cream"
          aria-label="Zoom in"
        >
          +
        </button>
        <button
          onClick={() => changeZoom(-0.1)}
          className="hud-slot flex h-7 w-7 items-center justify-center text-white/60 hover:text-cream"
          aria-label="Zoom out"
        >
          −
        </button>
        <button
          onClick={centerKeep}
          className="hud-slot flex h-7 w-7 items-center justify-center text-gold/80 hover:text-cream"
          aria-label="Center on the keep"
        >
          <IconCrown size={12} />
        </button>
      </div>

      {/* ---------------------------- overlays ---------------------------- */}
      {paused && !guideOpen ? (
        <PauseOverlay
          elapsed={elapsed}
          built={buildings.length}
          army={army.length}
          soundOn={soundOn}
          onToggleSound={onToggleSound}
          onResume={() => {
            sfx.click();
            setPaused(false);
          }}
          onRestart={restart}
          onExit={exit}
          onGuide={() => setGuideOpen(true)}
        />
      ) : null}

      {guideOpen ? (
        <GuideOverlay
          onClose={() => {
            sfx.click();
            setGuideOpen(false);
          }}
        />
      ) : null}

      {victoryOpen ? (
        <VictoryOverlay
          elapsed={elapsed}
          onContinue={() => {
            setVictoryOpen(false);
            setVictoryDismissed(true);
          }}
          onExit={exit}
        />
      ) : null}

      {/* Mini legend */}
      <div className="pointer-events-none absolute bottom-[156px] left-2 z-20 hidden items-center gap-3 lg:flex xl:hidden">
        {(["wood", "stone", "food", "gold"] as const).map((key) => {
          const Icon = RESOURCE_ICONS[key];
          return (
            <span key={key} className="flex items-center gap-1 font-pixel text-[7px] uppercase text-white/45">
              <Icon size={10} /> {resources[key]}
            </span>
          );
        })}
      </div>
    </div>
  );
}
