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
constexpr std::string_view HeightCodes = "01s2t3u";
constexpr std::pair<int, int> Neighbors[] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}};

bool flat(Terrain t) {
  return t == Terrain::Grass || t == Terrain::Meadow || t == Terrain::Dirt ||
         t == Terrain::Cobble || t == Terrain::Water || t == Terrain::Sand || t == Terrain::Corrupted;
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
  const int lower = here.height() - 1;
  for (auto [dx, dy] : Neighbors) {
    const auto& neighbor = cell(x + dx, y + dy);
    if (neighbor.height() == lower && neighbor.dry()) return true;
  }
  return false;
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
        if (!t.dry() || t.slope() || t.height() != here.height()) return {area, "Needs level, dry ground"};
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
  if (tool == Tool::Lower && !here.elevated()) return {point, "Point at a raised tile"};
  if (tool == Tool::Raise && !here.slope() && here.height() >= MaxHillHeight)
    return {point, "Already at the highest terrace"};
  if (tool == Tool::Slope && !slopeEdge(x, y)) return {point, "Choose a raised edge beside dry land"};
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
    Elevation next = tile.elevation;
    if (tool == Tool::Raise) {
      if (tile.slope()) {
        // Close the opening at its own terrace.
        next = makeElevation(tile.height(), false);
      } else if (tile.height() < MaxHillHeight) {
        next = makeElevation(tile.height() + 1, false);
      }
    } else if (tool == Tool::Slope) {
      next = makeElevation(tile.height(), true);
    } else {  // Tool::Lower steps one terrace down and clears any ramp.
      next = makeElevation(tile.height() - 1, false);
    }
    if (tile.elevation == next) return false;
    tile.elevation = next;
  }
  // Raising or flooding the last approach makes a slope ordinary high ground.
  // The closed tile keeps its own terrace.
  for (auto [dx, dy] : Neighbors) {
    const int nx = x + dx, ny = y + dy;
    if (nx < 0 || ny < 0 || nx >= diameter_ || ny >= diameter_) continue;
    auto& side = cells_[ny * diameter_ + nx];
    if (side.slope() && !slopeEdge(nx, ny)) side.elevation = makeElevation(side.height(), false);
  }
  // Lowering or flooding a tile can also strand the tile itself if it is a
  // ramp whose lower approach just vanished (e.g. painting water below).
  if (tile.slope() && !slopeEdge(x, y)) tile.elevation = makeElevation(tile.height(), false);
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
    for (int x = 0; x < diameter_; ++x) out << HeightCodes[static_cast<int>(cell(x, y).elevation)];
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
      if (y < foot - face) cells_[index].elevation = Elevation::Raised;
    }
    cells_[(foot - face - 1) * diameter_ + access].elevation = Elevation::Slope;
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
        const auto pos = HeightCodes.find(row[x]);
        if (pos == std::string_view::npos) return std::nullopt;
        auto& t = level.cells_[y * d + x];
        t.elevation = static_cast<Elevation>(pos);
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