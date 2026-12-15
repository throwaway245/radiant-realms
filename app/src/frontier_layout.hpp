#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string_view>
#include <utility>
#include <vector>

namespace radiant::frontier {

// Redesigned Test Level dimensions: larger 264x224 frontier valley.
constexpr int Width = 264;
constexpr int Height = 224;
constexpr int CenterX = Width / 2;
constexpr int CenterY = Height / 2;

// Starting small village (Amberbrook) in the South East of the campaign map.
constexpr double VillageDx = 66.0;
constexpr double VillageDy = 52.0;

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

// Organic mountain-ringed valley boundary cleanly tucked inside 264x224.
inline bool outsideValley(int x, int y) {
  if (x < 4 || y < 4 || x >= Width - 4 || y >= Height - 4) return true;
  const double dx = x - CenterX, dy = y - CenterY;
  const double nx = dx / 119.0, ny = dy / 99.0;
  const double angle = std::atan2(ny, nx);
  const double rim = 1.0 + 0.036 * std::sin(angle * 4.0 + 0.9) +
                     0.022 * std::cos(angle * 7.0 - 0.5) +
                     0.014 * std::sin(angle * 11.0 + 2.1);
  return std::hypot(nx, ny) > rim;
}

// Twin-River Valley waterway system with natural staggered Y-confluences:
// 1. Silvervein River: winds NE Highfall Tarn -> Central Valley -> SW Reedwater Lagoon.
// 2. Starlight Brook: flows from Starlight Lake into Silvervein at (+10, -8).
// 3. Amberbrook Branch: forks off downstream at (+2, +2) -> Eastmere Pool (north of SE village).
inline const Stroke mainRiver{
    {42, -56}, {34, -45}, {25, -33}, {18, -20}, {10, -8},
    {2, 2},    {-6, 13},  {-15, 24}, {-26, 33}, {-38, 41},
    {-48, 50}, {-54, 60}};

inline const Stroke eastRiver{
    {2, 2}, {16, 4}, {31, 6}, {45, 10}, {58, 16}, {72, 22}, {86, 25}};

inline const Stroke westRiver{
    {-20, -25}, {-14, -18}, {-4, -13}, {10, -8}};

inline const std::array<Oval, 10> lakes{{
    {-20, -35, 14.5, 9.2},  // Starlight Lake (main basin)
    {-32, -30, 8.8, 6.2},   // Starlight West Cove
    {-12, -43, 9.5, 5.8},   // Starlight North Bay
    {42, -56, 9.5, 5.8},    // Highfall Tarn (NE headwaters)
    {86, 25, 9.5, 6.0},     // Eastmere Pool (East basin)
    {-48, 62, 11.5, 6.4},   // Reedwater Lagoon (SW main lobe)
    {-36, 65, 7.5, 4.8},    // Reedwater East Bay
    {85, 43, 5.2, 3.5},     // Amberbrook Lily Pond (tranquil SE pond NE of village)
    {-90, 14, 7.8, 5.6},    // Mire Pool (Far West tarn)
    {-22, -74, 8.2, 4.8},   // Glacier Pool (Northern alpine basin)
}};

// Scenic wooded islet in the heart of Starlight Lake.
inline bool starlightIslet(double dx, double dy) {
  return std::hypot((dx + 19.5) / 3.1, (dy + 34.5) / 2.3) <= 1.0;
}

// Six wide cobbled bridges spanning every river channel perpendicularly.
inline const std::array<BridgeSpan, 6> bridges{{
    {54.5, 21.8, 60.8, 10.2, 2.55},    // Amberbrook Village Bridge (SE -> East)
    {29.2, 11.8, 32.6, 0.2, 2.45},     // Central Trade Bridge (South -> Mid-East)
    {-9.5, 27.5, -18.5, 18.5, 2.55},   // King's Crossing (Southvale -> West)
    {-33.0, 45.2, -41.0, 35.8, 2.35},  // Willow Ford Bridge (South -> SW Marsh)
    {16.2, -29.8, 26.8, -23.2, 2.45},  // Highland Arch Bridge (East -> North)
    {-12.0, -10.0, -6.0, -21.0, 2.40}, // Starlight Causeway (West -> NW)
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
  const double wobble = std::sin(dx * 0.22 + dy * 0.18) * 0.25;
  double best = std::sqrt(segmentDistanceSquared(dx, dy, mainRiver)) - (2.05 + wobble);
  best = std::min(best, std::sqrt(segmentDistanceSquared(dx, dy, eastRiver)) - (1.85 + wobble * 0.8));
  best = std::min(best, std::sqrt(segmentDistanceSquared(dx, dy, westRiver)) - (1.80 + wobble * 0.8));
  return best;
}

inline double waterSignedDistance(double dx, double dy) {
  if (starlightIslet(dx, dy)) return 1.5;
  double best = riverSignedDistance(dx, dy);
  for (const auto& lake : lakes) {
    const double d = ovalDistance(dx, dy, lake) * std::min(lake.rx, lake.ry);
    best = std::min(best, d);
  }
  return best;
}

// Cozy cobble village green at Amberbrook (SE) plus two ancient highland summit shrines.
inline bool inCobblePlaza(double dx, double dy) {
  if (std::hypot((dx - VillageDx) / 4.2, (dy - VillageDy) / 3.4) <= 1.0) return true;
  if (std::hypot((dx - 10.0) / 2.6, (dy + 62.5) / 2.0) <= 1.0) return true;  // Skycrown L3 shrine
  if (std::hypot((dx + 6.0) / 2.5, (dy - 55.5) / 2.0) <= 1.0) return true;   // Southvale L2 shrine
  return false;
}

// Winding country roads radiating outward from the SE village across the entire realm.
inline const std::vector<Stroke> roads{
    // North Village Road -> Amberbrook Bridge -> Eastfall Overlook -> Redridge Watch
    {{66, 48}, {64, 38}, {59, 30}, {54.5, 21.8}, {60.8, 10.2}, {62, 2}, {63, -5}, {63, -21}, {66, -32}, {71, -35}},
    // Spur into Eastfall Overlook west ramp
    {{63, -5}, {67, -5}},
    // West King's Road -> Ambercrest -> Southvale -> King's Crossing -> Thornwall -> Ironwood Ridge
    {{62, 52}, {52, 52}, {42, 50}, {28, 46}, {12, 41}, {-2, 34}, {-9.5, 27.5}, {-18.5, 18.5}, {-34, 14}, {-48, 13}, {-60, 12}},
    {{-60, 12}, {-67, 6}, {-70, -5}},
    // Spurs to Ambercrest Knoll & Southvale Crest ramps
    {{34, 48}, {34, 56}},
    {{-5, 36}, {-6, 49}},
    // Central Trade Road -> Centerwatch Tor -> Central Trade Bridge -> Highland Arch -> Skycrown Mesa
    {{52, 52}, {41, 39}, {30, 27}, {24, 19}, {29.2, 11.8}, {32.6, 0.2}, {29, -12}, {26.8, -23.2}, {16.2, -29.8}, {11, -43}, {10, -55}},
    // Spurs to Centerwatch Tor, Sunspire Rise & Redridge West Ramp
    {{24, 19}, {17, 19}},
    {{29, -12}, {39, -18}},
    {{32.6, 0.2}, {44, -14}, {53, -29}, {59, -43}},
    // Scenic Alpine Trail connecting Skycrown West Ramp -> Northern Pine Vale
    {{-6, -63}, {-15, -62}, {-22, -66}},
    // Southwest Marsh Trail -> Willow Ford Bridge -> Gloamfen Camp
    {{-9.5, 27.5}, {-21, 38}, {-33.0, 45.2}, {-41.0, 35.8}, {-52, 39}, {-64, 46}},
    // Northwest War Road -> Starlight Causeway -> Dreadhollow East Ramp
    {{-18.5, 18.5}, {-18, 4}, {-12.0, -10.0}, {-6.0, -21.0}, {-2, -29}, {-1, -45}, {-15, -51}, {-33, -49}, {-49, -49}},
    // Southern Dreadhollow Assault Trail (Thornwall -> Dreadhollow South Ramp)
    {{-54, 12}, {-58, -5}, {-62, -21}, {-66, -34}},
    // Starlight Lakeside Fishing Trail
    {{-2, -29}, {-6, -29}},
};

// Narrow rustic country lanes weaving between Amberbrook's cottages, windmill, and training tent.
inline const std::vector<Stroke> villageLanes{
    {{62.5, 51.5}, {60.0, 51.5}, {60.0, 54.5}},
    {{69.0, 51.5}, {72.5, 51.5}, {75.5, 51.5}},
    {{66.0, 54.8}, {66.0, 57.5}, {71.0, 57.5}},
    {{66.0, 57.5}, {62.0, 57.5}},
};

inline double roadDistance(double dx, double dy) {
  double best = 1e30;
  for (const auto& route : roads) best = std::min(best, segmentDistanceSquared(dx, dy, route));
  double d = std::sqrt(best) - 1.18;
  for (const auto& lane : villageLanes) {
    d = std::min(d, std::sqrt(segmentDistanceSquared(dx, dy, lane)) - 0.58);
  }
  return d;
}

// Sunlit meadow clearings stitched smoothly onto Grass via the 3x3 patch atlas.
inline const std::array<Oval, 14> meadowGlades{{
    {VillageDx, VillageDy, 20, 17},  // Amberbrook Village sunlit clearing (SE)
    {34, 61, 12, 9},                 // Ambercrest Knoll meadow
    {18, 43, 15, 11},                // Southvale Eastern Pastures
    {-6, 55, 13, 9},                 // Southvale Crest highland glade
    {10, 19, 11, 9},                 // Centerwatch Tor meadow
    {44, 24, 11, 8},                 // Amberbrook South Bank glade
    {75, -4, 13, 10},                // Eastfall Overlook plateau meadow
    {45, -14, 13, 9},                // Mid-East Birch Glade
    {39, -24, 10, 8},                // Sunspire Rise meadow
    {10, -62, 15, 10},               // Skycrown Mesa alpine meadow
    {-5, -36, 11, 8},                // Starlight East Shore glade
    {-32, 6, 13, 10},                // Western Riverlands pastures
    {-79, -5, 11, 9},                // Ironwood Ridge upland clearing
    {-18, -60, 11, 8},               // Northern Pine Vale
}};

inline bool isMeadow(double dx, double dy) {
  for (const auto& g : meadowGlades) {
    const double n = (smoothValueNoise(dx * 0.13, dy * 0.13, 19u) - 0.5) * 0.28;
    if (ovalDistance(dx, dy, g) + n <= 0.0) return true;
  }
  const double base = smoothValueNoise(dx * 0.075, dy * 0.075, 37u) * 0.65 +
                      smoothValueNoise(dx * 0.18, dy * 0.18, 79u) * 0.35;
  return base > 0.63;
}

// Corrupted Dreadlands surrounding Dreadhollow Acropolis (NW) and the three outlying camps.
inline const std::array<Oval, 6> corruptedZones{{
    {-66, -49, 25.0, 21.0},  // Dreadhollow Acropolis heart (NW)
    {-50, -45, 12.5, 10.5},  // Dreadhollow Eastern Blight Tendril
    {-66, -34, 12.0, 9.5},   // Dreadhollow Southern Blight Tendril
    {72, -43, 16.0, 12.5},   // Redridge Watch (NE)
    {-64, 46, 13.5, 10.5},   // Gloamfen Camp (SW)
    {-59, 13, 12.5, 9.5},    // Thornwall Raider Camp (W)
}};

inline bool isCorrupted(double dx, double dy) {
  for (const auto& z : corruptedZones) {
    const double n = (smoothValueNoise(dx * 0.15, dy * 0.15, 103u) - 0.5) * 0.32;
    if (ovalDistance(dx, dy, z) + n <= 0.0) return true;
  }
  return false;
}

// Handcrafted multi-level hill templates with organically beveled L1/L2/L3 rims:
// '.' = unchanged, '1'/'2'/'3' = flat summit at that elevation,
// 'a'/'b'/'c' = walkable ramp at elevation 1/2/3 connecting to elevation - 1.
struct HillTemplate {
  int dx, dy;
  std::vector<std::string_view> rows;
};

inline const std::vector<HillTemplate>& hillTemplates() {
  static const std::vector<HillTemplate> sculpted{
      // 1. Dreadhollow Acropolis (NW): Commanding 2-tier corrupted enemy citadel!
      //    Stronghold at (-65.5, -49.5) sits on L2; Huts at (-76, -46), (-55, -56)
      //    and Towers at (-53, -43), (-71, -39) sit on L1.
      {-84, -64, {
          "......111111111111111111111111......",
          "....1111111111111111111111111111....",
          "..11111111111111111111111111111111..",
          ".1111111111111111111111111111111111.",
          ".1111111111111111111111111111111111.",
          ".1111111111111111111111111111111111.",
          ".1111111111111111111111111111111111.",
          ".1111111111111111111111111111111111.",
          ".1111111111111122222222221111111111.",
          ".1111111111111222222222222111111111.",
          ".1111111111112222222222222211111111.",
          ".1111111111112222222222222211111111.",
          ".1111111111112222222222222211111111.",
          ".1111111111112222222222222b11111111.",
          ".1111111111112222222222222b11111111a",
          ".1111111111112222222222222b11111111a",
          ".1111111111112222222222222211111111a",
          ".1111111111112222222222222211111111.",
          ".1111111111111222222222222111111111.",
          ".11111111111111222bbb22221111111111.",
          ".1111111111111111111111111111111111.",
          ".1111111111111111111111111111111111.",
          ".1111111111111111111111111111111111.",
          ".1111111111111111111111111111111111.",
          ".1111111111111111111111111111111111.",
          ".1111111111111111111111111111111111.",
          ".111111111111111111111111111111111..",
          "..1111111111111111111111111111111...",
          "...11111111111111111111111111111....",
          ".....111111111111aaa1111111111......",
          "........1111111.......111111........",
      }},
      // 2. Skycrown Mesa (N): Grand 3-tier alpine plateau (L1 -> L2 -> L3!)
      {-6, -72, {
          "......11111111111111111111......",
          "....111111111111111111111111....",
          "..1111111111111111111111111111..",
          ".111111122222222222222221111111.",
          ".111111222222222222222222111111.",
          ".111112222222333333222222211111.",
          ".111112222223333333322222211111.",
          ".111112222223333333322222211111.",
          "a11111222222333333332222b111111.",
          "a11111222222333333332222b111111.",
          ".111112222223333333322222211111.",
          ".11111222222233cc33222222211111.",
          ".111111222222222222222222111111.",
          ".111111122222222222222221111111.",
          "..1111111111111111111111111111..",
          "...11111111111111111111111111...",
          ".....111111111aaa1111111111.....",
          ".......111111.....1111111.......",
      }},
      // 3. Redridge Bastion (NE): Stepped L1 -> L2 outpost hill guarding NE frontier
      //    EnemyHut at (+74, -44) sits on L2; EnemyTower at (+64, -39) sits on L1.
      {58, -52, {
          ".....111111111111111111.....",
          "...1111111111111111111111...",
          "..111111111111111111111111..",
          ".11111111111111111111111111.",
          ".11111111111111111111111111.",
          ".11111111111222222221111111.",
          ".11111111112222222222111111.",
          ".11111111112222222222111111.",
          "a1111111111b222222222111111.",
          "a1111111111b222222222111111.",
          ".11111111112222222222111111.",
          ".11111111112222222222111111.",
          ".11111111111222bb2221111111.",
          ".11111111111111111111111111.",
          ".11111111111111111111111111.",
          "..111111111111111111111111..",
          "...1111111111111111111111...",
          ".....1111111aaa11111111.....",
          ".......1111.....11111.......",
      }},
      // 4. Eastfall Overlook (Mid-E): L1 quarry terrace + beveled L2 gold crown north of Amberbrook
      {66, -11, {
          "....111111111111....",
          "..1111111111111111..",
          ".111111111111111111.",
          ".111111122222211111.",
          ".111111222222221111.",
          ".111111222222221111.",
          "a111111b22222221111.",
          "a111111b22222221111.",
          ".111111222222221111.",
          ".111111122222211111.",
          ".111111111111111111.",
          "..1111111111111111..",
          "....1111aa111111....",
          "......11..1111......",
      }},
      // 5. Ambercrest Knoll (SE): Gentle L1 outlook just west of Amberbrook Village
      {25, 56, {
          "....1111aa1111....",
          "..11111111111111..",
          ".1111111111111111.",
          ".1111111111111111.",
          ".1111111111111111.",
          ".1111111111111111a",
          ".1111111111111111a",
          ".1111111111111111.",
          "..11111111111111..",
          "....1111111111....",
          "......111111......",
      }},
      // 6. Southvale Crest (S): Stepped L1 -> L2 highland with ancient summit shrine
      {-17, 49, {
          ".....11111aaa1111.....",
          "...1111111111111111...",
          "..111111111111111111..",
          ".11111111111111111111.",
          ".11111112222222111111.",
          ".11111122222222211111.",
          ".11111122222222b11111a",
          ".11111122222222b11111a",
          ".11111122222222211111.",
          ".11111112222222111111.",
          ".11111111111111111111.",
          "..111111111111111111..",
          "...1111111111111111...",
          ".....111111111111.....",
      }},
      // 7. Centerwatch Tor (Center): Strategic L1 crossroads vantage bluff
      {2, 14, {
          "....11111111....",
          "..111111111111..",
          ".11111111111111.",
          ".11111111111111.",
          ".11111111111111.",
          ".11111111111111a",
          ".11111111111111a",
          ".11111111111111.",
          "..111111111111..",
          "....111aa111....",
          "......1..1......",
      }},
      // 8. Ironwood Ridge (Far W): Rugged L1 -> L2 western quarry plateau
      {-90, -12, {
          "....1111111111111....",
          "..11111111111111111..",
          ".1111111111111111111.",
          ".1111112222222111111.",
          ".1111122222222211111.",
          ".1111122222222211111.",
          ".1111122222222b11111a",
          ".1111122222222b11111a",
          ".1111122222222211111.",
          ".1111112222222111111.",
          ".1111111111111111111.",
          "..11111111111111111..",
          "....11111aa111111....",
          ".......11..1111......",
      }},
      // 9. Sunspire Rise (N-Center): Rolling L1 pine foothill east of Highland Arch
      {32, -29, {
          "....11111111....",
          "..111111111111..",
          ".11111111111111.",
          ".11111111111111.",
          ".11111111111111.",
          "a11111111111111.",
          "a11111111111111.",
          ".11111111111111.",
          "..111111111111..",
          "....111aa111....",
          "......1..1......",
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

    // --- 1. Amberbrook Village Green, Country Road & Bridgehead Braziers ---
    for (auto [x, y] : std::initializer_list<Point>{
             // Cozy village square & lane entrances (SE)
             {63.8, 54.0}, {68.2, 54.0}, {63.8, 49.6}, {68.2, 49.6},
             {64.0, 45.2}, {57.0, 50.6},
             // Amberbrook Village Bridge
             {52.2, 21.0}, {56.8, 22.8}, {58.6, 9.2}, {63.0, 11.2},
             // Central Trade Bridge
             {26.8, 11.2}, {31.6, 12.4}, {30.2, -0.4}, {35.0, 0.8},
             // King's Crossing
             {-7.8, 29.2}, {-11.2, 25.8}, {-16.8, 20.2}, {-20.2, 16.8},
             // Willow Ford Bridge
             {-31.2, 46.6}, {-34.8, 43.6}, {-39.2, 37.4}, {-42.8, 34.4},
             // Highland Arch Bridge
             {14.6, -31.8}, {17.8, -27.8}, {25.2, -25.2}, {28.4, -21.2},
             // Starlight Causeway & Lakeside Fishing Pier
             {-14.2, -9.2}, {-9.8, -11.0}, {-8.2, -20.2}, {-3.8, -21.8},
             {-5.2, -29.0},
         }) {
      add(PropKind::Brazier, x, y);
    }

    // --- 2. Amberbrook Village Well ---
    add(PropKind::StoneWell, 63.2, 50.2);

    // --- 3. Timber Bridge Railings / Posts along all 6 River Crossings + Starlight Pier ---
    for (const auto& b : bridges) {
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
    }
    // Starlight Lake eastern cove fishing jetty posts
    for (auto [x, y] : std::initializer_list<Point>{
             {-7.8, -29.8}, {-6.4, -29.4}, {-8.0, -28.2}, {-6.6, -27.8},
         }) {
      add(PropKind::BridgePost, x, y);
    }

    // --- 4. Rustic Village Garden & Wheat Field Fences (Amberbrook SE) ---
    for (auto [x, y] : std::initializer_list<Point>{
             // West Cottage garden fence
             {57.6, 47.2}, {58.6, 47.2}, {59.6, 47.2}, {61.6, 47.2},
             // Barracks yard rail
             {56.8, 54.4}, {57.8, 54.4}, {61.2, 54.4},
             // Windmill & eastern wheat plot borders (clear of Lily Pond beach!)
             {74.2, 45.8}, {75.2, 45.8}, {76.2, 45.8}, {77.2, 45.8},
             {74.2, 52.4}, {75.2, 52.4}, {76.2, 52.4}, {77.2, 52.4},
             // South Cottage yard fence
             {69.4, 59.0}, {70.4, 59.0}, {72.4, 59.0}, {73.4, 59.0},
             // Southvale & Eastfall wayside pasture fences
             {50.0, 48.8}, {51.0, 48.8}, {52.0, 48.8},
             {20.0, 38.5}, {21.0, 38.5}, {22.0, 38.5},
         }) {
      add(PropKind::Fence, x, y);
    }

    // --- 5. Golden Wheat & Crop Beds beside Amberbrook's Windmill ---
    for (auto [x, y] : std::initializer_list<Point>{
             {75.0, 47.2}, {76.8, 47.2},
             {75.0, 49.0}, {76.8, 49.0},
             {75.0, 50.8}, {76.8, 50.8},
             // Small outer cottage garden plot
             {58.2, 49.0}, {74.2, 56.8},
         }) {
      add(PropKind::WheatBed, x, y);
    }

    // --- 6. Market Handcarts along Village Lanes & Trade Roads ---
    for (auto [x, y] : std::initializer_list<Point>{
             {69.0, 50.2}, {62.8, 54.4}, {54.0, 50.4}, {60.5, 25.0},
             {30.8, 14.5}, {-12.0, 30.5}, {-4.5, -28.0},
         }) {
      add(PropKind::Handcart, x, y);
    }

    // --- 7. Ancient Standing Stones on Skycrown Mesa (L3), Southvale Crest (L2) & Starlight Islet ---
    for (auto [x, y] : std::initializer_list<Point>{
             // Skycrown Mesa L3 summit shrine
             {7.5, -64.2}, {12.5, -64.2}, {7.5, -61.0}, {12.5, -61.0}, {10.0, -65.4},
             // Southvale Crest L2 shrine
             {-8.4, 54.0}, {-3.6, 54.0}, {-8.4, 57.0}, {-3.6, 57.0}, {-6.0, 52.8},
             // Starlight Islet ancient monolith
             {-20.8, -34.2},
             // Eastfall Overlook lookout stones
             {75.5, -7.2}, {78.5, -7.2},
         }) {
      add(PropKind::StandingStone, x, y);
    }

    // --- 8. Dread Horde War-Braziers & Dark Banners around all 4 Enemy Camps ---
    for (auto [x, y] : std::initializer_list<Point>{
             // Dreadhollow Acropolis (NW) L2 Stronghold & L2/L1 Ramps
             {-68.5, -46.5}, {-62.5, -46.5}, {-68.5, -52.5}, {-62.5, -52.5},
             {-57.5, -51.5}, {-57.5, -47.5}, {-68.0, -43.5}, {-63.0, -43.5},
             {-48.5, -51.2}, {-48.5, -46.8}, {-68.5, -33.5}, {-63.5, -33.5},
             // Redridge Watch (NE)
             {71.0, -42.5}, {77.0, -42.5}, {68.0, -34.5}, {74.0, -34.5},
             // Gloamfen Camp (SW)
             {-71.0, 49.0}, {-64.5, 50.0}, {-57.5, 41.5},
             // Thornwall Raider Camp (W)
             {-65.0, 13.5}, {-58.5, 10.5}, {-52.5, 16.5},
         }) {
      add(PropKind::WarBrazier, x, y);
    }
    for (auto [x, y] : std::initializer_list<Point>{
             {-70.0, -48.5}, {-61.0, -48.5}, {-50.5, -50.5}, {-50.5, -47.5},
             {-67.5, -35.5}, {-64.5, -35.5}, {70.0, -45.5}, {77.5, -45.5},
             {-69.5, 45.5}, {-63.5, 9.5},
         }) {
      add(PropKind::DarkBanner, x, y);
    }

    // --- 9. Procedural Waterfront Reeds & Floating Lily Pads (exact water-aligned!) ---
    for (int ty = 6; ty < Height - 6; ty += 2) {
      for (int tx = 6; tx < Width - 6; tx += 2) {
        if (outsideValley(tx, ty)) continue;
        const double dx = tx - CenterX + 0.5, dy = ty - CenterY + 0.5;
        if (onBridge(dx, dy)) continue;
        const double wd = waterSignedDistance(dx, dy);
        const std::uint32_t h = coordHash(tx, ty, 409u);
        if (wd > 0.15 && wd < 1.35 && (h % 5u == 0u) && roadDistance(dx, dy) > 1.2) {
          add(PropKind::Reed, dx + (static_cast<int>((h >> 4) % 7u) - 3) * 0.12,
              dy + (static_cast<int>((h >> 8) % 7u) - 3) * 0.12, static_cast<int>(h & 3u));
        } else if (wd < -0.9 && wd > -3.5 && (h % 11u == 0u)) {
          add(PropKind::LilyPad, dx, dy, static_cast<int>((h >> 3) & 3u));
        }
      }
    }

    // --- 10. Sunlit Wildflower Clusters dotting the Meadow Glades & Village Yards ---
    for (int ty = 8; ty < Height - 8; ty += 3) {
      for (int tx = 8; tx < Width - 8; tx += 3) {
        if (outsideValley(tx, ty)) continue;
        const double dx = tx - CenterX + 0.5, dy = ty - CenterY + 0.5;
        if (isCorrupted(dx, dy) || inCobblePlaza(dx, dy) || onBridge(dx, dy)) continue;
        if (waterSignedDistance(dx, dy) < 1.8 || roadDistance(dx, dy) < 1.2) continue;
        if (!isMeadow(dx, dy)) continue;
        const std::uint32_t h = coordHash(tx, ty, 523u);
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
