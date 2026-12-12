#include "radiant/level.hpp"
#include "radiant/user_paths.hpp"

#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>

using namespace radiant;

int main(int argc, char** argv) {
  // A new level is a grass circle inside a square tile map.
  Level level;
  level.reset(40);
  assert(level.diameter == 40 && level.terrain.size() == 1600 && level.props.empty() && level.name == "Untitled Realm");
  for (int y = 0; y < 40; ++y) for (int x = 0; x < 40; ++x) {
    const Terrain t = level.terrainAt(x, y);
    assert((t != Terrain::Void) == level.inside(x, y));
    assert(t == Terrain::Void || t == Terrain::Grass || t == Terrain::Meadow);
  }
  assert(level.inside(20, 20) && level.inside(20, 0) && level.inside(0, 20));
  assert(!level.inside(0, 0) && !level.inside(39, 39) && !level.inside(-1, 20));
  assert(level.terrainAt(-1, 5) == Terrain::Void && level.terrainAt(40, 5) == Terrain::Void);
  assert(levelSlug("Azure Ford!") == "azure-ford" && levelSlug("---") == "level");

  // Terrain brush: the circle, buildings and cliff faces are respected; undo/redo.
  LevelEditor editor(level);
  editor.setBrush(2);
  assert(editor.paintTerrain(20, 20, Terrain::Water));
  assert(editor.level().terrainAt(20, 20) == Terrain::Water && editor.level().terrainAt(21, 21) == Terrain::Water);  // brush 2 paints 3x3
  assert(editor.level().terrainAt(23, 23) != Terrain::Water);
  assert(editor.paintTerrain(3, 20, Terrain::Meadow));
  for (int y = 0; y < 40; ++y) for (int x = 0; x < 40; ++x)
    if (editor.level().terrainAt(x, y) == Terrain::Meadow && (x < 6 || y < 18)) assert(editor.level().inside(x, y));
  assert(editor.paintTerrain(20, 20, Terrain::Void));
  assert(editor.level().terrainAt(20, 20) == Terrain::Void && editor.level().terrainAt(21, 21) == Terrain::Void);
  assert(editor.undo() && editor.level().terrainAt(20, 20) == Terrain::Water);
  assert(editor.redo() && editor.level().terrainAt(20, 20) == Terrain::Void);
  assert(!editor.redo() && editor.undo() && editor.undo() && editor.undo() && editor.level().terrainAt(20, 20) != Terrain::Water);
  assert(!editor.undo());
  assert(!editor.paintTerrain(20, 20, Terrain::Hill));  // hills are raised, never painted

  // Hills: a plateau gets the engine's four-row cliff face and one walkable stair.
  LevelEditor hills(level);
  hills.setBrush(2);
  assert(!hills.raiseHill(1, 1));
  assert(hills.raiseHill(20, 24));
  for (int y = 23; y <= 25; ++y) for (int x = 19; x <= 21; ++x) assert(hills.level().terrainAt(x, y) == Terrain::Hill);
  for (int x = 19; x <= 21; ++x) {
    for (int k = 1; k <= 4; ++k) {
      const Terrain t = hills.level().terrainAt(x, 25 + k);
      assert(t == (x == 20 ? Terrain::Ramp : Terrain::Cliff));
    }
    assert(hills.level().terrainAt(x, 30) == Terrain::Grass || hills.level().terrainAt(x, 30) == Terrain::Meadow);
  }
  hills.setBrush(1);
  assert(!hills.raiseHill(20, 24));  // hilltops are not raised again
  assert(hills.toggleRamp(19, 27));
  for (int k = 0; k < 4; ++k) assert(hills.level().terrainAt(19, 26 + k) == Terrain::Ramp);
  assert(hills.toggleRamp(19, 27));
  for (int k = 0; k < 4; ++k) assert(hills.level().terrainAt(19, 26 + k) == Terrain::Cliff);
  assert(!hills.toggleRamp(5, 5));
  hills.setBrush(1);
  assert(!hills.paintTerrain(19, 27, Terrain::Sand));  // cliff faces are never painted
  assert(hills.level().terrainAt(19, 27) == Terrain::Cliff);
  assert(hills.lower(20, 23));  // removing the top row keeps the rest of the plateau
  assert(hills.level().terrainAt(20, 23) != Terrain::Hill && hills.level().terrainAt(20, 24) == Terrain::Hill);
  assert(hills.lower(20, 25));
  for (int k = 1; k <= 4; ++k) assert(hills.level().terrainAt(20, 25 + k) != Terrain::Cliff && hills.level().terrainAt(20, 25 + k) != Terrain::Ramp);
  assert(hills.paintTerrain(19, 25, Terrain::Dirt));  // painting a hilltop lowers it with its face
  assert(hills.level().terrainAt(19, 25) == Terrain::Dirt && hills.level().terrainAt(19, 24) == Terrain::Hill);
  for (int k = 1; k <= 4; ++k) assert(hills.level().terrainAt(19, 25 + k) != Terrain::Cliff && hills.level().terrainAt(19, 25 + k) != Terrain::Ramp);
  assert(hills.undo() && hills.level().terrainAt(19, 25) == Terrain::Hill && hills.level().terrainAt(19, 26) == Terrain::Cliff);

  // Props: one per tile, never on water or in the void.
  assert(hills.paintTerrain(12, 12, Terrain::Water));
  assert(hills.placeProp(PropKind::Oak, 10, 10) && !hills.placeProp(PropKind::Fir, 10, 10));
  assert(!hills.placeProp(PropKind::Sapling, 12, 12) && !hills.placeProp(PropKind::Crate, 39, 39));
  assert(hills.placeProp(PropKind::Crate, 11, 10) && hills.level().props.size() == 2);
  assert(hills.level().props[0].x == 10.5 * TileSize && name(PropKind::Oak) == std::string("Oak Tree"));

  // Buildings snap to tiles, need open ground and never overlap; one Keep per level.
  assert(!hills.hasKeep());
  double bx = 0, by = 0;
  assert(hills.buildingSite(BuildingKind::Keep, 20, 33, bx, by));
  assert(bx == 20.5 * TileSize && by == 33.5 * TileSize);
  assert(hills.placeBuilding(BuildingKind::Keep, 20, 33) && hills.hasKeep());
  assert(hills.level().buildings.back().faction == Faction::Player);
  assert(!hills.placeBuilding(BuildingKind::Keep, 26, 33));
  assert(!hills.placeBuilding(BuildingKind::Cottage, 20, 33));
  assert(!hills.placeBuilding(BuildingKind::Cottage, 10, 10));  // the oak stands on the site
  assert(!hills.placeBuilding(BuildingKind::Cottage, 12, 12));  // water
  assert(hills.placeBuilding(BuildingKind::Cottage, 14, 14));
  assert(hills.placeBuilding(BuildingKind::Stronghold, 6, 30) && hills.level().buildings.back().faction == Faction::Enemy);
  assert(!hills.paintTerrain(14, 14, Terrain::Water));  // ground under buildings stays
  assert(hills.level().terrainAt(14, 14) != Terrain::Water);

  // Troops: continuous positions on walkable ground, outside building footprints.
  assert(hills.placeTroop(UnitKind::Villager, 14.5 * TileSize, 16.5 * TileSize));
  assert(!hills.placeTroop(UnitKind::Villager, 14.5 * TileSize, 14.5 * TileSize));
  assert(!hills.placeTroop(UnitKind::Villager, 12.5 * TileSize, 12.5 * TileSize));
  assert(hills.placeTroop(UnitKind::Raider, 8.5 * TileSize, 8.5 * TileSize) && hills.level().troops.back().faction == Faction::Enemy);
  const auto troopsBefore = hills.level().troops.size();

  // Erase removes the topmost thing under the pointer, then hills.
  assert(hills.erase(14.5 * TileSize, 16.5 * TileSize) && hills.level().troops.size() == troopsBefore - 1);
  assert(hills.erase(10.5 * TileSize, 10.5 * TileSize) && hills.level().props.size() == 1);
  assert(hills.erase(20 * TileSize, 33 * TileSize) && !hills.hasKeep());
  assert(hills.level().buildings.size() == 2);
  assert(!hills.problems().empty());
  assert(hills.erase(38.5 * TileSize, 38.5 * TileSize) == false);
  assert(hills.undo() && hills.hasKeep() && hills.undo() && hills.level().props.size() == 2);

  // Level files round-trip; corrupt files are rejected.
  const std::string path = argc > 1 ? argv[1] : (std::filesystem::temp_directory_path() / "radiant-level-test.level").string();
  assert(hills.save(path));
  LevelEditor loaded;
  assert(loaded.load(path));
  assert(loaded.level().name == hills.level().name && loaded.level().diameter == 40);
  assert(loaded.level().terrain == hills.level().terrain && loaded.level().props.size() == 2 && loaded.level().buildings.size() == 3 && loaded.level().troops.size() == troopsBefore - 1);
  { std::ofstream bad(path); bad << "RADIANT_LEVEL 7\n"; }
  assert(!loaded.load(path));
  assert(levelDirectory().filename() == "levels");

  // Playing an authored level: the engine takes the tile map, entities and hill rules.
  Level play;
  play.reset(48);
  LevelEditor author(play);
  author.setBrush(3);
  assert(author.raiseHill(24, 20));
  assert(author.placeProp(PropKind::Oak, 10, 10) && author.placeProp(PropKind::Crate, 11, 10));
  assert(author.placeBuilding(BuildingKind::Keep, 24, 36) && author.placeBuilding(BuildingKind::Stronghold, 40, 10));
  assert(author.placeTroop(UnitKind::Villager, 24.5 * TileSize, 39.5 * TileSize));
  assert(author.placeTroop(UnitKind::OrcBrute, 40.5 * TileSize, 12.5 * TileSize));
  play = author.level();
  Engine game(56, 40, 7);
  assert(game.loadLevel(play, true));
  assert(game.width() == 48 && game.height() == 48 && game.authored() && game.tile(47, 47).seen);
  assert(game.nodes().size() == 1 && game.props().size() == 1 && game.buildings().size() == 2 && game.units().size() == 2);
  assert(game.keepId() >= 0 && game.buildings().front().width == 3 && game.buildings().front().height == 3);
  assert(game.tile(24, 20).terrain == Terrain::Hill && game.tile(24, 24).terrain == Terrain::Ramp && game.tile(25, 24).terrain == Terrain::Cliff);
  assert(!game.walkable(25.5 * TileSize, 23.5 * TileSize) && game.walkable(24.5 * TileSize, 23.5 * TileSize) && game.walkable(24.5 * TileSize, 20.5 * TileSize));
  assert(game.resources().wood == play.start.wood && game.resources().gold == play.start.gold);
  game.update(1.0 / 30);
  assert(game.elapsed() > 0);
  game.restart();
  assert(game.width() == 48 && game.authored() && game.buildings().size() == 2 && game.elapsed() == 0);
  game.resetRealm();
  assert(!game.authored() && game.width() == 56 && game.height() == 40 && game.tile(0, 0).terrain == Terrain::Cliff);

  // The Arc Lands world can be captured as a level and replayed from it.
  Engine realm;
  const Level copy = Level::fromEngine(realm);
  assert(copy.diameter == 128 && !copy.buildings.empty() && !copy.props.empty() && !copy.troops.empty());
  int cliffs = 0, hillsInCopy = 0;
  for (int y = 0; y < copy.diameter; ++y) for (int x = 0; x < copy.diameter; ++x) {
    cliffs += copy.terrainAt(x, y) == Terrain::Cliff; hillsInCopy += copy.terrainAt(x, y) == Terrain::Hill;
  }
  assert(hillsInCopy > 20 && cliffs > 0);
  Engine again(8, 8, 1);
  assert(again.loadLevel(copy));
  // Woods in the far corners of the rectangular realm fall outside the circle.
  assert(again.width() == 128 && again.height() == 128 && again.nodes().size() >= realm.nodes().size() * 9 / 10 && again.buildings().size() == realm.buildings().size());
  if (argc > 1) {
    LevelEditor writer(copy);
    assert(writer.save(argv[1] + std::string(".arclands")));
    std::cout << "wrote " << argv[1] << ".arclands\n";
  }
  std::cout << "Level editor tests passed. " << cliffs << " cliff tiles, " << hillsInCopy << " hilltops in the Arc Lands capture.\n";
  return 0;
}
