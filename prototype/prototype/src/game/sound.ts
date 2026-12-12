class RetroSoundEngine {
  private ctx: AudioContext | null = null;
  public muted = false;

  private ensureCtx(): AudioContext | null {
    if (this.muted) return null;
    if (!this.ctx && typeof window !== 'undefined') {
      const AudioCtx =
        window.AudioContext ||
        (window as unknown as { webkitAudioContext: typeof AudioContext })
          .webkitAudioContext;
      if (AudioCtx) {
        this.ctx = new AudioCtx();
      }
    }
    if (this.ctx && this.ctx.state === 'suspended') {
      this.ctx.resume().catch(() => {});
    }
    return this.ctx;
  }

  private tone(
    freq: number,
    endFreq: number,
    duration: number,
    type: OscillatorType = 'square',
    gainVal = 0.06,
    delay = 0
  ) {
    const ctx = this.ensureCtx();
    if (!ctx) return;
    const now = ctx.currentTime + delay;
    const osc = ctx.createOscillator();
    const gain = ctx.createGain();
    osc.type = type;
    osc.frequency.setValueAtTime(freq, now);
    if (endFreq !== freq) {
      osc.frequency.exponentialRampToValueAtTime(
        Math.max(20, endFreq),
        now + duration
      );
    }
    gain.gain.setValueAtTime(gainVal, now);
    gain.gain.exponentialRampToValueAtTime(0.001, now + duration);
    osc.connect(gain);
    gain.connect(ctx.destination);
    osc.start(now);
    osc.stop(now + duration + 0.01);
  }

  playClick() {
    this.tone(520, 680, 0.045, 'square', 0.04);
  }

  playBuildPlace() {
    this.tone(190, 120, 0.09, 'triangle', 0.09);
    this.tone(360, 440, 0.07, 'square', 0.04, 0.05);
  }

  playBuildComplete() {
    this.tone(392, 392, 0.08, 'square', 0.05, 0);
    this.tone(523, 523, 0.08, 'square', 0.05, 0.08);
    this.tone(659, 659, 0.14, 'square', 0.06, 0.16);
  }

  playCommand() {
    this.tone(420, 540, 0.06, 'triangle', 0.05);
  }

  playAttackCommand() {
    this.tone(320, 220, 0.06, 'sawtooth', 0.05);
    this.tone(480, 380, 0.08, 'sawtooth', 0.05, 0.05);
  }

  playHit() {
    this.tone(160, 70, 0.06, 'sawtooth', 0.035);
  }

  playBow() {
    this.tone(620, 260, 0.05, 'triangle', 0.03);
  }

  playSolarFlare() {
    this.tone(260, 880, 0.22, 'sine', 0.08);
    this.tone(520, 1040, 0.28, 'triangle', 0.06, 0.06);
  }

  playSpinTick(step = 0) {
    this.tone(320 + step * 35, 360 + step * 35, 0.035, 'square', 0.035);
  }

  playSpinWin(lines: number) {
    const notes = lines >= 3 ? [523, 659, 784, 1046] : [440, 554, 659];
    notes.forEach((n, idx) => {
      this.tone(n, n * 1.02, 0.12, 'square', 0.06, idx * 0.08);
    });
  }

  playAscend() {
    this.tone(440, 880, 0.18, 'triangle', 0.07);
    this.tone(660, 1320, 0.22, 'square', 0.05, 0.09);
  }

  playWaveHorn() {
    this.tone(146, 142, 0.38, 'sawtooth', 0.07, 0);
    this.tone(220, 215, 0.45, 'sawtooth', 0.06, 0.2);
  }

  playVictory() {
    [523, 659, 784, 1046].forEach((n, i) => {
      this.tone(n, n, 0.18, 'square', 0.07, i * 0.12);
    });
  }
}

export const sfx = new RetroSoundEngine();
