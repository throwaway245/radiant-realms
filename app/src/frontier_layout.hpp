#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string_view>
#include <utility>
#include <vector>

// The Verdant Frontier test level.
//
// A 288 x 224 mountain-ringed valley. The river Azure runs west to east through
// the northern half and is crossed by three bridges. Dawnmere, the player's
// modest home village, sits in the south-east; the Dread camps hold the west,
// north and north-east instead of marching on the village.
namespace radiant::frontier {

constexpr int Width = 288;
constexpr int Height = 224;
constexpr int CenterX = Width / 2;
constexpr int CenterY = Height / 2;

// Dawnmere's centre tile, relative to the centre tile of the map.
constexpr int HomeTileDX = 80;
constexpr int HomeTileDY = 50;
// The same point in pixel-offset tile units from the map's centre pixel.
constexpr double HomeDX = HomeTileDX + 0.5;
constexpr double HomeDY = HomeTileDY + 0.5;

// The home meadow stays clear of the forest so the opening view reads as a
// village in a sunny clearing.
constexpr double HomeClearRX = 12.6;
constexpr double HomeClearRY = 10.4;

constexpr double ValleyRX = 131.0;
constexpr double ValleyRY = 99.5;

using Point = std::pair<double, double>;
using Stroke = std::vector<Point>;

struct Oval {
  double x, y, rx, ry;
};

struct BridgeSpan {
  double x0, y0, x1, y1, halfWidth;
};

enum class PropKind : unsigned char {
  Fence,
  Brazier,
  WarBrazier,
  WheatBed,
  Reed,
  LilyPad,
  Wildflower,
  StandingStone,
  Handcart,
  BridgePost,
  DarkBanner,
  StoneWell
};

struct FrontierProp {
  PropKind kind;
  double dx, dy;
  int variant{0};
};

// Deterministic coordinate hash for organic variation without runtime RNG state.
inline std::uint32_t coordHash(int x, int y, std::uint32_t salt = 0) {
  std::uint32_t h = static_cast<std::uint32_t>(x) * 374761393u +
                    static_cast<std::uint32_t>(y) * 668265263u + salt * 2147483647u;
  h = (h ^ (h >> 13)) * 1274126177u;
  return h ^ (h >> 16);
}

inline double smoothValueNoise(double x, double y, std::uint32_t salt = 0) {
  const int xi = static_cast<int>(std::floor(x));
  const int yi = static_cast<int>(std::floor(y));
  const double fx = x - xi, fy = y - yi;
  const double u = fx * fx * (3.0 - 2.0 * fx);
  const double v = fy * fy * (3.0 - 2.0 * fy);
  auto val = [&](int ix, int iy) {
    return static_cast<double>(coordHash(ix, iy, salt) & 0xffffu) / 65535.0;
  };
  const double a = val(xi, yi), b = val(xi + 1, yi);
  const double c = val(xi, yi + 1), d = val(xi + 1, yi + 1);
  return (a + (b - a) * u) + ((c + (d - c) * u) - (a + (b - a) * u)) * v;
}

inline double segmentDistanceSquared(double x, double y, const Stroke& path) {
  double best = 1e30;
  for (size_t i = 1; i < path.size(); ++i) {
    const auto [ax, ay] = path[i - 1];
    const auto [bx, by] = path[i];
    const double dx = bx - ax, dy = by - ay, den = dx * dx + dy * dy;
    const double t = den > 0 ? std::clamp(((x - ax) * dx + (y - ay) * dy) / den, 0.0, 1.0) : 0.0;
    const double ox = x - ax - dx * t, oy = y - ay - dy * t;
    best = std::min(best, ox * ox + oy * oy);
  }
  return best;
}

inline double ovalDistance(double x, double y, const Oval& o) {
  return std::hypot((x - o.x) / o.rx, (y - o.y) / o.ry) - 1.0;
}

// Organic mountain-ringed valley boundary. Tile coordinates are relative to the
// map's centre tile, so the shape is evaluated with tile-centre offsets.
inline bool outsideValley(int x, int y) {
  if (x < 3 || y < 3 || x >= Width - 3 || y >= Height - 3) return true;
  const double dx = x - CenterX + 0.5, dy = y - CenterY + 0.5;
  const double nx = dx / ValleyRX, ny = dy / ValleyRY;
  const double angle = std::atan2(ny, nx);
  const double rim = 1.0 + 0.026 * std::sin(angle * 4.0 + 0.7) +
                     0.017 * std::cos(angle * 7.0 - 0.4) +
                     0.010 * std::sin(angle * 11.0 + 1.1);
  return std::hypot(nx, ny) > rim;
}

// The Azure River: it leaves Silvermere Lake in the west, winds across the
// northern half of the valley and ends in Eastwater Tarn.
inline const Stroke river{
    {-110, -36}, {-100, -32}, {-90, -28}, {-80, -24}, {-70, -18}, {-60, -10},
    {-52, -6},   {-42, -7},   {-32, -10}, {-22, -11}, {-12, -8},  {-2, -5},
    {8, -4},     {18, -8},    {28, -10},  {38, -8},   {48, -3},   {58, 2},
    {68, 3},     {78, 5},     {88, 7},    {98, 8}};

inline const std::array<Oval, 7> lakes{{
    {-110, -36, 8.5, 5.8},   // Silvermere Lake (west basin)
    {-102, -42, 6.0, 4.2},   // Silvermere north bay
    {-114, -29, 4.2, 3.8},   // Silvermere cove
    {106, 11, 9.5, 6.2},     // Eastwater Tarn (east lobe)
    {98, 8, 5.6, 4.2},       // Eastwater Tarn (outflow lobe)
    {0, 64, 8.8, 5.2},       // Mirror Basin (south)
    {-52, 70, 7.5, 4.8},     // Lily Pond (south-west)
}};

// Three cobbled crossings: King's Bridge on the north highroad, Eastwater
// Bridge on the north-east trail and West Timber Ford on the Ironcrag road.
inline const std::array<BridgeSpan, 3> bridges{{
    {35.0, -3.0, 27.5, -15.5, 2.6},    // King's Bridge
    {86.5, 12.5, 77.5, -3.0, 2.6},     // Eastwater Bridge
    {-49.0, 4.0, -53.5, -14.0, 2.6},   // West Timber Ford
}};

inline bool onBridge(double dx, double dy) {
  for (const auto& b : bridges) {
    const double vx = b.x1 - b.x0, vy = b.y1 - b.y0;
    const double len2 = vx * vx + vy * vy;
    const double t = len2 > 0 ? ((dx - b.x0) * vx + (dy - b.y0) * vy) / len2 : 0.0;
    if (t < 0.0 || t > 1.0) continue;
    const double px = b.x0 + vx * t, py = b.y0 + vy * t;
    if (std::hypot(dx - px, dy - py) <= b.halfWidth) return true;
  }
  return false;
}

inline double riverSignedDistance(double dx, double dy) {
  const double wobble = std::sin(dx * 0.24 + dy * 0.17) * 0.26;
  return std::sqrt(segmentDistanceSquared(dx, dy, river)) - (2.05 + wobble);
}

inline double waterSignedDistance(double dx, double dy) {
  double best = riverSignedDistance(dx, dy);
  for (const auto& lake : lakes) {
    const double d = ovalDistance(dx, dy, lake) * std::min(lake.rx, lake.ry);
    best = std::min(best, d);
  }
  return best;
}

// Dawnmere's cobbled village green. The ellipse is generous enough to sit under
// the hall, cottages and windmill; tracks leave it to join the dirt roads.
inline bool inHomeCobble(double dx, double dy) {
  const double x = dx - HomeDX, y = dy - HomeDY;
  return (x * x) / (9.4 * 9.4) + (y * y) / (8.2 * 8.2) <= 1.0;
}

inline bool inHomeClearing(double dx, double dy) {
  const double x = dx - HomeDX, y = dy - HomeDY;
  return (x * x) / (HomeClearRX * HomeClearRX) + (y * y) / (HomeClearRY * HomeClearRY) < 1.0;
}

// Dirt tracks: the Dawnmere high road to the north-west, the eastern trail to
// Ravenmoor, the south-west road to Blightwood, and the winding link over West
// Timber Ford to Ironcrag. Two northern links join the approaches.
inline const std::vector<Stroke> roads{
    // Dawnmere north highroad -> King's Bridge -> Dreadspire approach
    {{76, 50}, {73, 45}, {68, 39}, {60, 31}, {52, 22}, {44, 13}, {38, 4}, {34, -4},
     {29, -15}, {24, -25}, {18, -35}, {10, -43}, {0, -48}, {-14, -52}, {-30, -54},
     {-46, -54}, {-54, -57}},
    // Dawnmere east trail -> Eastwater Bridge -> Ravenmoor Watch
    {{88, 50}, {92, 44}, {92, 34}, {88, 22}, {84, 10}, {80, -4}, {76, -14}, {66, -28},
     {56, -38}, {48, -46}, {44, -54}, {42, -62}},
    // Dawnmere south-west road -> Blightwood Outpost
    {{73, 53.5}, {66, 55}, {56, 56}, {46, 57}, {36, 58}, {24, 58}, {12, 58}, {0, 55},
     {-14, 52}, {-28, 50}, {-42, 48}, {-54, 50}, {-58, 56}},
    // Blightwood -> West Timber Ford -> Ironcrag Camp
    {{-28, 50}, {-34, 42}, {-42, 32}, {-46, 20}, {-48, 8}, {-49, 2}, {-50, -3},
     {-52, -12}, {-58, -20}, {-62, -27}, {-72, -31}, {-83, -28}, {-90, -18},
     {-92, -8}, {-91, 4}},
    // Highroad link to the Ironcrag road, north of the river
    {{-30, -54}, {-42, -45}, {-56, -38}, {-70, -35}, {-80, -32}, {-85, -28}},
    // Highroad link to Ravenmoor Watch
    {{18, -35}, {28, -44}, {36, -52}, {42, -62}},
};

inline double roadDistance(double dx, double dy) {
  double best = 1e30;
  for (const auto& route : roads) best = std::min(best, segmentDistanceSquared(dx, dy, route));
  return std::sqrt(best) - 1.18;
}

// Sunlit meadow clearings, including the wide home meadow around Dawnmere.
inline const std::array<Oval, 13> meadowGlades{{
    {HomeDX, HomeDY, 25.0, 19.0},  // Dawnmere meadow
    {62, 30, 11, 8},               // Highroad pastures
    {36, 20, 10, 8},               // Goldenspire approach
    {30, 60, 11, 8},               // South pasture
    {6, 78, 10, 7},                // Mirror Basin south shore
    {-26, 42, 12, 8},              // Blightwood march
    {-40, -32, 12, 9},             // Western flats
    {-4, -58, 12, 8},              // Highcrown foot
    {28, -42, 11, 8},              // North-east glade
    {-82, -14, 10, 8},             // Ironcrag approach
    {64, -22, 12, 8},              // Suncrest meadow
    {38, 80, 9, 7},                // South-east shore
    {-82, 40, 10, 8},              // Willow Rise meadow
}};

inline bool isMeadow(double dx, double dy) {
  for (const auto& g : meadowGlades) {
    const double n = (smoothValueNoise(dx * 0.14, dy * 0.14, 17u) - 0.5) * 0.28;
    if (ovalDistance(dx, dy, g) + n <= 0.0) return true;
  }
  const double base = smoothValueNoise(dx * 0.08, dy * 0.08, 31u) * 0.65 +
                      smoothValueNoise(dx * 0.19, dy * 0.19, 73u) * 0.35;
  return base > 0.62;
}

// Dread blight around the four camps. Dawnmere and its meadow lie far outside
// every blight oval.
inline const std::array<Oval, 4> corruptedZones{{
    {-64, -56, 24.0, 18.0},   // Dreadspire Citadel
    {42, -62, 13.0, 10.0},    // Ravenmoor Watch
    {-92, 6, 10.0, 8.0},      // Ironcrag Camp
    {-55, 49, 11.5, 9.0},     // Blightwood Outpost
}};

inline bool isCorrupted(double dx, double dy) {
  for (const auto& z : corruptedZones) {
    const double n = (smoothValueNoise(dx * 0.16, dy * 0.16, 97u) - 0.5) * 0.32;
    if (ovalDistance(dx, dy, z) + n <= 0.0) return true;
  }
  return false;
}

// Hill templates are placed by their top-left tile relative to the map's
// centre tile. Ramps belong to the upper level: a/b/c open onto the level
// immediately below and are validated by the generator before play starts.
struct HillTemplate {
  int dx, dy;
  std::vector<std::string_view> rows;
};

inline const std::vector<HillTemplate>& hillTemplates() {
  static const std::vector<HillTemplate> sculpted{

      {-106, 9, {
          "....111111111....",
          "..111111111111...",
          ".11111222111111..",
          ".111122222b11111.",
          ".111122222b11111.",
          ".11111222111111a.",
          ".11111111111111a.",
          "..11111111111111.",
          "...111111111111..",
          "....1111aa1111...",
          "......11..11.....",
      }},

      {52, -42, {
          "....1111111111...",
          "..1111111111111..",
          ".111111122221111.",
          ".111111222222111.",
          ".11111b222222111.",
          "a11111b222222111.",
          "a111111222222111.",
          ".111111122221111.",
          ".11111111111111..",
          "..111111111111...",
          "....111aa1111....",
      }},

      {-12, -80, {
          "......111111111111111111......",
          "....1111111111111111111111....",
          "..11111111111111111111111111..",
          ".1111111222222222222221111111.",
          ".1111112222222222222222111111.",
          ".1111122222233333322222211111.",
          ".1111122222333333332222211111.",
          "a11111222223333333322222b1111.",
          "a11111222223333333322222b1111.",
          ".1111122222333333332222211111.",
          ".1111122222233cc3322222211111.",
          ".1111112222222222222222111111.",
          ".1111111222222222222221111111.",
          "..11111111111111111111111111..",
          "...111111111111111111111111...",
          ".....111111111aaa11111111.....",
          ".......111111.....11111.......",
      }},

      {-78, 32, {
          "....11111aa1111..",
          "..11111111111111.",
          ".111111111111111.",
          ".111111111111111a",
          ".111111111111111a",
          ".111111111111111.",
          "..1111111111111..",
          "....1111111111...",
      }},

      {32, 26, {
          "....111111aa11111...",
          "..1111111111111111..",
          ".111111111111111111.",
          ".111111122222211111.",
          ".11111b222222221111.",
          "a11111b222222221111.",
          "a111111222222221111.",
          ".111111122222211111.",
          ".111111111111111111.",
          "..1111111111111111..",
          "....111111111111....",
      }},




      {-84, -67, {
          "......111111111111111111111111......",
          "....1111111111111111111111111111....",
          "..11111111111111111111111111111111..",
          ".1111111111111111111111111111111111.",
          ".1111111111111111111111111111111111.",
          ".1111111111111111111111111111111111.",
          ".1111111111111122222222221111111111.",
          ".1111111111111222222222222111111111.",
          ".1111111111112222222222222211111111.",
          ".1111111111112222222222222211111111.",
          ".1111111111112222222222222211111111.",
          ".1111111111112222222222222211111111.",
          ".11111111111b2222222222222211111111.",
          ".11111111111b2222222222222211111111.",
          ".11111111111b2222222222222211111111.",
          ".1111111111112222222222222211111111.",
          ".1111111111111222222222222111111111.",
          ".11111111111111222bbb22221111111111.",
          ".1111111111111111111111111111111111.",
          ".1111111111111111111111111111111111.",
          "a1111111111111111111111111111111111.",
          "a1111111111111111111111111111111111.",
          "a1111111111111111111111111111111111.",
          ".1111111111111111111111111111111111.",
          ".1111111111111111111111111111111111.",
          ".1111111111111111111111111111111111.",
          ".111111111111111111111111111111111..",
          "..1111111111111111111111111111111...",
          "...11111111111111111111111111111....",
          ".....11111111111aaa11111111111......",
          "........111111.......1111111........",
      }},

      {98, -18, {
          "....11111111111....",
          "..111111111111111..",
          ".11111122221111111.",
          ".11111222222b11111.",
          ".11111222222b11111a",
          ".11111222222111111a",
          ".11111122221111111.",
          ".11111111111111111.",
          "..111111111111111..",
          "....11111aa1111....",
      }},

      {18, 64, {
          "....1111aaa11111...",
          "..111111111111111..",
          ".11111111111111111.",
          ".11111111111111111.",
          ".11111111111111111.",
          ".11111111111111111.",
          ".11111111111111111.",
          "..111111111111111..",
          "....11111111111....",
      }},
  };
  return sculpted;
}

// Handcrafted set dressing (braziers, wells, fields, fence rows, reeds, lily
// pads, wildflowers, standing stones and Dread camp markers). Entries are
// sorted by dy once so the renderer can find its visible slice by bisection.
inline const std::vector<FrontierProp>& frontierProps() {
  static const std::vector<FrontierProp> props = [] {
    std::vector<FrontierProp> out;
    auto add = [&](PropKind kind, double dx, double dy, int variant = 0) {
      out.push_back({kind, dx, dy, variant});
    };
    auto local = [&](double x, double y) { return Point{HomeDX + x, HomeDY + y}; };

    // Dawnmere: hearth braziers flanking the hall, a well on the green, and a
    // handcart by the eastern cottages.
    for (const auto& p : std::initializer_list<Point>{
             local(-2.0, -0.1), local(2.0, -0.1), local(-7.2, 3.0), local(7.2, 3.0)}) {
      add(PropKind::Brazier, p.first, p.second);
    }
    add(PropKind::StoneWell, HomeDX - 2.2, HomeDY + 2.8);
    add(PropKind::Handcart, HomeDX + 2.9, HomeDY + 2.0, 0);
    add(PropKind::Fence, HomeDX - 8.4, HomeDY + 9.2);
    add(PropKind::Fence, HomeDX - 7.4, HomeDY + 9.2);
    add(PropKind::Fence, HomeDX - 6.4, HomeDY + 9.2);

    // The terraced wheat field east of the windmill, fenced on its north and
    // south edges. The beds sit outside the cobbles.
    for (int i = 0; i < 5; ++i) {
      add(PropKind::Fence, HomeDX + 8.7 + i * 1.0, HomeDY + 3.9);
      add(PropKind::Fence, HomeDX + 8.7 + i * 1.0, HomeDY + 8.3);
    }
    for (int row = 0; row < 3; ++row) for (int col = 0; col < 4; ++col) {
      add(PropKind::WheatBed, HomeDX + 9.2 + col * 1.0, HomeDY + 4.8 + row * 1.15, (row + col) & 1);
    }

    // Wildflowers in the sunny home meadow and a few farther glades.
    for (const auto& p : std::initializer_list<Point>{
             local(-11.5, 6.5), local(-12.6, 1.0), local(-13.5, -3.0), local(-4.5, -12.5),
             local(5.5, -11.5), local(14.0, -8.5), local(15.0, 0.5), local(14.5, 10.0),
             local(8.0, 11.5), local(-4.0, 12.5), local(-10.5, 11.0), local(11.0, 13.0)}) {
      add(PropKind::Wildflower, p.first, p.second, static_cast<int>(out.size()) & 1);
    }
    for (const auto& p : std::initializer_list<Point>{
             {62, 30}, {64, 29}, {36, 20}, {34, 60}, {10, 76}, {-26, 40}, {-40, -32},
             {-4, -58}, {28, -42}, {-82, -14}, {64, -22}, {38, 80}, {-82, 40}, {4, 54}}) {
      add(PropKind::Wildflower, p.first, p.second, static_cast<int>(out.size()) & 1);
    }

    // A ring of weathered standing stones on the south-west meadow.
    for (int i = 0; i < 7; ++i) {
      const double a = static_cast<double>(i) * 6.28318530718 / 7.0 + 0.4;
      add(PropKind::StandingStone, -30.0 + std::cos(a) * 3.4, 64.0 + std::sin(a) * 2.6, i);
    }

    // Reeds trace both banks of the Azure and the tarn / pond shallows.
    for (size_t i = 1; i + 1 < river.size(); i += 2) {
      const auto [ax, ay] = river[i - 1];
      const auto [bx, by] = river[i + 1];
      const double len = std::max(0.001, std::hypot(bx - ax, by - ay));
      const double nx = -(by - ay) / len, ny = (bx - ax) / len;
      for (double side : {-1.0, 1.0}) {
        add(PropKind::Reed, river[i].first + nx * side * 2.35,
            river[i].second + ny * side * 2.35, static_cast<int>(out.size()) & 1);
      }
    }
    for (size_t lakeId : {3u, 4u, 5u, 6u}) {
      const auto& lake = lakes[lakeId];
      for (double t : {-0.42, 0.36, 0.05}) {
        add(PropKind::LilyPad, lake.x + lake.rx * t, lake.y + lake.ry * (t * 0.7 - 0.12),
            static_cast<int>(out.size()) & 1);
      }
    }

    // Timber railings along both sides of each bridge.
    for (const auto& b : bridges) {
      const double vx = b.x1 - b.x0, vy = b.y1 - b.y0;
      const double len = std::hypot(vx, vy);
      const double nx = -vy / len, ny = vx / len;
      const int steps = std::max(3, static_cast<int>(std::round(len / 1.7)));
      for (int i = 0; i <= steps; ++i) {
        const double t = static_cast<double>(i) / steps;
        const double px = b.x0 + vx * t, py = b.y0 + vy * t;
        add(PropKind::BridgePost, px + nx * (b.halfWidth + 0.15), py + ny * (b.halfWidth + 0.15));
        add(PropKind::BridgePost, px - nx * (b.halfWidth + 0.15), py - ny * (b.halfWidth + 0.15));
      }
    }

    // Dread camp standards and war braziers marking each blight.
    auto campRing = [&](double cx, double cy, double halfW, double halfH) {
      add(PropKind::WarBrazier, cx, cy + halfH + 1.1);
      for (double side : {-1.0, 1.0}) {
        add(PropKind::WarBrazier, cx + side * halfW, cy + halfH + 0.8);
        add(PropKind::DarkBanner, cx + side * halfW * 0.82, cy - halfH);
      }
    };
    campRing(-64.5, -56.5, 13.0, 11.0);  // Dreadspire Citadel
    campRing(42.5, -63.0, 11.0, 8.5);    // Ravenmoor Watch
    campRing(-91.5, 7.0, 8.5, 6.5);      // Ironcrag Camp
    campRing(-56.5, 50.0, 8.5, 6.5);     // Blightwood Outpost

    std::stable_sort(out.begin(), out.end(), [](const FrontierProp& a, const FrontierProp& b) {
      return a.dy < b.dy;
    });
    return out;
  }();
  return props;
}

}  // namespace radiant::frontier
