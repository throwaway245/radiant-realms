#include "radiant/engine.hpp"

#include "radiant/hill_tiles.hpp"
#include "frontier_layout.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <initializer_list>
#include <utility>

namespace radiant {
namespace {

// Authored buildings are placed by the top-left tile of their footprint,
// relative to the map's centre tile. This keeps every footprint flush with the
// tile grid, including on hills and across terrain transitions.
struct Placement {
  BuildingKind kind;
  Faction faction;
  int x, y;
};

// Dawnmere: one tier-1 hall, three cottages and a windmill. No walls, towers or
// barracks: the player starts with a hamlet, not a fortress.
constexpr Placement DawnmereBuildings[] = {
    {BuildingKind::Keep, Faction::Player, 79, 47},
    {BuildingKind::Cottage, Faction::Player, 74, 49},
    {BuildingKind::Cottage, Faction::Player, 84, 50},
    {BuildingKind::Cottage, Faction::Player, 75, 54},
    {BuildingKind::Windmill, Faction::Player, 84, 54},
};

// Dreadspire Citadel: 5 structures on its two-tier blighted acropolis.
// Ravenmoor Watch: 3. Ironcrag Camp and Blightwood Outpost: 2 each.
constexpr Placement DreadCamps[] = {
    {BuildingKind::Stronghold, Faction::Enemy, -66, -58},
    {BuildingKind::EnemyHut, Faction::Enemy, -76, -62},
    {BuildingKind::EnemyHut, Faction::Enemy, -54, -47},
    {BuildingKind::EnemyTower, Faction::Enemy, -80, -53},
    {BuildingKind::EnemyTower, Faction::Enemy, -64, -45},
    {BuildingKind::EnemyHut, Faction::Enemy, 34, -68},
    {BuildingKind::EnemyHut, Faction::Enemy, 46, -62},
    {BuildingKind::EnemyTower, Faction::Enemy, 40, -56},
    {BuildingKind::EnemyHut, Faction::Enemy, -96, 4},
    {BuildingKind::EnemyTower, Faction::Enemy, -88, 8},
    {BuildingKind::EnemyHut, Faction::Enemy, -62, 44},
    {BuildingKind::EnemyTower, Faction::Enemy, -52, 50},
};

// Clearings kept free of trees around each camp. Coordinates are pixel-offset
// tile units from the map's centre.
struct Clearing {
  double x, y, rx, ry;
};

constexpr Clearing CampClearings[] = {
    {-64.5, -56.5, 21.0, 16.0},  // Dreadspire hill and its outworks
    {42.0, -63.0, 12.5, 10.0},   // Ravenmoor
    {-91.5, 7.0, 9.0, 8.0},      // Ironcrag
    {-56.0, 50.0, 9.0, 9.0},     // Blightwood
};

bool inCampClearing(double dx, double dy) {
  for (const auto& c : CampClearings) {
    const double nx = (dx - c.x) / c.rx, ny = (dy - c.y) / c.ry;
    if (nx * nx + ny * ny < 1.0) return true;
  }
  return false;
}

}  // namespace

void Engine::populateDawnmere() {
  const int cx = width_ / 2, cy = height_ / 2;
  const double t = TileSize;
  // Dawnmere's green is the home point used for starting camera placement.
  homeX_ = (cx + frontier::HomeDX) * t;
  homeY_ = (cy + frontier::HomeDY) * t;

  auto place = [&](const Placement& p) {
    const auto fp = buildingFootprint(p.kind);
    const double x = (cx + p.x + fp.first * 0.5) * t;
    const double y = (cy + p.y + fp.second * 0.5) * t;
    addBuilding(p.kind, p.faction, x, y);
    if (p.faction == Faction::Player && p.kind == BuildingKind::Keep) keepId_ = buildings_.back().id;
  };
  for (const auto& p : DawnmereBuildings) place(p);
  for (const auto& p : DreadCamps) place(p);
  selectedBuildingId_ = keepId_;

  // The whole population: four villagers (two wood, one food, one stone) and
  // the Warden. No spearmen, archers or garrison are issued at the start.
  struct Starter {
    UnitKind kind;
    WorkerRole role;
    double x, y;
  };
  constexpr Starter villagers[] = {
      {UnitKind::Villager, WorkerRole::Wood, -2.0, 1.6},
      {UnitKind::Villager, WorkerRole::Wood, 2.0, 2.3},
      {UnitKind::Villager, WorkerRole::Food, -0.8, 4.8},
      {UnitKind::Villager, WorkerRole::Stone, 1.6, 5.9},
  };
  for (const auto& v : villagers) {
    addUnit(v.kind, Faction::Player, homeX_ + v.x * t, homeY_ + v.y * t);
    units_.back().role = v.role;
    ++workerRoles_[static_cast<size_t>(v.role)];
  }
  addUnit(UnitKind::Warden, Faction::Player, homeX_ + 0.6 * t, homeY_ + 0.4 * t);

  // Static Dread garrisons. They defend their camps and never receive wave
  // reinforcements; Dreadspire keeps its Warlord as a final challenge.
  for (const auto& b : buildings_) {
    if (b.faction != Faction::Enemy) continue;
    const double below = b.y + b.height * t * .5;
    if (b.kind == BuildingKind::Stronghold) {
      addUnit(UnitKind::OrcBrute, Faction::Enemy, b.x - 48, below + 24, &b);
      addUnit(UnitKind::OrcBrute, Faction::Enemy, b.x + 48, below + 24, &b);
      addUnit(UnitKind::ShadowArcher, Faction::Enemy, b.x, below + 38, &b);
      addUnit(UnitKind::ShadowArcher, Faction::Enemy, b.x - 28, below + 42, &b);
      addUnit(UnitKind::DreadWarlord, Faction::Enemy, b.x, below + 52, &b);
    } else if (b.kind == BuildingKind::EnemyHut) {
      addUnit(UnitKind::Raider, Faction::Enemy, b.x - 26, below + 20, &b);
      addUnit(UnitKind::Raider, Faction::Enemy, b.x + 26, below + 20, &b);
      addUnit(UnitKind::OrcBrute, Faction::Enemy, b.x, below + 32, &b);
    } else if (b.kind == BuildingKind::EnemyTower) {
      addUnit(UnitKind::ShadowArcher, Faction::Enemy, b.x, below + 22, &b);
    }
  }

  // Tidy resources and decorations that would intersect a footprint.
  const auto blockedByBuilding = [&](double px, double py, double pad) {
    for (const auto& b : buildings_)
      if (std::abs(px - b.x) < b.width * t * .5 + pad && std::abs(py - b.y) < b.height * t * .5 + pad) return true;
    return false;
  };
  nodes_.erase(std::remove_if(nodes_.begin(), nodes_.end(),
                              [&](const Node& n) { return blockedByBuilding(n.x, n.y, 22); }),
               nodes_.end());
  decorations_.erase(std::remove_if(decorations_.begin(), decorations_.end(),
                                    [&](const Decoration& d) { return blockedByBuilding(d.x, d.y, 14); }),
                     decorations_.end());
  updateFog();
}

void Engine::generateDawnmereTerrain() {
  const int cx = width_ / 2, cy = height_ / 2;
  const int W = width_, H = height_;
  const double T = TileSize;

  // 1. Ground: cliff rim, cobbled bridge decks and village green, the Azure and
  //    its lakes, dirt roads, Dread blight, shorelines, meadows and grass.
  for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) {
    auto& cell = tiles_[static_cast<size_t>(y * W + x)];
    if (frontier::outsideValley(x, y)) {
      cell.terrain = Terrain::Cliff;
      continue;
    }
    const double dx = x - cx + 0.5, dy = y - cy + 0.5;
    const double wd = frontier::waterSignedDistance(dx, dy);
    if (frontier::onBridge(dx, dy)) cell.terrain = Terrain::Cobble;
    else if (wd <= 0.0) cell.terrain = Terrain::Water;
    else if (frontier::inHomeCobble(dx, dy)) cell.terrain = Terrain::Cobble;
    else if (frontier::roadDistance(dx, dy) <= 0.0) cell.terrain = Terrain::Dirt;
    else if (frontier::isCorrupted(dx, dy)) cell.terrain = Terrain::Corrupted;
    else if (wd <= 1.55 && frontier::smoothValueNoise(dx * 0.23, dy * 0.23, 13u) > 0.28) cell.terrain = Terrain::Sand;
    else if (frontier::isMeadow(dx, dy)) cell.terrain = Terrain::Meadow;
    else cell.terrain = Terrain::Grass;
  }

