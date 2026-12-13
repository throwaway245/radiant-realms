#pragma once

#include "radiant/sound.hpp"

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace radiant {

constexpr int TileSize = 32;
enum class Terrain { Grass, Meadow, Dirt, Cobble, Water, Cliff, Sand, Corrupted, Void };
enum class Elevation { Ground = 0, Raised = 1, Slope = 2, Raised2 = 3, Slope2 = 4, Raised3 = 5, Slope3 = 6 };
constexpr int MaxHillHeight = 3;
inline int elevationHeight(Elevation e) {
  switch (e) {
    case Elevation::Ground: return 0;
    case Elevation::Raised:
    case Elevation::Slope: return 1;
    case Elevation::Raised2:
    case Elevation::Slope2: return 2;
    case Elevation::Raised3:
    case Elevation::Slope3: return 3;
  }
  return 0;
}
inline bool elevationIsSlope(Elevation e) {
  return e == Elevation::Slope || e == Elevation::Slope2 || e == Elevation::Slope3;
}
inline Elevation makeElevation(int height, bool slope) {
  if (height <= 0) return Elevation::Ground;
  if (height == 1) return slope ? Elevation::Slope : Elevation::Raised;
  if (height == 2) return slope ? Elevation::Slope2 : Elevation::Raised2;
  return slope ? Elevation::Slope3 : Elevation::Raised3;
}
enum class Weather { Clear, Rain, Snow };
enum class NodeKind { Tree, Stone, Berry, Gold };
enum class DecorationKind { Sapling, Mushroom, Rock, Crate, Jar, Wagon };
struct Decoration { DecorationKind kind; double x, y; };
enum class Faction { Player, Enemy };
enum class UnitKind { Villager, Warden, Spearman, Swordsman, Archer, Sunweaver, PrismPaladin, Raider, OrcBrute, ShadowArcher, DreadWarlord };
enum class BuildingKind { Keep, Cottage, LumberCamp, Quarry, Windmill, Barracks, ArcheryRange, Watchtower, Blacksmith, SunSanctum, StoneWall, Stronghold, EnemyHut, EnemyTower };
enum class Resource { Wood, Stone, Food, Gold };
enum class WorkerRole { Auto, Wood, Stone, Gold, Food, Build };
enum class ArmyStance { Defend, Hold, Aggressive };
enum class UnitOrder { Idle, Move, Gather, Build, Attack };
enum class Technology { Archery, WatchtowerBlueprint, BlacksmithBlueprint, KnightTraining, SanctumBlueprint, TemperedBlades, PlateArmor, ForesterAxes, PrismaticRites };
enum class Relic { VanguardBanner, SunfeatherQuiver, GoldenHarvest, Hearthstone, LionheartCrest, ArclandsConduit, RadiantPrism };

// A slope belongs to the upper footprint at its own height, but opens its
// exposed edges to the level directly below (height - 1).
struct Cell {
  Terrain terrain{Terrain::Grass};
  Elevation elevation{Elevation::Ground};
  int height() const { return elevationHeight(elevation); }
  bool elevated() const { return elevation != Elevation::Ground; }
  bool slope() const { return elevationIsSlope(elevation); }
  bool dry() const { return terrain != Terrain::Void && terrain != Terrain::Cliff && terrain != Terrain::Water; }
  bool passable(bool winter) const { return dry() || (winter && terrain == Terrain::Water); }
  bool cliffTo(const Cell& other) const {
    const int h1 = height(), h2 = other.height();
    if (h1 == h2) return false;
    const int high = h1 > h2 ? h1 : h2;
    const int low = h1 > h2 ? h2 : h1;
    if (high - low > 1) return true;
    // A difference of exactly one level needs a ramp on the high side.
    const bool highIsSlope = (h1 > h2) ? slope() : other.slope();
    return !highIsSlope;
  }
};
struct Tile : Cell { bool seen{false}; bool visible{false}; };
// Nodes carry a stable id so the renderer can depth-sort them alongside
// buildings and units without rescanning the list.
struct Node { int id{}; NodeKind kind; double x{}, y{}; int amount{}; bool oak{}; };
struct Unit {
  int id{}; UnitKind kind{UnitKind::Villager}; Faction faction{Faction::Player};
  double x{}, y{}, hp{}, maxHp{}, damage{}, armor{}, speed{}, range{};
  double targetX{}, targetY{}; int targetId{-1};
  double attackTimer{}, gatherTimer{}, abilityTimer{}, carry{}, pathGoalX{}, pathGoalY{}, gatherX{}, gatherY{};
  NodeKind carryKind{NodeKind::Tree};
  std::vector<std::pair<double,double>> path;
  size_t pathIndex{};
  double pathRetry{};
  WorkerRole role{WorkerRole::Auto}; ArmyStance stance{ArmyStance::Defend}; UnitOrder order{UnitOrder::Idle};
  bool selected{false}, ranged{false}, attackMove{false}, gatherTargetSet{false};
};
struct TrainingOrder { UnitKind kind; double remaining; };
struct Projectile { int targetId{-1}; int sourceId{-1}; Faction faction{Faction::Player}; UnitKind kind{UnitKind::Archer}; double x{}, y{}, targetX{}, targetY{}, speed{340}, damage{}, splash{}, heal{}; };
struct Particle { double x{}, y{}, z{}, vx{}, vy{}, vz{}, life{}, maxLife{}, gravity{190}, size{3}; std::string color; };
struct FloatingText { double x{}, y{}, life{1}, maxLife{1}; std::string text, color; };
enum class GroundEffectKind { SolarFlare, MoveRing, AttackRing };
struct GroundEffect { GroundEffectKind kind{GroundEffectKind::MoveRing}; double x{}, y{}, radius{}, life{}, maxLife{}; std::string color; };
struct Building {
  int id{}; BuildingKind kind{BuildingKind::Keep}; Faction faction{Faction::Player};
  double x{}, y{}, hp{}, maxHp{}, buildProgress{1.0}, timer{}, attackTimer{}, rallyX{}, rallyY{};
  int width{3}, height{3}, tier{1};
  bool rallySet{false};
  std::vector<TrainingOrder> queue;
};
struct Resources { int wood{120}, stone{80}, food{100}, gold{35}; };
struct RelicDef { Relic id; const char* title; const char* text; };

class Level;
enum class LevelMode { Edit, Play };

class Engine {
 public:
  // The default game is the authored Arc Lands map; explicit dimensions are useful for engine tools.
  Engine(int width = 0, int height = 0, std::uint32_t seed = 245);
  void update(double dt);
  bool place(BuildingKind kind, double x, double y);
  bool recruit(UnitKind kind);
  bool queueTraining(int buildingId, UnitKind kind);
  bool research(Technology technology);
  bool upgradeKeep();
  void assignWorkerRole(WorkerRole role, int delta);
  void adjustWorkerRole(WorkerRole role, int delta);
  void setArmyStance(ArmyStance stance);
  bool solarFlare(double x, double y);
  void callWaveEarly();
  void chooseRelic(Relic relic);
  void selectAt(double x, double y, bool add = false, bool selectSameKind = false);
  void selectRectangle(double x1, double y1, double x2, double y2, bool add = false);
  void command(double x, double y, bool attack = false, bool forceMove = false);
  bool canSetRallyPoint(int buildingId) const;
  bool setRallyPoint(int buildingId, double x, double y);
  void selectArmy();
  void clearSelection();
  void togglePause();
  void toggleSpeed();
  void restart();
  void startLevel(const Level& level, LevelMode mode);
  bool authored() const { return authored_; }
  bool save(const std::string& path) const;
  bool load(const std::string& path);

  int width() const { return width_; }
  int height() const { return height_; }
  const Tile& tile(int x, int y) const;
  const Tile& tileAt(double x, double y) const;
  const std::vector<Node>& nodes() const { return nodes_; }
  const std::vector<Decoration>& decorations() const { return decorations_; }
  const std::vector<Unit>& units() const { return units_; }
  const std::vector<Building>& buildings() const { return buildings_; }
  const std::vector<Projectile>& projectiles() const { return projectiles_; }
  const std::vector<Particle>& particles() const { return particles_; }
  const std::vector<FloatingText>& floatingTexts() const { return floatingTexts_; }
  const std::vector<GroundEffect>& groundEffects() const { return groundEffects_; }
  const Resources& resources() const { return resources_; }
  int selectedCount() const;
  double elapsed() const { return elapsed_; }
  double seasonTimer() const { return seasonTimer_; }
  bool winter() const { return winter_; }
  Weather weather() const { return weather_; }
  bool paused() const { return paused_; }
  int speed() const { return speed_; }
  bool defeated() const { return defeated_; }
  bool won() const { return won_; }
  int wave() const { return wave_; }
  int keepId() const { return keepId_; }
  int selectedBuildingId() const { return selectedBuildingId_; }
  const Node* selectedNode() const { return selectedNodeIndex_>=0&&selectedNodeIndex_<static_cast<int>(nodes_.size())?&nodes_[static_cast<size_t>(selectedNodeIndex_)]:nullptr; }
  int kills() const { return kills_; }
  int campsRazed() const { return campsRazed_; }
  int trainedSoldiers() const { return trainedSoldiers_; }
  bool builtLumberCamp() const { return builtLumberCamp_; }
  double heroReviveTimer() const { return heroReviveTimer_; }
  int keepTier() const { return keepTier_; }
  int population() const;
  int populationCap() const;
  int waveNumber() const { return wave_; }
  double waveTimer() const { return raidTimer_; }
  double heroCooldown() const;
  int enemyBuildingsRemaining() const;
  bool researched(Technology technology) const;
  bool relicChoicePending() const { return relicChoicePending_; }
  const std::vector<Relic>& relicChoices() const { return relicChoices_; }
  const std::vector<Relic>& relics() const { return relics_; }
  bool hasRelic(Relic relic) const;
  const std::string& banner() const { return banner_; }
  bool canPlace(BuildingKind kind, double x, double y) const;
  bool isBuildingUnlocked(BuildingKind kind) const;
  bool canAfford(BuildingKind kind) const;
  bool walkable(double x, double y) const;
  bool canStep(int x, int y, int nx, int ny) const;
  void reveal(double x, double y, int radius);

 private:
  int width_, height_, nextId_{1}, keepId_{-1}, selectedBuildingId_{-1}, selectedNodeIndex_{-1}, keepTier_{1};
  const int originalWidth_, originalHeight_;
  bool defaultWorld_{}, authored_{};
  double homeX_{}, homeY_{};
  std::string banner_;
  std::uint32_t seed_, weatherSeed_{};
  std::vector<Tile> tiles_;
  // Reused by the single-threaded A* search so path requests do not allocate
  // and initialize several map-sized buffers for every moving unit.
  std::vector<unsigned char> navBlocked_, pathClosed_;
  std::vector<double> pathCost_;
  std::vector<int> pathParent_, pathReverse_;
  std::vector<std::pair<double,int>> pathOpen_;
  std::vector<Node> nodes_;
  std::vector<Decoration> decorations_;
  std::vector<Unit> units_;
  std::vector<Building> buildings_;
  std::vector<Projectile> projectiles_;
  std::vector<Particle> particles_;
  std::vector<FloatingText> floatingTexts_;
  std::vector<GroundEffect> groundEffects_;
  std::uint32_t effectSequence_{};
  Resources resources_;
  double elapsed_{}, seasonTimer_{180.0}, weatherTimer_{32.0}, raidTimer_{45.0}, passiveTimer_{}, bannerTimer_{}, fogTimer_{};
  int wave_{}, kills_{}, campsRazed_{}, trainedSoldiers_{};
  bool builtLumberCamp_{};
  Weather weather_{Weather::Clear};
  std::vector<Technology> techs_;
  std::vector<Relic> relics_, relicChoices_;
  std::array<int, 6> workerRoles_{};
  bool relicChoicePending_{false};
  double heroReviveTimer_{};
  SoundEngine sound_;
  ArmyStance stance_{ArmyStance::Defend};
  int speed_{1};
  bool winter_{false}, paused_{false}, defeated_{false}, won_{false};
  void resetState();
  void generateWorld();
  void addBuilding(BuildingKind kind, Faction faction, double x, double y, double progress = 1.0);
  bool unitSpace(double x, double y) const;
  std::optional<std::pair<double, double>> placementExit(const Unit& unit, double x, double y,
                                                         double halfW, double halfH) const;
  bool addUnit(UnitKind kind, Faction faction, double x, double y, const Building* source = nullptr);
  void updateUnits(double dt);
  void updateBuildings(double dt);
  void updateEconomy(double dt);
  void updateProjectiles(double dt);
  void updateEffects(double dt);
  void spawnBurst(double x, double y, const std::string& color, int count);
  void addFloatingText(double x, double y, std::string text, const std::string& color);
  void addGroundEffect(GroundEffectKind kind, double x, double y, double radius, const std::string& color, double life);
  void updateFog();
  double nextWeatherRandom();
  void spawnRaid();
  void move(Unit& unit, double x, double y, double dt);
  bool findPath(Unit& unit, double x, double y);
  void offerRelics();
  void showBanner(std::string text, double seconds = 4.5);
};

std::pair<int, int> buildingFootprint(BuildingKind kind);
std::string name(BuildingKind kind);
std::string name(UnitKind kind);
std::string relicName(Relic relic);

}  // namespace radiant
