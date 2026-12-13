#include "radiant/hill_tiles.hpp"
#include "radiant/level.hpp"

#include <cassert>
#include <cmath>
#include <iostream>

using namespace radiant;

namespace {
double center(int cell) { return (cell + .5) * TileSize; }

void generatedMaps() {
  for (const auto& game : {Engine(), Engine(56, 40, 7)}) {
    int summits = 0, faces = 0, openings = 0;
    for (int y = 3; y < game.height() - 3; ++y) for (int x = 3; x < game.width() - 3; ++x) {
      const auto& t = game.tile(x, y);
      if (!t.elevated()) continue;
      assert(t.dry() && game.walkable(center(x), center(y)));
      const auto& south = game.tile(x, y + 1);
      if (t.slope()) {
        ++openings;
        assert(hills::rim(game, x, y) == 0);
        assert(!south.elevated() || !game.tile(x, y - 1).elevated() ||
               !game.tile(x - 1, y).elevated() || !game.tile(x + 1, y).elevated());
      } else {
        ++summits;
        if (!south.elevated()) {
          ++faces;
          assert(hills::rim(game, x, y) & hills::South);
          assert(!game.canStep(x, y, x, y + 1));
          assert(south.terrain != Terrain::Cliff);  // a face doesn't consume the next tile
        }
      }
    }
    assert(summits > 20 && faces > 0 && openings > 0);
  }
}

void stitching() {
  using namespace hills;
  Engine game;
  Level level(48);
  assert(level.apply(Tool::Raise, 23, 23));
  game.startLevel(level, LevelMode::Edit);
  assert(rim(game, 23, 23) == (North | South | East | West));
  assert(faceEnds(game, 23, 23) == (West | East));
  for (int i = 1; i <= 3; ++i) {
    assert(level.apply(Tool::Raise, 23 + i, 23));
    assert(level.apply(Tool::Raise, 23, 23 + i));
  }
  game.startLevel(level, LevelMode::Edit);
  assert(rim(game, 23, 23) == (North | West | SE));
  assert(rim(game, 24, 23) == (North | South));
  assert(rim(game, 23, 24) == (East | West));
  assert(faceEnds(game, 24, 23) == West && faceEnds(game, 25, 23) == 0 && faceEnds(game, 26, 23) == East);
  assert(!game.canStep(23, 24, 24, 23));  // the two arms only meet at a corner here
  assert(level.apply(Tool::Slope, 25, 23));
  game.startLevel(level, LevelMode::Edit);
  assert(rim(game, 25, 23) == 0 && faceEnds(game, 24, 23) == (West | East));
  assert(game.canStep(25, 24, 25, 23) && game.canStep(25, 23, 25, 22));
  assert(surfaceY(game, center(23), center(23)) == center(23) - Lift);
  assert(unprojectY(game, center(23), center(23) - Lift) == center(23));
  assert(unprojectY(game, center(23), 23 * TileSize - Lift) == 23 * TileSize);
  assert(unprojectY(game, center(22), center(23)) == center(23));
}

Level settlement() {
  Level level(64);
  assert(level.apply(PropKind{BuildingKind::Keep}, 12, 12));
  assert(level.apply(PropKind{BuildingKind::EnemyTower}, 50, 47));
  for (int y = 27; y <= 33; ++y) for (int x = 27; x <= 33; ++x)
    assert(level.apply(Tool::Raise, x, y));
  return level;
}

void climb(int dx, int dy) {
  auto level = settlement();
  const int sx = 30 + 3 * dx, sy = 30 + 3 * dy;
  const int ux = 30 - 6 * dx, uy = 30 - 6 * dy;
  assert(level.apply(PropKind{UnitKind::Warden}, ux, uy));
  Engine game;
  game.startLevel(level, LevelMode::Play);
  game.selectArmy();
  game.command(center(30), center(30));
  for (int i = 0; i < 180; ++i) game.update(.05);
  assert(!game.tileAt(game.units()[0].x, game.units()[0].y).elevated());

  // The only entrance faces away from the unit. Both trips require a detour.
  assert(level.apply(Tool::Slope, sx, sy));
  game.startLevel(level, LevelMode::Play);
  for (int i = -2; i <= 2; ++i) {
    const double x = center(sx) + dx * i * TileSize / 4;
    const double y = center(sy) + dy * i * TileSize / 4;
    assert(hills::surfaceY(game, x, y) == y - (2 - i) * hills::Lift / 4);
  }
  game.selectArmy();
  game.toggleSpeed();
  const auto& unit = game.units().front();
  for (bool up : {true, false}) {
    const double goalX = center(up ? 30 : ux), goalY = center(up ? 30 : uy);
    game.command(goalX, goalY);
    bool crossed = false;
    for (int i = 0; i < 150 && unit.order == UnitOrder::Move; ++i) {
      const int x = int(unit.x / TileSize), y = int(unit.y / TileSize);
      game.update(.05);
      const int nx = int(unit.x / TileSize), ny = int(unit.y / TileSize);
      assert(game.canStep(x, y, nx, ny));
      assert(game.walkable(unit.x, unit.y));
      if (game.tile(x, y).elevated() != game.tile(nx, ny).elevated()) {
        assert(!crossed && (up ? nx : x) == sx && (up ? ny : y) == sy);
        crossed = true;
      }
    }
    assert(crossed && std::hypot(unit.x - goalX, unit.y - goalY) <= 12);
  }
}

void placement() {
  Level level = settlement();
  assert(level.apply(Tool::Slope, 27, 29));
  assert(level.apply(PropKind{BuildingKind::Barracks}, 31, 33));
  assert(level.apply(PropKind{UnitKind::Spearman}, 30, 30));
  Engine game;
  game.startLevel(level, LevelMode::Play);
  const auto& soldier = game.units().front();
  assert(game.tileAt(soldier.x, soldier.y).elevated() && game.tile(30, 22).visible);
  const double y = hills::surfaceY(game, soldier.x, soldier.y) - 12;
  game.selectRectangle(soldier.x - 1, y - 1, soldier.x + 1, y + 1);
  assert(game.selectedCount() == 1);
  assert(game.canPlace(BuildingKind::Cottage, 30 * TileSize, 29 * TileSize));
  assert(!game.canPlace(BuildingKind::Cottage, 27 * TileSize, 31 * TileSize)); // split
  assert(!game.canPlace(BuildingKind::Cottage, 28 * TileSize, 29 * TileSize)); // slope
  assert(game.canPlace(BuildingKind::Cottage, 26 * TileSize, 29 * TileSize));
  const auto& barracks = game.buildings().back();
  assert(game.tileAt(barracks.x, barracks.y).elevated());
  assert(game.queueTraining(barracks.id, UnitKind::Spearman));
  for (int i = 0; i < 130; ++i) game.update(.05);
  assert(game.units().size() == 2);
  assert(game.tileAt(game.units().back().x, game.units().back().y).elevated());

  auto edge = settlement();
  assert(edge.apply(PropKind{UnitKind::Villager}, 33, 29));
  game.startLevel(edge, LevelMode::Play);
  assert(game.place(BuildingKind::Cottage, 33 * TileSize, center(29)));
  const auto& worker = game.units().front();
  assert(game.tileAt(worker.x, worker.y).elevated() && game.walkable(worker.x, worker.y));
}
}  // namespace

int main() {
  generatedMaps();
  stitching();
  climb(0, 1);
  climb(0, -1);
  climb(-1, 0);
  climb(1, 0);
  placement();
  std::cout << "Tile elevation tests passed\n";
}
