#pragma once

#include "radiant/sdl_compat.hpp"

namespace radiant {

// Both drawing and hit testing use the game's 960x540 canvas, not window pixels.
struct MainMenu {
  static constexpr SDL_Rect Start{107, 336, 282, 54};
  static constexpr SDL_Rect Editor{Start.x, Start.y + 64, Start.w, Start.h};

  bool active{true};
  // Set when Level Editor is chosen instead of the game.
  bool editor{false};
  bool pressed{}, pressedEditor{};

  static bool overStart(int x, int y) {
    const SDL_Point point{x, y};
    return SDL_PointInRect(&point, &Start);
  }
  static bool overEditor(int x, int y) {
    const SDL_Point point{x, y};
    return SDL_PointInRect(&point, &Editor);
  }

  void keyDown(RRKeySym key) {
    if (key == RRKey_Return || key == RRKey_KP_Enter) { active = false; editor = false; }
    else if (key == RRKey_e || key == RRKey_E) { active = false; editor = true; }
  }

  // A choice is made only by a complete left click that starts and ends on the
  // same button; right clicks and presses that slide off do nothing.
  void button(int type, unsigned button, int x, int y) {
    if (button != Button1) return;
    if (type == ButtonPress) {
      pressed = overStart(x, y);
      pressedEditor = overEditor(x, y);
    }
    if (type == ButtonRelease) {
      if (pressed && overStart(x, y)) { active = false; editor = false; }
      if (pressedEditor && overEditor(x, y)) { active = false; editor = true; }
      pressed = pressedEditor = false;
    }
  }
};

} // namespace radiant
