#include "radiant/hill_tiles.hpp"
#include "radiant/level.hpp"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

using namespace radiant;

namespace {
double center(int cell) { return (cell + .5) * TileSize; }

void generatedMaps() {
  for (const auto& game : {Engine(), Engine(56, 40, 7)}) {
    int summits = 0, faces = 0, openings = 0, highest = 0;
    for (int y = 3; y < game.height() - 3; ++y) for (int x = 3; x < game.width() - 3; ++x) {
      const auto& t = game.tile(x, y);
      if (!t.elevated()) continue;
      highest = std::max(highest, t.elevation);
      assert(t.dry() && game.walkable(center(x), center(y)));
      const auto& south = game.tile(x, y + 1);
      if (t.slope()) {
        ++openings;
        assert(hills::rim(game, x, y) == 0);
        const auto lower = [&](int nx, int ny) {
          const auto& n = game.tile(nx, ny);
          return n.dry() && n.elevation == t.elevation - 1;
        };
        assert(lower(x, y + 1) || lower(x, y - 1) || lower(x - 1, y) || lower(x + 1, y));
      } else {
        ++summits;
        if (t.elevation > south.elevation && t.cliffTo(south)) {
          ++faces;
          assert(hills::rim(game, x, y) & hills::South);
          assert(!game.canStep(x, y, x, y + 1));
          assert(south.terrain != Terrain::Cliff);  // a face doesn't consume the next tile
        }
      }
    }
    assert(summits > 20 && faces > 0 && openings > 0);
    if (game.width() == 264) assert(highest == MaxElevation);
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

void tieredStitching() {
  using namespace hills;
  Level level(48);
  assert(level.apply(Tool::Raise, 22, 23));
  assert(level.apply(Tool::Raise, 23, 23));
  assert(level.apply(Tool::Raise, 23, 23));
  for (int i = 0; i < 3; ++i) assert(level.apply(Tool::Raise, 24, 23));

  Engine game;
  game.startLevel(level, LevelMode::Edit);
  assert(lift(game.tile(22, 23)) == TileSize);
  assert(lift(game.tile(23, 23)) == 2 * TileSize);
  assert(lift(game.tile(24, 23)) == 3 * TileSize);
  assert(span(game, 24, 23).bottom - span(game, 24, 23).top == TileSize);

  // Only the higher terrace owns the rim between two different elevations.
  assert(!(rim(game, 22, 23) & East) && (rim(game, 23, 23) & West));
  assert(!(rim(game, 23, 23) & East) && (rim(game, 24, 23) & West));

  // Wall segments share a texture seam only when both columns contain that level.
  assert(faceHeight(game.tile(24, 23), game.tile(24, 24)) == 3 * TileSize);
  assert(faceEnds(game, 22, 23, 0) == West);
  assert(faceEnds(game, 23, 23, 0) == West);
  assert(faceEnds(game, 23, 23, 1) == 0);
  assert(faceEnds(game, 24, 23, 0) == (West | East));
  assert(faceEnds(game, 24, 23, 1) == East);
  assert(faceEnds(game, 24, 23, 2) == East);

  // Surface and cliff-face picking both work across a three-level rise.
  assert(unprojectY(game, center(24), center(23) - 3 * Lift) == center(23));
  assert(unprojectY(game, center(24), 23 * TileSize - 3 * Lift) == 23 * TileSize);
  assert(unprojectY(game, center(24), 22.5 * TileSize) == center(23));
}

void steppedTerraces() {
  Level level(48);
  for (int y = 18; y <= 24; ++y) for (int x = 18; x <= 24; ++x)
    assert(level.apply(Tool::Raise, x, y));
  for (int y = 20; y <= 22; ++y) for (int x = 20; x <= 22; ++x)
    assert(level.apply(Tool::Raise, x, y));
  assert(level.apply(Tool::Raise, 21, 21));
  assert(level.cell(19, 20).elevation == 1 && level.cell(20, 20).elevation == 2);
  assert(level.cell(21, 21).elevation == 3 && !level.apply(Tool::Raise, 21, 21));

  // The ramp's crest is level 2 and its lower edge joins the level-1 terrace.
  assert(level.apply(Tool::Slope, 20, 20));
  assert(level.cell(20, 20).slope() && level.cell(20, 20).elevation == 2);
  Engine game;
  game.startLevel(level, LevelMode::Edit);
  const double y = center(20);
  assert(hills::rim(game, 20, 20) == 0);
  assert(hills::span(game, 20, 20).bottom - hills::span(game, 20, 20).top == TileSize);
  assert(std::abs(hills::surfaceY(game, 20 * TileSize + .01, y) - (y - hills::Lift)) < .05);
  assert(std::abs(hills::surfaceY(game, 21 * TileSize - .01, y) - (y - 2 * hills::Lift)) < .05);
  assert(game.canStep(19, 20, 20, 20) && game.canStep(20, 20, 21, 20));
  assert(!game.canStep(19, 21, 20, 21));
  assert(!game.canStep(21, 21, 21, 20));
  assert(level.apply(Tool::Lower, 21, 21) && level.cell(21, 21).elevation == 2);
}

void persistedTerraces() {
  const auto directory = std::filesystem::temp_directory_path();
  const auto version3File = directory / "radiant-realms-terraces-v3.rrlevel";
  const auto version2File = directory / "radiant-realms-terraces-v2.rrlevel";
  const auto version1File = directory / "radiant-realms-terraces-v1.rrlevel";
  Level level(48);
  for (int y = 18; y <= 24; ++y) for (int x = 18; x <= 24; ++x)
    assert(level.apply(Tool::Raise, x, y));
  for (int y = 20; y <= 22; ++y) for (int x = 20; x <= 22; ++x)
    assert(level.apply(Tool::Raise, x, y));
  assert(level.apply(Tool::Slope, 20, 20));
  assert(level.apply(Tool::Raise, 21, 21));
  assert(level.save(version3File));
  const auto restored = Level::load(version3File);
  assert(restored && restored->cell(20, 20).elevation == 2 && restored->cell(20, 20).slope());
  assert(restored->cell(21, 21).elevation == 3);

  Level oldLevel(48);
  assert(oldLevel.apply(Tool::Raise, 24, 24));
  assert(oldLevel.apply(Tool::Slope, 24, 24));
  assert(oldLevel.save(version2File));
  std::ifstream saved(version2File);
  std::string data((std::istreambuf_iterator<char>(saved)), {});
  assert(data.rfind("RADIANT_LEVEL 4", 0) == 0);
  data.replace(0, std::string("RADIANT_LEVEL 4").size(), "RADIANT_LEVEL 2");
  std::replace(data.begin(), data.end(), 'a', 's');
  if (const auto tail = data.rfind("\n0 0 0\n"); tail != std::string::npos) data.resize(tail + 1);
  saved.close();
  std::ofstream(version2File, std::ios::trunc) << data;
  const auto restoredVersion2 = Level::load(version2File);
  assert(restoredVersion2 && restoredVersion2->cell(24, 24).elevation == 1 && restoredVersion2->cell(24, 24).slope());

  std::ifstream savedLevel(version3File);
  std::string savedData((std::istreambuf_iterator<char>(savedLevel)), {});
  savedLevel.close();
  const auto terrainStart = savedData.find('\n', savedData.find('\n') + 1) + 1;
  const auto terrainBytes = static_cast<std::size_t>(level.diameter() * (level.diameter() + 1));
  assert(terrainStart > 1 && terrainStart + terrainBytes <= savedData.size());
  std::ofstream(version1File) << "RADIANT_LEVEL 1\n48\n" << savedData.substr(terrainStart, terrainBytes)
                              << "1\n20 20 5 9 22\n0\n";
  const auto restoredVersion1 = Level::load(version1File);
  assert(restoredVersion1 && restoredVersion1->cell(22, 24).elevation == 1 && restoredVersion1->cell(22, 24).slope());
  assert(restoredVersion1->cell(20, 20).elevation == 1 && restoredVersion1->cell(22, 25).elevation == 0);
  std::filesystem::remove(version3File);
  std::filesystem::remove(version2File);
  std::filesystem::remove(version1File);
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
  tieredStitching();
  steppedTerraces();
  persistedTerraces();
  climb(0, 1);
  climb(0, -1);
  climb(-1, 0);
  climb(1, 0);
  placement();
  std::cout << "Tile elevation tests passed\n";
}
