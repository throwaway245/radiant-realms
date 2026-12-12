import { useEffect, useRef, type ReactNode } from "react";
import { ART, CONTROLS } from "../game/data";
import { sfx } from "../utils/sound";
import {
  IconArrowRight,
  IconBook,
  IconCheck,
  IconClose,
  IconCrown,
  IconGrid,
  IconHammer,
  IconLock,
  IconMouse,
  IconPlay,
  IconSparkles,
  IconSun,
} from "./PixelIcons";
import { WardenPortrait } from "./PixelSprite";

/* ------------------------------------------------------------------ */
/* Base dialog                                                         */
/* ------------------------------------------------------------------ */

interface ModalProps {
  onClose: () => void;
  kicker: string;
  title: string;
  icon?: ReactNode;
  children: ReactNode;
  footer?: ReactNode;
  width?: string;
}

function Modal({ onClose, kicker, title, icon, children, footer, width = "max-w-[720px]" }: ModalProps) {
  const closeRef = useRef<HTMLButtonElement>(null);

  useEffect(() => {
    const previous = document.body.style.overflow;
    document.body.style.overflow = "hidden";
    closeRef.current?.focus();
    const onKey = (event: KeyboardEvent) => {
      if (event.key === "Escape") {
        event.preventDefault();
        onClose();
      }
    };
    window.addEventListener("keydown", onKey);
    return () => {
      window.removeEventListener("keydown", onKey);
      document.body.style.overflow = previous;
    };
  }, [onClose]);

  return (
    <div
      className="fixed inset-0 z-50 flex items-end justify-center p-0 sm:items-center sm:p-6"
      role="dialog"
      aria-modal="true"
      aria-label={title}
    >
      <button
        className="absolute inset-0 h-full w-full cursor-default bg-[rgba(10,8,18,0.78)] backdrop-blur-[3px]"
        onClick={onClose}
        aria-label="Close dialog"
        tabIndex={-1}
      />
      <div
        className={`anim-pop pixel-panel relative flex max-h-[92vh] w-full ${width} flex-col overflow-hidden rounded-[3px]`}
      >
        <div className="flex items-start justify-between gap-4 border-b-2 border-ink bg-[linear-gradient(180deg,#313a5e,#242b46)] px-4 py-3.5 sm:px-5">
          <div className="flex items-center gap-3">
            <span className="flex h-9 w-9 shrink-0 items-center justify-center border-2 border-ink bg-gold text-ink shadow-[inset_0_2px_0_rgba(255,255,255,0.45)]">
              {icon ?? <IconSun size={18} />}
            </span>
            <div>
              <div className="font-pixel text-[8px] uppercase tracking-[0.22em] text-gold/80">
                {kicker}
              </div>
              <h2 className="mt-1 font-display text-2xl leading-none text-cream sm:text-[28px]">
                {title}
              </h2>
            </div>
          </div>
          <button
            ref={closeRef}
            onClick={() => {
              sfx.click();
              onClose();
            }}
            className="btn-ghost flex h-8 w-8 shrink-0 items-center justify-center rounded-[2px]"
            aria-label="Close"
          >
            <IconClose size={16} />
          </button>
        </div>

        <div className="min-h-0 flex-1 overflow-y-auto px-4 py-4 sm:px-5 sm:py-5">{children}</div>

        {footer ? (
          <div className="border-t-2 border-ink bg-[#1c2138] px-4 py-3 sm:px-5">{footer}</div>
        ) : null}
      </div>
    </div>
  );
}

/* ------------------------------------------------------------------ */
/* How to play                                                         */
/* ------------------------------------------------------------------ */

