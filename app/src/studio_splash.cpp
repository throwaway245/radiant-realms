#include "radiant/studio_splash.hpp"

#ifdef RR_HAS_SDL
#include <SDL3_image/SDL_image.h>

#include <algorithm>
#include <cmath>
#include <string>
#include <unordered_map>
#include <vector>

namespace radiant {
namespace {

constexpr double FadeSeconds = 0.45;
constexpr auto MinimumHold = std::chrono::seconds(1);
constexpr std::uint32_t Background = 0xff101010u;

bool loadStudioLogo(std::vector<std::uint32_t>& pixels, int& width, int& height) {
  const std::string relativePath = "menu/studio_logo.png";
  const std::string path = std::string(RR_ART_DIR) + "/" + relativePath;
  SDL_Surface* source = IMG_Load(path.c_str());
  if (!source) {
    SDL_Log("Could not load the studio splash logo: %s", SDL_GetError());
    return false;
  }
  SDL_Surface* rgba = source->format == SDL_PIXELFORMAT_RGBA32
                          ? source
                          : SDL_ConvertSurface(source, SDL_PIXELFORMAT_RGBA32);
  if (rgba != source) SDL_DestroySurface(source);
  if (!rgba) return false;
  if (!SDL_LockSurface(rgba)) {
    SDL_Log("Could not lock the studio splash logo: %s", SDL_GetError());
    SDL_DestroySurface(rgba);
    return false;
  }

  width = rgba->w;
  height = rgba->h;
  const auto* format = SDL_GetPixelFormatDetails(rgba->format);
  if (width <= 0 || height <= 0 || !format) {
    SDL_UnlockSurface(rgba);
    SDL_DestroySurface(rgba);
    return false;
  }
  pixels.resize(static_cast<std::size_t>(width) * height);
  for (int y = 0; y < height; ++y) {
    const auto* row = static_cast<const Uint8*>(rgba->pixels) + y * rgba->pitch;
    for (int x = 0; x < width; ++x) {
      const Uint32 packed = *reinterpret_cast<const Uint32*>(row + x * 4);
      Uint8 r, g, b, a;
      SDL_GetRGBA(packed, format, nullptr, &r, &g, &b, &a);
      pixels[static_cast<std::size_t>(y) * width + x] =
          (static_cast<std::uint32_t>(a) << 24) | (static_cast<std::uint32_t>(r) << 16) |
          (static_cast<std::uint32_t>(g) << 8) | b;
    }
  }
  SDL_UnlockSurface(rgba);
  SDL_DestroySurface(rgba);
  return true;
}

bool draw(StudioSplash& splash, RRWindow window, Uint8 opacity) {
  splash.canvas->beginFrame(Background);
  if (opacity > 0 && !splash.canvas->sprite("studio_logo", splash.x, splash.y,
                                             splash.size, splash.size, false, opacity))
    return false;
  return splash.canvas->present(window, Background);
}

void paceFrame(const RRDisplay* display, std::chrono::steady_clock::time_point frameStart) {
  if (display->vsync) return;
  const double remaining = 1.0 / 60.0 -
      std::chrono::duration<double>(std::chrono::steady_clock::now() - frameStart).count();
  if (remaining > 0)
    SDL_DelayPrecise(static_cast<Uint64>(remaining * 1'000'000'000.0));
}

bool animate(StudioSplash& splash, RRDisplay* display, RRWindow window, bool fadeIn) {
  const auto started = std::chrono::steady_clock::now();
  while (true) {
    const auto frameStart = std::chrono::steady_clock::now();
    const double progress = std::clamp(
        std::chrono::duration<double>(frameStart - started).count() / FadeSeconds, 0.0, 1.0);
    const double opacity = fadeIn ? progress : 1.0 - progress;
    if (!draw(splash, window, static_cast<Uint8>(std::lround(opacity * 255.0)))) {
      SDL_Log("Could not present the studio splash: %s", SDL_GetError());
      return false;
    }
    if (progress >= 1.0) return true;
    paceFrame(display, frameStart);
  }
}

} // namespace

bool beginStudioSplash(StudioSplash& splash, RRDisplay* display, RRWindow window) {
  if (!display || !display->gpu) return false;
  std::vector<std::uint32_t> logoPixels;
  int logoWidth = 0, logoHeight = 0;
  if (!loadStudioLogo(logoPixels, logoWidth, logoHeight)) return false;

  std::unordered_map<std::string, GpuCanvas::ImageView> images;
  images.emplace("studio_logo", GpuCanvas::ImageView{logoPixels.data(), logoWidth, logoHeight});
  splash.canvas = std::make_unique<GpuCanvas>(display->gpu);
  if (!splash.canvas->initialize(images, 960, 540, window, RR_GPU_SHADER_DIR)) {
    SDL_Log("Could not initialize the studio splash renderer: %s", SDL_GetError());
    splash.canvas.reset();
    return false;
  }

  splash.size = 480;
  splash.x = (960 - splash.size) / 2;
  splash.y = (540 - splash.size) / 2;
  if (!animate(splash, display, window, true)) {
    splash.canvas.reset();
    return false;
  }
  splash.minimumHoldUntil = std::chrono::steady_clock::now() + MinimumHold;
  return true;
}

void finishStudioSplash(StudioSplash& splash, RRDisplay* display, RRWindow window) {
  if (!splash.canvas) return;
  while (std::chrono::steady_clock::now() < splash.minimumHoldUntil) {
    const auto frameStart = std::chrono::steady_clock::now();
    if (!draw(splash, window, 255)) {
      SDL_Log("Could not present the studio splash: %s", SDL_GetError());
      break;
    }
    paceFrame(display, frameStart);
  }
  animate(splash, display, window, false);
}

} // namespace radiant
#endif