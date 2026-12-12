#pragma once

#include "radiant/engine.hpp"

#include <filesystem>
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

struct Hill {
  // The south face occupies the four atlas rows below the summit.
  static constexpr int Face = 4;
  TileRect area;
  int stairX;
  int foot() const { return area.y + area.h; }
  bool landing(int x, int y) const {
    return x == stairX && (y == foot() || y == foot() - Face - 1);
  }
};

enum class Deposit { Fir, Oak, Berries, Stone, Gold };
using PropKind = std::variant<Deposit, DecorationKind, BuildingKind, UnitKind>;
struct LevelProp {
  PropKind kind;
  int x, y;
  TileRect bounds() const;
};

enum class Tool { Knoll, Plateau, Mesa, Stairs, Lower, Erase };
using Brush = std::variant<Terrain, Tool, PropKind>;

struct Target {
  TileRect area;
  const char* error{};
  int stairX{-1};
  bool valid() const { return error == nullptr; }
};

// Authored starting conditions only. No fog, clocks, ids, orders or campaign state.
class Level {
 public:
  explicit Level(int diameter = 72);
  int diameter() const { return diameter_; }
  Terrain terrain(int x, int y) const;
  const std::vector<LevelProp>& props() const { return props_; }
  const std::vector<Hill>& hills() const { return hills_; }
  Target preview(const Brush& brush, int x, int y) const;
  bool apply(const Brush& brush, int x, int y);

  bool save(const std::filesystem::path& path) const;
  static std::optional<Level> load(const std::filesystem::path& path);

 private:
  Terrain ground(int x, int y) const;
  const Hill* hillAt(int x, int y) const;
  const LevelProp* propAt(int x, int y) const;
  const char* checkHill(const Hill& hill) const;
  int diameter_;
  std::vector<Terrain> ground_;
  std::vector<Hill> hills_;
  std::vector<LevelProp> props_;
};

}  // namespace radiant