  // 2. Terraced hills (copied one cell at a time so ramps survive at the rims).
  for (const auto& hill : frontier::hillTemplates()) {
    int y = cy + hill.dy;
    for (const auto row : hill.rows) {
      int x = cx + hill.dx;
      for (const char mark : row) {
        if (mark != '.' && x >= 3 && y >= 3 && x < W - 3 && y < H - 3) {
          auto& cell = tiles_[static_cast<size_t>(y * W + x)];
          if (cell.dry()) {
            if (mark >= '1' && mark <= '3') {
              cell.elevation = mark - '0';
              cell.ramp = false;
            } else if (mark >= 'a' && mark <= 'c') {
              cell.elevation = (mark - 'a') + 1;
              cell.ramp = true;
            }
          }
        }
        ++x;
      }
      ++y;
    }
  }
  // Every surviving ramp is bare packed earth, except corrupted Dread ramps
  // which keep their blighted soil.
  for (int y = 3; y < H - 3; ++y) for (int x = 3; x < W - 3; ++x) {
    auto& cell = tiles_[static_cast<size_t>(y * W + x)];
    if (cell.slope() && cell.terrain != Terrain::Corrupted) cell.terrain = Terrain::Dirt;
  }
  // Safety pass: a ramp needs a dry tile one level below and must not have any
  // exposed cliff rim, otherwise it would be an unreachable decoration.
  for (int y = 3; y < H - 3; ++y) for (int x = 3; x < W - 3; ++x) {
    auto& cell = tiles_[static_cast<size_t>(y * W + x)];
    if (!cell.slope()) continue;
    const auto lowerDry = [&](int nx, int ny) {
      const auto& n = tile(nx, ny);
      return n.dry() && n.elevation == cell.elevation - 1;
    };
    const bool hasLower = lowerDry(x - 1, y) || lowerDry(x + 1, y) || lowerDry(x, y - 1) || lowerDry(x, y + 1);
    if (!hasLower || hills::rim(*this, x, y) != 0) cell.ramp = false;
  }

