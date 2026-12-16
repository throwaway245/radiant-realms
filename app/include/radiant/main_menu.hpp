#pragma once

#include "radiant/level_modes.hpp"
#include "radiant/sdl_compat.hpp"

#include <array>

namespace radiant {

// Both drawing and hit testing use the game's 960x540 canvas, not window pixels.
struct WorldMap {
  struct Level {
    const char* name;
    int x, y;
  };
  static constexpr std::array<Level, 7> Levels{{
    {"Test Level", 476, 262}, {"Amber Dunes", 746, 355}, {"Dreadspire", 763, 134},
    {"Frostfall", 337, 99}, {"Pinewatch", 168, 154}, {"Windmill Vale", 241, 359},
    {"Tidehaven", 466, 442}
  }};
  static constexpr int Back = -2, Outside = -1, TestLevel = 0;
  static constexpr SDL_Rect BackButton{18, 18, 106, 40};
  static constexpr SDL_Rect TestLabel{Levels[TestLevel].x - 84, Levels[TestLevel].y + 22, 168, 36};

  int selected{TestLevel}, hovered{Outside}, pressed{Outside};
  int focus() const { return hovered == Outside ? selected : hovered; }

  static SDL_Rect marker(int index) {
    const auto& level = Levels[index];
    const int r = index == TestLevel ? 24 : 20;
    return {level.x - r, level.y - r, 2 * r, 2 * r};
  }

  static int hit(int x, int y) {
    const SDL_Point point{x, y};
    if (SDL_PointInRect(&point, &BackButton)) return Back;
    if (SDL_PointInRect(&point, &TestLabel)) return TestLevel;
    for (int i = 0; i < static_cast<int>(Levels.size()); ++i) {
      const auto box = marker(i);
      if (SDL_PointInRect(&point, &box)) return i;
    }
    return Outside;
  }

  void cycle(int step) {
    const int count = static_cast<int>(Levels.size());
    const int from = hovered >= 0 ? hovered : selected;
    selected = (from + step + count) % count;
    hovered = pressed = Outside;
  }
};

struct MainMenu {
  static constexpr SDL_Rect Map{107, 336, 282, 54};
  static constexpr SDL_Rect Editor{Map.x, Map.y + 64, Map.w, Map.h};

  enum class Choice { None, Map, Editor, TestLevel };
  Choice choice{}, pressed{};
  WorldMap map;
  Clan clan{Clan::Dawnwardens};
  static constexpr SDL_Rect ClanBar{650, 18, 292, 40};
  bool active() const { return choice == Choice::None || choice == Choice::Map; }
  void cycleClan(int step = 1) { clan = nextClan(clan, step); }

  static Choice hit(int x, int y) {
    const SDL_Point point{x, y};
    if (SDL_PointInRect(&point, &Map)) return Choice::Map;
    if (SDL_PointInRect(&point, &Editor)) return Choice::Editor;
    return Choice::None;
  }

  void activateMarker(int target) {
    if (target == WorldMap::Back) *this = {};
    else if (target == WorldMap::TestLevel) choice = Choice::TestLevel;
    else if (target >= 0) map.selected = target;
  }

  void keyDown(RRKeySym key) {
    const bool enter = key == RRKey_Return || key == RRKey_KP_Enter;
    if (choice == Choice::Map) {
      if (key == RRKey_Escape) activateMarker(WorldMap::Back);
      else if (enter) activateMarker(map.focus());
      else if (key == RRKey_Right || key == RRKey_Down || key == RRKey_Tab) map.cycle(1);
      else if (key == RRKey_Left || key == RRKey_Up) map.cycle(-1);
      else if (key == RRKey_c || key == RRKey_C) cycleClan(1);
      return;
    }
    if (enter) choice = Choice::Map;
    if (key == RRKey_e) choice = Choice::Editor;
  }

  void button(int type, unsigned button, int x, int y) {
    if (button != Button1) return;
    if (choice == Choice::Map) {
      map.hovered = WorldMap::hit(x, y);
      if (type == ButtonPress) map.pressed = map.hovered;
      if (type == ButtonRelease) {
        if (map.pressed == map.hovered) activateMarker(map.hovered);
        map.pressed = WorldMap::Outside;
      }
      return;
    }
    if (type == ButtonPress) pressed = hit(x, y);
    if (type == ButtonRelease) {
      if (pressed == hit(x, y)) choice = pressed;
      pressed = Choice::None;
    }
  }
};

} // namespace radiant