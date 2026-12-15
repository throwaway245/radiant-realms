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

// Key settlement anchors relative to (CenterX, CenterY).
constexpr int VillageX = 64;
constexpr int VillageY = 48;
constexpr int StrongholdX = -68;
constexpr int StrongholdY = -50;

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

// Organic mountain-ringed valley boundary enclosing the 256 x 224 frontier realm.
inline bool outsideValley(int x, int y) {
  if (x < 3 || y < 3 || x >= Width - 3 || y >= Height - 3) return true;
  const double dx = x - CenterX, dy = y - CenterY;
  const double nx = dx / 117.5, ny = dy / 101.5;
  const double angle = std::atan2(ny, nx);
  const double rim = 1.0 + 0.030 * std::sin(angle * 5.0 + 1.1) +
                     0.019 * std::cos(angle * 8.0 - 0.5) +
                     0.011 * std::sin(angle * 13.0 + 0.7);
  return std::hypot(nx, ny) > rim;
}

// Starfall River flowing from Frostpine Tarn through central Heartlake to Eastmarsh Mere.
inline const Stroke river{
    {18, -80}, {12, -64}, {8, -46}, {4, -30}, {-4, -18},
    {-2, -4},  {6, 8},    {14, 18}, {24, 28}, {38, 28},
    {54, 22},  {70, 17},  {86, 15}, {102, 12}, {117, 10}};

// Westmere Branch forking southwest from Heartlake West Cove through Amberpond.
inline const Stroke westBranch{
    {-24, -10}, {-26, -6}, {-34, 4}, {-44, 16}, {-56, 26},
    {-70, 32},  {-86, 36}, {-102, 42}, {-114, 46}};

inline const std::array<Oval, 9> lakes{{
    {-12, -14, 14.5, 9.5},  // Heartlake (central basin)
    {1, -21, 9.5, 6.5},     // Heartlake North Bay
    {-24, -10, 8.5, 6.0},   // Heartlake West Cove
    {18, -76, 10.5, 5.8},   // Frostpine Tarn (headwaters)
    {56, 20, 11.5, 6.8},    // Eastmarsh Mere (west lobe)
    {70, 17, 8.2, 5.0},     // Eastmarsh Mere (east lobe)
    {-70, 32, 9.5, 6.2},    // Amberpond (southwest basin)
    {92, -32, 8.8, 5.8},    // Eastcliff Pool (northeastern tarn)
    {-38, 68, 8.2, 5.0},    // Southmeadow Pond
}};

// Scenic central islet inside Heartlake bearing an ancient lone oak.
inline bool heartlakeIslet(double dx, double dy) {
  return std::hypot((dx + 11.0) / 3.1, (dy + 13.5) / 2.3) <= 1.0;
}