  // 3. Resource nodes. Ground predicates keep deposits off water, bridges,
  //    tracks, slopes and cliff edges.
  const auto nodeGroundOk = [&](int x, int y) {
    if (x < 6 || y < 6 || x >= W - 6 || y >= H - 6) return false;
    const auto& c = tile(x, y);
    if (!c.dry() || c.slope()) return false;
    if (c.terrain != Terrain::Grass && c.terrain != Terrain::Meadow && c.terrain != Terrain::Corrupted) return false;
    if (c.elevated() && (c.cliffTo(tile(x - 1, y)) || c.cliffTo(tile(x + 1, y)) ||
                         c.cliffTo(tile(x, y - 1)) || c.cliffTo(tile(x, y + 1)))) return false;
    return true;
  };
  const auto treeAllowed = [&](int x, int y) {
    if (!nodeGroundOk(x, y)) return false;
    const double dx = x - cx + 0.5, dy = y - cy + 0.5;
    if (frontier::inHomeClearing(dx, dy) || inCampClearing(dx, dy)) return false;
    if (frontier::roadDistance(dx, dy) < 1.8) return false;
    // Leave scattered ashen clearings in the Dreadlands so the blight reads as
    // ruined woodland rather than a solid wall of dead trunks.
    if (tile(x, y).terrain == Terrain::Corrupted && (frontier::coordHash(x, y, 913u) & 3u) == 0u) return false;
    return true;
  };

