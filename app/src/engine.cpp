#include "radiant/engine.hpp"

#include <algorithm>
#include <cmath>
#include <random>

namespace radiant {
namespace {
constexpr double Pi = 3.14159265358979323846;
double distance(double ax, double ay, double bx, double by) { return std::hypot(ax - bx, ay - by); }
int footprint(BuildingKind kind) {
  switch (kind) {
    case BuildingKind::Keep: case BuildingKind::Stronghold: return 3;
    case BuildingKind::Barracks: return 3;
    default: return 2;
  }
}
int costWood(BuildingKind kind) {
  switch (kind) { case BuildingKind::Cottage: return 45; case BuildingKind::LumberCamp: return 55; case BuildingKind::Barracks: return 90; case BuildingKind::Watchtower: return 65; default: return 0; }
}
int costStone(BuildingKind kind) {
  switch (kind) { case BuildingKind::Barracks: return 35; case BuildingKind::Watchtower: return 50; default: return 0; }
}
}

Engine::Engine(int width, int height, std::uint32_t seed) : width_(width), height_(height), seed_(seed) { restart(); }

void Engine::restart() {
  nextId_ = 1; keepId_ = -1; resources_ = {120, 80, 100, 35}; elapsed_ = 0;
  seasonTimer_ = 180; weatherTimer_ = 32; raidTimer_ = 45; passiveTimer_ = 0; wave_ = 0; kills_ = 0;
  weather_ = Weather::Clear; winter_ = paused_ = defeated_ = won_ = false;
  units_.clear(); buildings_.clear(); nodes_.clear(); generateWorld();
  const double cx = width_ * TileSize / 2.0, cy = height_ * TileSize / 2.0;
  addBuilding(BuildingKind::Keep, Faction::Player, cx, cy);
  keepId_ = buildings_.back().id;
  addBuilding(BuildingKind::Barracks, Faction::Player, cx + 105, cy + 30);
  addBuilding(BuildingKind::Stronghold, Faction::Enemy, cx + width_ * TileSize * .30, cy - height_ * TileSize * .24);
  for (int i = 0; i < 4; ++i) addUnit(UnitKind::Villager, Faction::Player, cx - 52 + i * 20, cy + 93);
  addUnit(UnitKind::Warden, Faction::Player, cx + 4, cy + 47);
  addUnit(UnitKind::Spearman, Faction::Player, cx + 20, cy + 54);
  addUnit(UnitKind::Raider, Faction::Enemy, cx + width_ * TileSize * .26, cy - height_ * TileSize * .21);
  updateFog();
}

void Engine::generateWorld() {
  tiles_.assign(static_cast<size_t>(width_ * height_), {});
  std::mt19937 rng(seed_); std::uniform_real_distribution<double> chance(0.0, 1.0);
  const double cx = width_ / 2.0, cy = height_ / 2.0;
  for (int y = 0; y < height_; ++y) for (int x = 0; x < width_; ++x) {
    auto& t = tiles_[static_cast<size_t>(y * width_ + x)];
    const double d = std::hypot((x - cx) / (width_ * .5), (y - cy) / (height_ * .5));
    const double river = std::abs(x - (width_ * .57 + std::sin(y * .30) * 2.2));
    if (d > .97) t.terrain = Terrain::Water;
    else if (river < .62 && std::abs(y - cy) > 3.0) t.terrain = Terrain::Water;
    else if (d > .78) t.terrain = Terrain::Sand;
    else if (chance(rng) < .055) t.terrain = Terrain::Hill;
    else if (chance(rng) < .10) t.terrain = Terrain::Meadow;
    else if (chance(rng) < .04) t.terrain = Terrain::Dirt;
  }
  // The settlement clearing stays traversable, while finite resource patches ring the frontier.
  for (int y = 0; y < height_; ++y) for (int x = 0; x < width_; ++x) {
    const double wx = (x + .5) * TileSize, wy = (y + .5) * TileSize;
    const double d = distance(wx, wy, width_ * TileSize / 2.0, height_ * TileSize / 2.0);
    if (d < 165) tiles_[static_cast<size_t>(y * width_ + x)].terrain = (x + y) % 5 == 0 ? Terrain::Meadow : Terrain::Grass;
    if (d < 205 || d > std::min(width_, height_) * TileSize * .47) continue;
    const double roll = chance(rng);
    if (roll < .22) nodes_.push_back({NodeKind::Tree, wx, wy, 4 + static_cast<int>(chance(rng) * 5)});
    else if (roll < .265) nodes_.push_back({NodeKind::Stone, wx, wy, 5 + static_cast<int>(chance(rng) * 6)});
    else if (roll < .30) nodes_.push_back({NodeKind::Berry, wx, wy, 6 + static_cast<int>(chance(rng) * 5)});
    else if (roll < .315) nodes_.push_back({NodeKind::Gold, wx, wy, 3 + static_cast<int>(chance(rng) * 4)});
  }
}

const Tile& Engine::tile(int x, int y) const {
  static const Tile voidTile{Terrain::Water, false, false};
  if (x < 0 || y < 0 || x >= width_ || y >= height_) return voidTile;
  return tiles_[static_cast<size_t>(y * width_ + x)];
}

void Engine::addBuilding(BuildingKind kind, Faction faction, double x, double y, double progress) {
  const int size = footprint(kind);
  double hp = kind == BuildingKind::Keep ? 1400 : kind == BuildingKind::Stronghold ? 1050 : kind == BuildingKind::Barracks ? 520 : 380;
  buildings_.push_back({nextId_++, kind, faction, x, y, hp, hp, progress, 0, size, size});
}
void Engine::addUnit(UnitKind kind, Faction faction, double x, double y) {
  double hp = kind == UnitKind::Warden ? 260 : kind == UnitKind::Spearman ? 135 : kind == UnitKind::Raider ? 105 : 70;
  units_.push_back({nextId_++, kind, faction, x, y, hp, hp, x, y, -1, 0, 0, false});
}

bool Engine::walkable(double x, double y) const {
  const int tx = static_cast<int>(std::floor(x / TileSize)), ty = static_cast<int>(std::floor(y / TileSize));
  const auto terrain = tile(tx, ty).terrain;
  return (terrain != Terrain::Water || winter_) && terrain != Terrain::Cliff && terrain != Terrain::Hill;
}

bool Engine::canPlace(BuildingKind kind, double x, double y) const {
  const int size = footprint(kind);
  const double half = size * TileSize * .46;
  for (int sy : {-1, 1}) for (int sx : {-1, 1}) {
    const int tx = static_cast<int>((x + sx * half) / TileSize), ty = static_cast<int>((y + sy * half) / TileSize);
    const auto terrain = tile(tx, ty).terrain;
    if (terrain == Terrain::Water || terrain == Terrain::Hill || terrain == Terrain::Cliff) return false;
  }
  for (const auto& b : buildings_) if (distance(x, y, b.x, b.y) < (size + b.width) * TileSize * .42) return false;
  for (const auto& n : nodes_) if (n.amount > 0 && distance(x, y, n.x, n.y) < (size * TileSize * .47 + 8)) return false;
  return true;
}

bool Engine::place(BuildingKind kind, double x, double y) {
  if (kind == BuildingKind::Keep || kind == BuildingKind::Stronghold || defeated_ || won_ || !canPlace(kind, x, y)) return false;
  const int wood = costWood(kind), stone = costStone(kind);
  if (resources_.wood < wood || resources_.stone < stone) return false;
  resources_.wood -= wood; resources_.stone -= stone;
  addBuilding(kind, Faction::Player, x, y, 0);
  return true;
}

bool Engine::recruit(UnitKind kind) {
  if (defeated_ || won_ || (kind != UnitKind::Villager && kind != UnitKind::Spearman)) return false;
  const int cost = kind == UnitKind::Villager ? 35 : 45;
  const Resource res = kind == UnitKind::Villager ? Resource::Food : Resource::Food;
  (void)res;
  const bool host = std::any_of(buildings_.begin(), buildings_.end(), [&](const Building& b) {
    return b.faction == Faction::Player && b.buildProgress >= 1 && (kind == UnitKind::Villager ? b.kind == BuildingKind::Keep : b.kind == BuildingKind::Barracks);
  });
  if (!host || resources_.food < cost) return false;
  resources_.food -= cost;
  const auto it = std::find_if(buildings_.begin(), buildings_.end(), [&](const Building& b) { return b.faction == Faction::Player && b.buildProgress >= 1 && (kind == UnitKind::Villager ? b.kind == BuildingKind::Keep : b.kind == BuildingKind::Barracks); });
  addUnit(kind, Faction::Player, it->x + 16, it->y + 42);
  return true;
}

void Engine::selectAt(double x, double y, bool add) {
  if (!add) for (auto& u : units_) u.selected = false;
  double best = 26; Unit* choice = nullptr;
  for (auto& u : units_) if (u.faction == Faction::Player) {
    const double d = distance(x, y, u.x, u.y);
    if (d < best) { best = d; choice = &u; }
  }
  if (choice) choice->selected = !choice->selected;
}

void Engine::command(double x, double y, bool attack) {
  int targetId = -1;
  if (attack) {
    double best = 56;
    for (const auto& u : units_) if (u.faction == Faction::Enemy && distance(x, y, u.x, u.y) < best) { best = distance(x, y, u.x, u.y); targetId = u.id; }
    for (const auto& b : buildings_) if (b.faction == Faction::Enemy && distance(x, y, b.x, b.y) < best + 25) { best = distance(x, y, b.x, b.y); targetId = b.id; }
  }
  for (auto& u : units_) if (u.selected) { u.targetX = x; u.targetY = y; u.targetId = targetId; }
}
void Engine::selectArmy() { for (auto& u : units_) u.selected = u.faction == Faction::Player && u.kind != UnitKind::Villager; }
int Engine::selectedCount() const { return static_cast<int>(std::count_if(units_.begin(), units_.end(), [](const Unit& u) { return u.selected; })); }
void Engine::togglePause() { paused_ = !paused_; }

void Engine::reveal(double x, double y, int radius) {
  const int tx = static_cast<int>(x / TileSize), ty = static_cast<int>(y / TileSize), r2 = radius * radius;
  for (int dy = -radius; dy <= radius; ++dy) for (int dx = -radius; dx <= radius; ++dx) if (dx*dx + dy*dy <= r2) {
    const int px = tx + dx, py = ty + dy;
    if (px >= 0 && py >= 0 && px < width_ && py < height_) { auto& t = tiles_[static_cast<size_t>(py * width_ + px)]; t.seen = t.visible = true; }
  }
}
void Engine::updateFog() {
  for (auto& t : tiles_) t.visible = false;
  const int vision = weather_ == Weather::Clear ? 0 : 2;
  for (const auto& u : units_) if (u.faction == Faction::Player) reveal(u.x, u.y, std::max(2, (u.kind == UnitKind::Warden ? 8 : 5) - vision));
  for (const auto& b : buildings_) if (b.faction == Faction::Player && b.buildProgress >= 1) reveal(b.x, b.y, std::max(2, (b.kind == BuildingKind::Keep ? 8 : 5) - vision));
}

void Engine::updateEconomy(double dt) {
  for (auto& u : units_) if (u.faction == Faction::Player && u.kind == UnitKind::Villager) {
    if (u.targetId >= 0) continue;
    if (distance(u.x, u.y, u.targetX, u.targetY) > 18) continue;
    u.gatherTimer += dt;
    if (u.gatherTimer < 2.2) continue;
    u.gatherTimer = 0;
    Node* nearest = nullptr; double best = 112;
    for (auto& n : nodes_) if (n.amount > 0) { double d = distance(u.x, u.y, n.x, n.y); if (d < best) { best = d; nearest = &n; } }
    if (!nearest) continue;
    --nearest->amount;
    switch (nearest->kind) { case NodeKind::Tree: resources_.wood += 5; break; case NodeKind::Stone: resources_.stone += 4; break; case NodeKind::Berry: resources_.food += 6; break; case NodeKind::Gold: resources_.gold += 3; break; }
  }
  passiveTimer_ += dt;
  if (passiveTimer_ >= 8) {
    passiveTimer_ = 0;
    for (const auto& b : buildings_) if (b.faction == Faction::Player && b.kind == BuildingKind::Cottage && b.buildProgress >= 1) resources_.gold += 2;
  }
}

void Engine::updateBuildings(double dt) {
  for (auto& b : buildings_) {
    if (b.buildProgress < 1) { b.buildProgress = std::min(1.0, b.buildProgress + dt / 6.0); continue; }
    if (b.faction == Faction::Player && b.kind == BuildingKind::Watchtower) {
      b.timer -= dt;
      if (b.timer <= 0) {
        Unit* target = nullptr; double best = 190;
        for (auto& u : units_) if (u.faction == Faction::Enemy) { const double d = distance(b.x,b.y,u.x,u.y); if (d < best) {best=d;target=&u;} }
        if (target) { target->hp -= 24; b.timer = 1.4; }
      }
    }
  }
}

void Engine::updateUnits(double dt) {
  for (auto& u : units_) {
    if (u.hp <= 0) continue;
    const double speed = u.kind == UnitKind::Warden ? 76 : u.kind == UnitKind::Spearman ? 64 : u.kind == UnitKind::Raider ? 49 : 52;
    u.attackTimer = std::max(0.0, u.attackTimer - dt);
    Unit* targetUnit = nullptr; Building* targetBuilding = nullptr;
    if (u.targetId >= 0) {
      for (auto& candidate : units_) if (candidate.id == u.targetId && candidate.hp > 0 && candidate.faction != u.faction) targetUnit = &candidate;
      for (auto& candidate : buildings_) if (candidate.id == u.targetId && candidate.hp > 0 && candidate.faction != u.faction) targetBuilding = &candidate;
      if (!targetUnit && !targetBuilding) u.targetId = -1;
    }
    if (u.faction == Faction::Enemy && u.targetId < 0) {
      double nearest = 250;
      for (auto& p : units_) if (p.faction == Faction::Player && p.kind != UnitKind::Villager) { double d=distance(u.x,u.y,p.x,p.y); if (d<nearest) {nearest=d;targetUnit=&p;} }
      if (targetUnit) u.targetId = targetUnit->id;
      else {
        for (auto& b : buildings_) if (b.faction == Faction::Player) { double d=distance(u.x,u.y,b.x,b.y); if (d<nearest) {nearest=d;targetBuilding=&b;} }
        if (targetBuilding) u.targetId = targetBuilding->id;
      }
    }
    if (u.kind == UnitKind::Villager && u.faction == Faction::Player && u.targetId < 0 && distance(u.x,u.y,u.targetX,u.targetY) < 3) {
      Node* nearest = nullptr; double dBest = 115;
      for (auto& n : nodes_) if (n.amount > 0) { double d=distance(u.x,u.y,n.x,n.y); if (d<dBest) { dBest=d; nearest=&n; } }
      if (nearest) { u.targetX = nearest->x; u.targetY = nearest->y; }
    }
    if (targetUnit || targetBuilding) {
      const double tx = targetUnit ? targetUnit->x : targetBuilding->x, ty = targetUnit ? targetUnit->y : targetBuilding->y;
      const double reach = targetBuilding ? 34 : 24;
      const double d = distance(u.x,u.y,tx,ty);
      if (d > reach) { const double step = std::min(speed * dt, d - reach); const double nx=u.x+(tx-u.x)/d*step, ny=u.y+(ty-u.y)/d*step; if(walkable(nx,ny)){u.x=nx;u.y=ny;} }
      else if (u.attackTimer <= 0) {
        if (targetUnit) targetUnit->hp -= u.kind == UnitKind::Warden ? 25 : u.kind == UnitKind::Spearman ? 15 : 10;
        else targetBuilding->hp -= u.kind == UnitKind::Warden ? 20 : 11;
        u.attackTimer = u.kind == UnitKind::Warden ? .85 : 1.15;
      }
      continue;
    }
    const double d = distance(u.x,u.y,u.targetX,u.targetY);
    if (d > 4) {
      const double step = std::min(speed * dt, d); const double nx=u.x+(u.targetX-u.x)/d*step, ny=u.y+(u.targetY-u.y)/d*step;
      if (walkable(nx,ny)) { u.x=nx;u.y=ny; }
      else { const double nudgeX=u.x+(u.targetX-u.x)/d*step*.35; if(walkable(nudgeX,u.y))u.x=nudgeX; }
    }
  }
  units_.erase(std::remove_if(units_.begin(), units_.end(), [&](const Unit& u) {
    if (u.hp <= 0) { if (u.faction == Faction::Enemy) ++kills_; else if (u.kind == UnitKind::Warden) defeated_ = true; return true; }
    return false;
  }), units_.end());
  buildings_.erase(std::remove_if(buildings_.begin(), buildings_.end(), [&](const Building& b) {
    if (b.hp <= 0) { if (b.kind == BuildingKind::Stronghold) won_ = true; if (b.faction == Faction::Enemy) resources_.gold += 30; return true; }
    return false;
  }), buildings_.end());
  for (const auto& b : buildings_) if (b.kind == BuildingKind::Keep && b.faction == Faction::Player && b.hp <= 0) defeated_ = true;
}

void Engine::spawnRaid() {
  ++wave_;
  const auto it = std::find_if(buildings_.begin(), buildings_.end(), [&](const Building& b) { return b.id == keepId_; });
  if (it == buildings_.end()) return;
  const double angle = -Pi * .5 + (wave_ % 4) * .45;
  const double r = std::min(width_, height_) * TileSize * .39;
  addUnit(UnitKind::Raider, Faction::Enemy, it->x + std::cos(angle) * r, it->y + std::sin(angle) * r);
  if (wave_ % 2 == 0) addUnit(UnitKind::Raider, Faction::Enemy, it->x + std::cos(angle+.13) * r, it->y + std::sin(angle+.13) * r);
}

void Engine::update(double dt) {
  if (paused_ || defeated_ || won_) return;
  dt = std::clamp(dt, 0.0, .05); elapsed_ += dt;
  seasonTimer_ -= dt;
  if (seasonTimer_ <= 0) { winter_ = !winter_; seasonTimer_ = 180; weather_ = Weather::Clear; weatherTimer_ = 24; }
  weatherTimer_ -= dt;
  if (weatherTimer_ <= 0) {
    if (weather_ == Weather::Clear) { weather_ = winter_ ? Weather::Snow : Weather::Rain; weatherTimer_ = 15; }
    else { weather_ = Weather::Clear; weatherTimer_ = 32; }
  }
  raidTimer_ -= dt;
  if (raidTimer_ <= 0) { spawnRaid(); raidTimer_ = std::max(29.0, 52.0 - wave_ * 2.0); }
  updateUnits(dt); updateBuildings(dt); updateEconomy(dt); updateFog();
}

std::string name(BuildingKind k) {
  switch(k) { case BuildingKind::Keep:return "Radiant Keep"; case BuildingKind::Cottage:return "Timber Cottage"; case BuildingKind::LumberCamp:return "Lumber Camp"; case BuildingKind::Barracks:return "Royal Barracks"; case BuildingKind::Watchtower:return "Watchtower"; case BuildingKind::Stronghold:return "Dread Stronghold"; }
  return "Unknown";
}
std::string name(UnitKind k) {
  switch(k) { case UnitKind::Villager:return "Villager"; case UnitKind::Warden:return "Warden"; case UnitKind::Spearman:return "Spearman"; case UnitKind::Raider:return "Raider"; }
  return "Unknown";
}
}  // namespace radiant
