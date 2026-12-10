#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace radiant {

constexpr int TileSize = 32;
enum class Terrain { Grass, Meadow, Dirt, Water, Hill, Cliff, Sand };
enum class Weather { Clear, Rain, Snow };
enum class NodeKind { Tree, Stone, Berry, Gold };
enum class Faction { Player, Enemy };
enum class UnitKind { Villager, Warden, Spearman, Raider };
enum class BuildingKind { Keep, Cottage, LumberCamp, Barracks, Watchtower, Stronghold };
enum class Resource { Wood, Stone, Food, Gold };

struct Tile { Terrain terrain{Terrain::Grass}; bool seen{false}; bool visible{false}; };
struct Node { NodeKind kind; double x{}, y{}; int amount{}; };
struct Unit {
  int id{}; UnitKind kind{UnitKind::Villager}; Faction faction{Faction::Player};
  double x{}, y{}, hp{}, maxHp{}; double targetX{}, targetY{}; int targetId{-1};
  double attackTimer{}, gatherTimer{}; bool selected{false};
};
struct Building {
  int id{}; BuildingKind kind{BuildingKind::Keep}; Faction faction{Faction::Player};
  double x{}, y{}, hp{}, maxHp{}, buildProgress{1.0}, timer{};
  int width{3}, height{3};
};
struct Resources { int wood{120}, stone{80}, food{100}, gold{35}; };

class Engine {
 public:
  Engine(int width = 56, int height = 40, std::uint32_t seed = 245);
  void update(double dt);
  bool place(BuildingKind kind, double x, double y);
  bool recruit(UnitKind kind);
  void selectAt(double x, double y, bool add = false);
  void command(double x, double y, bool attack = false);
  void selectArmy();
  void togglePause();
  void restart();

  int width() const { return width_; }
  int height() const { return height_; }
  const Tile& tile(int x, int y) const;
  const std::vector<Node>& nodes() const { return nodes_; }
  const std::vector<Unit>& units() const { return units_; }
  const std::vector<Building>& buildings() const { return buildings_; }
  const Resources& resources() const { return resources_; }
  int selectedCount() const;
  double elapsed() const { return elapsed_; }
  double seasonTimer() const { return seasonTimer_; }
  bool winter() const { return winter_; }
  Weather weather() const { return weather_; }
  bool paused() const { return paused_; }
  bool defeated() const { return defeated_; }
  bool won() const { return won_; }
  int wave() const { return wave_; }
  int keepId() const { return keepId_; }
  bool canPlace(BuildingKind kind, double x, double y) const;
  void reveal(double x, double y, int radius);

 private:
  int width_, height_, nextId_{1}, keepId_{-1};
  std::uint32_t seed_;
  std::vector<Tile> tiles_;
  std::vector<Node> nodes_;
  std::vector<Unit> units_;
  std::vector<Building> buildings_;
  Resources resources_;
  double elapsed_{}, seasonTimer_{180.0}, weatherTimer_{32.0}, raidTimer_{45.0}, passiveTimer_{};
  int wave_{}, kills_{};
  Weather weather_{Weather::Clear};
  bool winter_{false}, paused_{false}, defeated_{false}, won_{false};
  void generateWorld();
  void addBuilding(BuildingKind kind, Faction faction, double x, double y, double progress = 1.0);
  void addUnit(UnitKind kind, Faction faction, double x, double y);
  bool walkable(double x, double y) const;
  void updateUnits(double dt);
  void updateBuildings(double dt);
  void updateEconomy(double dt);
  void updateFog();
  void spawnRaid();
};

std::string name(BuildingKind kind);
std::string name(UnitKind kind);

}  // namespace radiant
