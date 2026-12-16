#include "radiant/level.hpp"

#include <algorithm>
#include <fstream>
#include <stdexcept>
#include <string_view>

namespace radiant {
namespace {
constexpr int MinDiameter = 32, MaxDiameter = 128;
// The impassable campaign perimeter is not a paintable terrain.
constexpr std::string_view GroundCodes = "gmdcw-sx.";
constexpr std::string_view HeightCodes = "0123abc";
constexpr std::pair<int, int> Neighbors[] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}};

bool flat(Terrain t) {
  return t == Terrain::Grass || t == Terrain::Meadow || t == Terrain::Dirt ||
         t == Terrain::Cobble || t == Terrain::Water || t == Terrain::Sand || t == Terrain::Corrupted;
}

bool decodeHeight(char code, int version, int& elevation, bool& ramp) {
  if (version == 2) {
    if (code == '0') { elevation = 0; ramp = false; return true; }
    if (code == '1') { elevation = 1; ramp = false; return true; }
    if (code == 's') { elevation = 1; ramp = true; return true; }
    return false;
  }
  const auto pos = HeightCodes.find(code);
  if (pos == std::string_view::npos) return false;
  ramp = pos > MaxElevation;
  elevation = static_cast<int>(pos) - (ramp ? MaxElevation : 0);
  return true;
}

char encodeHeight(const Cell& cell) {
  const int code = cell.elevation + (cell.slope() ? MaxElevation : 0);
  return HeightCodes[static_cast<size_t>(code)];
}

TileRect centered(int x, int y, int w, int h) { return {x - w / 2, y - h / 2, w, h}; }

template <typename T>
std::optional<PropKind> decode(int value, T last) {
  if (value < 0 || value > static_cast<int>(last)) return std::nullopt;
  return static_cast<T>(value);
}
}  // namespace

TileRect LevelProp::bounds() const {
  if (const auto* building = std::get_if<BuildingKind>(&kind)) {
    auto [w, h] = buildingFootprint(*building);
    return centered(x, y, w, h);
  }
  if (kind == PropKind{DecorationKind::Wagon}) return centered(x, y, 2, 2);
  return {x, y};
}

Level::Level(int diameter) : diameter_(diameter) {
  if (diameter < MinDiameter || diameter > MaxDiameter) throw std::invalid_argument("Invalid level diameter");
  cells_.assign(diameter * diameter, Cell{Terrain::Void});
  for (int y = 0; y < diameter; ++y) {
    for (int x = 0; x < diameter; ++x) {
      const int dx = 2 * x + 1 - diameter, dy = 2 * y + 1 - diameter;
      if (dx * dx + dy * dy <= diameter * diameter) cells_[y * diameter + x].terrain = Terrain::Grass;
    }
  }
}

const Cell& Level::cell(int x, int y) const {
  static const Cell outside{Terrain::Void};
  if (x < 0 || y < 0 || x >= diameter_ || y >= diameter_) return outside;
  return cells_[y * diameter_ + x];
}

bool Level::slopeEdge(int x, int y) const {
  const auto& here = cell(x, y);
  if (!here.elevated() || !here.dry()) return false;
  for (auto [dx, dy] : Neighbors) {
    const auto& neighbor = cell(x + dx, y + dy);
    if (neighbor.elevation == here.elevation - 1 && neighbor.dry()) return true;
  }
  return false;
}

void Level::addActor(LevelActor actor) {
  if (actor.id <= 0) {
    int maxId = 0;
    for (const auto& existing : actors_) maxId = std::max(maxId, existing.id);
    actor.id = maxId + 1;
  }
  if (actor.kind == ActorKind::NonHumanFaction) {
    actor.human = false;
    actor.aiControlled = true;
  }
  actors_.push_back(std::move(actor));
}