export function HowToPlayModal({
  onClose,
  onStart,
}: {
  onClose: () => void;
  onStart: () => void;
}) {
  return (
    <Modal
      onClose={onClose}
      kicker="Field guide"
      title="How to play the test level"
      icon={<IconBook size={18} />}
      footer={
        <div className="flex flex-col gap-2 sm:flex-row sm:items-center sm:justify-between">
          <span className="font-pixel text-[8px] uppercase tracking-[0.14em] text-white/35">
            Tip: right-click to move and gather
          </span>
          <div className="flex gap-2">
            <button
              onClick={() => {
                sfx.click();
                onClose();
              }}
              className="pixel-btn btn-stone flex-1 rounded-[2px] px-4 py-2.5 font-pixel text-[9px] uppercase tracking-[0.1em] sm:flex-none"
            >
              Back to menu
            </button>
            <button
              onClick={() => {
                sfx.start();
                onStart();
              }}
              className="pixel-btn btn-gold flex flex-1 items-center justify-center gap-2 rounded-[2px] px-4 py-2.5 font-pixel text-[9px] uppercase tracking-[0.1em] sm:flex-none"
            >
              <IconPlay size={12} /> Start level
            </button>
          </div>
        </div>
      }
    >
      <div className="grid gap-4 sm:grid-cols-[1fr_180px]">
        <div>
          <p className="text-sm leading-relaxed text-white/75">
            You are the Warden of a young frontier outpost. This short test level
            shows off the settlement, gathering, building and company commands.
            There is no way to lose — poke at everything.
          </p>
          <div className="mt-4 grid gap-2 sm:grid-cols-2">
            {[
              { n: "01", title: "Gather", body: "Select villagers, right-click oaks and outcrops to put them to work." },
              { n: "02", title: "Build", body: "Open the Build tab, choose a camp, then click open grass." },
              { n: "03", title: "Command", body: "Select your spearmen and right-click to march them across the realm." },
              { n: "04", title: "Explore", body: "Scout north-east and find the Dread camp beyond the river." },
            ].map((step) => (
              <div key={step.n} className="border border-white/10 bg-ink/40 p-2.5">
                <div className="font-pixel text-[8px] tracking-[0.14em] text-gold/80">
                  STEP {step.n}
                </div>
                <div className="mt-1 font-pixel text-[10px] uppercase tracking-[0.06em] text-cream">
                  {step.title}
                </div>
                <p className="mt-1 text-[11px] leading-snug text-white/50">{step.body}</p>
              </div>
            ))}
          </div>
        </div>

        <div className="hidden flex-col border border-gold/20 bg-[linear-gradient(180deg,#232a44,#191527)] p-2.5 sm:flex">
          <div className="relative overflow-hidden border-2 border-ink bg-[radial-gradient(circle_at_50%_20%,#4b5d86,#212842)]">
            <WardenPortrait size={158} />
            <div className="pointer-events-none absolute inset-0 border-b-2 border-gold/30" />
          </div>
          <div className="mt-2 font-pixel text-[9px] uppercase tracking-[0.1em] text-cream">
            Warden Eldrin
          </div>
          <p className="mt-1 text-[10px] leading-snug text-white/40">
            “Every realm begins with a single roof — and a very stubborn Warden.”
          </p>
        </div>
      </div>

      <div className="mt-4 border-t border-white/10 pt-4">
        <div className="mb-2 flex items-center gap-2 font-pixel text-[9px] uppercase tracking-[0.16em] text-gold/80">
          <IconMouse size={12} /> Controls
        </div>
        <div className="grid gap-x-4 gap-y-1.5 sm:grid-cols-2">
          {CONTROLS.map((control) => (
            <div
              key={control.label}
              className="flex items-center justify-between gap-2 border-b border-white/[0.06] py-1.5 last:border-0"
            >
              <div className="flex flex-wrap items-center gap-1">
                {control.keys.map((key) => (
                  <kbd
                    key={key}
                    className="border border-white/20 bg-white/[0.06] px-1.5 py-0.5 font-pixel text-[8px] text-white/70 shadow-[0_2px_0_rgba(0,0,0,0.35)]"
                  >
                    {key}
                  </kbd>
                ))}
                <span className="ml-1 text-[11px] text-white/70">{control.label}</span>
              </div>
              <span className="hidden text-[10px] text-white/30 sm:block">{control.note}</span>
            </div>
          ))}
        </div>
      </div>
    </Modal>
  );
}

