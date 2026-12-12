#include "radiant/level.hpp"

#include <algorithm>
#include <fstream>
#include <stdexcept>
#include <string_view>

namespace radiant {
namespace {
constexpr int MinDiameter = 32, MaxDiameter = 128;
constexpr std::string_view GroundCodes = "gmdcwsx-.";
constexpr std::string_view ElevationCodes = "01nesw";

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
  cells_.assign(diameter * diameter, {Terrain::Void});
  for (int y = 0; y < diameter; ++y) {
    for (int x = 0; x < diameter; ++x) {
      const int dx = 2 * x + 1 - diameter, dy = 2 * y + 1 - diameter;
      if (dx * dx + dy * dy <= diameter * diameter) cells_[y * diameter + x].terrain = Terrain::Grass;
    }
  }
}

const TerrainCell& Level::cell(int x, int y) const {
  static const TerrainCell outside{Terrain::Void};
  if (x < 0 || y < 0 || x >= diameter_ || y >= diameter_) return outside;
  return cells_[y * diameter_ + x];
}

const LevelProp* Level::propAt(int x, int y) const {
  for (const auto& prop : props_) if (prop.bounds().contains(x, y)) return &prop;
  return nullptr;
}

bool Level::isLanding(int x, int y) const {
  return slopeLanding(x, y, [&](int tx, int ty) -> const TerrainCell& { return cell(tx, ty); });
}

const char* Level::checkSlope(Elevation slope, int x, int y) const {
  if (cell(x, y).elevation == Elevation::Ground) return "Raise this tile first";
  const auto [dx, dy] = TileSides[downhillSide(slope)];
  const auto& lower = cell(x + dx, y + dy);
  const auto& upper = cell(x - dx, y - dy);
  if (!dryLand(lower.terrain) || lower.elevation != Elevation::Ground || upper.elevation != Elevation::Raised)
    return "Needs low ground ahead and high ground behind";
  if (propAt(x + dx, y + dy) || propAt(x - dx, y - dy)) return "Keep both slope landings clear";
  return nullptr;
}

Target Level::preview(const Brush& brush, int x, int y) const {
  const TileRect point{x, y};
  const auto& here = cell(x, y);
  if (here.terrain == Terrain::Void) return {point, "Outside the realm"};
  if (const auto* paint = std::get_if<Terrain>(&brush)) {
    if (*paint != Terrain::Water && !dryLand(*paint)) return {point, "Choose a terrain brush"};
    if (*paint == Terrain::Water) {
      if (here.elevation != Elevation::Ground) return {point, "Lower this tile first"};
      if (propAt(x, y)) return {point, "Remove the prop first"};
      if (isLanding(x, y)) return {point, "Keep the slope landing dry"};
    }
    return {point};
  }
  if (const auto* elevation = std::get_if<Elevation>(&brush)) {
    if (!dryLand(here.terrain)) return {point, "Choose dry land"};
    if (here.elevation != *elevation && propAt(x, y)) return {point, "Clear this tile first"};
    return {point, isSlope(*elevation) ? checkSlope(*elevation, x, y) : nullptr};
  }
  if (const auto* prop = std::get_if<PropKind>(&brush)) {
    const auto area = LevelProp{*prop, x, y}.bounds();
    for (int ty = area.y; ty < area.y + area.h; ++ty) {
      for (int tx = area.x; tx < area.x + area.w; ++tx) {
        const auto& t = cell(tx, ty);
        if (!dryLand(t.terrain) || isSlope(t.elevation) || t.elevation != here.elevation)
          return {area, "Needs level, dry ground"};
        if (isLanding(tx, ty)) return {area, "Keep the slope landing clear"};
      }
    }
    for (const auto& other : props_) {
      if (other.bounds().overlaps(area)) return {area, "Already occupied"};
      if (*prop == PropKind{BuildingKind::Keep} && other.kind == *prop) return {area, "Only one player Keep"};
    }
    return {area};
  }
  const auto* prop = propAt(x, y);
  return prop ? Target{prop->bounds()} : Target{point, "Point at a prop"};
}

bool Level::apply(const Brush& brush, int x, int y) {
  const auto target = preview(brush, x, y);
  if (!target.valid()) return false;
  auto& here = cells_[y * diameter_ + x];
  if (const auto* paint = std::get_if<Terrain>(&brush)) {
    if (here.terrain == *paint) return false;
    here.terrain = *paint;
  } else if (const auto* elevation = std::get_if<Elevation>(&brush)) {
    if (here.elevation == *elevation) return false;
    here.elevation = *elevation;
    // Reshaping either landing restores any orphaned slope to a flat summit.
    for (auto [dx, dy] : TileSides) {
      const int nx = x + dx, ny = y + dy;
      const auto near = cell(nx, ny).elevation;
      if (isSlope(near) && checkSlope(near, nx, ny)) cells_[ny * diameter_ + nx].elevation = Elevation::Raised;
    }
  } else if (const auto* prop = std::get_if<PropKind>(&brush)) {
    props_.push_back({*prop, x, y});
  } else {
    props_.erase(std::find_if(props_.begin(), props_.end(), [&](const LevelProp& p) {
      return p.bounds().contains(x, y);
    }));
  }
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
    for (int x = 0; x < diameter_; ++x) out << ElevationCodes[static_cast<int>(cell(x, y).elevation)];
    out << '\n';
  }
  out << props_.size() << '\n';
  for (const auto& p : props_) {
    out << "ndbu"[p.kind.index()] << ' ' << std::visit([](auto k) { return static_cast<int>(k); }, p.kind)
        << ' ' << p.x << ' ' << p.y << '\n';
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
  int count;
  if (!(in >> count) || count < 0 || count > diameter_ * diameter_) return false;
  std::vector<bool> reserved(cells_.size());
  for (int i = 0; i < count; ++i) {
    constexpr int OldFaceRows = 4;
    TileRect area{};
    int entrance;
    if (!(in >> area.x >> area.y >> area.w >> area.h >> entrance) ||
        area.x < 0 || area.y < 0 || area.w < 3 || area.h <= OldFaceRows ||
        area.x >= diameter_ || area.y >= diameter_ || area.w > diameter_ - area.x ||
        area.h >= diameter_ - area.y || entrance <= area.x || entrance >= area.x + area.w - 1) return false;
    const int foot = area.y + area.h, rim = foot - OldFaceRows;
    for (int y = area.y; y <= foot; ++y) for (int x = area.x; x < area.x + area.w; ++x) {
      if (y == foot && x != entrance) continue;
      const auto index = y * diameter_ + x;
      if (reserved[index] || !dryLand(cells_[index].terrain)) return false;
      reserved[index] = true;
      if (y < rim) cells_[index].elevation = Elevation::Raised;
      else if (y == rim && x == entrance) cells_[index].elevation = Elevation::SlopeSouth;
    }
  }
  return true;
}

std::optional<Level> Level::load(const std::filesystem::path& path) {
  std::ifstream in(path);
  std::string magic;
  int version, d;
  if (!(in >> magic >> version >> d) || magic != "RADIANT_LEVEL" || (version != 1 && version != FileVersion) ||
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
    for (auto& t : level.cells_) {
      char code;
      if (!(in >> code)) return std::nullopt;
      const auto pos = ElevationCodes.find(code);
      if (pos == std::string_view::npos || (pos != 0 && !dryLand(t.terrain))) return std::nullopt;
      t.elevation = static_cast<Elevation>(pos);
    }
    for (int y = 0; y < d; ++y) for (int x = 0; x < d; ++x) {
      const auto elevation = level.cell(x, y).elevation;
      if (isSlope(elevation) && level.checkSlope(elevation, x, y)) return std::nullopt;
    }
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
      case 'b': prop = decode(id, BuildingKind::EnemyTower); break;
      case 'u': prop = decode(id, UnitKind::DreadWarlord); break;
      default: return std::nullopt;
    }
    if (!prop || !level.apply(*prop, x, y)) return std::nullopt;
  }
  in >> std::ws;
  if (!in.eof()) return std::nullopt;
  return level;
}

}  // namespace radiant