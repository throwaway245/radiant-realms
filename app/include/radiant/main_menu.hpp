#pragma once

#include "radiant/sdl_compat.hpp"

namespace radiant {

// Both drawing and hit testing use the game's 960x540 canvas, not window pixels.
struct MainMenu {
  static constexpr SDL_Rect Start{107, 336, 282, 54};
  static constexpr SDL_Rect Editor{Start.x, Start.y + 64, Start.w, Start.h};

  bool active{true};
  bool pressed{};

  static bool overStart(int x, int y) {
    const SDL_Point point{x, y};
    return SDL_PointInRect(&point, &Start);
  }

  void keyDown(RRKeySym key) {
    if (key == RRKey_Return || key == RRKey_KP_Enter) active = false;
  }

  void button(int type, unsigned button, int x, int y) {
    if (button != Button1) return;
    if (type == ButtonPress) pressed = overStart(x, y);
    if (type == ButtonRelease) {
      if (pressed && overStart(x, y)) active = false;
      pressed = false;
    }
  }
};

} // namespace radiant