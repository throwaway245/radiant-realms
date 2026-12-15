// Emberwick Vale: the authored "Test Level" campaign map.
//
// The vale is built in two steps. generateTestLevelTerrain() paints the land,
// water, hills and natural resources; buildTestLevel() places the two sides and
// their opening companies. Both are only used when Engine was created for the
// default world (width == 0 && height == 0), so the procedural fixtures used by
// engine tools and unit tests are unaffected.

#include "radiant/engine.hpp"
#include "radiant/hill_tiles.hpp"
#include "frontier_layout.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <utility>
#include <vector>

namespace radiant {
namespace {
constexpr double kTile = TileSize;

inline double distance(double ax, double ay, double bx, double by) {
  return std::hypot(ax - bx, ay - by);
}
}  // namespace

void Engine::generateTestLevelTerrain() {
  const int cx = width_ / 2, cy = height_ / 2;  // 144, 112

  // 1. Base ground. Bridges and roads take precedence over corrupted soil and
  //    meadow so every crossing and settlement stays walkable.
  for (int y = 0; y < height_; ++y) for (int x = 0; x < width_; ++x) {
    auto& cell = tiles_[static_cast<size_t>(y * width_ + x)];
    if (frontier::outsideValley(x, y)) { cell.terrain = Terrain::Cliff; continue; }
    const double dx = x - cx + 0.5, dy = y - cy + 0.5;
    const double water = frontier::waterSignedDistance(dx, dy);
    if (frontier::onBridge(dx, dy)) cell.terrain = Terrain::Cobble;
    else if (water <= 0.0) cell.terrain = Terrain::Water;
    else if (frontier::inCobblePlaza(dx, dy)) cell.terrain = Terrain::Cobble;
    else if (frontier::roadDistance(dx, dy) <= 0.0) cell.terrain = Terrain::Dirt;
    else if (frontier::isCorrupted(dx, dy)) cell.terrain = Terrain::Corrupted;
    else if (water <= 1.55 && frontier::smoothValueNoise(dx * 0.23, dy * 0.23, 13u) > 0.28) cell.terrain = Terrain::Sand;
    else if (frontier::isMeadow(dx, dy)) cell.terrain = Terrain::Meadow;
    else cell.terrain = Terrain::Grass;
  }

  // 2. All six terraced hills and their ramps.
  for (const auto& hill : frontier::hillTemplates()) {
    int y = cy + hill.dy;
    for (const auto& row : hill.rows) {
      int x = cx + hill.dx;
      for (const char mark : row) {
        if (mark != '.' && x >= 3 && y >= 3 && x < width_ - 3 && y < height_ - 3) {
          auto& cell = tiles_[static_cast<size_t>(y * width_ + x)];
          if (cell.dry()) {
            if (mark >= '1' && mark <= '3') { cell.elevation = mark - '0'; cell.ramp = false; }
            else if (mark >= 'a' && mark <= 'c') { cell.elevation = (mark - 'a') + 1; cell.ramp = true; }
          }
        }
        ++x;
      }
      ++y;
    }
  }

  // 3. Grassy ramps wear to packed earth. Close any ramp that does not join a
  //    clean lower approach, so the cliff stitching stays consistent.
  for (int y = 3; y < height_ - 3; ++y) for (int x = 3; x < width_ - 3; ++x) {
    auto& cell = tiles_[static_cast<size_t>(y * width_ + x)];
    if (cell.slope() && cell.terrain == Terrain::Grass) cell.terrain = Terrain::Dirt;
  }
  for (int y = 3; y < height_ - 3; ++y) for (int x = 3; x < width_ - 3; ++x) {
    auto& cell = tiles_[static_cast<size_t>(y * width_ + x)];
    if (!cell.slope()) continue;
    const auto lowerDry = [&](int nx, int ny) {
      const auto& n = tile(nx, ny);
      return n.dry() && n.elevation == cell.elevation - 1;
    };
    const bool hasLower = lowerDry(x - 1, y) || lowerDry(x + 1, y) || lowerDry(x, y - 1) || lowerDry(x, y + 1);
    if (!hasLower || hills::rim(*this, x, y) != 0) cell.ramp = false;
  }

  // Places where wild flora and deposits may be seeded: dry, natural ground away
  // from roads, paved aprons, steep faces and map edges.
  auto openTile = [&](int tx, int ty) -> bool {
    if (tx < 4 || ty < 4 || tx >= width_ - 4 || ty >= height_ - 4) return false;
    const auto& c = tile(tx, ty);
    if (!c.dry() || c.slope()) return false;
    if (c.terrain == Terrain::Dirt || c.terrain == Terrain::Cobble || c.terrain == Terrain::Sand) return false;
    const double dx = tx - cx + 0.5, dy = ty - cy + 0.5;
    if (frontier::roadDistance(dx, dy) < 1.8) return false;
    if (frontier::inCobblePlaza(dx, dy)) return false;
    if (c.elevated() &&
        (c.cliffTo(tile(tx - 1, ty)) || c.cliffTo(tile(tx + 1, ty)) ||
         c.cliffTo(tile(tx, ty - 1)) || c.cliffTo(tile(tx, ty + 1)))) return false;
    return true;
  };
  // Hearts of the three hostile camps are kept clear of trees and shrubs.
  const auto nearEnemyHeart = [](double dx, double dy) -> bool {
    return ((dx + 39.5) * (dx + 39.5)) / 361.0 + ((dy + 63.0) * (dy + 63.0)) / 196.0 <= 1.0 ||
           ((dx + 72.0) * (dx + 72.0)) / 169.0 + ((dy + 68.0) * (dy + 68.0)) / 100.0 <= 1.0 ||
           ((dx - 46.0) * (dx - 46.0)) / 144.0 + ((dy + 60.0) * (dy + 60.0)) / 81.0 <= 1.0;
  };
  const auto nearNode = [&](double wx, double wy, double radius) {
    return std::any_of(nodes_.begin(), nodes_.end(), [&](const Node& n) {
      return distance(n.x, n.y, wx, wy) < radius;
    });
  };

  // 4. Starter woods beside Emberwick, so the village has timber within reach.
  auto addTree = [&](int tx, int ty, bool oak) {
    if (!openTile(tx, ty)) return;
    const double wx = (tx + .5) * kTile, wy = (ty + .5) * kTile;
    if (nearNode(wx, wy, kTile * 1.01)) return;
    nodes_.push_back({nextId_++, NodeKind::Tree, wx, wy, 180, oak});
  };
  for (auto [dx, dy] : std::initializer_list<std::pair<int, int>>{
           {58, 56}, {60, 54}, {62, 55}, {56, 61}, {58, 63}, {57, 66}, {59, 71}, {56, 73},
           {104, 52}, {107, 54}, {103, 48}, {106, 50}, {102, 45}}) {
    addTree(cx + dx, cy + dy, true);
  }

  // 5. Oak woodlands and fir belts. Dense timber hugs the valley rim; the
  //    corrupted north is sparse and the sunlit southern meadows stay airy.
  for (int y = 5; y < height_ - 5; y += 2) for (int x = 5; x < width_ - 5; x += 2) {
    const std::uint32_t h = frontier::coordHash(x, y, 101u);
    const int tx = x + static_cast<int>(h & 1u), ty = y + static_cast<int>((h >> 1) & 1u);
    if (!openTile(tx, ty)) continue;
    const double dx = tx - cx + 0.5, dy = ty - cy + 0.5;
    if (frontier::inVillageClearing(dx, dy) || nearEnemyHeart(dx, dy)) continue;
    const double rimDist = std::hypot(dx / 140.0, dy / 106.0);
    const double forestNoise = frontier::smoothValueNoise(dx * 0.095, dy * 0.095, 211u) * 0.65 +
                               frontier::smoothValueNoise(dx * 0.21, dy * 0.21, 307u) * 0.35;
    const bool borderWood = rimDist > 0.82;
    const bool corrupted = tile(tx, ty).terrain == Terrain::Corrupted;
    const bool meadow = tile(tx, ty).terrain == Terrain::Meadow;
    const double threshold = borderWood ? 0.42 : corrupted ? 0.80 : meadow ? 0.76 : 0.52;
    if (forestNoise < threshold) continue;
    const bool northern = dy < -10 || rimDist > 0.85;
    const bool oak = northern ? ((h >> 4) % 4u == 0u) : ((h >> 4) % 3u != 0u);
    const double wx = (tx + .5) * kTile, wy = (ty + .5) * kTile;
    if (nearNode(wx, wy, kTile * 0.9)) continue;
    nodes_.push_back({nextId_++, NodeKind::Tree, wx, wy, 180, oak});
  }
  // A lone oak on Silvermere's grassy islet.
  nodes_.push_back({nextId_++, NodeKind::Tree, (cx - 95.7) * kTile, (cy - 57.3) * kTile, 180, true});

  // 6. Berry orchards: two by the village, the rest in meadow glades across the vale.
  const int berryGroves[][2] = {
      {69, 57}, {103, 57}, {44, 62}, {20, -40}, {-16, 60}, {-50, 28},
      {-66, 12}, {10, 64}, {62, -34}, {-86, -14}, {30, -34}};
  const int berryOffsets[][2] = {{-2, -1}, {0, -2}, {2, -1}, {-2, 1}, {0, 1}, {2, 1}, {-1, 3}, {1, 3}};
  for (const auto& grove : berryGroves) for (const auto& off : berryOffsets) {
    const int bx = cx + grove[0] + off[0], by = cy + grove[1] + off[1];
    if (!openTile(bx, by) || tile(bx, by).terrain == Terrain::Corrupted) continue;
    const double wx = (bx + .5) * kTile, wy = (by + .5) * kTile;
    // Clear overlapping saplings so the orchard reads as bright, open meadow.
    nodes_.erase(std::remove_if(nodes_.begin(), nodes_.end(), [&](const Node& n) {
      return n.kind == NodeKind::Tree && distance(n.x, n.y, wx, wy) < kTile * 1.4;
    }), nodes_.end());
    if (nearNode(wx, wy, kTile * 0.95)) continue;
    nodes_.push_back({nextId_++, NodeKind::Berry, wx, wy, 180, false});
  }

  // 7. Stone and gold. Starters ring Emberwick; rich veins crown the hills and
  //    wait in the northern corrupted ground as spoils for a bold company.
  auto addMineral = [&](int dx, int dy, NodeKind kind, int amount) {
    const int tx = cx + dx, ty = cy + dy;
    if (!openTile(tx, ty)) return;
    const double wx = (tx + .5) * kTile, wy = (ty + .5) * kTile;
    nodes_.erase(std::remove_if(nodes_.begin(), nodes_.end(), [&](const Node& n) {
      return distance(n.x, n.y, wx, wy) < kTile * 1.4;
    }), nodes_.end());
    nodes_.push_back({nextId_++, kind, wx, wy, amount, false});
  };
  // Starter quarry and gold seam just south-west of Emberwick.
  for (auto [dx, dy] : std::initializer_list<std::pair<int, int>>{{70, 76}, {72, 78}, {68, 78}})
    addMineral(dx, dy, NodeKind::Stone, 260);
  for (auto [dx, dy] : std::initializer_list<std::pair<int, int>>{{62, 72}, {64, 74}})
    addMineral(dx, dy, NodeKind::Gold, 280);
  // Outlying stone deposits in the lowlands and on the hill terraces.
  for (auto [dx, dy] : std::initializer_list<std::pair<int, int>>{
           {14, -36}, {32, 42}, {-6, 36}, {-46, 12}, {-80, 6}, {34, -56}, {74, -44},
           {-61, 20}, {6, 28}, {-36, -10},
           {38, 73}, {39, 74}, {-50, -56}, {-27, -56}, {-14, -70}, {-13, -71},
           {-66, -74}, {36, -70}, {37, -69}, {-10, 24}, {-21, 26}, {-9, 31},
           {-11, -78}, {-11, -73}, {2, -79}, {2, -72}})
    addMineral(dx, dy, NodeKind::Stone, 300);
  // Highland gold veins.
  for (auto [dx, dy] : std::initializer_list<std::pair<int, int>>{
           {-8, -75}, {-7, -76}, {-3, -75}, {-2, -76},     // Highcrown Tor's L3 crown
           {43, 76}, {45, 77}, {47, 76}, {48, 77},         // Goldenspire Down L2
           {-46, -65}, {-45, -64}, {-34, -66},             // Dreadspire treasury
           {41, -65}, {42, -64}, {48, -65},                // Grimfen hoard
           {-72, -70}, {-68, -70},                         // Thornwatch seam
           {60, -44}, {8, -58}, {-92, 6}})                 // Wild northern veins
    addMineral(dx, dy, NodeKind::Gold, 320);

  // 8. Handcrafted and scattered set dressing (crates, jars, wagons, saplings,
  //    mushrooms and rocks). The village heart is kept tidy for the player.
  auto addDeco = [&](DecorationKind kind, double dx, double dy) {
    const int tx = static_cast<int>(std::floor(cx + dx)), ty = static_cast<int>(std::floor(cy + dy));
    if (tx < 4 || ty < 4 || tx >= width_ - 4 || ty >= height_ - 4) return;
    const auto& c = tile(tx, ty);
    if (!c.dry() || c.slope()) return;
    const double wx = (cx + dx) * kTile, wy = (cy + dy) * kTile;
    if (nearNode(wx, wy, kTile * 0.85)) return;
    decorations_.push_back({kind, wx, wy});
  };
  for (auto [dx, dy] : std::initializer_list<std::pair<double, double>>{
           {72.4, 64.6}, {53.4, 61.4}, {46.4, -52.6}, {-66.4, -61.6}, {-18.4, -47.6}, {99.6, 44.4}})
    addDeco(DecorationKind::Wagon, dx, dy);
  for (auto [dx, dy] : std::initializer_list<std::pair<double, double>>{
           {84.4, 58.6}, {88.6, 57.6}, {94.6, 58.6}, {74.6, 66.6}, {97.4, 48.6}, {79.4, 71.4},
           {84.4, 64.6}, {-73.4, -62.4}, {48.4, -56.6}, {38.6, -58.4}})
    addDeco(DecorationKind::Crate, dx, dy);
  for (auto [dx, dy] : std::initializer_list<std::pair<double, double>>{
           {84.6, 64.6}, {88.4, 64.2}, {92.6, 65.6}, {77.4, 63.4}, {90.4, 70.4},
           {70.4, 74.6}, {97.4, 62.4}, {-66.4, -59.4}, {45.4, -56.4}})
    addDeco(DecorationKind::Jar, dx, dy);
  for (auto [dx, dy] : std::initializer_list<std::pair<double, double>>{
           {82.2, 70.6}, {74.2, 62.6}, {90.2, 52.6}, {45.4, 46.4}, {-10.4, 56.4},
           {70.4, 44.4}, {24.4, 56.4}, {-80.4, 18.4}, {56.4, -24.6}, {-4.4, -34.4}})
    addDeco(DecorationKind::Sapling, dx, dy);
  for (int y = 6; y < height_ - 6; y += 3) for (int x = 6; x < width_ - 6; x += 3) {
    const std::uint32_t h = frontier::coordHash(x, y, 709u);
    const int tx = x + static_cast<int>(h % 3u), ty = y + static_cast<int>((h >> 2) % 3u);
    if (tx < 4 || ty < 4 || tx >= width_ - 4 || ty >= height_ - 4) continue;
    const auto& c = tile(tx, ty);
    if (!c.dry() || c.slope() || c.terrain == Terrain::Cobble) continue;
    const double dx = tx - cx + 0.5, dy = ty - cy + 0.5;
    if (frontier::inVillageClearing(dx, dy) || nearEnemyHeart(dx, dy)) continue;
    if (frontier::roadDistance(dx, dy) < 1.2) continue;
    const double wx = (tx + .5) * kTile, wy = (ty + .5) * kTile;
    if (nearNode(wx, wy, kTile * 0.7)) continue;
    const bool nearWater = frontier::waterSignedDistance(dx, dy) < 2.2;
    const bool onHill = c.elevated();
    const bool corrupted = c.terrain == Terrain::Corrupted;
    const unsigned roll = (h >> 5) % 29u;
    if (nearWater && roll < 4u) addDeco(DecorationKind::Rock, dx, dy);
    else if (onHill && roll < 3u) addDeco(DecorationKind::Rock, dx, dy);
    else if (corrupted && roll < 3u) addDeco((h & 1u) ? DecorationKind::Rock : DecorationKind::Mushroom, dx, dy);
    else if (c.terrain == Terrain::Grass && roll == 0u) addDeco(DecorationKind::Mushroom, dx, dy);
    else if ((c.terrain == Terrain::Grass || c.terrain == Terrain::Meadow) && roll == 1u) addDeco(DecorationKind::Sapling, dx, dy);
    else if (c.terrain == Terrain::Sand && roll < 3u) addDeco(DecorationKind::Rock, dx, dy);
  }
}

void Engine::buildTestLevel() {
  width_ = originalWidth_;
  height_ = originalHeight_;
  authored_ = false;
  resetState();
  generateWorld();

  const auto px = [](double dx) { return (frontier::CenterX + dx) * kTile; };
  const auto py = [](double dy) { return (frontier::CenterY + dy) * kTile; };
  const auto addBuildingAt = [&](BuildingKind kind, Faction faction, double dx, double dy) {
    addBuilding(kind, faction, px(dx), py(dy));
  };

  // --- Emberwick: a small south-eastern village, not a fortress. Six buildings
  //     around a cobbled green: hall, militia yard, timber yard, windmill and
  //     two cottages. No walls, towers, sanctum or war machine.
  addBuildingAt(BuildingKind::Keep, Faction::Player, frontier::VillageX, frontier::VillageY);
  {
    const Building& hall = buildings_.back();
    keepId_ = hall.id;
    homeX_ = hall.x;
    homeY_ = hall.y;
    selectedBuildingId_ = keepId_;
  }
  addBuildingAt(BuildingKind::Barracks, Faction::Player, 76.5, 56.0);
  buildings_.back().rallyX = px(82.5);
  buildings_.back().rallyY = py(58.5);
  addBuildingAt(BuildingKind::LumberCamp, Faction::Player, 95.0, 51.0);
  addBuildingAt(BuildingKind::Windmill, Faction::Player, 96.0, 63.0);
  addBuildingAt(BuildingKind::Cottage, Faction::Player, 79.0, 67.0);
  addBuildingAt(BuildingKind::Cottage, Faction::Player, 93.0, 68.0);

  // --- The villagers and the village's first defenders.
  auto addVillager = [&](WorkerRole role, double dx, double dy) {
    addUnit(UnitKind::Villager, Faction::Player, px(dx), py(dy));
    units_.back().role = role;
    ++workerRoles_[static_cast<size_t>(role)];
  };
  addVillager(WorkerRole::Wood, 91.5, 53.5);
  addVillager(WorkerRole::Wood, 92.5, 55.5);
  addVillager(WorkerRole::Food, 70.5, 58.5);
  addVillager(WorkerRole::Food, 73.5, 58.5);
  addVillager(WorkerRole::Stone, 69.5, 74.5);
  addVillager(WorkerRole::Build, 82.5, 57.5);
  // The Warden keeps watch at the hall steps, on the village green's centre line.
  addUnit(UnitKind::Warden, Faction::Player, px(86.5), py(65.5));
  addUnit(UnitKind::Spearman, Faction::Player, px(89.5), py(66.5));
  addUnit(UnitKind::Spearman, Faction::Player, px(91.5), py(66.5));
  addUnit(UnitKind::Archer, Faction::Player, px(82.5), py(60.5));

  // --- The Dreadspire and its outlying war-camps in the north and west. Their
  //     numbers are fixed: on this level the horde mans its walls and sends no
  //     raid waves or reinforcements. (Nine holdings; twenty guards.)
  // Dreadspire Mound: stronghold on the L2 crown, huts and towers on the L1 terrace.
  addBuildingAt(BuildingKind::Stronghold, Faction::Enemy, -39.5, -63.5);
  addBuildingAt(BuildingKind::EnemyHut, Faction::Enemy, -32.0, -57.0);
  addBuildingAt(BuildingKind::EnemyHut, Faction::Enemy, -48.0, -57.0);
  addBuildingAt(BuildingKind::EnemyTower, Faction::Enemy, -46.0, -54.0);
  addBuildingAt(BuildingKind::EnemyTower, Faction::Enemy, -32.0, -54.0);
  // Thornwatch Ridge (far north-west), across Westmere Bridge.
  addBuildingAt(BuildingKind::EnemyHut, Faction::Enemy, -75.0, -68.0);
  addBuildingAt(BuildingKind::EnemyTower, Faction::Enemy, -68.0, -67.0);
  // Grimfen Barrow (north-east), across Ember Bridge.
  addBuildingAt(BuildingKind::EnemyHut, Faction::Enemy, 49.0, -59.0);
  addBuildingAt(BuildingKind::EnemyTower, Faction::Enemy, 42.0, -68.0);

  for (const auto& b : buildings_) {
    if (b.faction != Faction::Enemy) continue;
    const double below = b.y + b.height * kTile * 0.5;
    if (b.kind == BuildingKind::Stronghold) {
      addUnit(UnitKind::OrcBrute, Faction::Enemy, b.x - 48, below + 24, &b);
      addUnit(UnitKind::OrcBrute, Faction::Enemy, b.x + 48, below + 24, &b);
      addUnit(UnitKind::ShadowArcher, Faction::Enemy, b.x, below + 38, &b);
      addUnit(UnitKind::ShadowArcher, Faction::Enemy, b.x - 28, below + 42, &b);
    } else if (b.kind == BuildingKind::EnemyHut) {
      addUnit(UnitKind::Raider, Faction::Enemy, b.x - 26, below + 20, &b);
      addUnit(UnitKind::Raider, Faction::Enemy, b.x + 26, below + 20, &b);
      addUnit(UnitKind::OrcBrute, Faction::Enemy, b.x, below + 32, &b);
    } else if (b.kind == BuildingKind::EnemyTower) {
      addUnit(UnitKind::ShadowArcher, Faction::Enemy, b.x, below + 22, &b);
    }
  }

  // Remove any wild deposit or decoration that ended up inside a footprint.
  const auto overlapsBuilding = [&](double x, double y, double pad) {
    for (const auto& b : buildings_) {
      if (std::abs(x - b.x) < b.width * kTile * 0.5 + pad &&
          std::abs(y - b.y) < b.height * kTile * 0.5 + pad) return true;
    }
    return false;
  };
  nodes_.erase(std::remove_if(nodes_.begin(), nodes_.end(), [&](const Node& n) {
    return overlapsBuilding(n.x, n.y, 22);
  }), nodes_.end());
  decorations_.erase(std::remove_if(decorations_.begin(), decorations_.end(), [&](const Decoration& d) {
    return overlapsBuilding(d.x, d.y, 14);
  }), decorations_.end());

  updateFog();
}

}  // namespace radiant
