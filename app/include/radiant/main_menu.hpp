#pragma once

#include "radiant/level_modes.hpp"
#include "radiant/sdl_compat.hpp"
#include "radiant/world_map_art.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace radiant {

// The campaign route lies on a torn paper sheet that is larger than the 960x540
// canvas and is panned by dragging. Positions are logical world pixels; the
// terrain and paper frame are drawn at 2x from assets built by
// app/tools/build_world_map_assets.py (which mirrors Levels and populates
// world_map_art.hpp with the cut-out sprite placements).
// A node unlocks once every predecessor is complete: a fork lets the player pick
// either branch, and a merge node waits until all of its branches are done.
struct WorldMap {
  struct Level {
    const char* name;
    int x, y;
    std::array<int, 2> next;  // successors, -1 terminated
  };
  static constexpr std::array<Level, 14> Levels{{
    {"Test Level", 250, 760, {1, -1}},
    {"Windmill Vale", 440, 660, {2, 3}},
    {"Pinewatch", 600, 450, {4, -1}},
    {"Tidehaven", 610, 840, {4, -1}},
    {"Frostfall", 800, 640, {5, 7}},
    {"Thornwood", 950, 430, {6, -1}},
    {"Ravenhold", 1150, 390, {8, -1}},
    {"Saltmarsh", 1010, 830, {8, -1}},
    {"Dreadspire", 1240, 640, {9, 10}},
    {"Amber Dunes", 1420, 450, {11, -1}},
    {"Ironmere", 1410, 820, {11, -1}},
    {"Stonecrown", 1580, 640, {12, -1}},
    {"Emberfall", 1690, 810, {13, -1}},
    {"Sunless Throne", 1790, 560, {-1, -1}},
  }};
  enum class Status { Locked, Open, Completed };
  static constexpr int Back = -2, Outside = -1, TestLevel = 0;
  static constexpr int Width = world_map_art::kArtWidth * world_map_art::kScale;
  static constexpr int Height = world_map_art::kArtHeight * world_map_art::kScale;
  static constexpr int ViewW = 960, ViewH = 540;     // canvas size
  static constexpr int Pan = 120;                    // table visible past the sheet edge
  static constexpr SDL_Rect BackButton{18, 18, 106, 40};
  static constexpr SDL_Rect TestLabel{Levels[TestLevel].x - 84, Levels[TestLevel].y + 22, 168, 36};

  int selected{TestLevel}, hovered{Outside}, pressed{Outside};
  std::uint32_t done{};  // bit i is set once Levels[i] is complete
  double camX{}, camY{};  // world position of the canvas top-left corner
  bool down{}, dragged{};
  int pressX{}, pressY{};
  double pressCamX{}, pressCamY{};

  WorldMap() { centerOn(TestLevel); }

  static constexpr std::uint32_t predecessors(int target) {
    std::uint32_t mask = 0;
    for (int source = 0; source < static_cast<int>(Levels.size()); ++source)
      for (int next : Levels[static_cast<std::size_t>(source)].next)
        if (next == target) mask |= 1u << source;
    return mask;
  }

  int focus() const { return hovered == Outside ? selected : hovered; }
  bool completed(int index) const { return (done >> index) & 1u; }
  void setCompleted(int index, bool value = true) {
    if (value) done |= 1u << index;
    else done &= ~(1u << index);
  }
  bool unlocked(int index) const {
    const std::uint32_t need = predecessors(index);
    return (done & need) == need;
  }
  Status status(int index) const {
    return completed(index) ? Status::Completed : unlocked(index) ? Status::Open : Status::Locked;
  }

  static double clampX(double x) { return std::clamp(x, double(-Pan), double(Width - ViewW + Pan)); }
  static double clampY(double y) { return std::clamp(y, double(-Pan), double(Height - ViewH + Pan)); }
  int ix() const { return static_cast<int>(std::lround(camX)); }
  int iy() const { return static_cast<int>(std::lround(camY)); }

  void centerOn(int index) {
    const auto& level = Levels[static_cast<std::size_t>(index)];
    camX = clampX(level.x - ViewW / 2.0);
    camY = clampY(level.y - ViewH / 2.0);
  }
  void pan(double dx, double dy) {
    camX = clampX(camX + dx);
    camY = clampY(camY + dy);
  }

  static SDL_Rect marker(int index) {
    const auto& level = Levels[static_cast<std::size_t>(index)];
    const int r = index == TestLevel ? 24 : 20;
    return {level.x - r, level.y - r, 2 * r, 2 * r};
  }
  SDL_Rect toScreen(const SDL_Rect& world) const { return {world.x - ix(), world.y - iy(), world.w, world.h}; }
  SDL_Point screenPoint(int index) const {
    const auto& level = Levels[static_cast<std::size_t>(index)];
    return {level.x - ix(), level.y - iy()};
  }

  // Canvas-space hit test: fixed buttons first, then world markers under the camera.
  int hit(int x, int y) const {
    const SDL_Point screen{x, y};
    if (SDL_PointInRect(&screen, &BackButton)) return Back;
    const SDL_Point point{x + ix(), y + iy()};
    if (SDL_PointInRect(&point, &TestLabel)) return TestLevel;
    for (int i = 0; i < static_cast<int>(Levels.size()); ++i) {
      const auto box = marker(i);
      if (SDL_PointInRect(&point, &box)) return i;
    }
    return Outside;
  }

  // Pointer input: a press followed by movement past a small threshold drags the sheet.
  void press(int x, int y) {
    down = true;
    dragged = false;
    pressX = x;
    pressY = y;
    pressCamX = camX;
    pressCamY = camY;
    pressed = hovered = hit(x, y);
  }
  void move(int x, int y) {
    if (!down) {
      hovered = hit(x, y);
      return;
    }
    const int dx = x - pressX, dy = y - pressY;
    if (!dragged && dx * dx + dy * dy > 36) dragged = true;
    if (dragged) {
      camX = clampX(pressCamX - dx);
      camY = clampY(pressCamY - dy);
      hovered = Outside;
    }
  }
  // Returns the marker to activate, or Outside when the gesture was a drag or missed.
  int release(int x, int y) {
    const bool click = down && !dragged && hit(x, y) == pressed;
    const int target = click ? pressed : Outside;
    down = dragged = false;
    pressed = Outside;
    hovered = hit(x, y);
    return target;
  }

  void cycle(int step) {
    const int count = static_cast<int>(Levels.size());
    const int from = hovered >= 0 ? hovered : selected;
    selected = (from + step + count) % count;
    hovered = pressed = Outside;
    centerOn(selected);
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
    if (target == WorldMap::Back) {
      // Leaving the map keeps campaign progress; everything else returns to rest.
      const std::uint32_t progress = map.done;
      *this = {};
      map.done = progress;
    }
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
      if (type == ButtonPress) map.press(x, y);
      else if (type == ButtonRelease) activateMarker(map.release(x, y));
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
