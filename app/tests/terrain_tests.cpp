#include "radiant/level.hpp"

#include <cassert>
#include <cmath>
#include <iostream>

using namespace radiant;

namespace {
constexpr double middle(int tile) { return (tile + .5) * TileSize; }

void builtInHills() {
  for (const auto& game : {Engine(), Engine(56, 40, 7)}) {
    int summits = 0, dropoffs = 0, slopes = 0;
    for (int y = 3; y < game.height() - 3; ++y) for (int x = 3; x < game.width() - 3; ++x) {
      const auto& cell = game.tile(x, y);
      assert(cell.terrain != Terrain::Cliff);
      if (cell.elevation == Elevation::Raised) {
        ++summits;
        assert(game.walkable(middle(x), middle(y)));
        if (game.tile(x, y + 1).elevation == Elevation::Ground) {
          ++dropoffs;
          assert(game.walkable(middle(x), middle(y + 1)));
          assert(!game.canCross(x, y, x, y + 1));
        }
      } else if (isSlope(cell.elevation)) {
        ++slopes;
        const auto [dx, dy] = TileSides[downhillSide(cell.elevation)];
        assert(cell.terrain == Terrain::Grass || cell.terrain == Terrain::Meadow);
        assert(game.canCross(x, y, x + dx, y + dy) && game.canCross(x, y, x - dx, y - dy));
      }
    }
    assert(summits > 20 && dropoffs > 0 && slopes > 0);
  }
}

void climbInDirection(Elevation slope) {
  Level level(64);
  const auto [dx, dy] = TileSides[downhillSide(slope)];
  const auto at = [&](int across, int downhill) {
    return std::pair{32 - dy * across + dx * downhill, 32 + dx * across + dy * downhill};
  };
  auto raise = [&](int across, int downhill) {
    const auto [x, y] = at(across, downhill);
    assert(level.apply(Elevation::Raised, x, y));
  };
  for (int y = -4; y <= -1; ++y) for (int x = -2; x <= 2; ++x)
    if (x != -2 || y != -4) raise(x, y);
  raise(0, 0);
  raise(2, 0);  // A sheer spur directly between the unit and its destination.
  const auto [lowX, lowY] = at(2, 2);
  const auto [highX, highY] = at(2, -2);
  assert(level.apply(PropKind{UnitKind::Spearman}, lowX, lowY));
  assert(level.apply(PropKind{BuildingKind::Keep}, 17, 19));
  assert(level.apply(PropKind{BuildingKind::Stronghold}, 49, 46));
  Engine game;
  if (slope == Elevation::SlopeSouth) {
    game.startLevel(level, LevelMode::Play);
    game.selectArmy();
    game.command(middle(highX), middle(highY));
    for (int tick = 0; tick < 120; ++tick) {
      game.update(.05);
      const auto& unit = game.units().front();
      assert(game.elevationAt(unit.x, unit.y) == Elevation::Ground);
    }
  }
  assert(level.apply(slope, 32, 32));
  game.startLevel(level, LevelMode::Play);
  assert(game.canCross(32, 32, 32 + dx, 32 + dy));
  assert(game.canCross(32, 32, 32 - dx, 32 - dy));
  assert(!game.canCross(32, 32, 32 - dy, 32 + dx));
  assert(!game.canCross(32, 32, 32 + dx - dy, 32 + dy + dx));
  assert(game.walkable(middle(32), middle(32)));
  assert(game.elevationLift(middle(32), middle(32)) == HillRise * .5);
  for (const auto [x, y] : {at(0, -1), at(0, 0), at(0, 1)}) {
    const double worldX = middle(x), worldY = middle(y);
    assert(std::abs(game.pickSurface(worldX, game.surfaceY(worldX, worldY)) - worldY) < .01);
  }
  if (slope == Elevation::SlopeSouth) {
    game.reveal(middle(32), middle(32), 8);
    assert(game.canPlace(BuildingKind::Cottage, 33 * TileSize, 29 * TileSize));
    assert(!game.canPlace(BuildingKind::Cottage, 34 * TileSize, 32 * TileSize));
    assert(!game.canPlace(BuildingKind::Cottage, 33 * TileSize, 34 * TileSize));
  }
  game.selectArmy();
  auto march = [&](int goalX, int goalY, Elevation arrival) {
    game.command(middle(goalX), middle(goalY));
    bool crossedSlope = false;
    int lastX = static_cast<int>(game.units().front().x / TileSize);
    int lastY = static_cast<int>(game.units().front().y / TileSize);
    for (int tick = 0; tick < 240; ++tick) {
      game.update(.05);
      const auto& unit = game.units().front();
      const int x = static_cast<int>(unit.x / TileSize), y = static_cast<int>(unit.y / TileSize);
      assert(game.canCross(lastX, lastY, x, y));
      lastX = x;
      lastY = y;
      crossedSlope |= (x == 32 && y == 32);
      if (unit.order == UnitOrder::Idle) {
        assert(crossedSlope && x == goalX && y == goalY);
        assert(game.elevationAt(unit.x, unit.y) == arrival);
        return;
      }
    }
    assert(false && "The unit must route through the slope and reach its order");
  };
  march(highX, highY, Elevation::Raised);
  march(lowX, lowY, Elevation::Ground);
}

void trainOnHighGround() {
  Level level(64);
  for (int y = 25; y <= 29; ++y) for (int x = 28; x <= 32; ++x)
    assert(level.apply(Elevation::Raised, x, y));
  assert(level.apply(PropKind{BuildingKind::Barracks}, 30, 29));
  assert(level.apply(PropKind{BuildingKind::Keep}, 17, 19));
  assert(level.apply(PropKind{BuildingKind::Stronghold}, 49, 46));
  Engine game;
  game.startLevel(level, LevelMode::Play);
  assert(game.recruit(UnitKind::Spearman));
  for (int tick = 0; tick < 140; ++tick) game.update(.05);
  assert(game.units().size() == 1);
  const auto& unit = game.units().front();
  assert(game.elevationAt(unit.x, unit.y) == Elevation::Raised);
}
}  // namespace

int main() {
  builtInHills();
  for (auto slope : {Elevation::SlopeNorth, Elevation::SlopeEast, Elevation::SlopeSouth, Elevation::SlopeWest})
    climbInDirection(slope);
  trainOnHighGround();
  std::cout << "Tile elevation and slope tests passed\n";
}