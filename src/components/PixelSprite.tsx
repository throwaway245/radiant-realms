import type { CSSProperties, ReactNode } from "react";
import { ART, type BuildingKind, type UnitKind } from "../game/data";

interface SpriteAnimProps {
  src: string;
  frameW: number;
  frameH: number;
  frames: number;
  fps?: number;
  scale?: number;
  playing?: boolean;
  flip?: boolean;
  className?: string;
  style?: CSSProperties;
}

/** Renders one frame of a horizontal sprite sheet with a stepped CSS animation. */
export function SpriteAnim({
  src,
  frameW,
  frameH,
  frames,
  fps = 8,
  scale = 2,
  playing = true,
  flip = false,
  className = "",
  style,
}: SpriteAnimProps) {
  const width = frameW * scale;
  const height = frameH * scale;
  const sheetWidth = frameW * frames * scale;

  return (
    <div
      aria-hidden
      className={`pixelated ${className}`}
      style={{
        width,
        height,
        backgroundImage: `url(${src})`,
        backgroundRepeat: "no-repeat",
        backgroundSize: `${sheetWidth}px ${height}px`,
        backgroundPositionY: 0,
        imageRendering: "pixelated",
        transform: flip ? "scaleX(-1)" : undefined,
        ["--sprite-end" as string]: `-${sheetWidth}px`,
        animation: playing ? `sprite-play ${frames / fps}s steps(${frames}) infinite` : undefined,
        ...style,
      }}
    />
  );
}

export const UNIT_ART = {
  spearman: { src: ART.spearknightWalk, frameW: 64, frameH: 33, frames: 6 },
  archer: { src: ART.spearknightWalk, frameW: 64, frameH: 33, frames: 6 },
  warden: { src: ART.spearknightWalk, frameW: 64, frameH: 33, frames: 6 },
  villager: { src: ART.citizenWalk, frameW: 32, frameH: 30, frames: 8 },
  slime: { src: ART.slimeIdle, frameW: 27, frameH: 17, frames: 9 },
} as const;

export function UnitVisual({
  kind,
  scale = 1.6,
  moving = false,
}: {
  kind: UnitKind;
  scale?: number;
  moving?: boolean;
}) {
  const art = UNIT_ART[kind];
  const isSlime = kind === "slime";
  return (
    <SpriteAnim
      {...art}
      scale={kind === "villager" ? scale * 1.05 : scale}
      fps={kind === "slime" ? 6 : moving ? 10 : 5}
      playing
      flip={isSlime}
      style={{
        filter: isSlime
          ? "drop-shadow(0 3px 0 rgba(12,8,20,0.45)) hue-rotate(58deg) saturate(1.5) brightness(0.82)"
          : "drop-shadow(0 3px 0 rgba(12,8,20,0.45))",
      }}
    />
  );
}

function FarmPlot({ scale = 1 }: { scale?: number }) {
  const w = 112 * scale;
  const h = 72 * scale;
  return (
    <div
      aria-hidden
      className="relative"
      style={{
        width: w,
        height: h,
        background: "linear-gradient(180deg,#b78845,#9b6c37)",
        border: "3px solid #4f3a24",
        boxShadow: "inset 0 0 0 4px rgba(255,222,150,0.14), 0 6px 0 rgba(20,14,10,0.3)",
      }}
    >
      <div
        className="absolute inset-2"
        style={{
          backgroundImage:
            "repeating-linear-gradient(90deg,#5c9c3e 0 8px,transparent 8px 17px), repeating-linear-gradient(0deg,rgba(255,231,97,0.28) 0 3px,transparent 3px 11px)",
        }}
      />
      <div className="absolute inset-x-2 top-1 flex justify-between text-[8px] leading-none text-[#f6d67c]">
        {Array.from({ length: 12 }).map((_, i) => (
          <span key={i}>✦</span>
        ))}
      </div>
      <div
        className="absolute inset-x-2 bottom-1 flex justify-between text-[8px] leading-none text-[#f6d67c]"
        aria-hidden
      >
        {Array.from({ length: 12 }).map((_, i) => (
          <span key={i}>✦</span>
        ))}
      </div>
    </div>
  );
}

function TimberStack({ count = 3 }: { count?: number }) {
  return (
    <div aria-hidden className="absolute bottom-0 right-0 flex items-end gap-[2px]">
      {Array.from({ length: count }).map((_, i) => (
        <div
          key={i}
          className="rounded-[2px] border border-[#3f2a1b]"
          style={{
            width: 9,
            height: 34 + i * 5,
            background: "linear-gradient(90deg,#8a5a33,#c58a4a 45%,#7a4a29)",
          }}
        />
      ))}
    </div>
  );
}

