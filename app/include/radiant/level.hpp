#pragma once

#include "radiant/engine.hpp"

#include <algorithm>
#include <string>
#include <vector>

namespace radiant {

// A level is a circular tile map plus everything standing on it. The level
// editor edits this document; Engine::loadLevel() turns it into a playable realm.
struct Level {
  struct Prop { PropKind kind{PropKind::Fir}; double x{}, y{}; };
  struct Structure { BuildingKind kind{BuildingKind::Keep}; Faction faction{Faction::Player}; double x{}, y{}; };
  struct Troop { UnitKind kind{UnitKind::Villager}; Faction faction{Faction::Player}; double x{}, y{}; };

  std::string name{"Untitled Realm"};
  int diameter{72};
  Resources start{240, 150, 220, 110};
  // diameter * diameter cells, row major. Void is the darkness outside the circle.
  std::vector<Terrain> terrain;
  std::vector<Prop> props;
  std::vector<Structure> buildings;
  std::vector<Troop> troops;

  // A blank realm: a grass circle dotted with light meadow clearings.
  void reset(int diameter);
  // Captures a generated realm (the Arc Lands world) as a starting point.
  static Level fromEngine(const Engine& engine);
  bool inside(int tx, int ty) const;
  Terrain terrainAt(int tx, int ty) const;
  void setTerrain(int tx, int ty, Terrain terrain);
};

// Building footprints in tiles, identical to the engine's own specification.
void footprint(BuildingKind kind, int& width, int& height);
Faction naturalFaction(BuildingKind kind);
Faction naturalFaction(UnitKind kind);
const char* name(PropKind kind);
// Trees, berries, stone and gold are gathered by villagers; everything else is decoration.
bool isResource(PropKind kind);
// File name stem for a level name, e.g. "Azure Ford" -> "azure-ford".
std::string levelSlug(const std::string& name);

class LevelEditor {
  public:
  enum class Tool : unsigned char { Terrain, Hills, Nature, Buildings, Troops, Erase };

  explicit LevelEditor(Level level = {});
  const Level& level() const { return level_; }
  void load(Level level);
  void setName(const std::string& name);
  bool dirty() const { return dirty_; }
  void markSaved() { dirty_ = false; }
  int brush() const { return brush_; }
  void setBrush(int tiles) { brush_ = std::clamp(tiles, 1, 3); }

  // A stroke groups several edits into one undo step: beginStroke(), any number
  // of edits, endStroke(). Every edit reports whether it changed the level.
  void beginStroke() { stroke_ = true; }
  void endStroke() { stroke_ = false; strokeSaved_ = false; }
  // Terrain brush. Hills are never painted: raiseHill() builds them with their
  // cliff face, and painting over a hilltop lowers it first.
  bool paintTerrain(int tx, int ty, Terrain terrain);
  // Raises the brush area into a plateau. Its southern edge gets the engine's
  // four-row cliff face with one walkable stair column in the brush centre.
  bool raiseHill(int tx, int ty);
  // Turns the clicked cliff column into a ramp, or back into a cliff.
  bool toggleRamp(int tx, int ty);
  bool lower(int tx, int ty);
  bool placeProp(PropKind kind, int tx, int ty);
  // Snap-to-tile building site; x/y receive the centre in world pixels.
  bool buildingSite(BuildingKind kind, int tx, int ty, double& x, double& y) const;
  bool placeBuilding(BuildingKind kind, int tx, int ty);
  bool placeTroop(UnitKind kind, double x, double y);
  // Removes the troop, building or prop under a world point, else lowers a hill.
  bool erase(double x, double y);

  bool undo();
  bool redo();
  bool canUndo() const { return !undo_.empty(); }
  bool canRedo() const { return !redo_.empty(); }

  bool hasKeep() const;
  // Human readable reasons the level is not ready, most important first.
  std::vector<std::string> problems() const;

  bool save(const std::string& path) const;
  bool load(const std::string& path);
  static std::vector<std::string> listLevels(const std::string& directory);

  private:
  bool coveredByBuilding(int tx, int ty) const;
  bool lowerTile(int tx, int ty);
  void removeAt(int tx, int ty);
  void removeFace(int tx, int ty);
  void checkpoint();
  // A call outside a stroke is one undo step by itself.
  bool beginOperation();
  void endOperation(bool outer);

  Level level_;
  int brush_{1};
  bool dirty_{}, stroke_{}, strokeSaved_{};
  std::vector<Level> undo_, redo_;
};

}  // namespace radiant
