#pragma once

#include "radiant/engine.hpp"

#include <algorithm>
#include <cmath>

namespace radiant::hills {

// The first three rows of the escarpment atlas are the rim of the *top*;
// the last two are the vertical face. Neither occupies a second map cell.
enum Edge { West = 1, East = 2, North = 4, South = 8, NW = 16, NE = 32, SW = 64, SE = 128 };

inline int rim(const Engine& map, int x, int y) {
  const auto& here = map.tile(x, y);
  if (!here.elevated()) return 0;
  const auto& w = map.tile(x - 1, y);
  const auto& e = map.tile(x + 1, y);
  const auto& n = map.tile(x, y - 1);
  const auto& s = map.tile(x, y + 1);
  int mask = (here.cliffTo(w) ? West : 0) | (here.cliffTo(e) ? East : 0) |
             (here.cliffTo(n) ? North : 0) | (here.cliffTo(s) ? South : 0);
  // A missing diagonal between two solid neighbors needs an inside turn.
  const auto turn = [&](int dx, int dy) {
    const auto& sideX = dx < 0 ? w : e;
    const auto& sideY = dy < 0 ? n : s;
    return sideX.elevation == here.elevation && !sideX.slope() &&
           sideY.elevation == here.elevation && !sideY.slope() &&
           map.tile(x + dx, y + dy).elevation < here.elevation;
  };
  if (turn(-1, -1)) mask |= NW;
  if (turn( 1, -1)) mask |= NE;
  if (turn(-1,  1)) mask |= SW;
  if (turn( 1,  1)) mask |= SE;
  return mask;
}

inline int faceEnds(const Engine& map, int x, int y) {
  const auto joins = [&](int nx) {
    const auto& here = map.tile(nx, y);
    const auto& south = map.tile(nx, y + 1);
    return here.elevation > south.elevation && here.cliffTo(south);
  };
  return (joins(x - 1) ? 0 : West) | (joins(x + 1) ? 0 : East);
}

// One level in world pixels. A raised surface overlaps less than half the row
// behind it, so even one-cell paths remain visible and selectable.
constexpr int Lift = 12;

inline int lift(const Cell& cell) {
  return cell.elevation * Lift - (cell.slope() ? Lift / 2 : 0);
}

inline int edgeLift(const Cell& here, const Cell& adjacent) {
  if (here.slope() && (adjacent.elevation == here.elevation || adjacent.elevation == here.elevation - 1))
    return adjacent.elevation * Lift;
  return here.elevation * Lift;
}

struct Span { int top, bottom; };
inline Span span(const Engine& map, int x, int y) {
  const auto& t = map.tile(x, y);
  if (!t.slope()) return {y * TileSize - lift(t), (y + 1) * TileSize - lift(t)};
  return {y * TileSize - edgeLift(t, map.tile(x, y - 1)),
          (y + 1) * TileSize - edgeLift(t, map.tile(x, y + 1))};
}

inline double surfaceY(const Engine& map, double x, double y) {
  const auto& cell = map.tileAt(x, y);
  if (!cell.slope()) return y - lift(cell);

  // Travel linearly from the ramp midpoint to the height of each
  // neighbor. Blend the two closest edges for off-center and corner approaches.
  const int tx = static_cast<int>(std::floor(x / TileSize));
  const int ty = static_cast<int>(std::floor(y / TileSize));
  const double u = 2 * (x / TileSize - tx) - 1, v = 2 * (y / TileSize - ty) - 1;
  const double ax = std::abs(u), ay = std::abs(v);
  const double wx = ax * (1 - ay), wy = ay * (1 - ax);
  const double middle = lift(cell);
  if (wx + wy == 0) return y - middle;
  const int side = edgeLift(cell, map.tile(tx + (u < 0 ? -1 : 1), ty));
  const int end = edgeLift(cell, map.tile(tx, ty + (v < 0 ? -1 : 1)));
  const double edge = (wx * side + wy * end) / (wx + wy);
  return y - (middle + std::max(ax, ay) * (edge - middle));
}

inline double unprojectY(const Engine& map, double x, double screenY) {
  const int tx = int(std::floor(x / TileSize));
  int ty = int(std::floor(screenY / TileSize));
  if (map.tile(tx, ty + 1).seen && screenY >= span(map, tx, ty + 1).top) ++ty;
  const auto& tile = map.tile(tx, ty);
  if (!tile.seen || !tile.elevated()) return screenY;
  const auto row = span(map, tx, ty);
  if (screenY >= row.bottom) return (ty + .5) * TileSize;  // rock face belongs to the upper tile
  return ty * TileSize + (screenY - row.top) * TileSize / (row.bottom - row.top);
}

}  // namespace radiant::hills
