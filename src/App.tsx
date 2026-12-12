import { useCallback, useEffect, useState } from "react";
import { MainMenu } from "./components/MainMenu";
import {
  CreditsModal,
  EditorTeaserModal,
  HowToPlayModal,
} from "./components/MenuModals";
import TestLevel from "./components/TestLevel";
import { IconSun } from "./components/PixelIcons";
import { sfx } from "./utils/sound";

type Screen = "menu" | "level";
type MenuModal = "howto" | "credits" | "editor" | null;

function readSoundPreference() {
  if (typeof window === "undefined") return true;
  try {
    return window.localStorage.getItem("rr_sound") !== "off";
  } catch {
    return true;
  }
}

export default function App() {
  const [screen, setScreen] = useState<Screen>("menu");
  const [modal, setModal] = useState<MenuModal>(null);
  const [starting, setStarting] = useState(false);
  const [soundOn, setSoundOn] = useState(readSoundPreference);

  useEffect(() => {
    sfx.setEnabled(soundOn);
    try {
      window.localStorage.setItem("rr_sound", soundOn ? "on" : "off");
    } catch {
      /* storage may be unavailable — sound still works this session */
    }
  }, [soundOn]);

  useEffect(() => {
    if (screen !== "menu" || modal || starting) return;
    const onKey = (event: KeyboardEvent) => {
      const target = event.target as HTMLElement | null;
      if (target && ["INPUT", "TEXTAREA", "BUTTON", "SELECT"].includes(target.tagName)) return;
      if (event.key === "Enter") {
        event.preventDefault();
        startLevel();
      }
    };
    window.addEventListener("keydown", onKey);
    return () => window.removeEventListener("keydown", onKey);
    // eslint-disable-next-line react-hooks/exhaustive-deps
  }, [screen, modal, starting]);

  const startLevel = useCallback(() => {
    if (screen === "level" || starting) return;
    setModal(null);
    setStarting(true);
    window.setTimeout(() => {
      setScreen("level");
      setStarting(false);
    }, 850);
  }, [screen, starting]);

  const exitLevel = useCallback(() => {
    setScreen("menu");
    setModal(null);
    setStarting(false);
  }, []);

  const closeModal = useCallback(() => setModal(null), []);
  const toggleSound = useCallback(() => setSoundOn((value) => !value), []);

  return (
    <div className="relative min-h-screen bg-abyss">
      {screen === "menu" ? (
        <MainMenu
          onStart={startLevel}
          onOpenEditor={() => setModal("editor")}
          onOpenHowTo={() => setModal("howto")}
          onOpenCredits={() => setModal("credits")}
          soundOn={soundOn}
          onToggleSound={toggleSound}
        />
      ) : (
        <TestLevel onExit={exitLevel} soundOn={soundOn} onToggleSound={toggleSound} />
      )}

      {modal === "howto" ? (
        <HowToPlayModal onClose={closeModal} onStart={startLevel} />
      ) : null}
      {modal === "editor" ? <EditorTeaserModal onClose={closeModal} /> : null}
      {modal === "credits" ? <CreditsModal onClose={closeModal} /> : null}

      {starting ? (
        <div className="fixed inset-0 z-[80] flex items-center justify-center bg-[#110d1d]">
          <div className="anim-fade flex w-full max-w-[340px] flex-col items-center px-6">
            <div className="relative flex h-16 w-16 items-center justify-center border-[3px] border-ink bg-[linear-gradient(180deg,#fee761,#feae34)] text-ink shadow-[0_5px_0_#0d0a16,0_0_40px_rgba(254,174,52,0.35)]">
              <IconSun size={34} />
            </div>
            <div className="mt-5 font-display text-[30px] leading-none text-cream">
              Sunlit Meadowlands
            </div>
            <div className="mt-1.5 font-pixel text-[8px] uppercase tracking-[0.2em] text-white/40">
              Raising the frontier outpost
            </div>
            <div className="mt-4 h-2 w-full border-2 border-ink bg-black/50 p-[2px]">
              <div
                className="h-full bg-[linear-gradient(90deg,#63c74d,#fee761,#feae34)]"
                style={{ animation: "load-bar 850ms linear forwards" }}
              />
            </div>
            <div className="mt-3 font-pixel text-[7px] uppercase tracking-[0.12em] text-white/25">
              Waking the villagers · stacking the timber
            </div>
          </div>
        </div>
      ) : null}
    </div>
  );
}
