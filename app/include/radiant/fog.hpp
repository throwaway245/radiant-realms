#pragma once

#include "radiant/engine.hpp"
#include "radiant/hill_tiles.hpp"

#include <algorithm>
#include <cmath>
#include <vector>

namespace radiant::fog {

enum class State : unsigned char { Hidden, Explored, Visible };

struct Rect {
  int x0{}, y0{}, x1{}, y1{};
  bool empty() const { return x0 >= x1 || y0 >= y1; }
  Rect intersect(const Rect& other) const {
    return {std::max(x0, other.x0), std::max(y0, other.y0),
            std::min(x1, other.x1), std::min(y1, other.y1)};
  }
  bool overlaps(const Rect& other) const { return !intersect(other).empty(); }
};

struct Region { Rect rect; State state; };

inline State state(const Tile& tile) {
  if (tile.terrain == Terrain::Void) return State::Hidden;
  if (tile.visible) return State::Visible;
  return tile.seen ? State::Explored : State::Hidden;
}

inline Rect box(int x, int y, int halfWidth, int top, int bottom) {
  return {x - halfWidth, y - top, x + halfWidth, y + bottom};
}

inline bool touches(const Engine& map, double left, double top, double right, double bottom,
                    bool visibleOnly) {
  const int x0 = std::max(0, static_cast<int>(std::floor(left / TileSize)));
  const int y0 = std::max(0, static_cast<int>(std::floor(top / TileSize)));
  const int x1 = std::min(map.width() - 1, static_cast<int>(std::ceil(right / TileSize)) - 1);
  const int y1 = std::min(map.height() - 1, static_cast<int>(std::ceil(bottom / TileSize)) - 1);
  if (left == right || top == bottom) {
    const int x = std::clamp(static_cast<int>(std::floor(left / TileSize)), 0, map.width() - 1);
    const int y = std::clamp(static_cast<int>(std::floor(top / TileSize)), 0, map.height() - 1);
    const auto value = state(map.tile(x, y));
    return value == State::Visible || (!visibleOnly && value == State::Explored);
  }
  for (int y = y0; y <= y1; ++y) for (int x = x0; x <= x1; ++x) {
    const auto value = state(map.tile(x, y));
    if (value == State::Visible || (!visibleOnly && value == State::Explored)) return true;
  }
  return false;
}

inline bool footprint(const Engine& map, const Building& building, bool visibleOnly) {
  const double hx = building.width * TileSize * .5, hy = building.height * TileSize * .5;
  return touches(map, building.x - hx, building.y - hy, building.x + hx, building.y + hy, visibleOnly);
}

// The mask is projected once per frame. Each column is painted in terrain order:
// ground first, then explored raised surfaces and cliff faces. A hidden hill does
// not obscure visible ground underneath it, but a visible hill owns its face.
// Adjacent identical runs are merged so clipping sprites and drawing the overlay
// use a small set of rectangles rather than per-pixel GPU operations.
class Mask {
public:
  void rebuild(const Engine& map, int width, int height, double cameraX, double cameraY, double zoom) {
    width_ = std::max(0, width); height_ = std::max(0, height);
    regions_.clear();
    if (!width_ || !height_ || zoom <= 0) return;
    const double offsetX = -std::lround(cameraX * zoom), offsetY = -std::lround(cameraY * zoom);
    const auto worldX = [&](int x) { return static_cast<int>(std::lround(x * zoom + offsetX)); };
    const auto worldY = [&](int y) { return static_cast<int>(std::lround(y * zoom + offsetY)); };
    const int firstX = std::max(-1, static_cast<int>(std::floor(cameraX / TileSize)) - 1);
    const int lastX = std::min(map.width(), static_cast<int>(std::ceil((cameraX + width_ / zoom) / TileSize)) + 1);
    const int firstY = std::max(0, static_cast<int>(std::floor(cameraY / TileSize)) - MaxElevation - 2);
    const int lastY = std::min(map.height() - 1, static_cast<int>(std::ceil((cameraY + height_ / zoom) / TileSize)) + MaxElevation + 2);
    column_.assign(static_cast<std::size_t>(height_), State::Hidden);
    previous_.clear();
    current_.clear();
    for (int tx = firstX; tx <= lastX; ++tx) {
      const int x0 = std::max(0, worldX(tx * TileSize));
      const int x1 = std::min(width_, worldX((tx + 1) * TileSize));
      if (x0 >= x1) continue;
      std::fill(column_.begin(), column_.end(), State::Hidden);
      const auto paint = [&](int top, int bottom, State value) {
        top = std::max(0, top); bottom = std::min(height_, bottom);
        if (top < bottom) std::fill(column_.begin() + top, column_.begin() + bottom, value);
      };
      if (tx >= 0 && tx < map.width()) for (int ty = firstY; ty <= lastY; ++ty) {
        const auto& tile = map.tile(tx, ty);
        const State value = state(tile);
        paint(worldY(ty * TileSize), worldY((ty + 1) * TileSize), value);
        if (value == State::Hidden || !tile.elevated()) continue;
        const auto row = hills::span(map, tx, ty);
        paint(worldY(row.top), worldY(row.bottom), value);
        const auto& south = map.tile(tx, ty + 1);
        if (hills::faceHeight(tile, south) > 0) {
          const int faceTop = (ty + 1) * TileSize - hills::edgeLift(tile, south);
          const int faceBottom = (ty + 1) * TileSize - hills::edgeLift(south, tile);
          paint(worldY(faceTop), worldY(faceBottom), value);
        }
      }
      current_.clear();
      for (int y = 0; y < height_;) {
        const State value = column_[static_cast<std::size_t>(y)];
        int end = y + 1;
        while (end < height_ && column_[static_cast<std::size_t>(end)] == value) ++end;
        std::size_t index = regions_.size();
        bool merged = false;
        for (const auto prior : previous_) {
          auto& region = regions_[prior];
          if (region.rect.x1 == x0 && region.rect.y0 == y && region.rect.y1 == end && region.state == value) {
            region.rect.x1 = x1; index = prior; merged = true; break;
          }
        }
        if (!merged) regions_.push_back({{x0, y, x1, end}, value});
        current_.push_back(index);
        y = end;
      }
      previous_.swap(current_);
    }
    // A very zoomed-out viewport can have a fractional column gap at either
    // edge when world coordinates are outside the map. It is always hidden.
    if (firstX >= 0 || lastX < map.width()) return;
    if (regions_.empty()) regions_.push_back({{0, 0, width_, height_}, State::Hidden});
  }

  bool intersects(const Rect& box, bool visibleOnly) const {
    for (const auto& region : regions_) {
      if ((region.state == State::Visible || (!visibleOnly && region.state == State::Explored)) &&
          region.rect.overlaps(box)) return true;
    }
    return false;
  }

  void visibleRects(const Rect& box, std::vector<Rect>& output) const {
    for (const auto& region : regions_) if (region.state == State::Visible) {
      const auto clipped = region.rect.intersect(box);
      if (!clipped.empty()) output.push_back(clipped);
    }
  }

  State at(int x, int y) const {
    if (x < 0 || y < 0 || x >= width_ || y >= height_) return State::Hidden;
    for (const auto& region : regions_) {
      const auto& r = region.rect;
      if (x >= r.x0 && x < r.x1 && y >= r.y0 && y < r.y1) return region.state;
    }
    return State::Hidden;
  }

  const std::vector<Region>& regions() const { return regions_; }

private:
  int width_{}, height_{};
  std::vector<State> column_;
  std::vector<std::size_t> previous_, current_;
  std::vector<Region> regions_;
};

}  // namespace radiant::fog