bool Level::removeActor(int actorId) {
  const auto it = std::find_if(actors_.begin(), actors_.end(),
                               [&](const LevelActor& a) { return a.id == actorId; });
  if (it == actors_.end()) return false;
  actors_.erase(it);
  return true;
}

const LevelProp* Level::propAt(int x, int y) const {
  for (const auto& prop : props_) if (prop.bounds().contains(x, y)) return &prop;
  return nullptr;
}

Target Level::preview(const Brush& brush, int x, int y) const {
  const TileRect point{x, y};
  const auto& here = cell(x, y);
  if (here.terrain == Terrain::Void) return {point, "Outside the realm"};
  if (const auto* paint = std::get_if<Terrain>(&brush)) {
    if (!flat(*paint)) return {point, "Choose a terrain brush"};
    if (*paint == Terrain::Water && (propAt(x, y) || here.slope())) return {point, "Keep props and slopes dry"};
    return {point};
  }
  if (const auto* prop = std::get_if<PropKind>(&brush)) {
    const auto area = LevelProp{*prop, x, y}.bounds();
    for (int ty = area.y; ty < area.y + area.h; ++ty) {
      for (int tx = area.x; tx < area.x + area.w; ++tx) {
        const auto& t = cell(tx, ty);
        if (!t.dry() || t.slope() || t.elevation != here.elevation) return {area, "Needs level, dry ground"};
      }
    }
    for (const auto& other : props_) {
      if (other.bounds().overlaps(area)) return {area, "Already occupied"};
      if (*prop == PropKind{BuildingKind::Keep} && other.kind == *prop) return {area, "Only one player Keep"};
    }
    return {area};
  }
  const auto tool = std::get<Tool>(brush);
  const auto* prop = propAt(x, y);
  if (tool == Tool::Erase) return prop ? Target{prop->bounds()} : Target{point, "Point at a prop"};
  if (tool == Tool::Raise && here.elevation >= MaxElevation && !here.slope())
    return {point, "Maximum hill height reached"};
  if (tool == Tool::Lower && !here.elevated()) return {point, "Point at a raised tile"};
  if (tool == Tool::Slope && !slopeEdge(x, y)) return {point, "Choose a dry edge one level above"};
  if (prop && (tool == Tool::Slope || prop->bounds().w > 1 || prop->bounds().h > 1))
    return {point, "Clear the footprint first"};
  return {point};
}

bool Level::apply(const Brush& brush, int x, int y) {
  if (!preview(brush, x, y).valid()) return false;
  if (const auto* prop = std::get_if<PropKind>(&brush)) {
    props_.push_back({*prop, x, y});
    return true;
  }
  if (brush == Brush{Tool::Erase}) {
    props_.erase(std::find_if(props_.begin(), props_.end(), [&](const LevelProp& p) {
      return p.bounds().contains(x, y);
    }));
    return true;
  }
  auto& tile = cells_[y * diameter_ + x];
  if (const auto* paint = std::get_if<Terrain>(&brush)) {
    if (tile.terrain == *paint) return false;
    tile.terrain = *paint;
  } else {
    const auto tool = std::get<Tool>(brush);
    if (tool == Tool::Raise) {
      if (tile.slope()) tile.ramp = false;
      else ++tile.elevation;
    } else if (tool == Tool::Slope) {
      if (tile.slope()) return false;
      tile.ramp = true;
    } else {
      --tile.elevation;
      if (!tile.elevated()) tile.ramp = false;
    }
  }
  // Keep ramps only while at least one dry tile remains exactly one level below.
  const auto closeInvalidRamp = [&](int tx, int ty) {
    if (tx < 0 || ty < 0 || tx >= diameter_ || ty >= diameter_) return;
    auto& affected = cells_[ty * diameter_ + tx];
    if (affected.slope() && !slopeEdge(tx, ty)) affected.ramp = false;
  };
  closeInvalidRamp(x, y);
  for (auto [dx, dy] : Neighbors) closeInvalidRamp(x + dx, y + dy);
  return true;
}