/* ------------------------------------------------------------------ */
/* Level editor teaser                                                 */
/* ------------------------------------------------------------------ */

const EDITOR_TILES = [
  "gggggggggggg",
  "gggwwwwggggg",
  "ggwttttwgggg",
  "ggwttttwgggg",
  "gggwwwwggggg",
  "gggggggggggg",
  "gggwwwgggggg",
  "gggggggggggg",
];

export function EditorTeaserModal({ onClose }: { onClose: () => void }) {
  return (
    <Modal
      onClose={onClose}
      kicker="Realm workshop"
      title="Level Editor"
      icon={<IconHammer size={18} />}
      width="max-w-[760px]"
      footer={
        <div className="flex flex-col gap-2 sm:flex-row sm:items-center sm:justify-between">
          <span className="flex items-center gap-2 font-pixel text-[8px] uppercase tracking-[0.12em] text-white/35">
            <IconLock size={11} /> Not available in this test build
          </span>
          <div className="flex gap-2">
            <button
              onClick={() => {
                sfx.click();
                onClose();
              }}
              className="pixel-btn btn-gold flex-1 rounded-[2px] px-5 py-2.5 font-pixel text-[9px] uppercase tracking-[0.1em] sm:flex-none"
            >
              Back to menu
            </button>
          </div>
        </div>
      }
    >
      <div className="grid gap-4 md:grid-cols-[1.05fr_1fr]">
        <div>
          <p className="text-sm leading-relaxed text-white/75">
            The realm builder is still on the drawing table. This door is here now
            so you know where it will live: a place to paint terrain, raise keeps,
            script objectives, and playtest your own frontier without leaving the
            game.
          </p>

          {/* Tiny editor mock */}
          <div className="mt-4 overflow-hidden border-2 border-ink bg-[#1d1629] shadow-[inset_0_0_0_2px_rgba(90,105,136,0.25)]">
            <div className="flex items-center justify-between border-b border-white/10 bg-[#262b44] px-2 py-1.5">
              <div className="flex items-center gap-1.5">
                <IconGrid size={11} className="text-gold" />
                <span className="font-pixel text-[7px] uppercase tracking-[0.14em] text-white/55">
                  my_first_frontier.rrmap
                </span>
              </div>
              <div className="flex gap-1">
                <span className="h-2 w-2 border border-ink bg-[#e43b44]" />
                <span className="h-2 w-2 border border-ink bg-[#feae34]" />
                <span className="h-2 w-2 border border-ink bg-[#63c74d]" />
              </div>
            </div>
            <div className="flex">
              <div className="flex w-8 flex-col items-center gap-1.5 border-r border-white/10 bg-[#211c31] py-2">
                {[IconAxeGlyph, IconTreeGlyph, IconCastleGlyph, IconDotGlyph].map((Glyph, i) => (
                  <span
                    key={i}
                    className={`flex h-5 w-5 items-center justify-center border ${
                      i === 1 ? "border-gold bg-gold/20 text-cream" : "border-white/10 text-white/35"
                    }`}
                  >
                    <Glyph />
                  </span>
                ))}
              </div>
              <div className="relative flex-1 p-2">
                <div className="grid grid-cols-12 gap-[2px]">
                  {EDITOR_TILES.flatMap((row, y) =>
                    row.split("").map((tile, x) => (
                      <div
                        key={`${x}-${y}`}
                        className={`aspect-square ${
                          tile === "w"
                            ? "bg-[#93b578]"
                            : tile === "t"
                              ? "bg-[#c5b280]"
                              : (x + y) % 5 === 0
                                ? "bg-[#59873d]"
                                : "bg-[#67a048]"
                        }`}
                      />
                    )),
                  )}
                </div>
                <img
                  src={ART.tent}
                  alt=""
                  className="pixelated absolute left-[44%] top-[26%] w-8 drop-shadow-[0_3px_0_rgba(0,0,0,0.4)]"
                />
                <img
                  src={ART.oakTree}
                  alt=""
                  className="pixelated absolute left-[22%] top-[62%] w-7"
                />
                <img
                  src={ART.firTree}
                  alt=""
                  className="pixelated absolute left-[70%] top-[60%] w-8"
                />
                <div className="pointer-events-none absolute inset-1 border border-gold/40" />
                <span className="absolute bottom-2 right-2 border border-gold/30 bg-ink/80 px-1 py-0.5 font-pixel text-[6px] uppercase tracking-[0.1em] text-gold/80">
                  locked preview
                </span>
              </div>
            </div>
            <div className="flex items-center gap-1 border-t border-white/10 bg-[#262b44] px-2 py-1.5 opacity-60">
              {["Tiles", "Props", "Buildings", "Objectives"].map((tab) => (
                <span
                  key={tab}
                  className="border border-white/10 px-1.5 py-0.5 font-pixel text-[6px] uppercase tracking-[0.08em] text-white/45"
                >
                  {tab}
                </span>
              ))}
            </div>
          </div>
        </div>

        <div>
          <div className="mb-2 flex items-center gap-2 font-pixel text-[9px] uppercase tracking-[0.16em] text-gold/80">
            <IconSparkles size={12} /> On the workbench
          </div>
          <div className="space-y-2">
            {[
              { title: "Terrain brush", status: "Designed", done: true },
              { title: "Building & prop placement", status: "In progress", done: false },
              { title: "Objectives & wave scripting", status: "Planned", done: false },
              { title: "Instant playtest & map sharing", status: "Planned", done: false },
            ].map((feature) => (
              <div
                key={feature.title}
                className="flex items-center justify-between gap-2 border border-white/10 bg-ink/35 px-2.5 py-2"
              >
                <div className="flex items-center gap-2">
                  <span
                    className={`flex h-4 w-4 items-center justify-center border ${
                      feature.done
                        ? "border-meadow/60 bg-meadow/20 text-[#a9e88b]"
                        : "border-white/15 bg-white/[0.04] text-white/25"
                    }`}
                  >
                    {feature.done ? <IconCheck size={9} /> : <span className="h-0.5 w-1.5 bg-current" />}
                  </span>
                  <span className="text-[12px] text-white/70">{feature.title}</span>
                </div>
                <span className="font-pixel text-[7px] uppercase tracking-[0.08em] text-white/30">
                  {feature.status}
                </span>
              </div>
            ))}
          </div>

          <div className="mt-3 border-2 border-gold/25 bg-gold/[0.07] p-2.5">
            <div className="flex items-center gap-2 font-pixel text-[8px] uppercase tracking-[0.12em] text-cream">
              <IconLock size={10} /> Locked for now
            </div>
            <p className="mt-1.5 text-[11px] leading-snug text-white/55">
              There is no editor to open yet — this button becomes the real thing
              in a future update. For now, enjoy the hand-built test level.
            </p>
          </div>

          <div className="mt-3 flex items-center gap-2 text-[11px] text-white/40">
            <IconArrowRight size={12} className="text-gold/70" />
            First up after the menu pass: terrain painting.
          </div>
        </div>
      </div>
    </Modal>
  );
}