export function BuildingVisual({
  kind,
  scale = 1,
}: {
  kind: BuildingKind | "keep" | "barracks" | "field";
  scale?: number;
}) {
  const sprite = (src: string, w: number, h: number, extra?: ReactNode) => (
    <div className="relative" style={{ width: `${w * scale}px`, height: `${h * scale}px` }}>
      <img
        src={src}
        alt=""
        draggable={false}
        className="pixelated h-full w-full select-none object-contain"
        style={{ filter: "drop-shadow(0 6px 0 rgba(15,10,8,0.32))" }}
      />
      {extra}
    </div>
  );

  switch (kind) {
    case "keep":
      return sprite(ART.sanctuary, 88, 122);
    case "barracks":
      return sprite(ART.hovel, 78, 84);
    case "house":
      return sprite(ART.tent, 76, 70);
    case "field":
      return <FarmPlot scale={scale} />;
    case "lumber":
      return sprite(ART.wagon, 69, 73, <TimberStack count={3} />);
    case "quarry":
      return sprite(ART.wagon, 69, 73, (
        <img
          src={ART.stoneBig}
          alt=""
          draggable={false}
          className="pixelated absolute -right-2 bottom-0 select-none"
          style={{ width: 34 * scale, filter: "drop-shadow(0 3px 0 rgba(15,10,8,0.32))" }}
        />
      ));
    case "tower":
      return (
        <div className="relative" style={{ width: 64 * scale, height: 108 * scale }}>
          <div
            className="absolute bottom-0 left-1/2 -translate-x-1/2 border-[3px] border-[#2b1d13]"
            style={{
              width: "72%",
              height: "76%",
              background:
                "repeating-linear-gradient(90deg,#a56c3b 0 7px,#8a5730 7px 10px,#b97c46 10px 15px)",
              boxShadow:
                "inset 0 2px 0 rgba(255,215,150,0.35), inset 0 -4px 0 rgba(40,24,12,0.5), 0 5px 0 rgba(15,10,8,0.3)",
            }}
          >
            <div className="absolute left-1/2 top-[38%] h-4 w-4 -translate-x-1/2 -translate-y-1/2 border-2 border-[#2b1d13] bg-[#2b1d13]" />
          </div>
          <div
            className="absolute bottom-[72%] left-1/2 w-[96%] -translate-x-1/2 border-[3px] border-[#2b1d13]"
            style={{
              height: "18%",
              background: "repeating-linear-gradient(90deg,#c58a4a 0 6px,#9a6438 6px 12px)",
              boxShadow: "inset 0 3px 0 rgba(255,225,170,0.3)",
            }}
          />
          <div
            className="absolute bottom-[88%] left-1/2 w-[112%] -translate-x-1/2"
            style={{
              height: "16%",
              background: "linear-gradient(180deg,#556b8a,#39496256)",
              clipPath: "polygon(50% 0, 100% 100%, 0 100%)",
              backgroundColor: "#3b4a66",
            }}
          />
          <div className="absolute bottom-[90%] left-[18%] h-[46%] w-[3px] bg-[#2b1d13]" />
          <div
            className="absolute bottom-[calc(90%+18px)] left-[18%] h-4 w-6 border-2 border-[#2b1d13]"
            style={{ background: "linear-gradient(180deg,#fee761,#feae34)" }}
          />
        </div>
      );
    default:
      return null;
  }
}

export function TreeArt({ kind, scale = 1 }: { kind: "oak" | "fir"; scale?: number }) {
  const src = kind === "fir" ? ART.firTree : ART.oakTree;
  return (
    <img
      src={src}
      alt=""
      draggable={false}
      className="pixelated select-none"
      style={{
        width: 48 * scale,
        height: "auto",
        filter: "drop-shadow(0 5px 0 rgba(15,10,8,0.25))",
      }}
    />
  );
}

export function PropArt({ kind, scale = 1 }: { kind: "stone" | "mushroom" | "sapling"; scale?: number }) {
  const src = kind === "stone" ? ART.stoneBig : kind === "mushroom" ? ART.mushroom : ART.sapling;
  const w = kind === "stone" ? 30 : kind === "mushroom" ? 16 : 22;
  return (
    <img
      src={src}
      alt=""
      draggable={false}
      className="pixelated select-none"
      style={{ width: w * scale, height: "auto", filter: "drop-shadow(0 3px 0 rgba(15,10,8,0.22))" }}
    />
  );
}

export function WardenPortrait({ size = 64 }: { size?: number }) {
  return (
    <img
      src={ART.wardenPortrait}
      alt="Warden portrait"
      draggable={false}
      className="pixelated object-cover object-top"
      style={{ width: size, height: size, imageRendering: "pixelated" }}
    />
  );
}
