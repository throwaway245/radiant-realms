#pragma once

#include "radiant/engine.hpp"

#include <filesystem>
#include <iosfwd>
#include <optional>
#include <variant>

namespace radiant {

struct TileRect {
  int x, y, w{1}, h{1};
  bool contains(int tx, int ty) const {
    return tx >= x && tx < x + w && ty >= y && ty < y + h;
  }
  bool overlaps(TileRect other) const {
    return x < other.x + other.w && x + w > other.x && y < other.y + other.h && y + h > other.y;
  }
  double centerX() const { return (x + w * .5) * TileSize; }
  double centerY() const { return (y + h * .5) * TileSize; }
};

enum class Deposit { Fir, Oak, Berries, Stone, Gold };
using PropKind = std::variant<Deposit, DecorationKind, BuildingKind, UnitKind>;
struct LevelProp {
  PropKind kind;
  int x, y;
  TileRect bounds() const;
};

enum class Tool { Erase };
using Brush = std::variant<Terrain, Elevation, Tool, PropKind>;

inline bool sizedBrush(const Brush& brush) {
  const auto* elevation = std::get_if<Elevation>(&brush);
  return std::holds_alternative<Terrain>(brush) || (elevation && !isSlope(*elevation));
}

struct Target {
  TileRect area;
  const char* error{};
  bool valid() const { return error == nullptr; }
};

// Authored starting conditions only. No fog, clocks, ids, orders or campaign state.
class Level {
 public:
  static constexpr int FileVersion = 2;
  explicit Level(int diameter = 72);
  int diameter() const { return diameter_; }
  const TerrainCell& cell(int x, int y) const;
  Terrain terrain(int x, int y) const { return cell(x, y).terrain; }
  const std::vector<LevelProp>& props() const { return props_; }
  Target preview(const Brush& brush, int x, int y) const;
  bool apply(const Brush& brush, int x, int y);

  bool save(const std::filesystem::path& path) const;
  static std::optional<Level> load(const std::filesystem::path& path);

 private:
  const LevelProp* propAt(int x, int y) const;
  bool isLanding(int x, int y) const;
  const char* checkSlope(Elevation slope, int x, int y) const;
  bool readLegacyHills(std::istream& in);
  int diameter_;
  std::vector<TerrainCell> cells_;
  std::vector<LevelProp> props_;
};

}  // namespace radiant