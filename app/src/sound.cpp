#include "radiant/sound.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>

#ifdef RR_HAS_SDL
#include <SDL.h>
#endif

namespace radiant {
namespace {
constexpr double Pi = 3.14159265358979323846;
constexpr int MaxSamplesPerVoice = 44100 * 2;
}

void SoundEngine::push(const Voice& voice) {
  if (muted_.load()) return;
  const std::lock_guard<std::mutex> lock(mutex_);
  if (voices_.size() >= static_cast<size_t>(MaxVoices)) return;
  voices_.push_back(voice);
  ++queued_;
}

void SoundEngine::tone(float freq, float endFreq, float duration, Wave wave, float gain, float delay) {
  if (!handle_ || muted_.load() || duration <= 0) return;
  Voice v;
  v.active = true;
  v.wave = wave;
  v.phase = 0;
  v.phaseStep = static_cast<double>(freq) / SampleRate;
  v.endPhaseStep = static_cast<double>(std::max(20.0f, endFreq)) / SampleRate;
  v.gain = gain;
  v.age = 0;
  v.duration = duration;
  v.delay = std::max(0.0f, delay);
  push(v);
}

void SoundEngine::mix(float* out, int frames) {
  std::fill(out, out + frames, 0.0f);
  const std::lock_guard<std::mutex> lock(mutex_);
  const bool muted = muted_.load();
  for (auto& v : voices_) {
    if (!v.active) continue;
    for (int i = 0; i < frames; ++i) {
      const double time = v.age + static_cast<double>(i) / deviceRate_ - v.delay;
      if (time < 0) continue;
      if (time > v.duration) {
        v.active = false;
        break;
      }
      const double t = time / v.duration;
      const double step = v.phaseStep + (v.endPhaseStep - v.phaseStep) * t;
      v.phase += step;
      if (v.phase >= 1.0) v.phase -= std::floor(v.phase);
      double sample = 0;
      switch (v.wave) {
        case Wave::Square: sample = v.phase < 0.5 ? 1.0 : -1.0; break;
        case Wave::Triangle: sample = 4.0 * std::abs(v.phase - 0.5) - 1.0; break;
        case Wave::Sawtooth: sample = 2.0 * v.phase - 1.0; break;
        case Wave::Sine: sample = std::sin(2.0 * Pi * v.phase); break;
      }
      // Match the WebAudio envelope: linear attack, exponential decay to silence.
      const double envelope = std::exp(-4.5 * t) * std::min(1.0, (v.duration - time) * 400.0);
      out[i] += static_cast<float>(sample * envelope * v.gain);
    }
    v.age += static_cast<double>(frames) / deviceRate_;
    if (v.age > v.duration + v.delay) v.active = false;
  }
  voices_.erase(std::remove_if(voices_.begin(), voices_.end(),
                               [](const Voice& v) { return !v.active; }),
                voices_.end());
  (void)muted;
  for (int i = 0; i < frames; ++i) out[i] = std::max(-1.0f, std::min(1.0f, out[i]));
}

#ifdef RR_HAS_SDL
namespace {
void AudioCallback(void* userdata, Uint8* stream, int length) {
  auto* engine = static_cast<SoundEngine*>(userdata);
  std::vector<float> scratch(static_cast<size_t>(length / sizeof(float)));
  engine->mix(scratch.data(), static_cast<int>(scratch.size()));
  std::memcpy(stream, scratch.data(), scratch.size() * sizeof(float));
}
}  // namespace
#endif

bool SoundEngine::open() {
#ifdef RR_HAS_SDL
  if (handle_) return true;
  if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) return false;
  SDL_AudioSpec want{}, have{};
  want.freq = static_cast<int>(SampleRate);
  want.format = AUDIO_F32SYS;
  want.channels = 1;
  want.samples = 512;
  want.callback = AudioCallback;
  want.userdata = this;
  const std::uint32_t device = SDL_OpenAudioDevice(nullptr, 0, &want, &have, SDL_AUDIO_ALLOW_FREQUENCY_CHANGE);
  if (!device) {
    SDL_QuitSubSystem(SDL_INIT_AUDIO);
    return false;
  }
  handle_ = device;
  deviceRate_ = have.freq > 0 ? have.freq : want.freq;
  SDL_PauseAudioDevice(device, 0);
  return true;
#else
  return false;
#endif
}

void SoundEngine::close() {
  {const std::lock_guard<std::mutex> lock(mutex_);voices_.clear();}
#ifdef RR_HAS_SDL
  if (!handle_) return;
  SDL_CloseAudioDevice(handle_);
  SDL_QuitSubSystem(SDL_INIT_AUDIO);
#endif
  handle_ = 0;
}

}  // namespace radiant
