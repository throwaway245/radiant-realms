#include "radiant/engine.hpp"

#include <cassert>
#include <iostream>

using namespace radiant;

int main() {
  for (const auto& game : {Engine(), Engine(56, 40, 7)}) {
    int summits = 0, faces = 0, stairs = 0;
    for (int y = 3; y < game.height() - 3; ++y) {
      for (int x = 3; x < game.width() - 3; ++x) {
        const auto terrain = game.tile(x, y).terrain;
        const double px = (x + .5) * TileSize, py = (y + .5) * TileSize;
        if (terrain == Terrain::Hill) {
          ++summits;
          assert(game.walkable(px, py));
        } else if (terrain == Terrain::Cliff && game.tile(x, y - 1).terrain == Terrain::Hill) {
          ++faces;
          assert(!game.walkable(px, py));
          for (int row = 1; row < 4; ++row)
            assert(game.tile(x, y + row).terrain == Terrain::Cliff);
        } else if (terrain == Terrain::Ramp && game.tile(x, y - 1).terrain == Terrain::Hill) {
          ++stairs;
          for (int row = 0; row < 4; ++row) {
            assert(game.tile(x, y + row).terrain == Terrain::Ramp);
            assert(game.walkable(px, py + row * TileSize));
          }
        }
      }
    }
    assert(summits > 20 && faces > 0 && stairs > 0);
    std::cout << "summit=" << summits << " face=" << faces << " stair=" << stairs << '\n';
  }
}