bool Level::save(const std::filesystem::path& path) const {
  auto temp = path;
  temp += ".tmp";
  std::ofstream out(temp, std::ios::trunc);
  if (!out) return false;
  out << "RADIANT_LEVEL " << FileVersion << '\n' << diameter_ << '\n';
  for (int y = 0; y < diameter_; ++y) {
    for (int x = 0; x < diameter_; ++x) out << GroundCodes[static_cast<int>(terrain(x, y))];
    out << '\n';
  }
  for (int y = 0; y < diameter_; ++y) {
    for (int x = 0; x < diameter_; ++x) out << encodeHeight(cell(x, y));
    out << '\n';
  }
  out << props_.size() << '\n';
  for (const auto& p : props_) {
    out << "ndbu"[p.kind.index()] << ' ' << std::visit([](auto k) { return static_cast<int>(k); }, p.kind)
        << ' ' << p.x << ' ' << p.y << '\n';
  }
  out << static_cast<int>(mode_) << ' ' << static_cast<int>(pvpFormat_) << ' ' << actors_.size() << '\n';
  for (const auto& a : actors_) {
    std::string safeName = a.name.empty() ? "Actor" : a.name;
    std::replace(safeName.begin(), safeName.end(), ' ', '_');
    std::replace(safeName.begin(), safeName.end(), '\n', '_');
    out << a.id << ' ' << static_cast<int>(a.kind) << ' ' << static_cast<int>(a.human) << ' '
        << static_cast<int>(a.aiControlled) << ' ' << a.team << ' ' << static_cast<int>(a.clan) << ' '
        << static_cast<int>(a.race) << ' ' << a.primaryBuildingType << ' ' << a.primaryUnitType << ' '
        << static_cast<int>(a.eventKind) << ' ' << a.triggerTime << ' ' << a.duration << ' '
        << a.interval << ' ' << static_cast<int>(a.npcRole) << ' '
        << a.resources.wood << ' ' << a.resources.stone << ' ' << a.resources.food << ' '
        << a.resources.iron << ' ' << a.resources.copper << ' ' << a.resources.gold << ' '
        << a.spawnX << ' ' << a.spawnY << ' ' << safeName << '\n';
  }
  out.close();
  std::error_code error;
  if (out) {
    std::filesystem::rename(temp, path, error);
    if (!error) return true;
  }
  std::filesystem::remove(temp, error);
  return false;
}

bool Level::readLegacyHills(std::istream& in) {
  // Version 1 reserved four entire rows below each summit for its face. Free
  // those cells and open the last summit tile directly above the old access.
  constexpr int face = 4;
  int count;
  if (!(in >> count) || count < 0 || count > diameter_ * diameter_) return false;
  std::vector<bool> used(cells_.size());
  for (int i = 0; i < count; ++i) {
    TileRect a{};
    int access;
    if (!(in >> a.x >> a.y >> a.w >> a.h >> access) || a.x < 0 || a.y < 0 || a.w < 3 || a.h <= face ||
        a.x > diameter_ - a.w || a.y >= diameter_ - a.h || access <= a.x || access >= a.x + a.w - 1) return false;
    const int foot = a.y + a.h;
    for (int y = a.y; y <= foot; ++y) for (int x = a.x; x < a.x + a.w; ++x) {
      if (y == foot && x != access) continue;
      const int index = y * diameter_ + x;
      if (used[index] || !cells_[index].dry()) return false;
      used[index] = true;
      if (y < foot - face) cells_[index].elevation = 1;
    }
    auto& ramp = cells_[(foot - face - 1) * diameter_ + access];
    ramp.elevation = 1;
    ramp.ramp = true;
  }
  return true;
}