/* Small inline glyphs for the editor mock */
function IconAxeGlyph() {
  return (
    <svg viewBox="0 0 10 10" width="10" height="10" fill="currentColor" aria-hidden>
      <path d="M1 1h4v2h2v4H5V5H3v4H1V1z" />
    </svg>
  );
}
function IconTreeGlyph() {
  return (
    <svg viewBox="0 0 10 10" width="10" height="10" fill="currentColor" aria-hidden>
      <path d="M5 0l3 4H6l3 4H6v2H4V8H1l3-4H1z" />
    </svg>
  );
}
function IconCastleGlyph() {
  return (
    <svg viewBox="0 0 10 10" width="10" height="10" fill="currentColor" aria-hidden>
      <path d="M1 2h2v2h1V2h2v2h1V2h2v7H6V7H4v2H1z" />
    </svg>
  );
}
function IconDotGlyph() {
  return (
    <svg viewBox="0 0 10 10" width="10" height="10" fill="currentColor" aria-hidden>
      <path d="M2 2h6v6H2z" />
    </svg>
  );
}

/* ------------------------------------------------------------------ */
/* Credits                                                             */
/* ------------------------------------------------------------------ */

export function CreditsModal({ onClose }: { onClose: () => void }) {
  return (
    <Modal
      onClose={onClose}
      kicker="About this build"
      title="Field notes & credits"
      icon={<IconCrown size={18} />}
      width="max-w-[620px]"
      footer={
        <div className="flex justify-end">
          <button
            onClick={() => {
              sfx.click();
              onClose();
            }}
            className="pixel-btn btn-gold rounded-[2px] px-5 py-2.5 font-pixel text-[9px] uppercase tracking-[0.1em]"
          >
            Back to the frontier
          </button>
        </div>
      }
    >
      <p className="text-sm leading-relaxed text-white/75">
        Radiant Realms: Frontier Campaign is a cozy kingdom-building RTS prototype
        inspired by Northgard, Settlers: Heritage of Kings, Arc Lands, and the
        playful spirit of Slotbound.
      </p>

      <div className="mt-4 grid gap-3 sm:grid-cols-2">
        <div className="border border-white/10 bg-ink/40 p-3">
          <div className="font-pixel text-[8px] uppercase tracking-[0.16em] text-gold/80">Art</div>
          <p className="mt-1.5 text-[12px] leading-relaxed text-white/60">
            Key art generated for this browser build. Character and prop sprites
            from Jon Keller&apos;s <em>Arclands Asset Pack Teaser I</em>; full
            attribution lives in <code className="text-cream/80">docs/ART-CREDITS.md</code>.
          </p>
        </div>
        <div className="border border-white/10 bg-ink/40 p-3">
          <div className="font-pixel text-[8px] uppercase tracking-[0.16em] text-gold/80">
            Technology
          </div>
          <p className="mt-1.5 text-[12px] leading-relaxed text-white/60">
            React 19, Vite, TypeScript and Tailwind CSS. Pixel UI, terrain and
            map brushwork hand-built in-browser. The native C++ frontier lives
            alongside this browser build in <code className="text-cream/80">app/</code>.
          </p>
        </div>
        <div className="border border-white/10 bg-ink/40 p-3">
          <div className="font-pixel text-[8px] uppercase tracking-[0.16em] text-gold/80">
            Typefaces
          </div>
          <p className="mt-1.5 text-[12px] leading-relaxed text-white/60">
            Pixelify Sans, Silkscreen and Chakra Petch, served from Google Fonts
            under the SIL Open Font License.
          </p>
        </div>
        <div className="border border-white/10 bg-ink/40 p-3">
          <div className="font-pixel text-[8px] uppercase tracking-[0.16em] text-gold/80">
            This update
          </div>
          <p className="mt-1.5 text-[12px] leading-relaxed text-white/60">
            Introduces the launch menu, key-art backdrop, test-level entry point
            and a placeholder road to the realm builder.
          </p>
        </div>
      </div>

      <div className="mt-4 flex flex-wrap items-center gap-2 border-t border-white/10 pt-3">
        <span className="flex items-center gap-1.5 border border-white/10 bg-white/[0.04] px-2 py-1 font-pixel text-[8px] uppercase tracking-[0.1em] text-white/45">
          <IconSun size={10} className="text-gold/70" /> Build v0.3.0-test
        </span>
        <span className="flex items-center gap-1.5 border border-white/10 bg-white/[0.04] px-2 py-1 font-pixel text-[8px] uppercase tracking-[0.1em] text-white/45">
          Sunlit Meadowlands · Test slice
        </span>
      </div>
    </Modal>
  );
}
