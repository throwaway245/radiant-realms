#pragma once

#include "radiant/sdl_compat.hpp"

namespace radiant {

// Both drawing and hit testing use the game's 960x540 canvas, not window pixels.
struct MainMenu {
  static constexpr SDL_Rect Start{107, 336, 282, 54};
  static constexpr SDL_Rect Editor{Start.x, Start.y + 64, Start.w, Start.h};

  enum class Choice { None, Start, Editor };
  Choice choice{}, pressed{};
  bool active() const { return choice == Choice::None; }

  static Choice hit(int x, int y) {
    const SDL_Point point{x, y};
    if (SDL_PointInRect(&point, &Start)) return Choice::Start;
    if (SDL_PointInRect(&point, &Editor)) return Choice::Editor;
    return Choice::None;
  }

  void keyDown(RRKeySym key) {
    if (key == RRKey_Return || key == RRKey_KP_Enter) choice = Choice::Start;
    if (key == RRKey_e) choice = Choice::Editor;
  }

  void button(int type, unsigned button, int x, int y) {
    if (button != Button1) return;
    if (type == ButtonPress) pressed = hit(x, y);
    if (type == ButtonRelease) {
      if (pressed == hit(x, y)) choice = pressed;
      pressed = Choice::None;
    }
  }
};

} // namespace radiant