std::optional<Level> Level::load(const std::filesystem::path& path) {
  std::ifstream in(path);
  std::string magic;
  int version, d;
  if (!(in >> magic >> version >> d) || magic != "RADIANT_LEVEL" || version < 1 || version > FileVersion ||
      d < MinDiameter || d > MaxDiameter) return std::nullopt;
  Level level(d);
  for (auto& t : level.cells_) {
    char code;
    if (!(in >> code)) return std::nullopt;
    auto pos = GroundCodes.find(code);
    if (pos == std::string_view::npos || code == '-' || (code == '.') != (t.terrain == Terrain::Void)) return std::nullopt;
    t.terrain = static_cast<Terrain>(pos);
  }
  if (version == 1) {
    if (!level.readLegacyHills(in)) return std::nullopt;
  } else {
    std::string row;
    for (int y = 0; y < d; ++y) {
      if (!(in >> row) || row.size() != static_cast<size_t>(d)) return std::nullopt;
      for (int x = 0; x < d; ++x) {
        int elevation{};
        bool ramp{};
        if (!decodeHeight(row[x], version, elevation, ramp)) return std::nullopt;
        auto& t = level.cells_[y * d + x];
        t.elevation = elevation;
        t.ramp = ramp;
        if (t.elevated() && t.terrain == Terrain::Void) return std::nullopt;
      }
    }
    for (int y = 0; y < d; ++y) for (int x = 0; x < d; ++x)
      if (level.cell(x, y).slope() && !level.slopeEdge(x, y)) return std::nullopt;
  }
  int count;
  if (!(in >> count) || count < 0 || count > d * d) return std::nullopt;
  for (int i = 0; i < count; ++i) {
    int id, x, y;
    char type;
    if (!(in >> type >> id >> x >> y)) return std::nullopt;
    std::optional<PropKind> prop;
    switch (type) {
      case 'n': prop = decode(id, Deposit::Gold); break;
      case 'd': prop = decode(id, DecorationKind::Wagon); break;
      case 'b': prop = decode(id, BuildingKind::WildDen); break;
      case 'u': prop = decode(id, UnitKind::ElderDragon); break;
      default: return std::nullopt;
    }
    if (!prop || !level.apply(*prop, x, y)) return std::nullopt;
  }
  if (version >= 4) {
    int mode = 0, format = 0;
    size_t actorCount = 0;
    if (!(in >> mode >> format >> actorCount) || mode < 0 || mode > 1 || format < 0 || format > 3 ||
        actorCount > 64) return std::nullopt;
    level.setMode(static_cast<GameMode>(mode));
    level.setPvPFormat(static_cast<PvPFormat>(format));
    for (size_t i = 0; i < actorCount; ++i) {
      LevelActor a;
      int kind = 0, human = 1, ai = 0, clan = 0, race = 0, ev = 0, role = 0;
      std::string safeName;
      if (!(in >> a.id >> kind >> human >> ai >> a.team >> clan >> race
               >> a.primaryBuildingType >> a.primaryUnitType >> ev
               >> a.triggerTime >> a.duration >> a.interval >> role
               >> a.resources.wood >> a.resources.stone >> a.resources.food
               >> a.resources.iron >> a.resources.copper >> a.resources.gold
               >> a.spawnX >> a.spawnY >> safeName)) return std::nullopt;
      if (kind < 0 || kind > 3 || clan < 0 || clan > 3 || race < 0 || race > 3 ||
          ev < 0 || ev > 4 || role < 0 || role > 3) return std::nullopt;
      a.kind = static_cast<ActorKind>(kind);
      a.human = human != 0;
      a.aiControlled = ai != 0;
      a.clan = static_cast<Clan>(clan);
      a.race = static_cast<NonHumanRace>(race);
      a.eventKind = static_cast<EventKind>(ev);
      a.npcRole = static_cast<NpcRole>(role);
      std::replace(safeName.begin(), safeName.end(), '_', ' ');
      a.name = std::move(safeName);
      level.addActor(std::move(a));
    }
  }
  in >> std::ws;
  if (!in.eof()) return std::nullopt;
  return level;
}

}  // namespace radiant