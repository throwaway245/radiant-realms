#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string_view>
#include <utility>
#include <vector>

namespace radiant::frontier {

constexpr int Width = 256;
constexpr int Height = 224;
constexpr int CenterX = Width / 2;
constexpr int CenterY = Height / 2;

// Starting village center (Eastbrook hamlet, South-East quadrant).
constexpr double VillageX = 62.5;
constexpr double VillageY = 48.5;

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

// Organic mountain-ringed valley boundary.
inline bool outsideValley(int x, int y) {
  if (x < 3 || y < 3 || x >= Width - 3 || y >= Height - 3) return true;
  const double dx = x - CenterX, dy = y - CenterY;
  const double nx = dx / 119.5, ny = dy / 103.5;
  const double angle = std::atan2(ny, nx);
  const double rim = 1.0 + 0.030 * std::sin(angle * 5.0 + 0.6) +
                     0.022 * std::cos(angle * 8.0 - 0.5) +
                     0.014 * std::sin(angle * 13.0 + 1.2);
  return std::hypot(nx, ny) > rim;
}

// Winding Silvervein River sweeping diagonally from Eastcrag Tarn (NE)
// through central Heartmere Lake down into Briar Marsh (SW).
inline const Stroke river{
    {106, -36}, {88, -31}, {68, -24}, {52, -19}, {38, -14},
    {26, -8},   {14, -1},  {2, 5},    {-8, 10},  {-21, 18},
    {-34, 24},  {-48, 32}, {-62, 40}, {-76, 49}, {-92, 58}, {-112, 68}};

inline const std::array<Oval, 8> lakes{{
    {-8, 10, 11.5, 7.8},    // Heartmere Lake (central basin)
    {-2, 13, 7.8, 5.6},     // Heartmere East Bay
    {68, -24, 9.2, 5.8},    // Eastcrag Tarn (NE river headwaters)
    {31, -10, 7.4, 4.8},    // Sunpool Cove (mid-river bend)
    {-48, 32, 8.2, 5.2},    // Briar Marsh Pool (SW river basin)
    {-24, -64, 9.6, 6.0},   // Frostglass Tarn (NW alpine lake)
    {20, 58, 9.0, 5.5},     // Willowmere Pond (south meadow basin)
    {84, 14, 7.0, 4.8},     // Duskwater Pond (fishing tarn NE of Eastbrook)
}};

// Scenic wooded islet inside Heartmere Lake.
inline bool heartmereIslet(double dx, double dy) {
  return std::hypot((dx + 8.5) / 2.8, (dy - 9.5) / 2.1) <= 1.0;
}

// Four wide cobbled bridges spanning the Silvervein River.
inline const std::array<BridgeSpan, 4> bridges{{
    {52.5, -13.5, 47.5, -24.0, 2.35},   // Eastgate Stone Bridge (NE route)
    {21.2, 1.5, 15.2, -8.8, 2.50},      // King's Arch Bridge (central-east)
    {-19.5, 24.0, -24.8, 12.2, 2.45},   // Heartmere Causeway (central-west)
    {-58.5, 45.2, -65.5, 34.8, 2.30},   // Briar Ford Bridge (SW flank)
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
  const double wobble = std::sin(dx * 0.22 + dy * 0.19) * 0.26;
  return std::sqrt(segmentDistanceSquared(dx, dy, river)) - (2.05 + wobble);
}

inline double waterSignedDistance(double dx, double dy) {
  if (heartmereIslet(dx, dy)) return 1.5;
  double best = riverSignedDistance(dx, dy);
  for (const auto& lake : lakes) {
    const double d = ovalDistance(dx, dy, lake) * std::min(lake.rx, lake.ry);
    best = std::min(best, d);
  }
  return best;
}

// Cozy Eastbrook village green cobble apron + ancient highland shrine plazas.
inline bool inCobblePlaza(double dx, double dy) {
  // Small hamlet green beneath Eastbrook Keep (SE) and apron to its militia barracks.
  if (std::hypot((dx - VillageX) / 4.4, (dy - VillageY) / 3.6) <= 1.0) return true;
  if (std::abs(dx - VillageX) <= 1.4 && dy >= VillageY && dy <= 55.2) return true;
  // Ancient summit shrines on Highcrown Spire (L3) & Southmoor Knoll (L1).
  if (std::hypot((dx - 14.5) / 2.6, (dy + 64.0) / 2.1) <= 1.0) return true;
  if (std::hypot((dx + 21.5) / 2.4, (dy - 66.0) / 2.0) <= 1.0) return true;
  return false;
}

// Organic winding dirt road network linking Eastbrook Village across the entire frontier.
inline const std::vector<Stroke> roads{
    // West Highroad: Eastbrook -> south meadows -> Briarwood Outpost (SW)
    {{58, 49}, {46, 48}, {34, 43}, {18, 42}, {2, 42}, {-16, 43}, {-32, 45}, {-42, 48}},
    // North Trade Road: Eastbrook -> Eastgate Bridge -> Ashgate Outpost (NE) -> Ashridge Bluff
    {{62, 45}, {62, 32}, {60, 18}, {57, 2}, {52.5, -13.5}, {47.5, -24.0}, {50, -34}, {58, -40}, {64, -40}},
    {{50, -34}, {54, -44}, {56, -52}},
    // NW War Road: Eastbrook -> Goldenspire -> King's Arch Bridge -> Highcrown Spire (N)
    {{58, 48}, {46, 38}, {36, 26}, {28, 14}, {21.2, 1.5}, {15.2, -8.8}, {12, -24}, {14, -42}, {14.5, -56}},
    // Central Valley Road: King's Arch -> Heartmere Causeway -> Ironford Camp (mid-west)
    {{28, 14}, {12, 22}, {-2, 28}, {-19.5, 24.0}, {-24.8, 12.2}, {-28, -4}, {-34, -22}},
    // Dreadspire East Assault Road: Ironford -> Dreadspire Citadel East Ramp
    {{-34, -24}, {-40, -34}, {-45, -43}, {-49, -44}},
    // Northern Highland Trail: Highcrown <-> Frostglass Tarn <-> Dreadspire
    {{14, -42}, {0, -45}, {-14, -50}, {-28, -50}, {-42, -46}, {-48, -44}},
    // SW Flank Road: Briarwood -> Briar Ford Bridge -> Westwatch Crag -> Dreadspire South Ramp
    {{-48, 48}, {-58.5, 45.2}, {-65.5, 34.8}, {-68, 18}, {-70, -4}, {-67, -22}, {-65, -34}},
    // Westwatch Crag Spur
    {{-70, -4}, {-77, -12}},
    // Southmoor Sanctuary Spur (S)
    {{-16, 43}, {-21, 52}, {-21.5, 62}},
    // Eastbrook Overlook Quarry Spur (E)
    {{62, 32}, {72, 29}, {79, 29}},
    // Duskwater Fishing Pier Trail (ENE of village)
    {{60, 18}, {71, 16}, {77, 15}},
    // Goldenspire Expansion Lane
    {{36, 26}, {32, 33}, {24, 33}},
};

// Narrow cozy dirt lanes inside Eastbrook hamlet tying every cottage and windmill together.
inline const std::vector<Stroke> villageLanes{
    {{56, 46}, {56, 52}, {62.5, 52}, {70, 53}},
    {{56, 46}, {62.5, 45}, {68, 45}, {70, 53}},
    {{62.5, 52}, {62.5, 56}},
};

inline double roadDistance(double dx, double dy) {
  double best = 1e30;
  for (const auto& route : roads) best = std::min(best, segmentDistanceSquared(dx, dy, route));
  double d = std::sqrt(best) - 1.18;
  for (const auto& lane : villageLanes) {
    d = std::min(d, std::sqrt(segmentDistanceSquared(dx, dy, lane)) - 0.65);
  }
  return d;
}

// Sunlit meadow clearings stitched smoothly onto Grass via the 3x3 patch atlas.
inline const std::array<Oval, 14> meadowGlades{{
    {62.5, 49.0, 18.0, 15.0},  // Eastbrook Village home meadow (SE)
    {36.0, 42.0, 14.0, 10.0},  // Sunward Western Pastures
    {86.0, 29.0, 10.0, 8.0},   // Eastbrook Overlook Meadow
    {20.0, 58.0, 16.0, 11.0},  // Willowmere Basin Glade
    {27.0, 27.0, 11.0, 9.0},   // Goldenspire Terraces Glade
    {-22.0, 66.0, 11.0, 8.0},  // Southmoor Sanctuary Glade
    {-18.0, 38.0, 13.0, 9.0},  // Central Valley Crossroad Meadow
    {-9.0, -23.0, 11.0, 8.0},  // Suncrest Ridge Meadow
    {15.0, -63.0, 14.0, 10.0}, // Highcrown Spire Alpine Meadow
    {16.0, -34.0, 13.0, 9.0},  // Northern Highland Vale
    {74.0, 13.0, 10.0, 8.0},   // Duskwater Lakeside Meadow
    {40.0, 4.0, 11.0, 9.0},    // King's Arch East Meadow
    {-85.0, -12.0, 10.0, 8.0}, // Westwatch Crag Meadow
    {-64.0, 66.0, 10.0, 8.0},  // Redrock Mesa Glade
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

// Corrupted Dreadlands surrounding Dreadspire Citadel (NW) and the three outlying raider camps.
inline const std::array<Oval, 6> corruptedZones{{
    {-64, -49, 25.0, 21.0},  // Dreadspire Citadel heart (NW)
    {-47, -43, 12.5, 10.5},  // Dreadspire East Blight Tendril
    {-66, -35, 11.5, 9.5},   // Dreadspire South Blight Tendril
    {60, -39, 12.5, 9.5},    // Ashgate Outpost (NE)
    {-45, 47, 12.0, 9.0},    // Briarwood Outpost (SW)
    {-34, -24, 10.5, 8.5},   // Ironford Raider Camp (mid-west)
}};

inline bool isCorrupted(double dx, double dy) {
  for (const auto& z : corruptedZones) {
    const double n = (smoothValueNoise(dx * 0.16, dy * 0.16, 97u) - 0.5) * 0.32;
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
      // 1. Dreadspire Citadel (NW): Commanding 2-tier corrupted enemy stronghold!
      //    Stronghold at (-63.5, -50.5) sits on L2; Huts at (-74, -45), (-55, -56)
      //    and Towers at (-53, -42), (-67, -39) sit on L1!
      {-82, -64, {
          "......111111111111111111111111......",
          "....1111111111111111111111111111....",
          "..11111111111111111111111111111111..",
          ".1111111111111111111111111111111111.",
          ".1111111111111111111111111111111111.",
          ".1111111111111111111111111111111111.",
          ".1111111111111222222222211111111111.",
          ".1111111111112222222222221111111111.",
          ".1111111111122222222222222111111111.",
          ".1111111111122222222222222111111111.",
          ".1111111111122222222222222111111111.",
          ".1111111111122222222222222111111111.",
          ".1111111111122222222222222b11111111.",
          ".1111111111122222222222222b11111111.",
          ".1111111111122222222222222b11111111.",
          ".1111111111122222222222222111111111.",
          ".1111111111112222222222221111111111.",
          ".11111111111112222bbb22211111111111.",
          ".1111111111111111111111111111111111.",
          ".111111111111111111111111111111111a.",
          ".111111111111111111111111111111111a.",
          ".111111111111111111111111111111111a.",
          ".1111111111111111111111111111111111.",
          ".1111111111111111111111111111111111.",
          ".1111111111111111111111111111111111.",
          ".1111111111111111111111111111111111.",
          ".111111111111111111111111111111111..",
          "..1111111111111111111111111111111...",
          "...11111111111111111111111111111....",
          ".....11111111111aaa11111111111......",
          "........111111.......1111111........",
      }},
      // 2. Highcrown Spire (N): Grand 3-tier royal alpine mesa (L1 -> L2 -> L3!)
      {0, -72, {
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
      // 3. Westwatch Crag (Far West): Rugged L1 -> L2 lookout ridge
      {-94, -18, {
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
      // 4. Suncrest Ridge (Central-North): L1 stone terrace + L2 gold bluff over Heartmere
      {-18, -28, {
          "....1111111111...",
          "..1111111111111..",
          ".111111122221111.",
          ".111111222222111.",
          ".111111b22222111.",
          "a111111b22222111.",
          "a111111222222111.",
          ".111111122221111.",
          "..1111111111111..",
          "....111aa1111....",
      }},
      // 5. Ashridge Bluff (NE): Stepped L1 -> L2 highland behind Ashgate Outpost
      {58, -58, {
          "....1111111111...",
          "..1111111111111..",
          ".111111222211111.",
          ".111112222221111.",
          ".11111b222222111.",
          "a11111b222222111.",
          "a111111222222111.",
          ".111111222211111.",
          "..1111111111111..",
          "....111aa1111....",
      }},
      // 6. Eastbrook Overlook (East of starting village): Rich starter expansion shelf
      {79, 25, {
          "....11111111....",
          "..111111111111..",
          ".11111111111111.",
          "a11111111111111.",
          "a11111111111111.",
          ".11111111111111.",
          "..111111111111..",
          "....111aa111....",
      }},
      // 7. Southmoor Knoll (South-Central): Scenic L1 meadow sanctuary bluff
      {-30, 62, {
          "....1111aaa11111...",
          "..111111111111111..",
          ".11111111111111111.",
          ".11111111111111111.",
          ".11111111111111111.",
          ".11111111111111111.",
          "..111111111111111..",
          "....11111111111....",
      }},
      // 8. Goldenspire Terraces (SE-Central): Stepped L1 -> L2 highland guarding rich mines
      {18, 22, {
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
      // 9. Redrock Mesa (Far SW): Rolling southern plateau
      {-72, 62, {
          "....11111aa1111..",
          "..11111111111111.",
          ".111111111111111.",
          ".111111111111111a",
          ".111111111111111a",
          ".111111111111111.",
          "..1111111111111..",
          "....1111111111...",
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

    // --- 1. Eastbrook Village Braziers & River Bridgeheads ---
    for (auto [x, y] : std::initializer_list<Point>{
             // Village hall green corners
             {60.2, 46.2}, {64.8, 46.2}, {60.2, 50.8}, {64.8, 50.8},
             // Hamlet road entrances
             {53.8, 47.6}, {53.8, 50.8}, {60.2, 43.2}, {64.8, 43.2},
             // Barracks yard torches
             {60.2, 54.4}, {64.8, 54.4},
             // Eastgate Stone Bridge
             {50.0, -12.6}, {55.0, -14.4}, {45.0, -23.0}, {50.0, -25.0},
             // King's Arch Bridge
             {18.6, 2.8}, {23.6, 0.2}, {12.8, -7.5}, {17.6, -10.2},
             // Heartmere Causeway
             {-22.0, 24.8}, {-17.0, 23.2}, {-27.2, 13.0}, {-22.4, 11.4},
             // Briar Ford Bridge
             {-60.8, 46.2}, {-56.2, 44.2}, {-67.8, 35.8}, {-63.2, 33.8},
             // Duskwater fishing jetty
             {77.6, 14.5},
         }) {
      add(PropKind::Brazier, x, y);
    }

    // --- 2. Eastbrook Village Stone Well & Crossroads Well ---
    for (auto [x, y] : std::initializer_list<Point>{
             {58.8, 49.4}, {29.5, 16.5},
         }) {
      add(PropKind::StoneWell, x, y);
    }

    // --- 3. Timber Bridge Railings / Posts along all 4 River Crossings + Duskwater Pier ---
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
    for (auto [x, y] : std::initializer_list<Point>{
             {78.5, 13.8}, {79.8, 13.8}, {78.5, 15.2}, {79.8, 15.2},
         }) {
      add(PropKind::BridgePost, x, y);
    }

    // --- 4. Eastbrook Hamlet Wooden Fences ---
    for (auto [x, y] : std::initializer_list<Point>{
             // Village Windmill paddock
             {72.0, 49.6}, {73.0, 49.6}, {74.0, 49.6}, {75.0, 49.6}, {76.0, 49.6},
             {72.0, 56.8}, {73.0, 56.8}, {74.0, 56.8}, {75.0, 56.8}, {76.0, 56.8},
             // Cottage garden edges
             {53.6, 44.2}, {54.6, 44.2}, {57.4, 44.2}, {58.4, 44.2},
             {53.6, 54.4}, {54.6, 54.4}, {57.4, 54.4},
             {66.6, 43.2}, {69.4, 43.2},
             // Barracks yard
             {59.0, 58.2}, {60.0, 58.2}, {65.0, 58.2}, {66.0, 58.2},
             // Western meadow paddock
             {45.0, 44.5}, {46.0, 44.5}, {47.0, 44.5},
             {45.0, 51.5}, {46.0, 51.5}, {47.0, 51.5},
         }) {
      add(PropKind::Fence, x, y);
    }

    // --- 5. Golden Wheat & Crop Beds beside Eastbrook's Windmill & Pasture ---
    for (auto [x, y] : std::initializer_list<Point>{
             {72.6, 51.2}, {74.4, 51.2}, {76.2, 51.2},
             {72.6, 53.2}, {74.4, 53.2}, {76.2, 53.2},
             {72.6, 55.2}, {74.4, 55.2}, {76.2, 55.2},
             {45.6, 46.5}, {47.4, 46.5},
             {45.6, 48.5}, {47.4, 48.5},
         }) {
      add(PropKind::WheatBed, x, y);
    }

    // --- 6. Market Handcarts along Village Roads & Supply Yards ---
    for (auto [x, y] : std::initializer_list<Point>{
             {65.2, 49.4}, {58.4, 53.5}, {68.2, 50.8}, {51.5, 48.0},
             {61.5, 36.0}, {76.8, 16.4}, {26.5, 16.0}, {-17.0, 41.2},
         }) {
      add(PropKind::Handcart, x, y);
    }

    // --- 7. Ancient Standing Stones on Highcrown Spire (L3), Southmoor Knoll (L1) & Goldenspire ---
    for (auto [x, y] : std::initializer_list<Point>{
             {12.0, -65.5}, {17.0, -65.5}, {12.0, -62.5}, {17.0, -62.5}, {14.5, -66.5},
             {-24.0, 64.5}, {-19.0, 64.5}, {-24.0, 67.5}, {-19.0, 67.5}, {-21.5, 63.2},
             {25.5, 28.0},  {29.5, 28.0},
         }) {
      add(PropKind::StandingStone, x, y);
    }

    // --- 8. Dread Horde War-Braziers & Dark Banners around NW Citadel & Camps ---
    for (auto [x, y] : std::initializer_list<Point>{
             // Dreadspire Citadel (NW)
             {-66.5, -47.0}, {-60.5, -47.0}, {-66.5, -54.0}, {-60.5, -54.0},
             {-56.5, -51.5}, {-56.5, -48.5}, {-66.5, -44.5}, {-60.5, -44.5},
             {-46.8, -45.2}, {-46.8, -42.0}, {-66.8, -33.8}, {-63.2, -33.8},
             // Ashgate Outpost (NE)
             {61.0, -37.5}, {66.5, -42.0}, {54.0, -35.5},
             // Briarwood Outpost (SW)
             {-51.0, 49.5}, {-45.0, 45.8}, {-39.0, 42.5},
             // Ironford Camp (Mid-West)
             {-37.0, -23.0}, {-31.0, -25.5},
         }) {
      add(PropKind::WarBrazier, x, y);
    }
    for (auto [x, y] : std::initializer_list<Point>{
             {-68.0, -49.0}, {-59.0, -49.0}, {-48.5, -45.5}, {-48.5, -42.5},
             {-66.5, -35.2}, {-63.5, -35.2}, {66.0, -38.5},  {-50.0, 46.2}, {-32.0, -22.2},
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
        if (wd > 0.15 && wd < 1.35 && (h % 5u == 0u) && roadDistance(dx, dy) > 1.2) {
          add(PropKind::Reed, dx + (static_cast<int>((h >> 4) % 7u) - 3) * 0.12,
              dy + (static_cast<int>((h >> 8) % 7u) - 3) * 0.12, static_cast<int>(h & 3u));
        } else if (wd < -0.9 && wd > -3.5 && (h % 11u == 0u)) {
          add(PropKind::LilyPad, dx, dy, static_cast<int>((h >> 3) & 3u));
        }
      }
    }

    // --- 10. Sunlit Wildflower Clusters across Meadow Glades & Village Yards ---
    for (int ty = 8; ty < Height - 8; ty += 3) {
      for (int tx = 8; tx < Width - 8; tx += 3) {
        if (outsideValley(tx, ty)) continue;
        const double dx = tx - CenterX + 0.5, dy = ty - CenterY + 0.5;
        if (isCorrupted(dx, dy) || inCobblePlaza(dx, dy) || onBridge(dx, dy)) continue;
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
