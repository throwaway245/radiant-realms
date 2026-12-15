#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string_view>
#include <utility>
#include <vector>

namespace radiant::frontier {

// Expanded circular-valley campaign test level (up from 224x192).
constexpr int Width = 256;
constexpr int Height = 256;
constexpr int CenterX = Width / 2;
constexpr int CenterY = Height / 2;
constexpr double ValleyRadius = 118.5;

// Cloverbrook: the player's small starting village in the southeast quadrant
// (offsets in tiles from the map center; .5 aligns the 3x3 Keep to the grid).
constexpr double VillageX = 54.5;
constexpr double VillageY = 54.5;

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

// Organic circular mountain-ringed valley boundary.
inline bool outsideValley(int x, int y) {
  if (x < 3 || y < 3 || x >= Width - 3 || y >= Height - 3) return true;
  const double dx = x - CenterX + 0.5, dy = y - CenterY + 0.5;
  const double angle = std::atan2(dy, dx);
  const double rim = 1.0 + 0.024 * std::sin(angle * 5.0 + 0.6) +
                     0.015 * std::cos(angle * 8.0 - 0.9) +
                     0.010 * std::sin(angle * 13.0 + 1.2);
  return std::hypot(dx, dy) > ValleyRadius * rim;
}

// Two sweeping diagonal rivers divide Briarvale into three campaign tiers:
// 1. Silverwind River frames the peaceful southeast Cloverbrook homeland.
inline const Stroke silverwindRiver{
    {122, 2}, {104, 7}, {86, 11}, {66, 14}, {48, 19}, {34, 26}, {24, 34},
    {16, 45}, {10, 58}, {3, 74},  {-4, 90}, {-10, 106}, {-14, 122}};

// 2. Duskwater River guards the corrupted northwest Ashen Dreadlands.
inline const Stroke duskwaterRiver{
    {12, -122}, {7, -104}, {1, -86},  {-6, -68}, {-13, -50}, {-22, -33},
    {-34, -19}, {-50, -10}, {-68, -6}, {-86, -2}, {-104, 2},  {-122, 6}};

inline const std::array<Oval, 10> lakes{{
    {76.0, 61.0, 6.4, 4.6},    // Clover Pond (east of the starting village)
    {-18.0, 22.0, 12.5, 8.2},  // Mirrorheart Lake (main west basin)
    {-9.0, 25.0, 8.2, 6.0},    // Mirrorheart Lake (east bay)
    {30.0, -64.0, 13.0, 8.4},  // Crystalmere Lake (main northern basin)
    {40.0, -60.0, 8.2, 6.0},   // Crystalmere Lake (east cove)
    {-38.0, 66.0, 7.6, 5.0},   // Sunhollow Oasis (southwest dunes)
    {88.0, 10.0, 8.5, 5.0},    // Willowbend Basin (east Silverwind widening)
    {-1.0, 83.0, 7.8, 5.0},    // Southmere Pool (south Silverwind widening)
    {-4.0, -72.0, 8.2, 5.2},   // Gloomveil Tarn (north Duskwater widening)
    {-88.0, -34.0, 6.5, 4.6},  // Ashfen Pool (northwest Dreadlands)
}};

// Scenic islets resting inside Mirrorheart Lake and Crystalmere Lake.
inline bool onLakeIslet(double dx, double dy) {
  return std::hypot((dx + 17.5) / 3.0, (dy - 22.0) / 2.3) <= 1.0 ||
         std::hypot((dx - 30.5) / 2.8, (dy + 64.0) / 2.1) <= 1.0;
}

// Six wide cobbled bridges spanning the Silverwind (3) and Duskwater (3) rivers.
inline const std::array<BridgeSpan, 6> bridges{{
    {32.2, 34.0, 25.8, 26.0, 2.55},    // Cloverford Bridge (SE -> Crossroads)
    {67.0, 18.8, 65.0, 9.2, 2.40},     // Eastmill Bridge (SE -> NE Pinewoods)
    {14.6, 60.0, 5.4, 56.0, 2.40},     // Southreed Bridge (SE -> SW Frontier)
    {-30.7, -15.0, -37.3, -23.0, 2.60},// Duskspan Bridge (Center -> Dreadlands)
    {-8.4, -47.9, -17.6, -52.1, 2.40}, // Northmire Bridge (North -> Dreadspire E)
    {-74.9, 0.6, -77.1, -9.0, 2.40},   // Westford Bridge (SW -> Dreadlands W)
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
  const double wobble = std::sin(dx * 0.21 + dy * 0.16) * 0.24;
  const double d2 = std::min(segmentDistanceSquared(dx, dy, silverwindRiver),
                             segmentDistanceSquared(dx, dy, duskwaterRiver));
  return std::sqrt(d2) - (2.10 + wobble);
}

inline double waterSignedDistance(double dx, double dy) {
  if (onLakeIslet(dx, dy)) return 1.5;
  double best = riverSignedDistance(dx, dy);
  for (const auto& lake : lakes) {
    const double d = ovalDistance(dx, dy, lake) * std::min(lake.rx, lake.ry);
    best = std::min(best, d);
  }
  return best;
}

// Modest cobbled village green, central ruined crossroads, and ancient shrines.
inline bool inCobblePlaza(double dx, double dy) {
  // Cloverbrook village green and Keep doorstep (no grand castle avenues).
  if (std::hypot((dx - VillageX) / 2.5, (dy - VillageY) / 2.1) <= 1.0) return true;
  if (std::hypot((dx - (VillageX - 0.5)) / 3.6, (dy - (VillageY + 2.2)) / 2.2) <= 1.0) return true;
  // Wayfarer's Crossroads — ancient central meeting circle.
  if (std::hypot((dx - 4.0) / 5.2, (dy - 4.0) / 4.4) <= 1.0) return true;
  // Starfall Crown L3 summit sanctuary.
  if (std::hypot((dx - 12.5) / 3.0, (dy + 24.5) / 2.1) <= 1.0) return true;
  // Dreadspire Citadel L2 throne dais.
  if (std::hypot((dx + 58.5) / 4.2, (dy + 59.8) / 3.5) <= 1.0) return true;
  // Sunhollow Oasis waystone plinth.
  if (std::hypot((dx + 26.5) / 2.2, (dy - 65.5) / 1.8) <= 1.0) return true;
  return false;
}

// Winding dirt roads linking Cloverbrook to all six bridges, landmarks, and camps.
inline const std::vector<Stroke> roads{
    // Main Frontier Highroad: Cloverbrook -> Cloverford -> Crossroads -> Duskspan -> Dreadspire S
    {{54.5, 51.8}, {50.0, 47.0}, {42.0, 41.0}, {32.2, 34.0}, {25.8, 26.0}, {17.0, 16.5},
     {9.5, 9.0},   {4.0, 4.0},   {-6.0, -1.0}, {-18.5, -7.5}, {-30.7, -15.0},
     {-37.3, -23.0}, {-45.0, -30.5}, {-53.0, -37.5}, {-58.0, -45.0}},
    // Eastmill Road: Cloverbrook -> Eastmill Bridge -> NE Pinewoods -> Cinderfang
    {{54.5, 51.8}, {59.5, 43.0}, {64.0, 32.0}, {67.0, 18.8}, {65.0, 9.2},
     {62.0, -4.0}, {60.0, -17.0}, {60.0, -32.0}, {63.0, -45.5}},
    // Sunmeadow Bluff & Highpine Ridge quarry spurs
    {{64.0, 32.0}, {74.0, 32.5}},
    {{60.0, -16.5}, {74.0, -16.5}},
    // Southreed Road: Cloverbrook -> Southreed Bridge -> Reedwatch -> Oasis -> Thornmire
    {{51.5, 56.0}, {42.0, 56.0}, {29.0, 58.0}, {14.6, 60.0}, {5.4, 56.0},
     {-5.0, 55.0}, {-14.0, 57.0}, {-24.0, 57.0}, {-38.0, 56.0}, {-54.0, 50.0}, {-66.5, 43.5}},
    // Briarwatch Rise spur (SE homeland)
    {{33.0, 57.5}, {33.0, 72.0}},
    // Sunhollow Oasis -> Redrock Mesa north ramp
    {{-24.0, 57.0}, {-26.5, 65.5}, {-34.0, 73.0}, {-49.0, 76.0}},
    // Western Flank Road: Thornmire -> Westford Bridge -> Dreadspire South Approach
    {{-68.0, 38.5}, {-71.5, 21.0}, {-74.9, 0.6}, {-77.1, -9.0},
     {-67.5, -19.0}, {-62.5, -33.0}, {-58.0, -44.5}},
    // Ashenwatch Ridge spur
    {{-67.5, -19.0}, {-73.0, -19.5}},
    // Crossroads -> Starfall Crown south ramp
    {{4.0, 4.0}, {8.5, -5.0}, {12.5, -16.0}},
    // Crossroads -> Briarhollow Outpost -> Eastmill Road
    {{4.0, 4.0}, {18.0, -2.0}, {32.0, -8.0}, {45.0, -14.5}, {60.0, -17.0}},
    // Crossroads -> Mirrorheart East Shore -> Southreed Road
    {{4.0, 4.0}, {3.0, 18.0}, {2.0, 34.0}, {-3.5, 46.0}, {-8.0, 55.0}},
    // Crossroads -> Wayfarer's Bluff (north of Mirrorheart Lake)
    {{-6.0, -1.0}, {-18.0, 5.5}, {-30.0, 11.5}, {-37.0, 12.5}},
    // Northern Highland Road: Eastmill -> Crystalmere -> Northmire Bridge -> Dreadspire E
    {{60.0, -32.0}, {44.0, -42.0}, {30.0, -49.0}, {12.0, -48.0},
     {-8.4, -47.9}, {-17.6, -52.1}, {-30.0, -53.0}, {-41.0, -53.0}},
    // Starfall Crown east ramp & Crystalmere fishing jetty spurs
    {{27.0, -24.5}, {33.0, -34.0}, {30.0, -49.0}},
    {{30.0, -49.0}, {30.0, -55.0}},
    // Frostpine Crag trail (west around Crystalmere Lake)
    {{12.0, -48.0}, {11.0, -65.0}, {18.0, -75.5}, {27.0, -80.0}},
    // Mossback Knoll trail
    {{32.0, -8.0}, {34.0, 2.0}, {38.0, 6.5}},
};

// Narrow rustic footpaths tying Cloverbrook's cottages, windmill, and pond together.
inline const std::vector<Stroke> villageLanes{
    {{54.0, 56.5}, {49.0, 55.5}, {48.0, 54.0}},
    {{54.5, 56.5}, {60.0, 56.5}, {61.5, 55.5}},
    {{58.0, 56.0}, {59.5, 53.5}},
    {{60.5, 59.0}, {64.5, 61.8}, {69.2, 61.2}},
    {{54.5, 56.5}, {54.5, 62.5}},
};

inline double roadDistance(double dx, double dy) {
  double best = 1e30;
  for (const auto& route : roads) best = std::min(best, segmentDistanceSquared(dx, dy, route));
  double d = std::sqrt(best) - 1.15;
  for (const auto& lane : villageLanes) {
    d = std::min(d, std::sqrt(segmentDistanceSquared(dx, dy, lane)) - 0.58);
  }
  return d;
}

// Warm sandy Sunhollow Dunes basin in the southwest (framing Sunhollow Oasis & Redrock Mesa).
inline bool isDuneBasin(double dx, double dy) {
  const double n = (smoothValueNoise(dx * 0.13, dy * 0.13, 59u) - 0.5) * 0.30;
  if (ovalDistance(dx, dy, {-41.0, 69.0, 20.5, 16.5}) + n <= 0.0) return true;
  if (ovalDistance(dx, dy, {-51.0, 79.0, 14.0, 10.5}) + n <= 0.0) return true;
  return false;
}

inline bool isOasisFringe(double dx, double dy) {
  const double d = ovalDistance(dx, dy, {-38.0, 66.0, 7.6, 5.0}) * 5.0;
  return d > 1.1 && d <= 3.6;
}

// Corrupted soil surrounding Dreadspire Citadel, the NW Dreadlands, and outlying camps.
inline const std::array<Oval, 9> corruptedZones{{
    {-59.0, -59.0, 27.0, 23.0},  // Dreadspire Citadel heart
    {-45.0, -31.0, 13.5, 11.0},  // Grimfang Gate bridgehead
    {-78.0, -24.0, 16.0, 12.5},  // Ashenwatch & Ashfen blight
    {-32.0, -53.0, 12.0, 9.5},   // Northmire blight tendril
    {-54.0, -42.0, 13.0, 10.0},  // Dreadspire southern approach
    {-14.0, 54.0, 8.5, 7.0},     // Reedwatch Camp (S-Central)
    {46.0, -16.0, 10.5, 8.5},    // Briarhollow Outpost (E-Central)
    {-69.0, 41.0, 12.0, 9.5},    // Thornmire Redoubt (SW)
    {64.0, -48.0, 12.0, 9.5},    // Cinderfang Encampment (NE)
}};

inline double corruptedSignedDistance(double dx, double dy) {
  double best = 1e30;
  const double n = (smoothValueNoise(dx * 0.16, dy * 0.16, 97u) - 0.5) * 0.30;
  for (const auto& z : corruptedZones) {
    best = std::min(best, (ovalDistance(dx, dy, z) + n) * std::min(z.rx, z.ry));
  }
  return best;
}

inline bool isCorrupted(double dx, double dy) {
  return corruptedSignedDistance(dx, dy) <= 0.0;
}

// Sunlit meadow clearings (stitched smoothly onto Grass via the 3x3 patch atlas).
inline const std::array<Oval, 14> meadowGlades{{
    {54.5, 54.5, 19.0, 15.0},   // Cloverbrook Village green & buildable pasture
    {44.0, 40.0, 12.0, 9.0},    // Cloverford South Meadow
    {62.0, 34.0, 11.0, 9.0},    // Eastmill South Pasture
    {33.0, 74.0, 13.0, 9.0},    // Briarwatch Meadowlands
    {82.0, 33.0, 10.0, 7.0},    // Sunmeadow Bluff top
    {4.0, 4.0, 15.0, 12.0},     // Wayfarer's Crossroads vale
    {18.0, 16.0, 11.0, 8.5},    // Cloverford North Glade
    {-4.0, 34.0, 10.0, 8.0},    // Mirrorheart South Glade
    {13.0, -24.0, 14.0, 9.5},   // Starfall Crown alpine meadow
    {45.0, 6.0, 10.0, 7.5},     // Mossback Knoll lawn
    {-46.0, 13.0, 11.0, 8.0},   // Wayfarer's Bluff meadow
    {30.0, -49.0, 12.0, 8.0},   // Crystalmere South Glade
    {27.0, -85.0, 10.0, 6.5},   // Frostpine Crag glade
    {83.0, -16.0, 10.0, 7.0},   // Highpine Ridge clearing
}};

inline bool isMeadow(double dx, double dy) {
  if (isOasisFringe(dx, dy)) return true;
  // Leave a slim Grass band before corrupted soil so both 3x3 patch atlases stitch cleanly.
  if (corruptedSignedDistance(dx, dy) < 2.2) return false;
  const double n = (smoothValueNoise(dx * 0.14, dy * 0.14, 17u) - 0.5) * 0.26;
  for (const auto& g : meadowGlades) {
    if (ovalDistance(dx, dy, g) + n <= 0.0) return true;
  }
  const double base = smoothValueNoise(dx * 0.075, dy * 0.075, 31u) * 0.65 +
                      smoothValueNoise(dx * 0.18, dy * 0.18, 73u) * 0.35;
  return base > 0.63;
}

// Keep the starting village's wheat patch clear of trees and stray wildflowers.
inline bool inVillageWheatField(double dx, double dy) {
  return dx >= 63.2 && dx <= 68.4 && dy >= 54.6 && dy <= 61.6;
}

// Handcrafted multi-level hill templates with beveled L1/L2/L3 rims:
// '.' = unchanged, '1'/'2'/'3' = flat summit at that elevation,
// 'a'/'b'/'c' = walkable ramp at elevation 1/2/3 connecting to elevation - 1.
struct HillTemplate {
  int dx, dy;
  std::vector<std::string_view> rows;
};

inline const std::vector<HillTemplate>& hillTemplates() {
  static const std::vector<HillTemplate> sculpted{
      // 1. Sunmeadow Bluff (SE): Gentle L1 terrace NE of Cloverbrook Village
      {74, 28, {
          "....111111111....",
          "..1111111111111..",
          ".111111111111111.",
          ".111111111111111.",
          "a111111111111111.",
          "a111111111111111.",
          ".111111111111111.",
          ".111111111111111.",
          "..1111111111111..",
          "....111aaa111....",
      }},
      // 2. Briarwatch Rise (S/SE): L1 -> L2 homeland ridge SW of Cloverbrook
      {24, 72, {
          "....1111aaa1111....",
          "..111111111111111..",
          ".11111111111111111.",
          ".11111222222111111.",
          ".11112222222b11111a",
          ".11112222222b11111a",
          ".11112222222111111.",
          ".11111222221111111.",
          ".11111111111111111.",
          "..111111111111111..",
          "....11111111111....",
      }},
      // 3. Starfall Crown (Central-North): Grand 3-tier ancient sanctuary mesa (L1 -> L2 -> L3)
      {-2, -32, {
          "......111111111111111111......",
          "....1111111111111111111111....",
          "..11111111111111111111111111..",
          ".1111111222222222222221111111.",
          ".1111112222222222222222111111.",
          ".1111122222233333322222211111.",
          ".1111122222333333332222211111.",
          "a1111b222223333333322222b1111a",
          "a1111b222223333333322222b1111a",
          ".1111122222333333332222211111.",
          ".1111122222233cc3322222211111.",
          ".1111112222222222222222111111.",
          ".1111111222222222222221111111.",
          "..11111111111111111111111111..",
          "...111111111111111111111111...",
          "....1111111111111111111111....",
          "......1111111aaa11111111......",
      }},
      // 4. Highpine Ridge (E/NE): L1 -> L2 timber-and-gold plateau north of Willowbend
      {74, -22, {
          "....111111111111....",
          "..1111111111111111..",
          ".111111111111111111.",
          ".111111222222211111.",
          ".111112222222221111.",
          "a1111b2222222221111.",
          "a1111b2222222221111.",
          ".111112222222221111.",
          ".111111222222211111.",
          ".111111111111111111.",
          "..1111111111111111..",
          "....11111aa11111....",
      }},
      // 5. Wayfarer's Bluff (Central-West): L1 -> L2 overlook west of Mirrorheart Lake
      {-55, 8, {
          "....11111111111....",
          "..111111111111111..",
          ".11111111111111111.",
          ".11111222222111111.",
          ".11112222222b11111a",
          ".11112222222b11111a",
          ".11112222222111111.",
          ".11111222221111111.",
          ".11111111111111111.",
          "..111111111111111..",
          "....1111aa11111....",
      }},
      // 6. Redrock Mesa (SW): L1 -> L2 sandy mesa rising south of Sunhollow Oasis
      {-58, 76, {
          "....1111aaa11111....",
          "..1111111111111111..",
          ".111111111111111111.",
          ".11111122bb22211111.",
          ".111112222222221111.",
          ".111112222222221111a",
          ".111112222222221111a",
          ".111112222222221111.",
          ".111111222222211111.",
          ".111111111111111111.",
          "..1111111111111111..",
          "....111111111111....",
      }},
      // 7. Mossback Knoll (Central-East): Compact L1 bluff between the SE bridges
      {38, 2, {
          "...1111111111...",
          "..111111111111..",
          ".11111111111111.",
          ".11111111111111.",
          "a11111111111111.",
          "a11111111111111.",
          ".11111111111111.",
          "..111111111111..",
          "....111aa111....",
      }},
      // 8. Frostpine Crag (Far North): L1 -> L2 ridge north of Crystalmere Lake
      {18, -90, {
          "....11111111111....",
          "..111111111111111..",
          ".11111111111111111.",
          ".11111222222211111.",
          ".11112222222221111.",
          ".11112222222221111.",
          ".11112222222221111.",
          ".1111122bb22211111.",
          ".11111111111111111.",
          "..111111111111111..",
          "....1111aaa1111....",
      }},
      // 9. Ashenwatch Ridge (NW): L1 -> L2 corrupted crag between Westford & Ashfen Pool
      {-90, -24, {
          "....1111111111....",
          "..11111111111111..",
          ".1111111111111111.",
          ".1111122222111111.",
          ".1111222222b11111a",
          ".1111222222b11111a",
          ".1111222222111111.",
          ".1111122221111111.",
          ".1111111111111111.",
          "..11111111111111..",
          "....1111111111....",
      }},
      // 10. Dreadspire Citadel (Far NW): Commanding 2-tier corrupted enemy acropolis.
      //     Stronghold at (-58.5, -60.5) on L2; Huts at (-70, -58), (-47, -64) and
      //     Towers at (-46, -56), (-63, -49) on L1.
      {-76, -74, {
          "......111111111111111111111111......",
          "....1111111111111111111111111111....",
          "..11111111111111111111111111111111..",
          ".1111111111111111111111111111111111.",
          ".1111111111111111111111111111111111.",
          ".1111111111111111111111111111111111.",
          ".1111111111111111111111111111111111.",
          ".1111111111112222222222111111111111.",
          ".1111111111122222222222211111111111.",
          ".1111111111222222222222221111111111.",
          ".1111111111222222222222221111111111.",
          ".1111111111222222222222221111111111.",
          ".1111111111222222222222221111111111.",
          ".11111111112222222222222b1111111111.",
          ".11111111112222222222222b1111111111.",
          ".11111111112222222222222b1111111111.",
          ".1111111111222222222222221111111111.",
          ".1111111111222222222222221111111111.",
          ".1111111111122222222222211111111111.",
          ".1111111111112222bbb222111111111111.",
          ".1111111111111111111111111111111111a",
          ".1111111111111111111111111111111111a",
          ".1111111111111111111111111111111111a",
          ".1111111111111111111111111111111111.",
          ".1111111111111111111111111111111111.",
          ".1111111111111111111111111111111111.",
          ".1111111111111111111111111111111111.",
          "..11111111111111111111111111111111..",
          "....1111111111111111111111111111....",
          "......11111111111aaa1111111111......",
      }},
  };
  return sculpted;
}

// World-wide handcrafted environmental set dressing rendered by the frontend
// (sorted by Y, elevation-aware, fog-aware, and frustum-culled).
inline const std::vector<FrontierProp>& frontierProps() {
  static const std::vector<FrontierProp> props = [] {
    std::vector<FrontierProp> out;
    auto add = [&](PropKind kind, double dx, double dy, int variant = 0) {
      out.push_back({kind, dx, dy, variant});
    };

    // --- 1. Warm Lantern Braziers: Cloverbrook Village, Crossroads & Friendly Bridges ---
    for (auto [x, y] : std::initializer_list<Point>{
             {52.3, 51.8}, {56.7, 51.8},  // Village north road lantern pair
             {52.8, 58.1}, {56.1, 58.1},  // Village green lanterns
             {69.0, 59.8},                // Clover Pond jetty lantern
             {1.0, 1.5},   {7.0, 6.5},    // Wayfarer's Crossroads
             {30.0, -54.5},               // Crystalmere fishing camp
             {-28.2, 64.2},               // Sunhollow Oasis camp
         }) {
      add(PropKind::Brazier, x, y);
    }

    // --- 2. Stone Wells (Cloverbrook green & Wayfarer's Crossroads) ---
    add(PropKind::StoneWell, 51.2, 56.2);
    add(PropKind::StoneWell, 4.0, 4.0);

    // --- 3. Timber Bridge Posts & Bridgehead Braziers across all 6 River Crossings ---
    for (size_t bi = 0; bi < bridges.size(); ++bi) {
      const auto& b = bridges[bi];
      const double vx = b.x1 - b.x0, vy = b.y1 - b.y0;
      const double len = std::hypot(vx, vy);
      const double nx = -vy / len, ny = vx / len;
      const int steps = std::max(3, static_cast<int>(std::round(len / 1.8)));
      for (int i = 0; i <= steps; ++i) {
        const double t = static_cast<double>(i) / steps;
        const double px = b.x0 + vx * t, py = b.y0 + vy * t;
        add(PropKind::BridgePost, px + nx * (b.halfWidth + 0.15), py + ny * (b.halfWidth + 0.15));
        add(PropKind::BridgePost, px - nx * (b.halfWidth + 0.15), py - ny * (b.halfWidth + 0.15));
      }
      // Silverwind bridges carry warm lanterns; Duskwater's far ends carry dark war-braziers.
      const double off = b.halfWidth + 0.65;
      add(PropKind::Brazier, b.x0 + nx * off, b.y0 + ny * off);
      add(PropKind::Brazier, b.x0 - nx * off, b.y0 - ny * off);
      const PropKind farKind = bi >= 3 ? PropKind::WarBrazier : PropKind::Brazier;
      add(farKind, b.x1 + nx * off, b.y1 + ny * off);
      add(farKind, b.x1 - nx * off, b.y1 - ny * off);
    }
    // Small timber fishing jetties on Clover Pond, Mirrorheart Lake & Crystalmere Lake.
    for (auto [x, y] : std::initializer_list<Point>{
             {69.6, 60.5}, {70.8, 60.5}, {69.6, 61.9}, {70.8, 61.9},
             {-1.6, 24.4}, {-0.4, 24.4}, {-1.6, 25.8}, {-0.4, 25.8},
             {29.2, -55.4}, {30.8, -55.4}, {29.2, -56.6}, {30.8, -56.6},
         }) {
      add(PropKind::BridgePost, x, y);
    }

    // --- 4. Rustic Wooden Fences around Cloverbrook's Cottages & Wheat Patch ---
    for (auto [x, y] : std::initializer_list<Point>{
             // Cottage 1 & 2 garden borders (open-ended, never a fortification)
             {45.8, 51.4}, {46.8, 51.4}, {46.5, 59.8}, {47.5, 59.8}, {48.5, 59.8},
             // Cottage 3 north hedge-fence
             {58.8, 50.2}, {59.8, 50.2}, {60.8, 50.2},
             // Windmill wheat-field fences
             {64.2, 54.6}, {65.2, 54.6}, {66.2, 54.6}, {67.2, 54.6},
             {64.2, 61.4}, {65.2, 61.4}, {66.2, 61.4}, {67.2, 61.4},
             // Abandoned farmstead fence along the Cloverford pasture
             {41.0, 36.5}, {42.0, 36.5}, {43.0, 36.5},
         }) {
      add(PropKind::Fence, x, y);
    }

    // --- 5. Golden Wheat Beds beside Cloverbrook's Windmill & Outer Croft ---
    for (auto [x, y] : std::initializer_list<Point>{
             {64.9, 56.2}, {66.7, 56.2},
             {64.9, 58.1}, {66.7, 58.1},
             {64.9, 60.0}, {66.7, 60.0},
             // Small sunlit croft along the north-west lane toward Cloverford
             {41.4, 38.0}, {43.2, 38.0},
         }) {
      add(PropKind::WheatBed, x, y);
    }

    // --- 6. Rustic Handcarts in Cloverbrook & along Frontier Trade Routes ---
    for (auto [x, y] : std::initializer_list<Point>{
             {62.2, 53.8}, {45.0, 54.0}, {66.2, 63.4},
             {34.5, 36.0}, {6.8, 2.2},   {28.0, -53.2}, {-25.0, 63.5},
         }) {
      add(PropKind::Handcart, x, y);
    }

    // --- 7. Ancient Standing Stones (Starfall Crown L3, Crossroads, Islets, Oasis, Bluffs) ---
    for (auto [x, y] : std::initializer_list<Point>{
             // Starfall Crown L3 royal sanctuary ring
             {10.0, -25.8}, {15.0, -25.8}, {10.0, -23.2}, {15.0, -23.2}, {12.5, -26.4},
             // Wayfarer's Crossroads
             {0.5, 6.2}, {7.5, 1.8},
             // Lake islets
             {-16.2, 21.8}, {31.6, -63.8},
             // Sunhollow Oasis & Redrock Mesa / Frostpine Crag
             {-26.5, 65.5}, {-48.5, 82.0}, {27.5, -85.0},
             // Sunmeadow Bluff overlook stone (near SE village)
             {82.5, 32.5},
         }) {
      add(PropKind::StandingStone, x, y);
    }

    // --- 8. Dread Horde War-Braziers & Dark Banners across all 6 Enemy Camps ---
    for (auto [x, y] : std::initializer_list<Point>{
             // Dreadspire Citadel (NW) — L2 dais, L2 ramps, and L1 assault ramps
             {-61.5, -57.8}, {-55.5, -57.8}, {-61.5, -63.2}, {-55.5, -63.2},
             {-51.2, -62.0}, {-51.2, -58.0}, {-60.8, -53.2}, {-56.2, -53.2},
             {-42.0, -55.2}, {-42.0, -50.8}, {-60.2, -46.0}, {-55.8, -46.0},
             // Grimfang Gate (NW bridgehead)
             {-51.2, -31.2}, {-44.0, -27.5}, {-40.0, -30.5},
             // Reedwatch Camp (S-Central)
             {-16.2, 55.2}, {-11.8, 55.2},
             // Briarhollow Outpost (E-Central)
             {50.2, -16.8}, {45.2, -12.0},
             // Thornmire Redoubt (SW)
             {-74.2, 43.2}, {-67.2, 40.5}, {-63.0, 38.0},
             // Cinderfang Encampment (NE)
             {68.2, -48.8}, {62.2, -44.2}, {58.0, -46.5},
         }) {
      add(PropKind::WarBrazier, x, y);
    }
    for (auto [x, y] : std::initializer_list<Point>{
             {-62.2, -60.2}, {-54.8, -60.2}, {-43.2, -54.5}, {-43.2, -51.5},
             {-59.8, -47.0}, {-56.2, -47.0}, {-46.8, -34.2}, {-15.8, 52.2},
             {49.8, -19.8},  {-73.8, 40.2},  {67.8, -51.8},
         }) {
      add(PropKind::DarkBanner, x, y);
    }

    // --- 9. Procedural Waterfront Reeds & Floating Lily Pads ---
    for (int ty = 6; ty < Height - 6; ty += 2) {
      for (int tx = 6; tx < Width - 6; tx += 2) {
        if (outsideValley(tx, ty)) continue;
        const double dx = tx - CenterX + 0.5, dy = ty - CenterY + 0.5;
        if (onBridge(dx, dy)) continue;
        const double wd = waterSignedDistance(dx, dy);
        const std::uint32_t h = coordHash(tx, ty, 401u);
        if (wd > 0.15 && wd < 1.35 && (h % 5u == 0u) && roadDistance(dx, dy) > 1.3) {
          add(PropKind::Reed, dx + (static_cast<int>((h >> 4) % 7u) - 3) * 0.12,
              dy + (static_cast<int>((h >> 8) % 7u) - 3) * 0.12, static_cast<int>(h & 3u));
        } else if (wd < -0.9 && wd > -3.6 && !isCorrupted(dx, dy) && (h % 11u == 0u)) {
          add(PropKind::LilyPad, dx, dy, static_cast<int>((h >> 3) & 3u));
        }
      }
    }

    // --- 10. Sunlit Wildflower Clusters dotting Meadow Glades & Cloverbrook's Pastures ---
    for (int ty = 8; ty < Height - 8; ty += 3) {
      for (int tx = 8; tx < Width - 8; tx += 3) {
        if (outsideValley(tx, ty)) continue;
        const double dx = tx - CenterX + 0.5, dy = ty - CenterY + 0.5;
        if (isCorrupted(dx, dy) || inCobblePlaza(dx, dy) || onBridge(dx, dy)) continue;
        if (inVillageWheatField(dx, dy) || (isDuneBasin(dx, dy) && !isOasisFringe(dx, dy))) continue;
        if (waterSignedDistance(dx, dy) < 1.8 || roadDistance(dx, dy) < 1.2) continue;
        if (!isMeadow(dx, dy)) continue;
        const std::uint32_t h = coordHash(tx, ty, 521u);
        if (h % 4u == 0u) {
          add(PropKind::Wildflower, dx + (static_cast<int>((h >> 5) % 9u) - 4) * 0.15,
              dy + (static_cast<int>((h >> 10) % 9u) - 4) * 0.15, static_cast<int>((h >> 2) % 3u));
        }
      }
    }

    std::sort(out.begin(), out.end(), [](const FrontierProp& a, const FrontierProp& b) {
      return a.dy < b.dy;
    });
    return out;
  }();
  return props;
}

}  // namespace radiant::frontier
