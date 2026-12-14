#pragma once

#include <array>
#include <atomic>
#include <cstdint>
#include <mutex>
#include <vector>

namespace radiant {

// Small square/triangle/saw/sine synthesiser. Requested tones are queued into
// a bounded voice list and pushed in small chunks to a bound SDL3 audio stream
// via serviceStream(), so the game loop never blocks on audio.
class SoundEngine {
 public:
  enum class Wave : std::uint8_t { Square, Triangle, Sawtooth, Sine };

  SoundEngine() = default;
  ~SoundEngine() { close(); }
  SoundEngine(const SoundEngine&) = delete;
  SoundEngine& operator=(const SoundEngine&) = delete;

  bool open();
  void close();
  bool available() const { return handle_ != 0; }
  void setMuted(bool muted) { muted_ = muted; }
  bool muted() const { return muted_; }

  void tone(float freq, float endFreq, float duration, Wave wave, float gain,
            float delay = 0.0f);

  void playClick() { tone(520, 680, 0.045f, Wave::Square, 0.040f); }
  void playBuildPlace() {
    tone(190, 120, 0.09f, Wave::Triangle, 0.090f);
    tone(360, 440, 0.07f, Wave::Square, 0.040f, 0.05f);
  }
  void playBuildComplete() {
    tone(392, 392, 0.08f, Wave::Square, 0.050f);
    tone(523, 523, 0.08f, Wave::Square, 0.050f, 0.08f);
    tone(659, 659, 0.14f, Wave::Square, 0.060f, 0.16f);
  }
  void playCommand() { tone(420, 540, 0.06f, Wave::Triangle, 0.050f); }
  void playAttackCommand() {
    tone(320, 220, 0.06f, Wave::Sawtooth, 0.050f);
    tone(480, 380, 0.08f, Wave::Sawtooth, 0.050f, 0.05f);
  }
  void playHit() { tone(160, 70, 0.06f, Wave::Sawtooth, 0.035f); }
  void playBow() { tone(620, 260, 0.05f, Wave::Triangle, 0.030f); }
  void playSolarFlare() {
    tone(260, 880, 0.22f, Wave::Sine, 0.080f);
    tone(520, 1040, 0.28f, Wave::Triangle, 0.060f, 0.06f);
  }
  void playAscend() {
    tone(440, 880, 0.18f, Wave::Triangle, 0.070f);
    tone(660, 1320, 0.22f, Wave::Square, 0.050f, 0.09f);
  }
  void playWaveHorn() {
    tone(146, 142, 0.38f, Wave::Sawtooth, 0.070f);
    tone(220, 215, 0.45f, Wave::Sawtooth, 0.060f, 0.20f);
  }
  void playVictory() {
    static const std::array<float, 4> notes{523, 659, 784, 1046};
    for (size_t i = 0; i < notes.size(); ++i)
      tone(notes[i], notes[i], 0.18f, Wave::Square, 0.070f, 0.12f * static_cast<float>(i));
  }

  // Renders `frames` of mono float samples. Public so tests can exercise it.
  void mix(float* out, int frames);
  // Pushes a small chunk into the bound SDL3 audio stream (no-op without a device).
  void serviceStream();

 private:
  struct Voice {
    bool active{false};
    Wave wave{Wave::Square};
    double phase{0}, phaseStep{0}, endPhaseStep{0}, gain{}, age{}, duration{}, delay{};
  };
  void push(const Voice& voice);

  static constexpr double SampleRate = 44100.0;
  static constexpr int MaxVoices = 48;
  std::vector<Voice> voices_;
  std::mutex mutex_;  // guards voices_ across tone(), mix(), and close()
  std::atomic<bool> muted_{false};
  std::uint32_t handle_{0};
  // Opaque SDL3 audio stream handle. Kept as void* so this header stays free of
  // SDL and the class layout is identical in every translation unit (the engine
  // is built with RR_HAS_SDL while the tests are not).
  void* streamHandle_{nullptr};
};

}  // namespace radiant