  // Woodland belts: fir-dominant in the cooler north, oak-dominant in the
  // south, a deep border wood along the rim, and sparse ashen growth in blight.
  for (int y = 6; y < H - 6; y += 2) for (int x = 6; x < W - 6; x += 2) {
    const std::uint32_t h = frontier::coordHash(x, y, 101u);
    const int tx = x + static_cast<int>(h & 1u);
    const int ty = y + static_cast<int>((h >> 1) & 1u);
    if (!treeAllowed(tx, ty)) continue;
    const double dx = tx - cx + 0.5, dy = ty - cy + 0.5;
    const double forestNoise = frontier::smoothValueNoise(dx * 0.09, dy * 0.09, 211u) * 0.64 +
                               frontier::smoothValueNoise(dx * 0.21, dy * 0.21, 307u) * 0.36;
    const double rimDist = std::hypot(dx / frontier::ValleyRX, dy / frontier::ValleyRY);
    const bool borderWood = rimDist > 0.82;
    const auto ground = tile(tx, ty).terrain;
    const double threshold = borderWood ? 0.46 : ground == Terrain::Corrupted ? 0.76 :
                             ground == Terrain::Meadow ? 0.71 : 0.57;
    if (forestNoise < threshold) continue;
    const bool northern = dy < -18.0;
    const bool oak = northern ? ((h >> 4) % 5u == 0u) : ((h >> 4) % 4u != 0u);
    nodes_.push_back({nextId_++, NodeKind::Tree, (tx + .5) * T, (ty + .5) * T, 180, oak});
  }
  // A few hand-placed oak groves ring Dawnmere. The nearest trees stand just
  // outside the home clearing, inside the hall's opening field of view.
  const auto addTree = [&](int tx, int ty) {
    if (!treeAllowed(tx, ty)) return;
    const double wx = (tx + .5) * T, wy = (ty + .5) * T;
    if (std::any_of(nodes_.begin(), nodes_.end(), [&](const Node& n) {
          return std::hypot(n.x - wx, n.y - wy) < T * 0.92; })) return;
    nodes_.push_back({nextId_++, NodeKind::Tree, wx, wy, 180, true});
  };
  const double groves[][2] = {{14.0, 2.0}, {11.0, 13.0}, {-13.0, 10.0}, {2.0, -15.0}, {17.0, 7.0}};
  const int treeOffsets[][2] = {{-2, -1}, {0, -2}, {2, -1}, {-2, 1}, {0, 1}, {2, 1}, {-1, 3}, {1, 3}};
  for (const auto& g : groves) for (const auto& o : treeOffsets) {
    const int tx = cx + static_cast<int>(std::floor(frontier::HomeDX + g[0] + o[0]));
    const int ty = cy + static_cast<int>(std::floor(frontier::HomeDY + g[1] + o[1]));
    addTree(tx, ty);
  }

