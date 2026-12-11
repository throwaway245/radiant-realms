#include "radiant/sound.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>

#ifdef RR_HAS_SDL
#include <SDL3/SDL.h>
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
// SDL3 streams are fed from the game thread. Keeping the chunk small bounds the
// added latency while an idle stream stays silent (mix() returns zeros).
constexpr int StreamChunkFrames = 256;
}  // namespace
#endif

void SoundEngine::serviceStream() {
#ifdef RR_HAS_SDL
  auto* stream_ = static_cast<SDL_AudioStream*>(streamHandle_);
  if (!stream_) return;
  const int queued = SDL_GetAudioStreamQueued(stream_);
  const int target = static_cast<int>(sizeof(float)) * StreamChunkFrames;
  if (queued > target * 4) return;  // device is behind; avoid unbounded growth
  float scratch[StreamChunkFrames]{};
  mix(scratch, StreamChunkFrames);
  SDL_PutAudioStreamData(stream_, scratch, static_cast<int>(sizeof(scratch)));
#else
  (void)0;
#endif
}

bool SoundEngine::open() {
#ifdef RR_HAS_SDL
  if (handle_) return true;
  if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) return false;
  // SDL3 opens the device first and then binds a stream to it: this removes the
  // SDL2 audio spec negotiation loop and the SDL_AUDIO_ALLOW_* flags.
  SDL_AudioSpec want{};
  want.format = SDL_AUDIO_F32;
  want.channels = 1;
  want.freq = static_cast<int>(SampleRate);
  const SDL_AudioDeviceID device = SDL_OpenAudioDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &want);
  if (!device) {
    SDL_QuitSubSystem(SDL_INIT_AUDIO);
    return false;
  }
  SDL_AudioSpec have{};
  if (SDL_GetAudioDeviceFormat(device, &have, nullptr)) {
    deviceRate_ = have.freq > 0 ? have.freq : want.freq;
  }
  SDL_AudioStream* stream = SDL_CreateAudioStream(&want, &have);
  if (!stream || !SDL_BindAudioStream(device, stream)) {
    if (stream) SDL_DestroyAudioStream(stream);
    SDL_CloseAudioDevice(device);
    SDL_QuitSubSystem(SDL_INIT_AUDIO);
    return false;
  }
  streamHandle_ = stream;
  handle_ = device;
  return true;
#else
  return false;
#endif
}

void SoundEngine::close() {
  {const std::lock_guard<std::mutex> lock(mutex_);voices_.clear();}
#ifdef RR_HAS_SDL
  if (!handle_) return;
  if (streamHandle_) SDL_DestroyAudioStream(static_cast<SDL_AudioStream*>(streamHandle_));
  streamHandle_ = nullptr;
  SDL_CloseAudioDevice(handle_);
  SDL_QuitSubSystem(SDL_INIT_AUDIO);
#endif
  handle_ = 0;
}

}  // namespace radiant
