#include "radiant/engine.hpp"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>

namespace radiant {
namespace {
constexpr int MinSaveVersion = 8;
constexpr int CurrentSaveVersion = 15;
constexpr size_t MaxSavedNodes = 20000;
constexpr size_t MaxSavedTechs = 16;
constexpr size_t MaxSavedRelics = 16;
constexpr size_t MaxSavedRelicChoices = 3;
constexpr size_t MaxSavedBuildings = 2000;
constexpr size_t MaxSavedQueue = 5;
constexpr size_t MaxSavedUnits = 10000;
constexpr size_t MaxSavedProjectiles = 20000;

template <typename Enum>
Enum clampEnum(int value, Enum last) {
  return static_cast<Enum>(std::clamp(value, 0, static_cast<int>(last)));
}
}  // namespace

bool Engine::save(const std::string& path) const {
  if (authored()) return false;  // Custom maps and playtests never replace a campaign.
  const std::filesystem::path target(path);
  auto temp = target;
  temp += ".tmp";
  std::ofstream out(temp, std::ios::trunc);
  if (!out) return false;

  // Legacy realm/unlocked slots remain `1 1` for backward-compatible headers.
  out << "RADIANT_SAVE " << CurrentSaveVersion << '\n'
      << width_ << ' ' << height_ << ' ' << 1 << ' ' << 1 << ' '
      << seed_ << ' ' << weatherSeed_ << '\n';
  // Fifth timer slot was the retired passiveTimer_; keep writing 0 for format compatibility.
  out << std::setprecision(12)
      << elapsed_ << ' ' << seasonTimer_ << ' ' << weatherTimer_ << ' '
      << raidTimer_ << ' ' << 0 << ' ' << heroReviveTimer_ << '\n';
  out << resources_.wood << ' ' << resources_.stone << ' '
      << resources_.food << ' ' << resources_.gold << '\n';
  out << keepTier_ << ' ' << wave_ << ' ' << kills_ << ' ' << nextId_ << ' '
      << speed_ << ' ' << static_cast<int>(winter_) << ' '
      << static_cast<int>(weather_) << ' ' << static_cast<int>(stance_) << ' '
      << static_cast<int>(paused_) << ' ' << static_cast<int>(defeated_) << ' '
      << static_cast<int>(won_) << ' ' << campsRazed_ << ' '
      << trainedSoldiers_ << ' ' << static_cast<int>(builtLumberCamp_) << '\n';

  out << tiles_.size();
  for (const auto& t : tiles_) out << ' ' << static_cast<int>(t.seen);
  out << '\n';

  out << nodes_.size() << '\n';
  for (const auto& n : nodes_) {
    out << n.id << ' ' << static_cast<int>(n.kind) << ' '
        << n.x << ' ' << n.y << ' ' << n.amount << ' '
        << static_cast<int>(n.oak) << '\n';
  }

  out << techs_.size();
  for (auto t : techs_) out << ' ' << static_cast<int>(t);
  out << '\n';

  out << relics_.size();
  for (auto r : relics_) out << ' ' << static_cast<int>(r);
  out << '\n';

  out << relicChoices_.size();
  for (auto r : relicChoices_) out << ' ' << static_cast<int>(r);
  out << ' ' << static_cast<int>(relicChoicePending_) << '\n';

  out << buildings_.size() << '\n';
  for (const auto& b : buildings_) {
    out << b.id << ' ' << static_cast<int>(b.kind) << ' '
        << static_cast<int>(b.faction) << ' ' << b.x << ' ' << b.y << ' '
        << b.hp << ' ' << b.maxHp << ' ' << b.buildProgress << ' '
        << b.timer << ' ' << b.attackTimer << ' ' << b.width << ' '
        << b.height << ' ' << b.tier << ' ' << b.rallyX << ' ' << b.rallyY << ' '
        << static_cast<int>(b.rallySet) << ' ' << b.queue.size();
    for (const auto& q : b.queue) out << ' ' << static_cast<int>(q.kind) << ' ' << q.remaining;
    out << '\n';
  }

  out << units_.size() << '\n';
  for (const auto& u : units_) {
    out << u.id << ' ' << static_cast<int>(u.kind) << ' '
        << static_cast<int>(u.faction) << ' ' << u.x << ' ' << u.y << ' '
        << u.hp << ' ' << u.maxHp << ' ' << u.damage << ' ' << u.armor << ' '
        << u.speed << ' ' << u.range << ' ' << u.targetX << ' ' << u.targetY << ' '
        << u.targetId << ' ' << u.attackTimer << ' ' << u.gatherTimer << ' '
        << u.abilityTimer << ' ' << u.carry << ' '
        << static_cast<int>(u.carryKind) << ' ' << static_cast<int>(u.role) << ' '
        << static_cast<int>(u.stance) << ' ' << static_cast<int>(u.order) << ' '
        << static_cast<int>(u.ranged) << ' ' << static_cast<int>(u.attackMove) << ' '
        << u.gatherX << ' ' << u.gatherY << ' ' << static_cast<int>(u.gatherTargetSet) << '\n';
  }

  out << projectiles_.size() << '\n';
  for (const auto& p : projectiles_) {
    out << p.targetId << ' ' << p.sourceId << ' '
        << static_cast<int>(p.faction) << ' ' << static_cast<int>(p.kind) << ' '
        << p.x << ' ' << p.y << ' ' << p.targetX << ' ' << p.targetY << ' '
        << p.speed << ' ' << p.damage << ' ' << p.splash << ' ' << p.heal << '\n';
  }

  // Version 15 appends guard posts and shelter timers so older readers can stop after projectiles.
  out << units_.size() << '\n';
  for (const auto& u : units_) {
    out << u.id << ' ' << u.postX << ' ' << u.postY << ' ' << u.fleeTimer << '\n';
  }

  out.close();
  std::error_code error;
  if (out) {
    std::filesystem::rename(temp, target, error);
    if (!error) return true;
  }
  std::filesystem::remove(temp, error);
  return false;
}

bool Engine::load(const std::string& path) {
  std::ifstream in(path);
  std::string magic;
  int version{}, w{}, h{}, realm{}, unlocked{};
  std::uint32_t seed{}, weatherSeed{};
  if (!(in >> magic >> version) || magic != "RADIANT_SAVE" ||
      version < MinSaveVersion || version > CurrentSaveVersion ||
      !(in >> w >> h >> realm >> unlocked >> seed) ||
      (version >= 9 && !(in >> weatherSeed)) ||
      w != width_ || h != height_ ||
      realm < 1 || realm > 3 || unlocked < realm || unlocked > 3) {
    return false;
  }

  const std::uint32_t previousSeed = seed_;
  auto fail = [&]() {
    // Never leave the engine in a partially loaded state after a corrupt/truncated file.
    seed_ = previousSeed;
    restart();
    return false;
  };

  seed_ = seed;
  restart();

  double legacyPassiveTimer{};
  if (!(in >> elapsed_ >> seasonTimer_ >> weatherTimer_ >> raidTimer_ >>
        legacyPassiveTimer >> heroReviveTimer_)) {
    return fail();
  }

  int speed{}, winter{}, weather{}, stance{}, paused{}, defeated{}, won{};
  int campsRazed{}, trainedSoldiers{}, builtLumberCamp{};
  if (!(in >> resources_.wood >> resources_.stone >> resources_.food >> resources_.gold >>
        keepTier_ >> wave_ >> kills_ >> nextId_ >> speed >> winter >> weather >> stance >>
        paused >> defeated >> won >> campsRazed >> trainedSoldiers >> builtLumberCamp)) {
    return fail();
  }
  speed_ = speed == 2 ? 2 : 1;
  winter_ = winter != 0;
  weather_ = clampEnum(weather, Weather::Snow);
  stance_ = clampEnum(stance, ArmyStance::Aggressive);
  paused_ = paused != 0;
  defeated_ = defeated != 0;
  won_ = won != 0;
  campsRazed_ = std::max(0, campsRazed);
  trainedSoldiers_ = std::max(0, trainedSoldiers);
  builtLumberCamp_ = builtLumberCamp != 0;
  weatherSeed_ = version >= 9 ? weatherSeed : (seed_ ^ 0xa53c9e17u);
  if (weatherSeed_ == 0) weatherSeed_ = 1;

  size_t count{};
  if (!(in >> count) || count != tiles_.size()) return fail();
  for (auto& t : tiles_) {
    int seen{};
    if (!(in >> seen)) return fail();
    t.seen = seen != 0;
    t.visible = false;
  }

  if (!(in >> count) || count > MaxSavedNodes) return fail();
  nodes_.clear();
  for (size_t i = 0; i < count; ++i) {
    int id = 0, kind = 0, amount = 0, oak = 0;
    double x = 0, y = 0;
    if (version >= 14) {
      if (!(in >> id >> kind >> x >> y >> amount >> oak)) return fail();
    } else if (!(in >> kind >> x >> y >> amount) || (version >= 13 && !(in >> oak))) {
      return fail();
    }
    if (id <= 0) id = nextId_++;
    else if (id >= nextId_) nextId_ = id + 1;
    nodes_.push_back({id, clampEnum(kind, NodeKind::Gold), x, y, amount, oak != 0});
  }

  if (!(in >> count) || count > MaxSavedTechs) return fail();
  techs_.clear();
  for (size_t i = 0; i < count; ++i) {
    int t{};
    if (!(in >> t)) return fail();
    techs_.push_back(clampEnum(t, Technology::PrismaticRites));
  }

  if (!(in >> count) || count > MaxSavedRelics) return fail();
  relics_.clear();
  for (size_t i = 0; i < count; ++i) {
    int r{};
    if (!(in >> r)) return fail();
    relics_.push_back(clampEnum(r, Relic::RadiantPrism));
  }

  if (!(in >> count) || count > MaxSavedRelicChoices) return fail();
  relicChoices_.clear();
  for (size_t i = 0; i < count; ++i) {
    int r{};
    if (!(in >> r)) return fail();
    relicChoices_.push_back(clampEnum(r, Relic::RadiantPrism));
  }
  int pending{};
  if (!(in >> pending)) return fail();
  relicChoicePending_ = pending != 0;
  paused_ = paused_ || relicChoicePending_;

  if (!(in >> count) || count > MaxSavedBuildings) return fail();
  buildings_.clear();
  keepId_ = -1;
  for (size_t i = 0; i < count; ++i) {
    Building b;
    int kind{}, faction{}, rallySet = 0;
    size_t q{};
    if (!(in >> b.id >> kind >> faction >> b.x >> b.y >> b.hp >> b.maxHp >>
          b.buildProgress >> b.timer >> b.attackTimer >> b.width >> b.height >> b.tier)) {
      return fail();
    }
    if (version >= 11) {
      if (!(in >> b.rallyX >> b.rallyY >> rallySet)) return fail();
      b.rallySet = rallySet != 0;
    } else {
      b.rallyX = b.x;
      b.rallyY = b.y + b.height * TileSize * .5 + 34;
    }
    if (!(in >> q) || q > MaxSavedQueue) return fail();
    b.kind = clampEnum(kind, BuildingKind::EnemyTower);
    b.faction = clampEnum(faction, Faction::Enemy);
    if (version < 11 && b.kind == BuildingKind::Barracks &&
        std::abs(b.x - (homeX_ + 3.98 * TileSize)) < 2 &&
        std::abs(b.y - (homeY_ + 2.38 * TileSize)) < 2) {
      b.rallyX = homeX_ + 2.05 * TileSize;
      b.rallyY = homeY_ + 2.1 * TileSize;
    }
    for (size_t j = 0; j < q; ++j) {
      int uk{};
      double remaining{};
      if (!(in >> uk >> remaining)) return fail();
      b.queue.push_back({clampEnum(uk, UnitKind::DreadWarlord), remaining});
    }
    buildings_.push_back(std::move(b));
    if (buildings_.back().kind == BuildingKind::Keep &&
        buildings_.back().faction == Faction::Player) {
      keepId_ = buildings_.back().id;
    }
  }

  if (!(in >> count) || count > MaxSavedUnits) return fail();
  units_.clear();
  for (size_t i = 0; i < count; ++i) {
    Unit u;
    int kind{}, faction{}, carryKind{}, role{}, st{}, order{}, ranged{}, attackMove{};
    if (!(in >> u.id >> kind >> faction >> u.x >> u.y >> u.hp >> u.maxHp >>
          u.damage >> u.armor >> u.speed >> u.range >> u.targetX >> u.targetY >>
          u.targetId >> u.attackTimer >> u.gatherTimer >> u.abilityTimer >>
          u.carry >> carryKind >> role >> st >> order >> ranged >> attackMove)) {
      return fail();
    }
    if (version >= 12) {
      int set{};
      if (!(in >> u.gatherX >> u.gatherY >> set)) return fail();
      u.gatherTargetSet = set != 0;
    }
    u.kind = clampEnum(kind, UnitKind::DreadWarlord);
    u.faction = clampEnum(faction, Faction::Enemy);
    u.carryKind = clampEnum(carryKind, NodeKind::Gold);
    u.role = clampEnum(role, WorkerRole::Build);
    u.stance = clampEnum(st, ArmyStance::Aggressive);
    u.order = clampEnum(order, UnitOrder::Attack);
    u.ranged = ranged != 0;
    u.attackMove = attackMove != 0;
    if (u.order == UnitOrder::Gather && u.carry <= 0) {
      if (!u.gatherTargetSet) {
        u.gatherX = u.targetX;
        u.gatherY = u.targetY;
        u.gatherTargetSet = true;
      }
      const Node* target = nullptr;
      double nearest = 1e30;
      for (const auto& n : nodes_) {
        if (n.amount <= 0) continue;
        const double d = std::hypot(n.x - u.gatherX, n.y - u.gatherY);
        if (d < nearest) {
          nearest = d;
          target = &n;
        }
      }
      if (target) u.carryKind = target->kind;
    }
    units_.push_back(std::move(u));
  }

  if (!(in >> count) || count > MaxSavedProjectiles) return fail();
  projectiles_.clear();
  for (size_t i = 0; i < count; ++i) {
    Projectile p;
    int faction{}, kind{};
    if (!(in >> p.targetId >> p.sourceId >> faction >> kind >> p.x >> p.y >>
          p.targetX >> p.targetY >> p.speed >> p.damage >> p.splash) ||
        (version >= 10 && !(in >> p.heal))) {
      return fail();
    }
    p.faction = clampEnum(faction, Faction::Enemy);
    p.kind = clampEnum(kind, UnitKind::DreadWarlord);
    projectiles_.push_back(p);
  }

  // Older saves predate posts: every unit guards the spot it was standing on.
  for (auto& u : units_) {
    u.postX = u.x;
    u.postY = u.y;
    u.fleeTimer = 0;
  }
  if (version >= 15) {
    if (!(in >> count) || count != units_.size()) return fail();
    for (auto& u : units_) {
      int id{};
      if (!(in >> id >> u.postX >> u.postY >> u.fleeTimer) || id != u.id) return fail();
      u.fleeTimer = std::max(0.0, u.fleeTimer);
    }
  }

  for (auto& u : units_) {
    if (!unitSpace(u.x, u.y)) relocateToOpenGround(u, 18);
  }
  selectedBuildingId_ = keepId_;
  updateFog();
  return true;
}

}  // namespace radiant
