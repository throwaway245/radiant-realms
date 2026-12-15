#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string_view>
#include <utility>
#include <vector>

namespace radiant::frontier {

constexpr int Width = 264;
constexpr int Height = 228;
constexpr int CenterX = Width / 2;
constexpr int CenterY = Height / 2;

// Player starting hamlet (Oakhaven) coordinates relative to the valley center.
constexpr double VillageX = 58.5;
constexpr double VillageY = 44.5;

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

// Organic mountain-ringed valley boundary spanning 264 x 228 tiles.
inline bool outsideValley(int x, int y) {
  if (x < 3 || y < 3 || x >= Width - 3 || y >= Height - 3) return true;
  const double dx = x - CenterX, dy = y - CenterY;
  const double nx = dx / 122.0, ny = dy / 104.0;
  const double angle = std::atan2(ny, nx);
  const double rim = 1.0 + 0.030 * std::sin(angle * 4.0 + 0.8) +
                     0.022 * std::cos(angle * 7.0 - 0.5) +
                     0.014 * std::sin(angle * 11.0 + 1.2);
  return std::hypot(nx, ny) > rim;
}

// Silverbrook River: flows from the NW Highland Tarn into Heartmere Lake,
// continues south across the lower valley into the Southern Bay, and joins
// the East Tributary coming down from Reed Mere north of Oakhaven.
inline const std::array<Stroke, 3> rivers{{
    // Upper Silverbrook (Highland Tarn -> Heartmere North-West Cove)
    {{-42, -68}, {-37, -54}, {-32, -40}, {-28, -26}, {-23, -14}, {-16, -6}},
    // Lower Silverbrook (Heartmere South-East -> Southern Estuary Bay)
    {{11, 2}, {18, 12}, {23, 24}, {27, 36}, {28, 50}, {24, 66}, {18, 82}, {12, 98}},
    // East Tributary (Reed Mere -> joins Lower Silverbrook near (24, 29))
    {{94, 24}, {84, 30}, {72, 26}, {58, 22}, {44, 21}, {34, 24}, {23, 28}},
}};

inline const std::array<Oval, 10> lakes{{
    {-4, -3, 18.5, 12.2},   // Heartmere Lake (main central basin)
    {7, -12, 11.5, 7.6},    // Heartmere North Bay
    {-19, 1, 11.0, 8.2},    // Heartmere West Cove
    {-42, -69, 11.5, 7.2},  // Highland Source Tarn (main)
    {-53, -63, 7.8, 5.4},   // Highland Source Tarn (west cove)
    {86, 31, 10.0, 6.8},    // Reed Mere (west lobe, NE of Oakhaven)
    {95, 23, 7.2, 5.2},     // Reed Mere (east lobe)
    {-66, 54, 11.2, 7.0},   // Mossy Fen (east lobe)
    {-76, 48, 8.2, 5.4},    // Mossy Fen (west lobe)
    {36, -68, 9.2, 5.8},    // Ashwater Pool (North-East)
}};

// Scenic central island inside Heartmere Lake.
inline bool starfallIsle(double dx, double dy) {
  return std::hypot((dx + 3.5) / 5.4, (dy + 2.5) / 4.2) <= 1.0;
}

// Five wide cobbled bridges connecting Oakhaven, Starfall Isle, and the frontier.
inline const std::array<BridgeSpan, 5> bridges{{
    {51.0, 15.0, 51.0, 29.0, 2.4},    // Northford Stone Bridge (East Tributary)
    {20.0, 44.0, 35.0, 44.0, 2.4},    // Westwatch Timber Bridge (Lower Silverbrook)
    {-3.5, 0.5, -3.5, 13.0, 2.1},     // Starfall Causeway (South Shore -> Starfall Isle)
    {-37.5, -32.0, -23.5, -32.0, 2.4},// King's River Bridge (Upper Silverbrook)
    {13.5, 14.0, 27.0, 14.0, 2.2},    // Eastford Crossing (Heartmere Outlet)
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
  const double wobble = std::sin(dx * 0.22 + dy * 0.16) * 0.28;
  double best = 1e30;
  for (const auto& stream : rivers) {
    best = std::min(best, segmentDistanceSquared(dx, dy, stream));
  }
  return std::sqrt(best) - (2.15 + wobble);
}

inline double waterSignedDistance(double dx, double dy) {
  if (starfallIsle(dx, dy)) return 1.8;
  double best = riverSignedDistance(dx, dy);
  for (const auto& lake : lakes) {
    const double d = ovalDistance(dx, dy, lake) * std::min(lake.rx, lake.ry);
    best = std::min(best, d);
  }
  return best;
}

// Cobblestone greens and ancient hilltop shrine plazas.
inline bool inCobblePlaza(double dx, double dy) {
  // Oakhaven cozy village green around the Keep.
  if (std::hypot((dx - VillageX) / 5.4, (dy - VillageY) / 4.2) <= 1.0) return true;
  // Short cobbled aprons outside Barracks and Windmill.
  if (std::hypot((dx - 51.0) / 2.6, (dy - 50.0) / 2.0) <= 1.0) return true;
  if (std::hypot((dx - 65.0) / 2.5, (dy - 49.0) / 2.0) <= 1.0) return true;
  // Ancient cobble shrine on Starfall Isle.
  if (std::hypot((dx + 3.5) / 2.4, (dy + 2.5) / 1.9) <= 1.0) return true;
  // Ancient cobble shrine on Highcrown Summit L3.
  if (std::hypot((dx + 6.0) / 2.8, (dy + 72.0) / 2.2) <= 1.0) return true;
  // Ancient cobble shrine on Southspire Bluff L1.
  if (std::hypot((dx + 10.0) / 2.5, (dy - 65.0) / 2.0) <= 1.0) return true;
  return false;
}

// Organic winding dirt roads linking Oakhaven to every region of the valley.
inline const std::vector<Stroke> roads{
    // Village North Lane -> Northford Stone Bridge -> Eastmeadow Fork -> Ironpeak Outpost
    {{VillageX, VillageY - 3.5}, {56, 36}, {51, 29}, {51, 15}, {51, 4}, {54, -10}, {60, -24}, {66, -38}, {72, -46}},
    // Village West Lane -> Westwatch Timber Bridge -> Southern Plains -> Southspire Bluff
    {{VillageX - 4.5, VillageY}, {48, 44}, {35, 44}, {20, 44}, {6, 46}, {-6, 52}, {-10, 58}},
    // Southern Plains -> Amberfall Terraces -> Mossfen Raider Camp
    {{6, 46}, {-12, 43}, {-28, 41}, {-42, 42}, {-54, 40}, {-62, 37}},
    // Starfall Isle Path (Westwatch/South Plains -> Heartmere South Shore -> Starfall Causeway)
    {{6, 46}, {-2, 32}, {-3.5, 19}, {-3.5, 13}, {-3.5, 0.5}},
    // Crossroads North-East -> Eastford Crossing -> Heartmere North Shore -> Ashcross Vanguard
    {{51, 15}, {39, 14}, {27.0, 14.0}, {13.5, 14.0}, {12, 6}, {24, -10}, {28, -28}, {28, -46}},
    // Heartmere East Bank -> Sunstone Mesa West Approach
    {{51, 4}, {44, -8}, {42, -20}},
    // Northern Highway -> Highcrown Summit South Ramp -> King's River Bridge -> Dreadspire Citadel
    {{28, -46}, {14, -52}, {0, -56}, {-6, -63}},
    {{0, -56}, {-14, -46}, {-23.5, -32}, {-37.5, -32}, {-48, -32}, {-55, -36}},
    // Dreadspire Citadel Eastern Assault Approach
    {{-55, -36}, {-52, -46}, {-58, -47}},
    // Western Frontier Trail (Mossfen -> Briarwatch Camp -> Whispering Ridge -> Dreadspire South Ramp)
    {{-62, 37}, {-52, 27}, {-42, 16}, {-44, 4}, {-46, -10}, {-54, -22}, {-66, -28}, {-70, -34}},
    // Cozy inner Oakhaven spurs to cottages, windmill, and barracks
    {{VillageX - 6.0, VillageY - 3.5}, {VillageX, VillageY - 3.5}, {VillageX + 6.0, VillageY - 3.5}},
    {{VillageX + 1.5, VillageY + 3.5}, {65.0, 49.0}},
    {{VillageX - 2.5, VillageY + 3.5}, {51.0, 50.0}},
};

inline double roadDistance(double dx, double dy) {
  double best = 1e30;
  for (const auto& route : roads) best = std::min(best, segmentDistanceSquared(dx, dy, route));
  return std::sqrt(best) - 1.15;
}

// Sunlit meadow clearings stitched smoothly onto Grass.
inline const std::array<Oval, 14> meadowGlades{{
    {VillageX, VillageY, 22, 17},  // Oakhaven sunlit southeast vale
    {78, 6, 13, 9},                // Eastmeadow Knoll summit glade
    {48, -18, 12, 9},              // Sunstone Vale
    {6, 48, 16, 10},               // Southern Plains
    {-10, 65, 13, 9},              // Southspire Sanctuary Glade
    {-42, 46, 14, 10},             // Amberfall Meadow
    {-3.5, -2.5, 6.0, 4.8},        // Starfall Isle glade
    {-4, 21, 14, 9},               // Heartmere South Shore
    {-6, -72, 14, 10},             // Highcrown Alpine Meadow
    {18, -32, 13, 9},              // Heartmere Northeast Meadow
    {-48, -4, 12, 9},              // Whispering Ridge Meadow
    {-84, 18, 11, 8},              // Briarcliff Glade
    {64, 12, 13, 9},               // Northford Pastures
    {38, 66, 14, 10},              // South-East Coastal Glade
}};

inline bool isMeadow(double dx, double dy) {
  for (const auto& g : meadowGlades) {
    const double n = (smoothValueNoise(dx * 0.13, dy * 0.13, 19u) - 0.5) * 0.30;
    if (ovalDistance(dx, dy, g) + n <= 0.0) return true;
  }
  const double base = smoothValueNoise(dx * 0.075, dy * 0.075, 37u) * 0.65 +
                      smoothValueNoise(dx * 0.18, dy * 0.18, 79u) * 0.35;
  return base > 0.63;
}

// Corrupted Dreadlands surrounding Dreadspire Citadel (NW) and the four enemy camps.
inline const std::array<Oval, 7> corruptedZones{{
    {-67, -46, 26.0, 22.0},  // Dreadspire Citadel heart (NW)
    {-54, -37, 13.0, 11.0},  // Dreadspire East tendril
    {-72, -31, 13.0, 10.5},  // Dreadspire South tendril
    {74, -49, 14.5, 11.5},   // Ironpeak Outpost (NE)
    {-63, 37, 12.5, 10.0},   // Mossfen Raider Camp (SW)
    {-42, 16, 9.5, 7.5},     // Briarwatch Forward Camp (Mid-W)
    {28, -52, 9.5, 8.0},     // Ashcross Vanguard (Center-N)
}};

inline bool isCorrupted(double dx, double dy) {
  for (const auto& z : corruptedZones) {
    const double n = (smoothValueNoise(dx * 0.16, dy * 0.16, 103u) - 0.5) * 0.32;
    if (ovalDistance(dx, dy, z) + n <= 0.0) return true;
  }
  return false;
}

// Nine handcrafted multi-level terraced hills (elevations 1-3, ramps a/b/c).
// '.' = unchanged, '1'/'2'/'3' = flat summit at elevation 1/2/3,
// 'a'/'b'/'c' = walkable ramp at elevation 1/2/3 opening to elevation - 1.
struct HillTemplate {
  int dx, dy;
  std::vector<std::string_view> rows;
};

inline const std::vector<HillTemplate>& hillTemplates() {
  static const std::vector<HillTemplate> sculpted{
      // 1. Eastmeadow Knoll (E-SE, just north of Northford Stone Bridge)
      {67, -2, {
          "....11111111111...",
          "..11111111111111..",
          ".1111111111111111.",
          ".1111111111111111.",
          "a1111111111111111.",
          "a1111111111111111.",
          ".1111111111111111.",
          "..11111111111111..",
          "....1111aaa1111...",
          "......11...11.....",
      }},
      // 2. Sunstone Mesa (E-Central): 2-tier L1 -> L2 gold crown plateau
      {34, -33, {
          "....111111111111....",
          "..1111111111111111..",
          ".111111122221111111.",
          ".111111222222111111.",
          ".11111b222222111111.",
          ".11111b222222111111.",
          ".111111222222111111.",
          ".111111122221111111.",
          "..1111111111111111..",
          "...111111aaa11111...",
          ".....1111...1111....",
      }},
      // 3. Dreadspire Citadel (Far NW): massive 2-tier corrupted enemy bastion!
      //    Stronghold at (-66, -46) on L2; Huts at (-79, -51) & (-58, -33) on L1;
      //    Towers at (-70, -30) & (-52, -46) on L1.
      {-88, -61, {
          "......1111111111111111111111111111......",
          "....11111111111111111111111111111111....",
          "..111111111111111111111111111111111111..",
          ".11111111111111111111111111111111111111.",
          ".11111111111111111111111111111111111111.",
          ".11111111111111111111111111111111111111.",
          ".11111111111111112222222222221111111111.",
          ".11111111111111122222222222222111111111.",
          ".11111111111111222222222222222211111111.",
          ".11111111111111222222222222222211111111.",
          ".11111111111111222222222222222211111111.",
          ".111111111111112222222222222222b1111111.",
          ".111111111111112222222222222222b1111111.",
          ".111111111111112222222222222222b1111111.",
          ".1111111111111122222222222222221111111a.",
          ".1111111111111122222222222222221111111a.",
          ".1111111111111122222222222222221111111a.",
          ".11111111111111122222222222222111111111.",
          ".11111111111111112222bbb222221111111111.",
          ".11111111111111111111111111111111111111.",
          ".11111111111111111111111111111111111111.",
          ".11111111111111111111111111111111111111.",
          ".11111111111111111111111111111111111111.",
          ".11111111111111111111111111111111111111.",
          ".11111111111111111111111111111111111111.",
          ".11111111111111111111111111111111111111.",
          ".11111111111111111111111111111111111111.",
          ".11111111111111111111111111111111111111.",
          ".11111111111111111111111111111111111111.",
          "..111111111111111111111111111111111111..",
          "...1111111111111111111111111111111111...",
          ".....11111111111111aaa1111111111111.....",
          "........1111111111.....111111111........",
      }},
      // 4. Highcrown Summit (Due North): grand 3-tier organic royal plateau (L1 -> L2 -> L3!)
      {-22, -82, {
          "......11111111111111111111......",
          "....111111111111111111111111....",
          "..1111111111111111111111111111..",
          ".111111112222222222222211111111.",
          ".111111122222222222222221111111.",
          ".111111222222333333222222111111.",
          ".111111222223333333322222111111.",
          "a111111222223333333322222b11111.",
          "a111111222223333333322222b11111.",
          ".111111222223333333322222111111.",
          ".111111222222333cc3222222111111.",
          ".111111122222222222222221111111.",
          ".111111112222222222222211111111.",
          "..1111111111111111111111111111..",
          "...11111111111111111111111111...",
          ".....1111111111aaa111111111.....",
          ".......1111111.....111111.......",
      }},
      // 5. Whispering Ridge (Central-West): L1 -> L2 lookout crown above Heartmere West Cove
      {-65, -14, {
          "....11111111111....",
          "..111111111111111..",
          ".11111122222111111.",
          ".11111222222b11111.",
          ".11111222222b11111a",
          ".11111122222111111a",
          ".11111111111111111.",
          "..111111111111111..",
          "....11111aa11111...",
      }},
      // 6. Amberfall Terraces (SW): rolling L1 -> L2 highland guarding rich mines
      {-54, 42, {
          "....111111aa11111...",
          "..1111111111111111..",
          ".111111111111111111.",
          ".111111122222211111.",
          ".111111b22222221111.",
          "a111111b22222221111.",
          "a111111122222221111.",
          ".111111122222211111.",
          ".111111111111111111.",
          "..1111111111111111..",
          "....111111111111....",
      }},
      // 7. Southspire Bluff (Deep South): scenic L1 meadow sanctuary bluff
      {-20, 58, {
          "....11111aaa11111...",
          "..1111111111111111..",
          ".111111111111111111.",
          ".111111111111111111.",
          ".111111111111111111.",
          ".111111111111111111.",
          ".111111111111111111.",
          "..1111111111111111..",
          "....111111111111....",
      }},
      // 8. Ironpeak Bastion (Far NE): rugged L1 terrace hosting the NE enemy outpost
      {60, -59, {
          "....1111111111111111111....",
          "..11111111111111111111111..",
          ".1111111111111111111111111.",
          ".1111111111111111111111111.",
          ".1111111111111111111111111.",
          ".1111111111111111111111111.",
          ".1111111111111111111111111.",
          ".1111111111111111111111111.",
          ".1111111111111111111111111.",
          ".1111111111111111111111111.",
          ".1111111111111111111111111.",
          ".1111111111111111111111111.",
          ".1111111111111111111111111.",
          "..11111111111111111111111..",
          "...11111111111aaa1111111...",
          ".....11111111.....11111....",
      }},
      // 9. Briarcliff Rise (Far West): woodland L1 ridge overlooking Mossy Fen
      {-96, 12, {
          "....11111111111...",
          "..11111111111111..",
          ".111111111111111a.",
          ".111111111111111a.",
          ".1111111111111111.",
          "..11111111111111..",
          "....1111aaa1111...",
      }},
  };
  return sculpted;
}

// Handcrafted environmental set dressing rendered by the frontend
// (sorted by Y, elevation-aware, fog-aware, and frustum-culled).
inline const std::vector<FrontierProp>& frontierProps() {
  static const std::vector<FrontierProp> props = [] {
    std::vector<FrontierProp> out;
    auto add = [&](PropKind kind, double dx, double dy, int variant = 0) {
      out.push_back({kind, dx, dy, variant});
    };

    // --- 1. Oakhaven Village Square, Lane Braziers & Bridgehead Lanterns ---
    for (auto [x, y] : std::initializer_list<Point>{
             // Village green around the Keep
             {56.0, 42.2}, {61.0, 42.2}, {56.0, 46.8}, {61.0, 46.8},
             // Northford Stone Bridge
             {48.4, 15.2}, {53.6, 15.2}, {48.4, 28.8}, {53.6, 28.8},
             // Westwatch Timber Bridge
             {20.2, 41.4}, {20.2, 46.6}, {34.8, 41.4}, {34.8, 46.6},
             // Starfall Causeway
             {-5.9, 1.0},  {-1.1, 1.0},  {-5.9, 12.6}, {-1.1, 12.6},
             // King's River Bridge
             {-37.2, -34.6}, {-37.2, -29.4}, {-23.8, -34.6}, {-23.8, -29.4},
             // Eastford Crossing
             {13.5, 11.5}, {13.5, 16.5}, {27.0, 11.5}, {27.0, 16.5},
         }) {
      add(PropKind::Brazier, x, y);
    }

    // --- 2. Oakhaven Village Well ---
    add(PropKind::StoneWell, 54.6, 43.4);

    // --- 3. Bridge Posts along all 5 River Crossings ---
    for (const auto& b : bridges) {
      const double vx = b.x1 - b.x0, vy = b.y1 - b.y0;
      const double len = std::hypot(vx, vy);
      const double nx = -vy / len, ny = vx / len;
      const int steps = std::max(3, static_cast<int>(std::round(len / 1.9)));
      for (int i = 0; i <= steps; ++i) {
        const double t = static_cast<double>(i) / steps;
        const double px = b.x0 + vx * t, py = b.y0 + vy * t;
        add(PropKind::BridgePost, px + nx * (b.halfWidth + 0.15), py + ny * (b.halfWidth + 0.15));
        add(PropKind::BridgePost, px - nx * (b.halfWidth + 0.15), py - ny * (b.halfWidth + 0.15));
      }
    }

    // --- 4. Cozy Village Fences bordering Cottages, Barracks Yard & Windmill Paddock ---
    for (auto [x, y] : std::initializer_list<Point>{
             // Barracks training yard
             {48.5, 48.2}, {49.5, 48.2}, {52.5, 48.2}, {53.5, 48.2},
             // Windmill farm paddock
             {63.0, 53.0}, {64.0, 53.0}, {65.0, 53.0}, {66.0, 53.0}, {67.0, 53.0}, {68.0, 53.0},
             {68.5, 48.0}, {68.5, 49.0}, {68.5, 50.0}, {68.5, 51.0}, {68.5, 52.0},
             // Cottage garden hedges
             {50.2, 39.2}, {51.2, 39.2}, {52.2, 39.2}, {53.2, 39.2},
             {62.2, 39.2}, {63.2, 39.2}, {64.2, 39.2}, {65.2, 39.2},
         }) {
      add(PropKind::Fence, x, y);
    }

    // --- 5. Golden Wheat & Crop Beds around Oakhaven's Windmill ---
    for (auto [x, y] : std::initializer_list<Point>{
             {66.8, 48.5}, {66.8, 50.2}, {66.8, 51.8},
             {63.5, 51.6}, {65.2, 51.6},
             {61.8, 51.6}, {61.8, 49.8},
             {66.8, 46.8}, {68.4, 46.8},
         }) {
      add(PropKind::WheatBed, x, y);
    }

    // --- 6. Handcarts along Trade Roads & Village Lanes ---
    for (auto [x, y] : std::initializer_list<Point>{
             {55.8, 47.4}, {62.6, 47.2}, {52.5, 31.5}, {36.8, 43.2}, {15.0, 45.2},
         }) {
      add(PropKind::Handcart, x, y);
    }

    // --- 7. Ancient Standing Stones (Starfall Isle, Highcrown Summit L3, Southspire Bluff L1) ---
    for (auto [x, y] : std::initializer_list<Point>{
             // Starfall Isle circle
             {-5.6, -4.0}, {-1.4, -4.0}, {-5.6, -1.0}, {-1.4, -1.0},
             // Highcrown Summit L3 shrine
             {-8.5, -73.8}, {-3.5, -73.8}, {-8.5, -70.6}, {-3.5, -70.6}, {-6.0, -75.0},
             // Southspire Bluff L1 sanctuary
             {-12.5, 63.5}, {-7.5, 63.5}, {-12.5, 66.5}, {-7.5, 66.5}, {-10.0, 62.2},
         }) {
      add(PropKind::StandingStone, x, y);
    }

    // --- 8. Dread Horde War-Braziers & Dark Banners around Enemy Strongholds ---
    for (auto [x, y] : std::initializer_list<Point>{
             // Dreadspire Citadel (NW)
             {-69.2, -43.0}, {-62.8, -43.0}, {-69.2, -49.0}, {-62.8, -49.0},
             {-55.5, -50.8}, {-55.5, -46.8}, {-69.5, -39.5}, {-64.5, -39.5},
             {-74.0, -32.0}, {-68.0, -32.0}, {-50.5, -48.5}, {-50.5, -43.5},
             // Ironpeak Outpost (NE)
             {72.5, -47.0}, {79.5, -47.0}, {65.0, -44.0},
             // Mossfen Raider Camp (SW)
             {-69.0, 38.0}, {-62.5, 39.0}, {-54.5, 37.5},
             // Briarwatch Camp (Mid-W)
             {-44.5, 17.5}, {-39.5, 17.5},
             // Ashcross Vanguard (Center-N)
             {25.5, -50.5}, {30.5, -50.5},
         }) {
      add(PropKind::WarBrazier, x, y);
    }
    for (auto [x, y] : std::initializer_list<Point>{
             {-70.5, -46.0}, {-61.5, -46.0}, {-73.0, -34.5}, {-69.0, -34.5},
             {-52.5, -49.5}, {-52.5, -42.5}, {78.5, -51.5}, {-67.5, 34.5},
             {-43.0, 14.0}, {26.5, -54.0},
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
        const std::uint32_t h = coordHash(tx, ty, 409u);
        if (wd > 0.15 && wd < 1.35 && (h % 5u == 0u) && roadDistance(dx, dy) > 1.3) {
          add(PropKind::Reed, dx + (static_cast<int>((h >> 4) % 7u) - 3) * 0.12,
              dy + (static_cast<int>((h >> 8) % 7u) - 3) * 0.12, static_cast<int>(h & 3u));
        } else if (wd < -1.0 && wd > -3.8 && (h % 11u == 0u)) {
          add(PropKind::LilyPad, dx, dy, static_cast<int>((h >> 3) & 3u));
        }
      }
    }

    // --- 10. Sunlit Wildflower Clusters dotting Meadow Glades ---
    for (int ty = 8; ty < Height - 8; ty += 3) {
      for (int tx = 8; tx < Width - 8; tx += 3) {
        if (outsideValley(tx, ty)) continue;
        const double dx = tx - CenterX + 0.5, dy = ty - CenterY + 0.5;
        if (isCorrupted(dx, dy) || inCobblePlaza(dx, dy) || onBridge(dx, dy)) continue;
        if (waterSignedDistance(dx, dy) < 1.8 || roadDistance(dx, dy) < 1.2) continue;
        if (!isMeadow(dx, dy)) continue;
        const std::uint32_t h = coordHash(tx, ty, 541u);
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
