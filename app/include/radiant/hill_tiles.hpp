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
  const auto exposed = [&](const Cell& adjacent) {
    return here.elevation > adjacent.elevation && here.cliffTo(adjacent);
  };
  int mask = (exposed(w) ? West : 0) | (exposed(e) ? East : 0) |
             (exposed(n) ? North : 0) | (exposed(s) ? South : 0);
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

inline int faceEnds(const Engine& map, int x, int y, int layer = 0) {
  // Layers are counted down from this column's highest exposed segment.
  const int faceLevel = map.tile(x, y).elevation - 1 - layer;
  const auto joins = [&](int nx) {
    const auto& here = map.tile(nx, y);
    const auto& south = map.tile(nx, y + 1);
    return here.elevation > south.elevation && here.cliffTo(south) &&
           faceLevel >= south.elevation && faceLevel < here.elevation;
  };
  return (joins(x - 1) ? 0 : West) | (joins(x + 1) ? 0 : East);
}

// Each elevation step is one complete map tile in screen space.
constexpr int Lift = TileSize;

inline int lift(const Cell& cell) {
  return cell.elevation * Lift - (cell.slope() ? Lift / 2 : 0);
}

inline int edgeLift(const Cell& here, const Cell& adjacent) {
  if (here.slope() && (adjacent.elevation == here.elevation || adjacent.elevation == here.elevation - 1))
    return adjacent.elevation * Lift;
  return here.elevation * Lift;
}

inline int faceHeight(const Cell& higher, const Cell& lower) {
  if (higher.elevation <= lower.elevation || !higher.cliffTo(lower)) return 0;
  return (higher.elevation - lower.elevation) * Lift;
}

struct Span { int top, bottom; };
inline Span span(const Engine& map, int x, int y) {
  const auto& t = map.tile(x, y);
  if (!t.slope()) return {y * TileSize - lift(t), (y + 1) * TileSize - lift(t)};
  const int north = y * TileSize - edgeLift(t, map.tile(x, y - 1));
  const int south = (y + 1) * TileSize - edgeLift(t, map.tile(x, y + 1));
  // Keep a ramp drawable when its projected north and south edges coincide.
  if (north == south) return {north - TileSize / 2, south + TileSize / 2};
  return {std::min(north, south), std::max(north, south)};
}

inline double surfaceY(const Engine& map, double x, double y) {
  const auto& cell = map.tileAt(x, y);
  if (!cell.slope()) return y - lift(cell);

  // Travel linearly from the ramp midpoint to the height of each
  // neighbor. Blend the two closest edges for off-center and corner approaches.
  const int tx = int(x / TileSize), ty = int(y / TileSize);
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
  const int screenRow = int(std::floor(screenY / TileSize));
  const int first = std::max(0, screenRow);
  const int last = std::min(map.height() - 1, screenRow + MaxElevation + 2);
  // Raised surfaces and their faces can occupy several screen rows above the
  // map cell, so pick the front-most visible hill that covers the pointer.
  for (int ty = last; ty >= first; --ty) {
    const auto& tile = map.tile(tx, ty);
    if (!tile.seen || !tile.elevated()) continue;
    const auto row = span(map, tx, ty);
    if (screenY >= row.top && screenY < row.bottom) {
      const int height = std::max(1, row.bottom - row.top);
      return ty * TileSize + (screenY - row.top) * TileSize / height;
    }
    const auto& south = map.tile(tx, ty + 1);
    const int wallHeight = faceHeight(tile, south);
    const int wallTop = (ty + 1) * TileSize - edgeLift(tile, south);
    if (wallHeight > 0 && screenY >= wallTop && screenY < wallTop + wallHeight)
      return (ty + .5) * TileSize;  // rock face belongs to the upper tile
  }
  return screenY;
}

}  // namespace radiant::hills
