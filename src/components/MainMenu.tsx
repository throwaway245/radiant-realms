import type { CSSProperties } from "react";
import { ART, REALMS } from "../game/data";
import { sfx } from "../utils/sound";
import {
  IconArrowRight,
  IconBook,
  IconCrown,
  IconHammer,
  IconLock,
  IconPlay,
  IconSound,
  IconSoundOff,
  IconSun,
} from "./PixelIcons";

interface MainMenuProps {
  onStart: () => void;
  onOpenEditor: () => void;
  onOpenHowTo: () => void;
  onOpenCredits: () => void;
  soundOn: boolean;
  onToggleSound: () => void;
}

const MOTES = [
  { top: "16%", left: "44%", delay: "0s", size: 4 },
  { top: "31%", left: "58%", delay: "1.4s", size: 3 },
  { top: "24%", left: "71%", delay: "2.6s", size: 5 },
  { top: "48%", left: "38%", delay: "3.4s", size: 3 },
  { top: "62%", left: "66%", delay: "0.8s", size: 4 },
  { top: "40%", left: "86%", delay: "2s", size: 3 },
  { top: "72%", left: "30%", delay: "4.2s", size: 3 },
  { top: "55%", left: "52%", delay: "5s", size: 2 },
  { top: "20%", left: "26%", delay: "3.1s", size: 3 },
  { top: "68%", left: "82%", delay: "1.8s", size: 4 },
];

const QUICK_KEYS = [
  { keys: ["W", "A", "S", "D"], label: "Pan" },
  { keys: ["⌘", "Scroll"], label: "Zoom" },
  { keys: ["RMB"], label: "Orders" },
];

const testRealm = REALMS[0];

