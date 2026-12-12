#include "radiant/level.hpp"

#include <algorithm>
#include <fstream>
#include <stdexcept>
#include <string_view>

namespace radiant {
namespace {
constexpr int MinDiameter = 32, MaxDiameter = 128;
// Indexed by Terrain. Hills, cliffs and ramps live in the separate hill layer.
constexpr std::string_view GroundCodes = "gmdcw---sx.";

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
  ground_.assign(diameter * diameter, Terrain::Void);
  for (int y = 0; y < diameter; ++y) {
    for (int x = 0; x < diameter; ++x) {
      const int dx = 2 * x + 1 - diameter, dy = 2 * y + 1 - diameter;
      if (dx * dx + dy * dy <= diameter * diameter) ground_[y * diameter + x] = Terrain::Grass;
    }
  }
}

Terrain Level::ground(int x, int y) const {
  if (x < 0 || y < 0 || x >= diameter_ || y >= diameter_) return Terrain::Void;
  return ground_[y * diameter_ + x];
}

const Hill* Level::hillAt(int x, int y) const {
  for (const auto& hill : hills_) if (hill.area.contains(x, y)) return &hill;
  return nullptr;
}

const LevelProp* Level::propAt(int x, int y) const {
  for (const auto& prop : props_) if (prop.bounds().contains(x, y)) return &prop;
  return nullptr;
}

Terrain Level::terrain(int x, int y) const {
  const Hill* hill = hillAt(x, y);
  if (!hill) return ground(x, y);
  if (y < hill->foot() - Hill::Face) return Terrain::Hill;
  return x == hill->stairX ? Terrain::Ramp : Terrain::Cliff;
}

const char* Level::checkHill(const Hill& hill) const {
  const auto& a = hill.area;
  if (a.x < 0 || a.y < 0 || a.w < 3 || a.h <= Hill::Face || a.w > diameter_ || a.h > diameter_ ||
      a.x > diameter_ - a.w || a.y > diameter_ - a.h || hill.stairX <= a.x || hill.stairX >= a.x + a.w - 1)
    return "Leave room for the hill and stairs";
  for (const auto& other : hills_) {
    if (a.overlaps(other.area) || a.contains(other.stairX, other.foot()) ||
        other.area.contains(hill.stairX, hill.foot())) return "Hills cannot overlap";
  }
  for (const auto& prop : props_) {
    if (a.overlaps(prop.bounds()) || prop.bounds().contains(hill.stairX, hill.foot())) return "Clear the footprint first";
  }
  for (int y = a.y; y <= hill.foot(); ++y) {
    for (int x = a.x; x < a.x + a.w; ++x) {
      if (y == hill.foot() && x != hill.stairX) continue;
      if (ground(x, y) == Terrain::Void || ground(x, y) == Terrain::Water) return "Choose dry land inside the realm";
    }
  }
  return nullptr;
}

Target Level::preview(const Brush& brush, int x, int y) const {
  const TileRect cell{x, y};
  if (ground(x, y) == Terrain::Void) return {cell, "Outside the realm"};
  const auto* hill = hillAt(x, y);
  if (const auto* paint = std::get_if<Terrain>(&brush)) {
    if (!flat(*paint)) return {cell, "Choose a terrain brush"};
    if (hill) return {cell, "Lower this hill first"};
    if (*paint == Terrain::Water) {
      if (propAt(x, y)) return {cell, "Remove the prop first"};
      for (const auto& h : hills_) if (h.landing(x, y)) return {cell, "Keep the stairs clear"};
    }
    return {cell};
  }
  if (const auto* prop = std::get_if<PropKind>(&brush)) {
    const auto area = LevelProp{*prop, x, y}.bounds();
    const bool high = terrain(x, y) == Terrain::Hill;
    for (int ty = area.y; ty < area.y + area.h; ++ty) {
      for (int tx = area.x; tx < area.x + area.w; ++tx) {
        const auto t = terrain(tx, ty);
        if (t == Terrain::Void || t == Terrain::Water || t == Terrain::Cliff || t == Terrain::Ramp ||
            (t == Terrain::Hill) != high) return {area, "Needs level, dry ground"};
        for (const auto& h : hills_) if (h.landing(tx, ty)) return {area, "Keep the stairs clear"};
      }
    }
    for (const auto& other : props_) {
      if (other.bounds().overlaps(area)) return {area, "Already occupied"};
      if (*prop == PropKind{BuildingKind::Keep} && other.kind == *prop) return {area, "Only one player Keep"};
    }
    return {area};
  }
  const auto tool = std::get<Tool>(brush);
  if (tool == Tool::Erase) {
    const auto* prop = propAt(x, y);
    return prop ? Target{prop->bounds()} : Target{cell, "Point at a prop"};
  }
  if (tool == Tool::Lower || tool == Tool::Stairs) {
    if (!hill) return {cell, "Point at a hill"};
    if (tool == Tool::Lower) return {hill->area};
    const TileRect stairs{x, hill->foot() - Hill::Face, 1, Hill::Face};
    const int y0 = hill->foot();
    if (x == hill->area.x || x == hill->area.x + hill->area.w - 1 || !flat(terrain(x, y0)) ||
        ground(x, y0) == Terrain::Water || propAt(x, y0) || propAt(x, stairs.y - 1))
      return {stairs, "Leave space at both ends"};
    return {stairs};
  }
  const int w = tool == Tool::Knoll ? 5 : tool == Tool::Plateau ? 7 : 11;
  const int h = tool == Tool::Knoll ? 3 : tool == Tool::Plateau ? 5 : 7;
  const auto area = centered(x, y, w, h + Hill::Face);
  return {area, checkHill({area, x}), x};
}

bool Level::apply(const Brush& brush, int x, int y) {
  const auto target = preview(brush, x, y);
  if (!target.valid()) return false;
  if (const auto* paint = std::get_if<Terrain>(&brush)) {
    auto& tile = ground_[y * diameter_ + x];
    if (tile == *paint) return false;
    tile = *paint;
  } else if (const auto* prop = std::get_if<PropKind>(&brush)) {
    props_.push_back({*prop, x, y});
  } else {
    switch (std::get<Tool>(brush)) {
      case Tool::Erase:
        props_.erase(std::find_if(props_.begin(), props_.end(), [&](const LevelProp& p) {
          return p.bounds().contains(x, y);
        }));
        break;
      case Tool::Lower: case Tool::Stairs: {
        auto hill = std::find_if(hills_.begin(), hills_.end(), [&](const Hill& h) { return h.area.contains(x, y); });
        if (std::get<Tool>(brush) == Tool::Lower) hills_.erase(hill);
        else {
          if (hill->stairX == x) return false;
          hill->stairX = x;
        }
        break;
      }
      default: hills_.push_back({target.area, target.stairX}); break;
    }
  }
  return true;
}

bool Level::save(const std::filesystem::path& path) const {
  auto temp = path;
  temp += ".tmp";
  std::ofstream out(temp, std::ios::trunc);
  if (!out) return false;
  out << "RADIANT_LEVEL 1\n" << diameter_ << '\n';
  for (int y = 0; y < diameter_; ++y) {
    for (int x = 0; x < diameter_; ++x) out << GroundCodes[static_cast<int>(ground(x, y))];
    out << '\n';
  }
  out << hills_.size() << '\n';
  for (const auto& h : hills_)
    out << h.area.x << ' ' << h.area.y << ' ' << h.area.w << ' ' << h.area.h << ' ' << h.stairX << '\n';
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

std::optional<Level> Level::load(const std::filesystem::path& path) {
  std::ifstream in(path);
  std::string magic;
  int version, d;
  if (!(in >> magic >> version >> d) || magic != "RADIANT_LEVEL" || version != 1 ||
      d < MinDiameter || d > MaxDiameter) return std::nullopt;
  Level level(d);
  for (auto& t : level.ground_) {
    char code;
    if (!(in >> code)) return std::nullopt;
    auto pos = GroundCodes.find(code);
    if (pos == std::string_view::npos || code == '-' || (code == '.') != (t == Terrain::Void)) return std::nullopt;
    t = static_cast<Terrain>(pos);
  }
  int count;
  if (!(in >> count) || count < 0 || count > d * d) return std::nullopt;
  for (int i = 0; i < count; ++i) {
    Hill h{};
    if (!(in >> h.area.x >> h.area.y >> h.area.w >> h.area.h >> h.stairX) || level.checkHill(h)) return std::nullopt;
    level.hills_.push_back(h);
  }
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