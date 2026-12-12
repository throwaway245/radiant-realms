#include "radiant/engine.hpp"

#include <stdexcept>

using namespace radiant;

namespace {
void check(bool ok, const char* message) {
  if (!ok) throw std::runtime_error(message);
}

void checkTerraces(const Engine& game, int expected) {
  int ramps = 0;
  for (int y = 0; y < game.height(); ++y) {
    for (int x = 0; x < game.width(); ++x) {
      const auto t = game.tile(x, y).terrain;
      const double px = (x + .5) * TileSize, py = (y + .5) * TileSize;
      if (t == Terrain::Hill) {
        const auto below = game.tile(x, y + 1).terrain;
        check(below == t || below == Terrain::Cliff || below == Terrain::Ramp, "missing face");
        if (game.tile(x - 1, y).terrain != t) {
          check(!game.walkable(x * TileSize - 5, py) && !game.walkable(x * TileSize + 5, py),
                "walkable sheer edge");
        }
      } else if (t == Terrain::Ramp) {
        ++ramps;
        check(game.tile(x, y - 1).terrain == Terrain::Hill, "stairs must meet the summit");
        for (int dy = -TileSize; dy <= TileSize; ++dy)
          check(game.walkable(px, py + dy), "blocked stair approach");
      } else if (t == Terrain::Cliff) {
        check(!game.walkable(px, py), "walkable cliff");
      }
    }
  }
  check(ramps == 2 * expected, "expected a two-tile ramp on each terrace");
}
}

int main() {
  Engine game;
  checkTerraces(game, 6);
  const int cx = game.width() / 2, cy = game.height() / 2;
  auto cottage = [&](int x, int y) {
    return game.canPlace(BuildingKind::Cottage, (cx + x) * TileSize, (cy + y) * TileSize);
  };
  check(cottage(-12, 3), "cannot build on flat summit");
  check(!cottage(-14, 3), "building straddles elevations");
  check(!cottage(-9, 5), "building obstructs stairs");
  checkTerraces(Engine(56, 40, 7), 1);
  checkTerraces(Engine(16, 16, 7), 0);
}
