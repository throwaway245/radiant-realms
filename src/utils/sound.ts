/**
 * Tiny "retro UI" synth so the menu and level have tactile feedback without
 * shipping audio files. Everything is generated with the Web Audio API and is
 * only created after a user gesture, per browser autoplay rules.
 */

let ctx: AudioContext | null = null;
let enabled = true;

type Wave = OscillatorType;

function getContext(): AudioContext | null {
  if (typeof window === "undefined") return null;
  try {
    if (!ctx) {
      const Ctor =
        window.AudioContext ??
        (window as unknown as { webkitAudioContext?: typeof AudioContext }).webkitAudioContext;
      if (!Ctor) return null;
      ctx = new Ctor();
    }
    if (ctx.state === "suspended") void ctx.resume();
    return ctx;
  } catch {
    return null;
  }
}

function tone(freq: number, duration: number, opts: { type?: Wave; gain?: number; delay?: number; slideTo?: number } = {}) {
  if (!enabled) return;
  const audio = getContext();
  if (!audio) return;
  const { type = "square", gain = 0.045, delay = 0, slideTo } = opts;
  const start = audio.currentTime + delay;
  const osc = audio.createOscillator();
  const volume = audio.createGain();
  osc.type = type;
  osc.frequency.setValueAtTime(freq, start);
  if (slideTo) osc.frequency.exponentialRampToValueAtTime(Math.max(30, slideTo), start + duration);
  volume.gain.setValueAtTime(0.0001, start);
  volume.gain.exponentialRampToValueAtTime(gain, start + 0.012);
  volume.gain.exponentialRampToValueAtTime(0.0001, start + duration);
  osc.connect(volume);
  volume.connect(audio.destination);
  osc.start(start);
  osc.stop(start + duration + 0.02);
}

export const sfx = {
  setEnabled(next: boolean) {
    enabled = next;
  },
  get enabled() {
    return enabled;
  },
  hover() {
    tone(620, 0.035, { gain: 0.012, type: "triangle" });
  },
  click() {
    tone(420, 0.055, { type: "square", gain: 0.028 });
    tone(660, 0.05, { delay: 0.035, gain: 0.022 });
  },
  select() {
    tone(740, 0.06, { type: "triangle", gain: 0.03 });
  },
  error() {
    tone(190, 0.12, { type: "sawtooth", gain: 0.025, slideTo: 120 });
  },
  build() {
    tone(280, 0.08, { type: "square", gain: 0.03 });
    tone(420, 0.09, { delay: 0.07, gain: 0.025 });
    tone(560, 0.12, { delay: 0.15, gain: 0.02 });
  },
  train() {
    tone(520, 0.07, { type: "triangle", gain: 0.03 });
    tone(780, 0.1, { delay: 0.07, type: "triangle", gain: 0.024 });
  },
  order() {
    tone(340, 0.05, { type: "triangle", gain: 0.02 });
  },
  complete() {
    [523, 659, 784, 1046].forEach((freq, i) =>
      tone(freq, 0.18, { delay: i * 0.09, type: "triangle", gain: 0.03 }),
    );
  },
  start() {
    [392, 523, 659, 880].forEach((freq, i) =>
      tone(freq, 0.22, { delay: i * 0.08, type: "square", gain: 0.026 }),
    );
  },
};
