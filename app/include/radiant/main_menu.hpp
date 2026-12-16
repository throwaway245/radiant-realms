#pragma once

#include "radiant/level_modes.hpp"
#include "radiant/sdl_compat.hpp"

#include <array>
#include <utility>

namespace radiant {

// Campaign select is a large parchment map on a wooden table.
// The world is bigger than the 960x540 canvas viewport and is explored by
// dragging with the mouse (or WASD). Levels are points of interest linked by
// dotted campaign paths. Paths may branch and quickly merge again; a merge
// node stays locked until EVERY incoming branch is completed.
struct WorldMap {
  struct Level {
    const char* name;
    int x, y;  // world-space coords inside the parchment (0..WorldW, 0..WorldH)
  };

  // Logical viewport (canvas) size. Drawing and hit testing use the game's
  // 960x540 canvas, not window pixels.
  static constexpr int ViewW = 960;
  static constexpr int ViewH = 540;
  // Parchment world size: deliberately larger than one screen so dragging is
  // required to see the whole campaign.
  static constexpr int WorldW = 1600;
  static constexpr int WorldH = 1080;
  static constexpr int PaperInset = 28;  // parchment margin around paint
  static constexpr int DragThreshold = 6;

  // Progression order is NOT index order: the graph below forms two diamonds
  // in series (0 -> {4,5} -> 1 -> {3,2} -> 6) so branches merge quickly.
  static constexpr std::array<Level, 7> Levels{{
    {"Test Level", 220, 800},    // 0 start (playable)
    {"Amber Dunes", 830, 790},   // 1 center merge (needs 4+5)
    {"Dreadspire", 1100, 980},   // 2 lower branch of second diamond
    {"Frostfall", 1080, 570},    // 3 upper branch of second diamond
    {"Pinewatch", 480, 600},     // 4 upper branch of first diamond
    {"Windmill Vale", 500, 980}, // 5 lower branch of first diamond
    {"Tidehaven", 1400, 770}     // 6 final merge (needs 2+3)
  }};

  // Directed campaign edges. Dotted lines are drawn for each edge.
  static constexpr std::array<std::pair<int, int>, 8> Edges{{
    {0, 4}, {0, 5},  // start branches
    {4, 1}, {5, 1},  // ... quickly merge at Amber Dunes
    {1, 3}, {1, 2},  // center branches again
    {3, 6}, {2, 6}   // ... and merge at Tidehaven finale
  }};

  static constexpr int Back = -2, Outside = -1, TestLevel = 0;
  static constexpr SDL_Rect BackButton{18, 18, 106, 40};

  int selected{TestLevel}, hovered{Outside}, pressed{Outside};
  // Top-left of the viewport inside the parchment world.
  int camX{0}, camY{440};
  std::array<bool, 7> completed{};

  // Mouse-drag panning state (screen-space press point + cam at press).
  bool panning{false};
  int pressSX{0}, pressSY{0}, pressCamX{0}, pressCamY{0};
  bool movedBeyondTap{false};

  int focus() const { return hovered == Outside ? selected : hovered; }

  void clampCamera() {
    const int maxX = WorldW - ViewW;
    const int maxY = WorldH - ViewH;
    if (camX < 0) camX = 0;
    if (camY < 0) camY = 0;
    if (camX > maxX) camX = maxX;
    if (camY > maxY) camY = maxY;
  }

  void ensureVisible(int index) {
    if (index < 0 || index >= static_cast<int>(Levels.size())) return;
    const auto& lv = Levels[static_cast<size_t>(index)];
    const int margin = 90;
    if (lv.x - margin < camX) camX = lv.x - margin;
    if (lv.x + margin > camX + ViewW) camX = lv.x + margin - ViewW;
    if (lv.y - margin < camY) camY = lv.y - margin;
    if (lv.y + margin > camY + ViewH) camY = lv.y + margin - ViewH;
    clampCamera();
  }

  // World <-> screen (canvas) conversion for the pannable layer.
  int toScreenX(int wx) const { return wx - camX; }
  int toScreenY(int wy) const { return wy - camY; }
  int toWorldX(int sx) const { return sx + camX; }
  int toWorldY(int sy) const { return sy + camY; }

  SDL_Rect markerScreen(int index) const {
    const auto& level = Levels[static_cast<size_t>(index)];
    const int r = index == TestLevel ? 24 : 20;
    return {level.x - camX - r, level.y - camY - r, 2 * r, 2 * r};
  }

  SDL_Rect testLabelScreen() const {
    const auto& lv = Levels[TestLevel];
    return {lv.x - camX - 84, lv.y - camY + 22, 168, 36};
  }