// Five wide cobbled bridges spanning both branches of the river system.
inline const std::array<BridgeSpan, 5> bridges{{
    {15.2, 26.8, 22.8, 19.2, 2.45},    // King's Crossing (central SE -> NW road)
    {86.0, 10.2, 86.0, 19.8, 2.40},    // Eastmere Causeway (SE -> NE flank)
    {-43.2, 6.5, -34.8, 13.5, 2.35},   // Riverfork Crossing (central -> SW)
    {1.0, -39.2, 11.0, -36.8, 2.40},   // Northgate Bridge (Heartlake -> Highcrown)
    {-53.2, 17.2, -46.8, 24.8, 2.35},  // Westbend Stone Bridge (SW -> NW)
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
  const double dMain = std::sqrt(segmentDistanceSquared(dx, dy, river)) - (2.05 + wobble);
  const double dWest = std::sqrt(segmentDistanceSquared(dx, dy, westBranch)) - (1.85 + wobble * 0.8);
  return std::min(dMain, dWest);
}

inline double waterSignedDistance(double dx, double dy) {
  if (heartlakeIslet(dx, dy)) return 1.6;
  double best = riverSignedDistance(dx, dy);
  for (const auto& lake : lakes) {
    const double d = ovalDistance(dx, dy, lake) * std::min(lake.rx, lake.ry);
    best = std::min(best, d);
  }
  return best;
}

// Sunbrook village green, humble aprons, and ancient summit shrines.
inline bool inCobblePlaza(double dx, double dy) {
  // Small village square around Sunbrook Keep in the southeast.
  if (std::hypot((dx - VillageX) / 4.4, (dy - VillageY) / 3.6) <= 1.0) return true;
  // Short market apron toward the northwest barracks road.
  if (std::abs(dx - (VillageX - 4.0)) <= 1.4 && std::abs(dy - (VillageY + 1.0)) <= 1.4) return true;
  // Ancient cobble shrines on Highcrown Mesa L3 summit & Southguard Knoll.
  if (std::hypot((dx + 13.0) / 2.7, (dy + 78.0) / 2.1) <= 1.0) return true;
  if (std::hypot((dx + 11.0) / 2.5, (dy - 60.0) / 2.0) <= 1.0) return true;
  return false;
}

// Organic winding dirt road network connecting Sunbrook across all three valley realms.
inline const std::vector<Stroke> roads{
    // Great King's Highway: Sunbrook -> King's Crossing -> Heartlake East -> Northgate Bridge -> Dreadcrag
    {{64, 48}, {52, 43}, {40, 38}, {28, 30}, {22.8, 19.2}, {15.2, 26.8}},
    {{22.8, 19.2}, {16, 10}, {12, -2}, {16, -16}, {16, -28}, {11.0, -36.8}, {1.0, -39.2}},
    // Northgate Bridge -> Highcrown Mesa south ramp & west to Dreadcrag East Ramp
    {{1.0, -39.2}, {-8, -46}, {-13, -58}, {-13, -69}},
    {{-8, -46}, {-24, -44}, {-38, -42}, {-49, -42}},
    // Eastmere Trade Road: Sunbrook -> Eastmere Causeway -> Eastcliff -> Ashfall Outpost
    {{64, 48}, {71, 40}, {80, 30}, {86, 19.8}, {86, 10.2}, {82, -2}, {74, -18}, {68, -32}, {58, -44}, {48, -50}},
    // Eastcliff Spur toward Eastcliff Pool
    {{74, -18}, {82, -26}},
    // Southern Meadow Trail: Sunbrook -> Goldenspire Terraces -> Southguard Knoll -> Southmeadow Pond
    {{64, 48}, {52, 54}, {38, 56}, {22, 58}, {6, 58}, {-10, 56}},
    {{-10, 56}, {-24, 62}, {-32, 65}},
    // Westmarch Road: King's Crossing -> Heartlake South Shore -> Riverfork Crossing -> Westwatch Ridge
    {{15.2, 26.8}, {4, 18}, {-10, 12}, {-26, 10}, {-34.8, 13.5}, {-43.2, 6.5}},
    {{-43.2, 6.5}, {-48, -2}, {-50, -10}},
    // Westmarch War Road: Riverfork Crossing -> Westbend Bridge -> Midwatch Camp -> Dreadcrag South Ramp
    {{-34.8, 13.5}, {-42, 22}, {-46.8, 24.8}, {-53.2, 17.2}, {-62, 14}, {-74, 15}},
    {{-74, 15}, {-74, 0}, {-70, -18}, {-68, -31}},
    // Blightwood Outpost Trail (SW)
    {{-46.8, 24.8}, {-44, 34}, {-54, 46}, {-68, 52}},
    // Sunbrook village dirt lanes
    {{56, 54}, {59, 51}, {64, 48}, {71, 46}},
    {{64, 48}, {68, 52}, {70, 56}},
    {{57, 46}, {60, 47}, {64, 48}},
    // Outlying village starter spur east toward quarry & Sunbrook Overlook ramp
    {{71, 46}, {76, 48}, {80, 48}},
};

inline double roadDistance(double dx, double dy) {
  double best = 1e30;
  for (const auto& route : roads) best = std::min(best, segmentDistanceSquared(dx, dy, route));
  return std::sqrt(best) - 1.15;
}

// Sunlit meadow clearings seamlessly stitched onto Grass.
inline const std::array<Oval, 12> meadowGlades{{
    {64, 48, 25, 20},    // Sunbrook village valley lawn
    {22, 52, 14, 10},    // Goldenspire meadow
    {-10, 62, 12, 9},    // Southguard sanctuary glade
    {76, 20, 11, 8},     // Eastmere pastures
    {14, 12, 13, 10},    // King's Crossing sunlit shore
    {-8, 10, 13, 9},     // Heartlake southern shore
    {10, -28, 12, 9},    // Northgate meadow
    {-13, -78, 15, 10},  // Highcrown alpine meadow
    {58, -28, 13, 10},   // Eastcliff ridge meadow
    {-50, -16, 11, 9},   // Westwatch glade
    {-38, 66, 12, 9},    // Southmeadow oasis
    {-92, -6, 10, 9},    // Ironback meadow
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

// Corrupted Dreadlands surrounding Dreadcrag Acropolis (NW) and three outlying Raider Camps.
inline const std::array<Oval, 6> corruptedZones{{
    {-68, -48, 27.0, 22.0},  // Dreadcrag Acropolis heart (NW)
    {-54, -42, 13.0, 10.5},  // Dreadcrag eastern blight tendril
    {-68, -33, 12.5, 10.0},  // Dreadcrag southern blight tendril
    {46, -54, 14.0, 11.0},   // Ashfall Outpost (NE)
    {-71, 55, 13.5, 10.5},   // Blightwood Outpost (SW)
    {-82, 16, 12.0, 9.5},    // Midwatch Raider Camp (West)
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
      // 1. Dreadcrag Acropolis (NW): Commanding 2-tier corrupted enemy stronghold!
      //    Stronghold at (-68, -50) sits on L2; Huts at (-80, -44), (-56, -56) and
      //    Towers at (-55, -41), (-72.5, -38) sit on L1.
      {-85, -63, {
          "......111111111111111111111111......",
          "....1111111111111111111111111111....",
          "..11111111111111111111111111111111..",
          ".1111111111111111111111111111111111.",
          ".1111111111111111111111111111111111.",
          ".1111111111111111111111111111111111.",
          ".1111111111222222222221111111111111.",
          ".1111111112222222222222111111111111.",
          ".1111111122222222222222211111111111.",
          ".1111111122222222222222211111111111.",
          ".1111111122222222222222211111111111.",
          ".1111111122222222222222211111111111.",
          ".11111111222222222222222b1111111111.",
          ".11111111222222222222222b1111111111.",
          ".11111111222222222222222b1111111111.",
          ".1111111122222222222222211111111111.",
          ".1111111112222222222222111111111111.",
          ".1111111111222bbb222221111111111111.",
          ".1111111111111111111111111111111111.",
          ".111111111111111111111111111111111a.",
          ".111111111111111111111111111111111a.",
          ".111111111111111111111111111111111a.",
          ".1111111111111111111111111111111111.",
          ".1111111111111111111111111111111111.",
          ".1111111111111111111111111111111111.",
          ".1111111111111111111111111111111111.",
          "..11111111111111111111111111111111..",
          "...111111111111111111111111111111...",
          ".....11111111111aaa111111111111.....",
          "........1111111.....11111111........",
      }},
      // 2. Highcrown Mesa (N): Grand 3-tier organic royal plateau (L1 -> L2 -> L3!)
      {-28, -86, {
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
      // 3. Sunbrook Overlook (East of Village): Friendly L1 -> beveled L2 bluff with backyard quarry & gold!
      {78, 43, {
          "....11111111111...",
          "..11111111111111..",
          ".1111111222211111.",
          ".1111112222221111.",
          "a11111b2222221111.",
          "a11111b2222221111.",
          ".1111112222221111.",
          ".1111111222211111.",
          "..11111111111111..",
          "....1111aa11111...",
      }},
      // 4. Eastcliff Citadel Ridge (NE): L1 quarry terrace + beveled L2 lookout crown
      {48, -34, {
          "....11111111111....",
          "..111111111111111..",
          ".11111112222111111.",
          ".11111122222211111.",
          ".11111b22222211111a",
          ".11111b22222211111a",
          ".11111122222211111.",
          ".11111112222111111.",
          "..111111111111111..",
          "....1111aa11111....",
      }},
      // 5. Ironback Bluff (Far West): Rugged L1 -> beveled L2 western mesa
      {-101, -12, {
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
      // 6. Southguard Knoll (Deep South): Peaceful L1 meadow sanctuary bluff
      {-20, 56, {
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
      // 7. Westwatch Ridge (Center-West): Tactical L1 bluff with beveled L2 crown overlooking Heartlake
      {-58, -22, {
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
      // 8. Goldenspire Terraces (Center-South): Stepped L1 -> L2 highland guarding rich mines
      {14, 44, {
          "....111111aa11111...",
          "..1111111111111111..",
          ".111111111111111111.",
          ".111111122222211111.",
          ".11111b222222221111.",
          ".11111b222222221111a",
          ".111111222222221111a",
          ".111111122222211111.",
          ".111111111111111111.",
          "..1111111111111111..",
          "....111111111111....",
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

    // --- 1. Sunbrook Village Braziers & Bridgehead Braziers ---
    for (auto [x, y] : std::initializer_list<Point>{
             // Village square lanterns
             {61.6, 50.6}, {66.4, 50.6}, {61.6, 45.4}, {66.4, 45.4},
             {53.6, 52.8}, {58.4, 52.8},  // Barracks approach
             // King's Crossing
             {13.4, 24.4}, {17.0, 29.2}, {21.0, 16.8}, {24.6, 21.6},
             // Eastmere Causeway
             {83.2, 10.2}, {88.8, 10.2}, {83.2, 19.8}, {88.8, 19.8},
             // Riverfork Crossing
             {-45.0, 8.6}, {-41.2, 4.4}, {-36.8, 15.6}, {-33.0, 11.4},
             // Northgate Bridge
             {1.0, -42.0}, {1.0, -36.4}, {11.0, -39.6}, {11.0, -34.0},
             // Westbend Stone Bridge
             {-55.2, 19.0}, {-51.0, 15.4}, {-49.0, 26.6}, {-44.8, 23.0},
             // Heartlake East Shore Jetty
             {3.2, -11.5},
         }) {
      add(PropKind::Brazier, x, y);
    }

    // --- 2. Sunbrook Village Well ---
    add(PropKind::StoneWell, 60.2, 48.2);
    add(PropKind::StoneWell, 68.5, 48.6);

    // --- 3. Timber Bridge Railings / Posts along all 5 River Crossings + Heartlake Jetty ---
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
    // Heartlake jetty posts
    for (auto [x, y] : std::initializer_list<Point>{
             {1.8, -11.8}, {3.2, -12.6}, {2.4, -10.4}, {3.8, -11.2},
         }) {
      add(PropKind::BridgePost, x, y);
    }

    // --- 4. Cozy Wooden Fences around Sunbrook Village Gardens & Windmill Fields ---
    for (auto [x, y] : std::initializer_list<Point>{
             // West Cottage garden fence
             {54.5, 43.2}, {55.5, 43.2}, {58.5, 43.2}, {59.5, 43.2},
             // East Cottage garden fence
             {68.5, 43.2}, {69.5, 43.2}, {72.5, 43.2}, {73.5, 43.2},
             // Windmill farm paddock fences
             {67.2, 53.6}, {68.2, 53.6}, {72.2, 53.6}, {73.2, 53.6},
             {67.2, 61.6}, {68.2, 61.6}, {69.2, 61.6}, {71.2, 61.6}, {72.2, 61.6}, {73.2, 61.6},
             // Barracks training yard edge
             {53.5, 57.6}, {54.5, 57.6}, {55.5, 57.6}, {57.5, 57.6}, {58.5, 57.6},
         }) {
      add(PropKind::Fence, x, y);
    }

    // --- 5. Golden Wheat & Crop Beds around Sunbrook Windmill Farm ---
    for (auto [x, y] : std::initializer_list<Point>{
             {67.8, 55.4}, {67.8, 57.4}, {67.8, 59.4},
             {72.4, 55.4}, {72.4, 57.4}, {72.4, 59.4},
             {69.6, 59.4}, {71.0, 59.4},
             // Meadow strip east of Windmill
             {74.6, 55.8}, {74.6, 57.8}, {74.6, 59.8},
         }) {
      add(PropKind::WheatBed, x, y);
    }

    // --- 6. Market Handcarts along Trade Roads & Village Square ---
    for (auto [x, y] : std::initializer_list<Point>{
             {67.0, 49.4}, {60.0, 50.8}, {58.2, 46.8},
             {36.0, 35.5}, {18.5, 16.5}, {76.0, 36.0},
             {13.5, -24.5}, {-28.5, 11.5}, {25.5, 55.5},
         }) {
      add(PropKind::Handcart, x, y);
    }

    // --- 7. Ancient Standing Stones on Highcrown Mesa (L3), Southguard Knoll (L1) & Sunbrook Overlook ---
    for (auto [x, y] : std::initializer_list<Point>{
             {-15.5, -79.5}, {-10.5, -79.5}, {-15.5, -76.5}, {-10.5, -76.5}, {-13.0, -80.5},
             {-13.5, 58.5},  {-8.5, 58.5},   {-13.5, 61.5},  {-8.5, 61.5},   {-11.0, 57.2},
             {88.0, 46.5},   {92.0, 46.5},
         }) {
      add(PropKind::StandingStone, x, y);
    }

    // --- 8. Dread Horde War-Braziers & Dark Banners around Enemy Strongholds ---
    for (auto [x, y] : std::initializer_list<Point>{
             // Dreadcrag Acropolis (NW)
             {-71.0, -47.0}, {-65.0, -47.0}, {-71.0, -53.5}, {-65.0, -53.5},
             {-60.0, -50.5}, {-60.0, -47.5}, {-70.5, -43.5}, {-65.5, -43.5},
             {-50.0, -44.2}, {-50.0, -41.0}, {-70.2, -33.5}, {-65.2, -33.5},
             // Ashfall Outpost (NE)
             {44.5, -52.0}, {50.5, -54.0}, {39.5, -48.5},
             // Blightwood Outpost (SW)
             {-76.5, 57.5}, {-70.0, 59.0}, {-64.0, 51.0},
             // Midwatch Raider Camp (West)
             {-86.5, 16.0}, {-80.5, 15.5}, {-75.5, 19.5},
         }) {
      add(PropKind::WarBrazier, x, y);
    }
    for (auto [x, y] : std::initializer_list<Point>{
             {-72.5, -49.0}, {-63.5, -49.0}, {-52.0, -44.0}, {-52.0, -40.5},
             {-74.0, -35.5}, {-63.5, -35.5}, {50.5, -57.5},  {-76.5, 53.5}, {-86.0, 12.0},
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
        if (wd > 0.15 && wd < 1.35 && (h % 5u == 0u) && roadDistance(dx, dy) > 1.2) {
          add(PropKind::Reed, dx + (static_cast<int>((h >> 4) % 7u) - 3) * 0.12,
              dy + (static_cast<int>((h >> 8) % 7u) - 3) * 0.12, static_cast<int>(h & 3u));
        } else if (wd < -0.9 && wd > -3.5 && (h % 11u == 0u)) {
          add(PropKind::LilyPad, dx, dy, static_cast<int>((h >> 3) & 3u));
        }
      }
    }

    // --- 10. Sunlit Wildflower Clusters dotting Meadow Glades & Village Yards ---
    for (int ty = 8; ty < Height - 8; ty += 3) {
      for (int tx = 8; tx < Width - 8; tx += 3) {
        if (outsideValley(tx, ty)) continue;
        const double dx = tx - CenterX + 0.5, dy = ty - CenterY + 0.5;
        if (isCorrupted(dx, dy) || inCobblePlaza(dx, dy) || onBridge(dx, dy)) continue;
        if (waterSignedDistance(dx, dy) < 1.8 || roadDistance(dx, dy) < 1.2) continue;
        if (!isMeadow(dx, dy)) continue;
        const std::uint32_t h = coordHash(tx, ty, 523u);
        if (h % 4u == 0u) {
          const double fx = dx + (static_cast<int>((h >> 5) % 9u) - 4) * 0.15;
          const double fy = dy + (static_cast<int>((h >> 10) % 9u) - 4) * 0.15;
          if (!outsideValley(static_cast<int>(std::floor(CenterX + fx)),
                             static_cast<int>(std::floor(CenterY + fy))) &&
              waterSignedDistance(fx, fy) >= 1.8) {
            add(PropKind::Wildflower, fx, fy, static_cast<int>((h >> 2) % 3u));
          }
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
