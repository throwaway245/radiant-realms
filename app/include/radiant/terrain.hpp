#pragma once

#include <array>
#include <cmath>
#include <utility>

namespace radiant {

constexpr int TileSize = 32;
constexpr int HillRise = 24;

enum class Terrain { Grass, Meadow, Dirt, Cobble, Water, Sand, Corrupted, Cliff, Void };
enum class Elevation { Ground, Raised, SlopeNorth, SlopeEast, SlopeSouth, SlopeWest };

struct TerrainCell {
  Terrain terrain{Terrain::Grass};
  Elevation elevation{Elevation::Ground};
};

// Cardinal sides are ordered clockwise; a slope is named for its downhill side.
inline constexpr std::array<std::pair<int, int>, 4> TileSides{{{0, -1}, {1, 0}, {0, 1}, {-1, 0}}};
constexpr int oppositeSide(int side) { return (side + 2) % 4; }
constexpr bool isSlope(Elevation elevation) { return elevation >= Elevation::SlopeNorth; }
constexpr int downhillSide(Elevation slope) {
  return static_cast<int>(slope) - static_cast<int>(Elevation::SlopeNorth);
}
constexpr bool dryLand(Terrain terrain) {
  return terrain != Terrain::Void && terrain != Terrain::Water && terrain != Terrain::Cliff;
}

// Tile-local coordinates are normalized to [0, 1]. Matching the two end
// heights of a shared edge makes both movement and rendering continuous.
constexpr double tileHeight(Elevation elevation, double x, double y) {
  switch (elevation) {
    case Elevation::Ground: return 0;
    case Elevation::Raised: return 1;
    case Elevation::SlopeNorth: return y;
    case Elevation::SlopeEast: return 1 - x;
    case Elevation::SlopeSouth: return 1 - y;
    case Elevation::SlopeWest: return x;
  }
  return 0;
}

constexpr std::pair<double, double> edgeHeights(Elevation elevation, int side) {
  switch (side) {
    case 0: return {tileHeight(elevation, 0, 0), tileHeight(elevation, 1, 0)};
    case 1: return {tileHeight(elevation, 1, 0), tileHeight(elevation, 1, 1)};
    case 2: return {tileHeight(elevation, 0, 1), tileHeight(elevation, 1, 1)};
    default: return {tileHeight(elevation, 0, 0), tileHeight(elevation, 0, 1)};
  }
}

constexpr bool connectsAcross(Elevation from, Elevation to, int side) {
  return edgeHeights(from, side) == edgeHeights(to, oppositeSide(side));
}

template <typename CellAt>
double pickSurfaceY(double x, double projectedY, CellAt cellAt) {
  const int tx = static_cast<int>(std::floor(x / TileSize));
  const double u = x / TileSize - tx;
  const int first = static_cast<int>(std::floor(projectedY / TileSize));
  // The foreground crown can hide the last part of the ground behind it.
  for (int ty = static_cast<int>(std::floor((projectedY + HillRise) / TileSize)); ty >= first; --ty) {
    const auto& here = cellAt(tx, ty);
    if (here.terrain == Terrain::Void) continue;
    const double top = ty * TileSize - HillRise * tileHeight(here.elevation, u, 0);
    const double bottom = (ty + 1) * TileSize - HillRise * tileHeight(here.elevation, u, 1);
    if (projectedY >= top && projectedY < bottom) return ty * TileSize + TileSize * (projectedY - top) / (bottom - top);
    const double nextTop = (ty + 1) * TileSize - HillRise * tileHeight(cellAt(tx, ty + 1).elevation, u, 0);
    if (projectedY >= bottom && projectedY < nextTop) return (ty + .5) * TileSize;
  }
  return projectedY;
}

template <typename CellAt>
bool slopeLanding(int x, int y, CellAt cellAt) {
  for (int side = 0; side < 4; ++side) {
    const auto [dx, dy] = TileSides[side];
    const auto elevation = cellAt(x + dx, y + dy).elevation;
    if (isSlope(elevation) && downhillSide(elevation) % 2 == side % 2) return true;
  }
  return false;
}

}  // namespace radiant