export function MainMenu({
  onStart,
  onOpenEditor,
  onOpenHowTo,
  onOpenCredits,
  soundOn,
  onToggleSound,
}: MainMenuProps) {
  const start = () => {
    sfx.start();
    onStart();
  };

  return (
    <div className="relative flex min-h-screen w-full flex-col overflow-hidden bg-abyss text-white">
      {/* ---------------------------------------------------------------- */}
      {/* Key art backdrop                                                  */}
      {/* ---------------------------------------------------------------- */}
      <div className="pointer-events-none absolute inset-0 overflow-hidden">
        <img
          src={ART.heroArt}
          alt=""
          className="anim-drift h-full w-full scale-[1.06] object-cover object-[62%_center] will-change-transform"
          style={{ animationDuration: "42s" }}
        />
        <div className="absolute inset-0 bg-[linear-gradient(90deg,rgba(15,12,26,0.96)_0%,rgba(17,13,30,0.88)_28%,rgba(17,13,30,0.56)_52%,rgba(15,12,26,0.18)_74%,rgba(15,12,26,0.5)_100%)]" />
        <div className="absolute inset-0 bg-[linear-gradient(180deg,rgba(15,12,26,0.72)_0%,transparent_22%,transparent_68%,rgba(13,10,22,0.95)_100%)]" />
        <div className="absolute inset-0 bg-[radial-gradient(ellipse_at_58%_38%,rgba(254,174,52,0.16),transparent_58%)]" />
        <div className="vignette absolute inset-0" />
        <div className="absolute inset-0 opacity-[0.18] mix-blend-soft-light dither" />
        {MOTES.map((mote, i) => (
          <span
            key={i}
            className="absolute block bg-cream"
            style={
              {
                top: mote.top,
                left: mote.left,
                width: mote.size,
                height: mote.size,
                boxShadow: "0 0 10px 2px rgba(254,231,97,0.55)",
                animation: `twinkle 7s ease-in-out ${mote.delay} infinite`,
              } as CSSProperties
            }
          />
        ))}
      </div>

      {/* ---------------------------------------------------------------- */}
      {/* Top bar                                                          */}
      {/* ---------------------------------------------------------------- */}
      <header className="relative z-20 flex items-center justify-between gap-4 px-5 py-4 sm:px-8 lg:px-12 lg:py-6">
        <div className="flex items-center gap-3">
          <div className="pixel-edge relative flex h-11 w-11 items-center justify-center rounded-[3px] bg-[linear-gradient(180deg,#3b4668,#232a44)] text-gold">
            <IconSun size={24} />
            <span className="absolute -right-1 -top-1 h-2 w-2 border border-ink bg-cream" />
          </div>
          <div className="leading-none">
            <div className="font-pixel text-[11px] text-cream sm:text-[12px]">RADIANT REALMS</div>
            <div className="mt-1 font-pixel text-[8px] tracking-[0.22em] text-white/45 sm:text-[9px]">
              FRONTIER CAMPAIGN
            </div>
          </div>
        </div>

        <nav className="flex items-center gap-1.5 sm:gap-2.5" aria-label="Menu">
          <button
            className="btn-ghost hidden items-center gap-2 rounded-[2px] px-3 py-2 font-pixel text-[9px] uppercase tracking-[0.12em] sm:flex"
            onClick={() => {
              sfx.click();
              onOpenHowTo();
            }}
            onMouseEnter={() => sfx.hover()}
          >
            <IconBook size={14} /> How to play
          </button>
          <button
            className="btn-ghost hidden items-center gap-2 rounded-[2px] px-3 py-2 font-pixel text-[9px] uppercase tracking-[0.12em] md:flex"
            onClick={() => {
              sfx.click();
              onOpenCredits();
            }}
            onMouseEnter={() => sfx.hover()}
          >
            <IconCrown size={14} /> Credits
          </button>
          <div className="mx-0.5 hidden h-6 w-px bg-white/15 sm:block" />
          <button
            className="btn-ghost flex h-9 w-9 items-center justify-center rounded-[2px]"
            onClick={() => {
              onToggleSound();
              if (!soundOn) sfx.click();
            }}
            aria-label={soundOn ? "Mute interface sound" : "Enable interface sound"}
            aria-pressed={soundOn}
            title={soundOn ? "Sound on" : "Sound off"}
          >
            {soundOn ? <IconSound size={16} /> : <IconSoundOff size={16} />}
          </button>
          <span className="hidden items-center gap-2 rounded-[2px] border border-cream/20 bg-ink/50 px-2.5 py-2 font-pixel text-[8px] uppercase tracking-[0.16em] text-white/55 lg:flex">
            <span className="h-1.5 w-1.5 bg-meadow" /> Test build v0.3.0
          </span>
        </nav>
      </header>

      {/* ---------------------------------------------------------------- */}
      {/* Hero content                                                      */}
      {/* ---------------------------------------------------------------- */}
      <main className="relative z-10 mx-auto flex w-full max-w-[1320px] flex-1 items-center px-5 py-8 sm:px-8 sm:py-6 lg:px-12">
        <div className="grid w-full items-end gap-10 lg:grid-cols-[minmax(0,1fr)_320px]">
          <div className="anim-rise max-w-[590px]">
            <div className="flex items-center gap-3">
              <span className="h-[2px] w-7 bg-gold/80 sm:w-10" />
              <span className="eyebrow text-[8px] text-cream/80 sm:text-[9px]">
                A cozy kingdom-building RTS
              </span>
              <IconSun size={12} className="text-gold" />
            </div>

            <h1 className="hero-logo mt-4 select-none text-[clamp(3.9rem,8.2vw,6.6rem)] sm:mt-5">
              <span className="block">RADIANT</span>
              <span className="block">REALMS</span>
            </h1>

            <div className="mt-5 flex flex-wrap items-center gap-x-3 gap-y-2">
              <span className="inline-flex items-center gap-2 border-2 border-gold/40 bg-ink/65 px-2.5 py-1.5">
                <span className="h-1.5 w-1.5 bg-gold" />
                <span className="font-pixel text-[8px] uppercase tracking-[0.18em] text-cream sm:text-[9px]">
                  Frontier Campaign
                </span>
              </span>
              <span className="font-pixel text-[8px] uppercase tracking-[0.16em] text-white/45 sm:text-[9px]">
                Chapter I · Test Level
              </span>
            </div>

            <p className="mt-5 max-w-[470px] text-[15px] leading-relaxed text-white/80 sm:text-base">
              Raise a settlement in the Sunlit Meadowlands, rally your company, and
              carve a home out of the frontier. Gather, build, and command — one
              small kingdom at a time.
            </p>

            {/* Primary actions */}
            <div className="mt-7 flex w-full max-w-[430px] flex-col gap-3">
              <button
                onClick={start}
                onMouseEnter={() => sfx.hover()}
                className="pixel-btn btn-gold group flex w-full items-center gap-4 rounded-[3px] px-3 py-3 text-left sm:px-4"
                data-testid="start-test-level"
              >
                <span className="flex h-11 w-11 shrink-0 items-center justify-center border-[3px] border-ink/75 bg-ink/15 text-ink shadow-[inset_0_2px_0_rgba(255,255,255,0.4)] sm:h-12 sm:w-12">
                  <IconPlay size={20} />
                </span>
                <span className="min-w-0 flex-1">
                  <span className="block font-pixel text-[13px] uppercase tracking-[0.06em] sm:text-[15px]">
                    Start Test Level
                  </span>
                  <span className="mt-1 block text-[11px] font-semibold text-ink/70 sm:text-xs">
                    Sunlit Meadowlands · Frontier Outpost
                  </span>
                </span>
                <IconArrowRight
                  size={20}
                  className="shrink-0 text-ink/70 transition-transform duration-150 group-hover:translate-x-1"
                />
              </button>

              <button
                onClick={() => {
                  sfx.click();
                  onOpenEditor();
                }}
                onMouseEnter={() => sfx.hover()}
                className="pixel-btn btn-stone group flex w-full items-center gap-4 rounded-[3px] px-3 py-3 text-left sm:px-4"
                data-testid="open-level-editor"
              >
                <span className="flex h-11 w-11 shrink-0 items-center justify-center border-[2px] border-white/15 bg-ink/35 text-gold/90 sm:h-12 sm:w-12">
                  <IconHammer size={22} />
                </span>
                <span className="min-w-0 flex-1">
                  <span className="flex items-center gap-2 font-pixel text-[12px] uppercase tracking-[0.06em] sm:text-[14px]">
                    Level Editor
                    <IconLock size={11} className="text-gold/70" />
                  </span>
                  <span className="mt-1 block text-[11px] font-medium text-white/50 sm:text-xs">
                    Forge your own frontier · Coming soon
                  </span>
                </span>
                <span className="shrink-0 border border-gold/35 bg-gold/10 px-1.5 py-1 font-pixel text-[7px] uppercase tracking-[0.12em] text-gold/90">
                  Soon
                </span>
              </button>
            </div>

            <div className="mt-4 flex flex-wrap items-center gap-x-4 gap-y-2 text-[11px] text-white/45">
              <span className="flex items-center gap-1.5">
                <IconSun size={11} className="text-gold/80" /> Runs in your browser
              </span>
              <span className="hidden h-3 w-px bg-white/20 sm:block" />
              <span>≈ 10 minute test scenario</span>
              <button
                className="flex items-center gap-1.5 text-cream/70 underline decoration-cream/25 underline-offset-4 transition-colors hover:text-cream sm:hidden"
                onClick={onOpenHowTo}
              >
                <IconBook size={11} /> How to play
              </button>
            </div>
          </div>

          {/* Realm dossier */}
          <aside className="anim-rise hidden lg:block" style={{ animationDelay: "180ms" }}>
            <div className="glass-panel relative overflow-hidden rounded-[3px] p-4">
              <div className="absolute inset-x-0 top-0 h-[3px] bg-[linear-gradient(90deg,#63c74d,#fee761,#feae34)]" />
              <div className="flex items-center justify-between">
                <span className="font-pixel text-[8px] uppercase tracking-[0.2em] text-white/45">
                  Now entering
                </span>
                <span className="flex items-center gap-1.5 border border-meadow/40 bg-meadow/10 px-1.5 py-1 font-pixel text-[7px] uppercase tracking-[0.12em] text-[#a9e88b]">
                  <span className="h-1 w-1 bg-meadow" /> Test level
                </span>
              </div>

              <div className="mt-3 flex items-start gap-3">
                <div className="flex h-12 w-12 shrink-0 items-center justify-center border-2 border-ink bg-[radial-gradient(circle_at_50%_30%,#fee761,#feae34_55%,#c8781c)] text-ink shadow-[inset_0_2px_0_rgba(255,255,255,0.5)]">
                  <IconSun size={28} />
                </div>
                <div>
                  <h2 className="font-display text-[25px] leading-none text-cream">
                    {testRealm.name}
                  </h2>
                  <p className="mt-1.5 font-pixel text-[8px] uppercase tracking-[0.16em] text-white/40">
                    Chapter I · Realm 01 / 03
                  </p>
                </div>
              </div>

              <p className="mt-3 text-xs leading-relaxed text-white/60">
                {testRealm.description}
              </p>

              <div className="mt-4 grid grid-cols-3 gap-2 border-y border-white/10 py-3">
                {[
                  { k: "Biome", v: "Meadow" },
                  { k: "Threat", v: "Low" },
                  { k: "Goals", v: "4" },
                ].map((stat) => (
                  <div key={stat.k}>
                    <div className="font-pixel text-[7px] uppercase tracking-[0.16em] text-white/35">
                      {stat.k}
                    </div>
                    <div className="mt-1 font-pixel text-[11px] text-cream/90">{stat.v}</div>
                  </div>
                ))}
              </div>

              <div className="mt-3.5 space-y-2">
                {[
                  ["Raise a lumber camp", true],
                  ["Recruit a spearman", true],
                  ["Scout the Dread camp", true],
                ].map(([label, ready]) => (
                  <div key={String(label)} className="flex items-center gap-2 text-[11px] text-white/55">
                    <span
                      className={`h-1.5 w-1.5 ${
                        ready ? "bg-meadow" : "bg-white/25"
                      }`}
                    />
                    {label}
                  </div>
                ))}
              </div>

              <button
                onClick={onOpenCredits}
                className="mt-4 flex w-full items-center justify-between border-t border-white/10 pt-3 text-left font-pixel text-[8px] uppercase tracking-[0.14em] text-white/35 transition-colors hover:text-cream/80"
              >
                Field notes & credits
                <IconArrowRight size={12} />
              </button>
            </div>

            <div className="mt-3 flex items-center gap-2 px-1">
              <span className="h-1.5 w-1.5 animate-pulse bg-gold" />
              <span className="font-pixel text-[8px] uppercase tracking-[0.16em] text-white/40">
                More realms in development
              </span>
            </div>
          </aside>
        </div>
      </main>

      {/* ---------------------------------------------------------------- */}
      {/* Footer strip                                                      */}
      {/* ---------------------------------------------------------------- */}
      <footer className="relative z-20 border-t border-white/10 bg-[linear-gradient(180deg,rgba(15,12,26,0.55),rgba(11,9,19,0.92))] backdrop-blur-[6px]">
        <div className="mx-auto flex w-full max-w-[1320px] flex-col gap-3 px-5 py-4 sm:flex-row sm:items-center sm:justify-between sm:px-8 lg:px-12">
          <div className="flex items-center gap-3">
            <span className="flex h-7 w-7 items-center justify-center border-2 border-ink bg-[#262b44] text-gold">
              <IconSun size={16} />
            </span>
            <div className="leading-tight">
              <div className="font-pixel text-[9px] uppercase tracking-[0.14em] text-cream/85">
                The frontier awaits
              </div>
              <div className="text-[10px] text-white/35">
                Prototype build · concept art & Arclands sprites
              </div>
            </div>
          </div>

          <div className="hidden items-center gap-2 md:flex">
            {QUICK_KEYS.map((item) => (
              <div key={item.label} className="flex items-center gap-1.5">
                {item.keys.map((key) => (
                  <kbd
                    key={key}
                    className="rounded-[2px] border border-white/20 bg-white/[0.06] px-1.5 py-0.5 font-pixel text-[8px] text-white/65 shadow-[0_2px_0_rgba(0,0,0,0.4)]"
                  >
                    {key}
                  </kbd>
                ))}
                <span className="font-pixel text-[8px] uppercase tracking-[0.1em] text-white/30">
                  {item.label}
                </span>
              </div>
            ))}
          </div>

          <div className="flex items-center justify-between gap-4 sm:justify-end">
            <button
              className="font-pixel text-[8px] uppercase tracking-[0.14em] text-white/35 transition-colors hover:text-cream/80 md:hidden"
              onClick={onOpenCredits}
            >
              Credits
            </button>
            <span className="font-pixel text-[8px] tracking-[0.08em] text-white/25">
              v0.3.0-test · Made with sunshine
            </span>
          </div>
        </div>
      </footer>
    </div>
  );
}