  // Berry orchards: three within easy reach of Dawnmere and six wild groves
  // across the valley. All coordinates are tile-centre offsets from the centre.
  const auto addBerryGrove = [&](double ax, double ay) {
    const int offs[][2] = {{-2, -1}, {0, -2}, {2, -1}, {-2, 1}, {0, 1}, {2, 1}, {-1, 3}, {1, 3}};
    for (const auto& o : offs) {
      const int tx = cx + static_cast<int>(std::floor(ax + o[0]));
      const int ty = cy + static_cast<int>(std::floor(ay + o[1]));
      if (!nodeGroundOk(tx, ty)) continue;
      const auto terrain = tile(tx, ty).terrain;
      if (terrain == Terrain::Corrupted || terrain == Terrain::Dirt || terrain == Terrain::Sand) continue;
      if (frontier::roadDistance(ax + o[0], ay + o[1]) < 1.35) continue;
      const double wx = (tx + .5) * T, wy = (ty + .5) * T;
      nodes_.erase(std::remove_if(nodes_.begin(), nodes_.end(), [&](const Node& n) {
        return n.kind == NodeKind::Tree && std::hypot(n.x - wx, n.y - wy) < T * 1.3; }), nodes_.end());
      if (std::any_of(nodes_.begin(), nodes_.end(), [&](const Node& n) {
            return std::hypot(n.x - wx, n.y - wy) < T * 0.95; })) continue;
      nodes_.push_back({nextId_++, NodeKind::Berry, wx, wy, 180, false});
    }
  };
  addBerryGrove(frontier::HomeDX + 1.0, frontier::HomeDY - 9.0);
  addBerryGrove(frontier::HomeDX + 1.0, frontier::HomeDY + 9.0);
  addBerryGrove(frontier::HomeDX + 16.0, frontier::HomeDY + 4.0);
  for (const auto& p : std::initializer_list<std::pair<double, double>>{
           {-33.5, -36.5}, {31.5, -34.5}, {-21.5, 37.5}, {64.5, 26.5}, {-84.5, -18.5}, {11.5, 80.5}}) {
    addBerryGrove(p.first, p.second);
  }

  // Minerals: starter stone and gold close to Dawnmere, then richer deposits
  // on the hills, around the camps and along the outer meadows.
  const auto addMineral = [&](double ax, double ay, NodeKind kind, int amount) {
    const int tx = cx + static_cast<int>(std::floor(ax));
    const int ty = cy + static_cast<int>(std::floor(ay));
    if (!nodeGroundOk(tx, ty)) return;
    const double wx = (tx + .5) * T, wy = (ty + .5) * T;
    nodes_.erase(std::remove_if(nodes_.begin(), nodes_.end(), [&](const Node& n) {
      return n.kind == NodeKind::Tree && std::hypot(n.x - wx, n.y - wy) < T * 1.25; }), nodes_.end());
    if (std::any_of(nodes_.begin(), nodes_.end(), [&](const Node& n) {
          return std::hypot(n.x - wx, n.y - wy) < T * 0.88; })) return;
    nodes_.push_back({nextId_++, kind, wx, wy, amount, false});
  };
  // Starter quarries: south-west and south-east of the green.
  for (const auto& p : std::initializer_list<std::pair<double, double>>{
           {70.5, 58.5}, {71.5, 58.5}, {72.5, 58.5}, {71.5, 57.5}, {72.5, 59.5},
           {88.5, 59.5}, {89.5, 59.5}, {90.5, 59.5}, {89.5, 60.5}, {88.5, 60.5}}) {
    addMineral(p.first, p.second, NodeKind::Stone, 250);
  }
  // Starter gold: a small vein north of the berry orchard.
  for (const auto& p : std::initializer_list<std::pair<double, double>>{
           {80.5, 37.5}, {81.5, 36.5}, {82.5, 37.5}}) {
    addMineral(p.first, p.second, NodeKind::Gold, 260);
  }
  // Outlying quarries and gold veins.
  for (const auto& p : std::initializer_list<std::pair<double, double>>{
           {55.5, -30.5}, {57.5, -30.5}, {59.5, -30.5}, {35.5, 38.5}, {37.5, 38.5},
           {-37.5, 36.5}, {-39.5, 36.5}, {-22.5, 66.5}, {-20.5, 66.5}, {100.5, -6.5},
           {102.5, -6.5}, {44.5, -46.5}, {46.5, -46.5}, {-17.5, 20.5}, {-15.5, 20.5},
           {4.5, 84.5}, {-54.5, 24.5}, {26.5, -58.5}}) {
    addMineral(p.first, p.second, NodeKind::Stone, 300);
  }
  for (const auto& p : std::initializer_list<std::pair<double, double>>{
           {1.5, -72.5}, {3.5, -73.5}, {5.5, -72.5},                    // Highcrown L3 summit
           {41.5, 31.5}, {43.5, 32.5}, {42.5, 34.5}, {44.5, 33.5},      // Goldenspire L2
           {62.5, -39.5}, {64.5, -38.5}, {63.5, -36.5},                 // Suncrest L2
           {-55.5, -60.5}, {-53.5, -58.5}, {-70.5, -60.5},              // Dreadspire treasury
           {-37.5, -24.5}, {-43.5, 36.5}, {25.5, 83.5}, {-87.5, -4.5}, {66.5, 8.5}}) {
    addMineral(p.first, p.second, NodeKind::Gold, 320);
  }

