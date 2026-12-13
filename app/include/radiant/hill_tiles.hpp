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
  const int h = here.height();
  if (h <= 0) return 0;
  const auto& w = map.tile(x - 1, y);
  const auto& e = map.tile(x + 1, y);
  const auto& n = map.tile(x, y - 1);
  const auto& s = map.tile(x, y + 1);
  // The rim belongs to the upper tile only. A ramp has no rim on the side it
  // opens; it only shows a rim where it still forms a cliff (distant drop or
  // a higher wall next to a lower ramp is drawn by the higher tile).
  int mask = 0;
  if (h > w.height() && here.cliffTo(w)) mask |= West;
  if (h > e.height() && here.cliffTo(e)) mask |= East;
  if (h > n.height() && here.cliffTo(n)) mask |= North;
  if (h > s.height() && here.cliffTo(s)) mask |= South;
  if (here.slope()) return mask;
  // A missing diagonal between two solid neighbors needs an inside turn.
  const auto turn = [&](int dx, int dy) {
    const auto& ox = dx < 0 ? w : e;
    const auto& oy = dy < 0 ? n : s;
    return ox.height() == h && !ox.slope() && oy.height() == h && !oy.slope() &&
           map.tile(x + dx, y + dy).height() < h;
  };
  if (turn(-1, -1)) mask |= NW;
  if (turn( 1, -1)) mask |= NE;
  if (turn(-1,  1)) mask |= SW;
  if (turn( 1,  1)) mask |= SE;
  return mask;
}

inline int faceEnds(const Engine& map, int x, int y) {
  const auto& here = map.tile(x, y);
  const int h = here.height();
  const int southH = map.tile(x, y + 1).height();
  const auto joins = [&](int nx) {
    const auto& side = map.tile(nx, y);
    if (side.height() != h) return false;
    if (!side.cliffTo(map.tile(nx, y + 1))) return false;
    // Faces at different depths (e.g. 2->1 next to 1->0) must not merge.
    return map.tile(nx, y + 1).height() == southH;
  };
  return (joins(x - 1) ? 0 : West) | (joins(x + 1) ? 0 : East);
}

// One level in world pixels. A raised surface overlaps less than half the row
// behind it, so even one-cell paths remain visible and selectable.
constexpr int Lift = 12;

inline int upperLift(const Cell& cell) { return cell.height() * Lift; }

inline int lift(const Cell& cell) {
  if (cell.slope()) return cell.height() * Lift - Lift / 2;
  return cell.height() * Lift;
}

inline int edgeLift(const Cell& here, const Cell& adjacent) {
  if (!here.slope()) return lift(here);
  const int h = here.height();
  const int upper = h * Lift;
  const int lower = (h - 1) * Lift;
  if (adjacent.slope() && adjacent.height() == h) return upper - Lift / 2;
  const int nUpper = adjacent.height() * Lift;
  return std::clamp(nUpper, lower, upper);
}

// Effective surface height of `neighbor` as seen from a slope `slopeCell`.
// Same-height ramps meet at half height in the middle of their shared edge;
// anything else clamps to the ramp's own [lower, upper] interval.
inline int slopeEdgeHeight(const Cell& slopeCell, const Cell& neighbor) {
  const int h = slopeCell.height();
  const int upper = h * Lift;
  const int lower = (h - 1) * Lift;
  if (neighbor.slope() && neighbor.height() == h) return upper - Lift / 2;
  const int nUpper = neighbor.height() * Lift;
  return std::clamp(nUpper, lower, upper);
}

struct Span { int top, bottom; };
inline Span span(const Engine& map, int x, int y) {
  const auto& t = map.tile(x, y);
  if (!t.slope()) return {y * TileSize - lift(t), (y + 1) * TileSize - lift(t)};
  const int north = slopeEdgeHeight(t, map.tile(x, y - 1));
  const int south = slopeEdgeHeight(t, map.tile(x, y + 1));
  return {y * TileSize - north, (y + 1) * TileSize - south};
}

inline double surfaceY(const Engine& map, double x, double y) {
  const auto& cell = map.tileAt(x, y);
  if (!cell.slope()) return y - lift(cell);

  // Travel linearly from half height at the center to the height of each
  // neighbor. Blend the two closest edges for off-center and corner approaches.
  const int tx = int(x / TileSize), ty = int(y / TileSize);
  const double u = 2 * (x / TileSize - tx) - 1, v = 2 * (y / TileSize - ty) - 1;
  const double ax = std::abs(u), ay = std::abs(v);
  const double wx = ax * (1 - ay), wy = ay * (1 - ax);
  const double middle = cell.height() * Lift - Lift * .5;
  if (wx + wy == 0) return y - middle;
  const int side = slopeEdgeHeight(cell, map.tile(tx + (u < 0 ? -1 : 1), ty));
  const int end = slopeEdgeHeight(cell, map.tile(tx, ty + (v < 0 ? -1 : 1)));
  const double edge = (wx * side + wy * end) / (wx + wy);
  return y - (middle + std::max(ax, ay) * (edge - middle));
}

inline double unprojectY(const Engine& map, double x, double screenY) {
  const int tx = int(std::floor(x / TileSize));
  if (tx < 0 || tx >= map.width()) return screenY;
  // The visible extent of a tile is its span plus, for a south cliff, the rock
  // face down to the top of the tile below. Taller stacks can overlap more
  // than one row behind, so scan all candidates and keep the topmost (largest
  // y, drawn last) whose extent contains the sample.
  const int base = int(std::floor(screenY / TileSize));
  int best = -1;
  Span bestRow{0, 0};
  for (int ty = base; ty <= base + MaxHillHeight + 1; ++ty) {
    if (ty < 0 || ty >= map.height()) continue;
    const auto& tile = map.tile(tx, ty);
    if (!tile.seen) continue;
    const auto row = span(map, tx, ty);
    int faceBottom = row.bottom;
    if ((rim(map, tx, ty) & South) && ty + 1 < map.height()) {
      faceBottom = span(map, tx, ty + 1).top;
      if (faceBottom < row.bottom) faceBottom = row.bottom;
    }
    if (screenY >= row.top && screenY < faceBottom) {
      best = ty;
      bestRow = row;
    }
  }
  if (best < 0) {
    int ty = base;
    if (ty + 1 < map.height() && ty + 1 >= 0 && map.tile(tx, ty + 1).seen &&
        screenY >= span(map, tx, ty + 1).top)
      ++ty;
    const auto& tile = map.tile(tx, ty);
    if (!tile.seen || !tile.elevated()) return screenY;
    const auto row = span(map, tx, ty);
    if (screenY >= row.bottom) return (ty + .5) * TileSize;
    if (row.bottom <= row.top) return screenY;
    return ty * TileSize + (screenY - row.top) * TileSize / (row.bottom - row.top);
  }
  const auto& tile = map.tile(tx, best);
  if (!tile.elevated()) return screenY;
  if (screenY >= bestRow.bottom) return (best + .5) * TileSize;  // rock face belongs to the upper tile
  if (bestRow.bottom <= bestRow.top) return screenY;
  return best * TileSize + (screenY - bestRow.top) * TileSize / (bestRow.bottom - bestRow.top);
}

}  // namespace radiant::hills
