#pragma once

#ifdef RR_HAS_SDL
#include "radiant/gpu_canvas.hpp"
#include "radiant/sdl_compat.hpp"

#include <chrono>
#include <memory>

namespace radiant {

struct StudioSplash {
  std::unique_ptr<GpuCanvas> renderer;
  int imageWidth{}, imageHeight{};
  int x{}, y{}, width{}, height{};
  std::chrono::steady_clock::time_point minimumHoldUntil{};
};

bool beginStudioSplash(StudioSplash& splash, RRDisplay* display, RRWindow window);
void finishStudioSplash(StudioSplash& splash, RRDisplay* display, RRWindow window);

} // namespace radiant
#endif