  int hit(int sx, int sy) const {
    const SDL_Point point{sx, sy};
    if (SDL_PointInRect(&point, &BackButton)) return Back;
    const SDL_Rect label = testLabelScreen();
    if (SDL_PointInRect(&point, &label)) return TestLevel;
    for (int i = 0; i < static_cast<int>(Levels.size()); ++i) {
      const auto box = markerScreen(i);
      if (SDL_PointInRect(&point, &box)) return i;
    }
    return Outside;
  }

  bool isCompleted(int index) const {
    if (index < 0 || index >= static_cast<int>(completed.size())) return false;
    return completed[static_cast<size_t>(index)];
  }

  // A node is unlocked when every direct predecessor is completed.
  // The start node has no predecessors and is always unlocked.
  bool isUnlocked(int index) const {
    if (index < 0 || index >= static_cast<int>(Levels.size())) return false;
    bool hasPred = false;
    for (const auto& e : Edges) {
      if (e.second == index) {
        hasPred = true;
        if (!isCompleted(e.first)) return false;
      }
    }
    (void)hasPred;
    return true;
  }

  bool isAvailable(int index) const { return isUnlocked(index) && !isCompleted(index); }

  int predecessorCount(int index) const {
    int n = 0;
    for (const auto& e : Edges) if (e.second == index) ++n;
    return n;
  }

  // Debug/placeholder progression (no level backing yet): mark an unlocked
  // node complete, or un-complete it by toggling again.
  bool toggleComplete(int index) {
    if (index < 0 || index >= static_cast<int>(Levels.size())) return false;
    if (!isUnlocked(index)) return false;
    completed[static_cast<size_t>(index)] = !completed[static_cast<size_t>(index)];
    return true;
  }

  void resetCampaign() {
    completed = {};
    selected = TestLevel;
    hovered = pressed = Outside;
    camX = 0;
    camY = 440;
    clampCamera();
  }

  void panBy(int dx, int dy) {
    camX += dx;
    camY += dy;
    clampCamera();
  }

  void beginDrag(int sx, int sy) {
    panning = true;
    movedBeyondTap = false;
    pressSX = sx;
    pressSY = sy;
    pressCamX = camX;
    pressCamY = camY;
  }

  void dragTo(int sx, int sy) {
    if (!panning) return;
    const int dx = sx - pressSX;
    const int dy = sy - pressSY;
    if (dx * dx + dy * dy > DragThreshold * DragThreshold) movedBeyondTap = true;
    camX = pressCamX - dx;
    camY = pressCamY - dy;
    clampCamera();
  }

  bool endDrag(int sx, int sy) {
    dragTo(sx, sy);
    const bool wasDrag = movedBeyondTap;
    panning = false;
    movedBeyondTap = false;
    return wasDrag;
  }

  void cycle(int step) {
    const int count = static_cast<int>(Levels.size());
    const int from = hovered >= 0 ? hovered : selected;
    selected = (from + step + count) % count;
    hovered = pressed = Outside;
    ensureVisible(selected);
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
      // WASD pans the large parchment; arrows keep cycling the selection.
      else if (key == RRKey_w) map.panBy(0, -48);
      else if (key == RRKey_s) map.panBy(0, 48);
      else if (key == RRKey_a || key == RRKey_A) map.panBy(-48, 0);
      else if (key == RRKey_d || key == RRKey_D) map.panBy(48, 0);
      // Placeholder progression: no level backing yet, so X toggles
      // completion of the focused unlocked node to demo branch gating.
      // R resets the whole campaign.
      else if (key == RRKey_x || key == RRKey_X) {
        const int f = map.focus();
        if (f >= 0) {
          map.toggleComplete(f);
          map.selected = f;
        }
      } else if (key == RRKey_r || key == RRKey_R) {
        map.resetCampaign();
      }
      return;
    }
    if (enter) choice = Choice::Map;
    if (key == RRKey_e) choice = Choice::Editor;
  }

  void motion(int x, int y) {
    if (choice != Choice::Map) return;
    if (map.panning) {
      map.dragTo(x, y);
      return;
    }
    map.hovered = map.hit(x, y);
  }

  void button(int type, unsigned button, int x, int y) {
    if (button != Button1) return;
    if (choice == Choice::Map) {
      if (type == ButtonPress) {
        map.beginDrag(x, y);
        map.hovered = map.hit(x, y);
        map.pressed = map.hovered;
      } else if (type == ButtonRelease) {
        const bool wasDrag = map.endDrag(x, y);
        map.hovered = map.hit(x, y);
        // A real drag pans the map and must NOT activate a marker.
        if (!wasDrag && map.pressed == map.hovered) activateMarker(map.hovered);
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