  // 4. Hand-placed camp stores and household clutter, then a light scatter of
  //    mushrooms, saplings and rocks for the rest of the valley.
  const auto addDeco = [&](DecorationKind kind, double ax, double ay) {
    const int tx = cx + static_cast<int>(std::floor(ax));
    const int ty = cy + static_cast<int>(std::floor(ay));
    if (tx < 5 || ty < 5 || tx >= W - 5 || ty >= H - 5) return;
    const auto& c = tile(tx, ty);
    if (!c.dry() || c.slope()) return;
    const double wx = (tx + .5) * T, wy = (ty + .5) * T;
    if (std::any_of(nodes_.begin(), nodes_.end(), [&](const Node& n) {
          return std::hypot(n.x - wx, n.y - wy) < T * 0.85; })) return;
    decorations_.push_back({kind, wx, wy});
  };
  const auto hx = frontier::HomeDX, hy = frontier::HomeDY;
  for (const auto& p : std::initializer_list<std::pair<double, double>>{
           {hx - 3.0, hy + 6.0}, {hx + 7.0, hy + 7.0}, {hx + 12.0, hy + 2.0}}) addDeco(DecorationKind::Wagon, p.first, p.second);
  for (const auto& p : std::initializer_list<std::pair<double, double>>{
           {hx - 7.0, hy - 1.0}, {hx + 6.0, hy - 1.0}, {hx + 11.0, hy + 4.0},
           {-58.5, -40.5}, {50.5, -58.5}, {-97.5, 2.5}, {-64.5, 47.5}}) addDeco(DecorationKind::Crate, p.first, p.second);
  for (const auto& p : std::initializer_list<std::pair<double, double>>{
           {hx + 7.0, hy - 2.0}, {hx + 6.0, hy + 6.0}, {hx - 7.0, hy + 7.0},
           {-66.5, -50.5}, {36.5, -64.5}, {-84.5, 7.5}, {42.5, -52.5}, {-93.5, 11.5}, {-50.5, 45.5}}) addDeco(DecorationKind::Jar, p.first, p.second);
  for (const auto& p : std::initializer_list<std::pair<double, double>>{
           {hx - 7.5, hy + 2.0}, {hx + 7.5, hy - 3.0}, {hx + 3.5, hy + 11.0}}) addDeco(DecorationKind::Sapling, p.first, p.second);

  for (int y = 6; y < H - 6; y += 3) for (int x = 6; x < W - 6; x += 3) {
    const std::uint32_t h = frontier::coordHash(x, y, 709u);
    const int tx = x + static_cast<int>(h % 3u);
    const int ty = y + static_cast<int>((h >> 2) % 3u);
    if (tx < 5 || ty < 5 || tx >= W - 5 || ty >= H - 5) continue;
    const auto& c = tile(tx, ty);
    if (!c.dry() || c.slope() || c.terrain == Terrain::Cobble || c.terrain == Terrain::Dirt) continue;
    const double dx = tx - cx + 0.5, dy = ty - cy + 0.5;
    if (frontier::roadDistance(dx, dy) < 1.2) continue;
    if (frontier::inHomeCobble(dx, dy)) continue;
    const double fromHome = std::hypot(dx - hx, dy - hy);
    if (fromHome < 10.0) continue;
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

}  // namespace radiant
