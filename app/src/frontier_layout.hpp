#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string_view>
#include <utility>
#include <vector>

namespace radiant::frontier {

// The rebuilt test level is a bit bigger than the old 224x192 valley so the
// south-east lowlands have room for the player's home hamlet.
constexpr int Width = 248;
constexpr int Height = 216;
constexpr int CenterX = Width / 2;
constexpr int CenterY = Height / 2;

// Mountain-ringed valley half extents.
constexpr double ValleyHalfWidth = 116.5;
constexpr double ValleyHalfHeight = 100.5;

// Where the player starts: a small hamlet in the south-east of the valley
// (positive dx is east, positive dy is south) instead of a walled capital.
constexpr double VillageX = 40.0;
constexpr double VillageY = 60.0;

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
  const double nx = dx / ValleyHalfWidth, ny = dy / ValleyHalfHeight;
  const double angle = std::atan2(ny, nx);
  const double rim = 1.0 + 0.032 * std::sin(angle * 5.0 + 0.4) +
                     0.020 * std::cos(angle * 9.0 - 0.8) +
                     0.012 * std::sin(angle * 13.0 + 1.5);
  return std::hypot(nx, ny) > rim;
}

// Winding Azure River flowing from Silvermere Lake across the southern valley into Eastwater Tarn.
inline const Stroke river{
    {-54, -30}, {-57, -18}, {-54, -5}, {-47, 8},  {-39, 17},
    {-34, 21},  {-24, 27},  {-12, 30}, {0, 30},   {14, 33},
    {26, 30},   {38, 23},   {52, 18},  {68, 14},  {84, 10}, {98, 8}};

inline const std::array<Oval, 8> lakes{{
    {-58, -42, 13.5, 8.8},  // Silvermere Lake (main basin)
    {-47, -46, 9.5, 6.5},   // Silvermere North Bay
    {-64, -35, 8.5, 7.2},   // Silvermere West Cove
    {14, 34, 9.0, 5.2},     // Mirror Basin (South)
    {56, 18, 10.0, 6.2},    // Eastwater Tarn (West lobe)
    {68, 14, 7.2, 4.8},     // Eastwater Tarn (East lobe)
    {21, -59, 8.6, 5.2},    // Northern Highland Tarn
    {-78, 26, 7.2, 5.0},    // Southwest Lily Pond
}};

// Small scenic islet inside Silvermere Lake.
inline bool silvermereIslet(double dx, double dy) {
  return std::hypot((dx + 56.5) / 2.9, (dy + 41.5) / 2.2) <= 1.0;
}

// Four wide cobbled bridges spanning the Azure River.
inline const std::array<BridgeSpan, 4> bridges{{
    {-58.0, -11.5, -50.2, -5.5, 2.20},  // Northwest Pinewood Bridge
    {-36.5, 17.0, -32.0, 25.0, 2.35},   // West Timber Ford
    {0.0, 26.2, 0.0, 34.2, 2.55},       // King's Stone Bridge (South)
    {36.0, 18.8, 40.5, 27.2, 2.35},     // East Watch Bridge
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
  if (silvermereIslet(dx, dy)) return 1.5;
  double best = riverSignedDistance(dx, dy);
  for (const auto& lake : lakes) {
    const double d = ovalDistance(dx, dy, lake) * std::min(lake.rx, lake.ry);
    best = std::min(best, d);
  }
  return best;
}

// Hamlet market square, its two crossing lanes and cobble aprons, plus the
// ancient summit shrines. Everything hamlet-shaped is anchored to VillageX/Y.
inline bool inCobblePlaza(double dx, double dy) {
  const double vx = dx - VillageX, vy = dy - VillageY;
  if (std::hypot(vx / 5.2, vy / 4.4) <= 1.0) return true;
  if (std::abs(vx) <= 1.6 && std::abs(vy) <= 15.0) return true;
  if (std::abs(vy) <= 1.6 && std::abs(vx) <= 17.0) return true;
  // Windmill & lumber yard cobble aprons.
  if (std::hypot((vx + 6.0) / 2.6, (vy - 5.0) / 2.0) <= 1.0) return true;
  if (std::hypot((vx - 7.5) / 2.8, (vy + 5.5) / 2.2) <= 1.0) return true;
  // Ancient cobble shrines on Highcrown Mesa L3 summit & Southguard Knoll.
  if (std::hypot((dx + 6.0) / 2.6, (dy + 64.0) / 2.0) <= 1.0) return true;
  if (std::hypot((dx + 11.0) / 2.5, (dy - 61.0) / 2.1) <= 1.0) return true;
  return false;
}

// Organic winding dirt road network. Every route now hangs off the south-east
// hamlet (VillageX, VillageY) and reaches the same regions as before.
inline const std::vector<Stroke> roads{
    // Hamlet West Road -> West Timber Ford -> Blightwood Outpost
    {{40, 60}, {27, 60}, {15, 58}, {3, 54}, {-9, 48}, {-21, 41}, {-31, 33},
     {-36.5, 16}, {-32.0, 25}, {-34, 31}, {-50, 34}, {-60, 41}, {-66, 46}},
    // Northwest Spur -> Northwest Pinewood Bridge -> Ironcrag Camp
    {{-21, 41}, {-27, 28}, {-31, 14}, {-36, 2}, {-44, -2}, {-50.2, -5.5},
     {-58.0, -11.5}, {-66, -18}, {-73, -25}},
    // Hamlet North Lane -> East Watch Bridge -> North Trade Road -> Highcrown Ramp
    {{40, 60}, {47, 54}, {52, 46}, {52, 36}, {46, 30}, {40.5, 27.2}, {36, 18.8},
     {30, 10}, {22, 4}, {16, 0}, {10, -4}, {4, -10}, {0, -17}, {0, -29},
     {-3, -40}, {-6, -49}, {-6, -56}},
    // Silvermere Lakeside Trail -> Fishing Camp
    {{-2, -32}, {-16, -34}, {-30, -35}, {-45, -36}},
    // Northeast War Road -> Dreadspire West & South Assault Ramps
    {{16, 0}, {26, -8}, {27, -22}, {34, -33}, {40, -44}, {46, -46}},
    {{34, -33}, {46, -33}, {59, -35}, {61, -39}},
    // East Watch Bridge -> East Highroad -> Ashridge Watch
    {{36, 18.8}, {40.5, 27.2}, {53, 32}, {64, 39}, {69, 45}},
    // Hamlet South Lane -> King's Stone Bridge -> Southguard Knoll
    {{40, 73}, {30, 66}, {20, 56}, {11, 47}, {4, 40}, {1, 34.2}, {0, 26.2}, {0, 17}},
    {{0, 34.2}, {0, 44}, {-7, 51}, {-11, 56}},
    // Southeast Goldenspire Trail
    {{0, 42}, {16, 45}, {29, 45}, {34, 45}},
    // Southwest Willow Rise Lane
    {{-32, 28}, {-22, 39}, {-32, 43}},
    // Hamlet loop road around the market square
    {{28, 60}, {40, 48}, {52, 60}, {40, 72}, {28, 60}},
    // Hamlet East Road -> Ashridge Watch
    {{40, 60}, {48, 56}, {56, 50}, {62, 48}, {69, 45}},
};

// Cozy narrower lanes threading between the hamlet's cottages and yards.
inline const std::vector<Stroke> townLanes{
    {{33, 55}, {33, 65}},
    {{47, 55}, {47, 65}},
    {{34, 54}, {46, 54}},
    {{34, 66}, {46, 66}},
    {{40, 52}, {40, 46}},
    {{40, 68}, {40, 74}},
};

inline double roadDistance(double dx, double dy) {
  double best = 1e30;
  for (const auto& route : roads) best = std::min(best, segmentDistanceSquared(dx, dy, route));
  double d = std::sqrt(best) - 1.18;
  for (const auto& lane : townLanes) {
    d = std::min(d, std::sqrt(segmentDistanceSquared(dx, dy, lane)) - 0.62);
  }
  return d;
}

// Sunlit meadow clearings (smoothly stitched onto Grass via the 3x3 patch atlas).
inline const std::array<Oval, 14> meadowGlades{{
    {40, 60, 21, 17},      // Hamlet village green
    {0, 0, 20, 17},        // Old valley lawn at the crossroads
    {-32, -38, 12, 9},     // Silvermere East Glade
    {-6, -40, 14, 10},     // Northern Orchard Vale
    {24, -34, 11, 9},      // Northeast Approach Glade
    {-42, 4, 10, 9},       // Western Pastures
    {29, 10, 11, 9},       // Eastern Mill Pastures
    {-18, 43, 13, 9},      // Southwest Meadowlands
    {20, 48, 12, 9},       // Mirror Basin South Meadow
    {-11, 61, 10, 8},      // Southguard Sanctuary Glade
    {-41, 43, 10, 8},      // Willow Rise Summit Meadow
    {42, 45, 11, 9},       // Goldenspire Meadow
    {-6, -63, 13, 10},     // Highcrown Mesa Alpine Meadow
    {-78, 0, 10, 9},       // Ironback Meadow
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

// Corrupted Dreadlands surrounding Dreadspire Acropolis and the three outlying Raider Camps.
inline const std::array<Oval, 6> corruptedZones{{
    {63, -53, 25.0, 21.0},  // Dreadspire Acropolis heart
    {48, -44, 13.0, 11.0},  // Dreadspire Western Blight Tendril
    {70, -39, 12.0, 10.0},  // Dreadspire Southern Blight Tendril
    {-64, 47, 12.5, 9.5},   // Blightwood Outpost (SW)
    {-74, -26, 10.5, 8.5},  // Ironcrag Raider Camp (NW)
    {68, 45, 12.0, 9.5},    // Ashridge Watch (SE)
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
      // 1. Westwatch Ridge (W): Organic L1 bluff with beveled L2 lookout crown
      {-44, -21, {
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
      // 2. Suncrest Plateau (E): L1 stone quarry terrace + beveled L2 gold crown
      {31, -20, {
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
      // 3. Highcrown Mesa (N): Grand 3-tier organic royal plateau (L1 -> L2 -> L3!)
      {-21, -74, {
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
      // 4. Willow Rise (SW): Rolling L1 orchard bluff south of West Timber Ford
      {-49, 37, {
          "....11111aa1111..",
          "..11111111111111.",
          ".111111111111111.",
          ".111111111111111a",
          ".111111111111111a",
          ".111111111111111.",
          "..1111111111111..",
          "....1111111111...",
      }},
      // 5. Goldenspire Terraces (SE): Stepped L1 -> beveled L2 highland guarding rich mines
      {33, 37, {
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
      // 6. Dreadspire Acropolis (NE): Commanding 2-tier corrupted enemy stronghold!
      //    Shifted cleanly inside the valley rim with organically beveled L2 bastion.
      //    Stronghold at (+64, -55) sits on L2; Huts at (+51, -59), (+73, -45) &
      //    Towers at (+49, -46), (+63, -40) sit on L1!
      {44, -67, {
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
      // 7. Ironback Bluff (Far West): Rugged L1 -> beveled L2 western ridge
      {-87, -9, {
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
      // 8. Southguard Knoll (Deep South): Scenic L1 meadow sanctuary bluff
      {-20, 54, {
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

// World-wide handcrafted environmental set dressing rendered by the frontend
// (sorted by Y, elevation-aware, fog-aware, and frustum-culled).
inline const std::vector<FrontierProp>& frontierProps() {
  static const std::vector<FrontierProp> props = [] {
    std::vector<FrontierProp> out;
    auto add = [&](PropKind kind, double dx, double dy, int variant = 0) {
      out.push_back({kind, dx, dy, variant});
    };

    // --- 1. Hamlet Square, Lane Ends & Bridgehead Braziers ---
    auto hamlet = [&](PropKind kind, double x, double y, int variant = 0) {
      add(kind, x + VillageX, y + VillageY, variant);
    };
    for (auto [x, y] : std::initializer_list<Point>{
             {-2.4, 2.4},   {2.4, 2.4},    {-2.4, -2.4},  {2.4, -2.4},   // Keep square corners
             {-6.6, -6.6},  {6.6, -6.6},   {-6.6, 6.6},   {6.6, 6.6},    // Lane ends
             {-6.6, -12.4}, {6.6, -12.4},  {-6.6, 13.4},  {6.6, 13.4},   // Lane mouths
         }) {
      hamlet(PropKind::Brazier, x, y);
    }
    for (auto [x, y] : std::initializer_list<Point>{
             {-2.6, 26.2},  {2.6, 26.2},   {-2.6, 34.0},  {2.6, 34.0},   // King's Stone Bridge
             {-38.6, 17.5}, {-34.5, 16.2}, {-34.2, 24.8}, {-29.8, 24.0}, // West Timber Ford
             {33.8, 19.2},  {38.2, 18.2},  {38.3, 27.4},  {42.6, 26.5},  // East Watch Bridge
             {-59.2, -9.8}, {-56.5, -13.2},{-51.5, -3.8}, {-48.8, -7.2}, // NW Pinewood Bridge
             {-46.2, -35.8},                                             // Silvermere Fishing Pier
         }) {
      add(PropKind::Brazier, x, y);
    }

    // --- 2. Hamlet Square Well & Farmyard Wells ---
    for (auto [x, y] : std::initializer_list<Point>{
             {-4.5, -3.5}, {9.0, -9.5}, {-9.0, 8.2},
         }) {
      hamlet(PropKind::StoneWell, x, y);
    }

    // --- 3. Timber Bridge Railings / Posts along all 4 River Crossings + Silvermere Pier ---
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
    // Silvermere southern cove fishing jetty posts
    for (auto [x, y] : std::initializer_list<Point>{
             {-48.5, -36.2}, {-47.2, -35.6}, {-48.8, -34.6}, {-47.5, -34.0},
         }) {
      add(PropKind::BridgePost, x, y);
    }

    // --- 4. Hamlet Square, Cottage Gardens & Farmyard Fences ---
    for (auto [x, y] : std::initializer_list<Point>{
             // Market square borders
             {-5.8, -3.2}, {-4.8, -3.2}, {4.8, -3.2}, {5.8, -3.2},
             {-5.8, 3.6},  {-4.8, 3.6},  {4.8, 3.6},  {5.8, 3.6},
             // Windmill paddock (north of the square)
             {-1.8, -8.8}, {-0.8, -8.8}, {0.2, -8.8}, {1.2, -8.8},
             // Barracks yard (south of the square)
             {-2.8, 8.8}, {-1.8, 8.8}, {1.8, 8.8}, {2.8, 8.8},
             // West cottage garden fence
             {-8.4, -4.6}, {-8.4, -3.6}, {-8.4, -2.6}, {-8.4, 3.4},
             {-8.4, 4.4},  {-8.4, 5.4},  {-8.4, 6.4},
             // East orchard fence
             {9.4, -4.6}, {9.4, -3.6}, {9.4, 4.4}, {9.4, 5.4},
         }) {
      hamlet(PropKind::Fence, x, y);
    }

    // --- 5. Golden Wheat & Crop Beds around the Hamlet Fields ---
    for (auto [x, y] : std::initializer_list<Point>{
             // North windmill field
             {-1.8, -10.6}, {0.2, -10.6}, {2.2, -10.6},
             {-1.8, -12.4}, {0.2, -12.4}, {2.2, -12.4},
             {-1.8, -14.2}, {0.2, -14.2},
             // South meadow strips
             {-4.8, 11.4}, {-2.8, 11.4}, {4.8, 11.4}, {6.8, 11.4},
             // West kitchen garden
             {-7.4, 8.4}, {-5.6, 8.4}, {-7.4, 10.2}, {-5.6, 10.2},
             // Western Pastures (open range west of the valley)
             {-28.5, 6.5}, {-30.3, 6.5}, {-28.5, 8.5}, {-30.3, 8.5},
         }) {
      if (std::abs(x) > 20.0)
        add(PropKind::WheatBed, x, y);
      else
        hamlet(PropKind::WheatBed, x, y);
    }

    // --- 6. Market Handcarts along Trade Roads & Supply Yards ---
    for (auto [x, y] : std::initializer_list<Point>{
             {3.4, 3.2}, {-3.8, -3.4}, {13.6, -9.2}, {-14.4, 9.2},
             {-25.0, 2.2}, {25.5, -2.5}, {3.2, -24.5},
         }) {
      hamlet(PropKind::Handcart, x, y);
    }
    for (auto [x, y] : std::initializer_list<Point>{
             {3.2, 37.0}, {-39.5, -36.5}, {28.0, 42.5},
         }) {
      add(PropKind::Handcart, x, y);
    }

    // --- 7. Ancient Standing Stones on Highcrown Mesa (L3), Southguard Knoll (L1) & Suncrest ---
    for (auto [x, y] : std::initializer_list<Point>{
             {-8.5, -65.5}, {-3.5, -65.5}, {-8.5, -62.5}, {-3.5, -62.5}, {-6.0, -66.5},
             {-13.5, 59.5}, {-8.5, 59.5},  {-13.5, 62.5}, {-8.5, 62.5},  {-11.0, 58.2},
             {40.5, -15.5}, {44.5, -15.5},
         }) {
      add(PropKind::StandingStone, x, y);
    }

    // --- 8. Dread Horde War-Braziers & Dark Banners around Enemy Strongholds ---
    for (auto [x, y] : std::initializer_list<Point>{
             // Dreadspire Stronghold & L2/L1 Ramps (shifted to match {44,-67})
             {61.0, -51.5}, {67.0, -51.5}, {61.0, -58.5}, {67.0, -58.5},
             {54.2, -56.0}, {54.2, -52.0}, {60.5, -48.5}, {66.5, -48.5},
             {44.5, -48.2}, {44.5, -43.8}, {59.2, -37.5}, {64.2, -37.5},
             // Blightwood Outpost (SW)
             {-69.0, 48.0}, {-62.5, 49.5}, {-57.5, 42.5},
             // Ironcrag Raider Camp (NW)
             {-77.0, -25.0}, {-71.0, -24.5},
             // Ashridge Watch (SE)
             {66.5, 46.5}, {73.0, 47.0}, {61.5, 40.5},
         }) {
      add(PropKind::WarBrazier, x, y);
    }
    for (auto [x, y] : std::initializer_list<Point>{
             {59.5, -53.5}, {68.5, -53.5}, {46.5, -47.5}, {46.5, -44.5},
             {60.0, -39.0}, {63.5, -39.0}, {-68.5, 45.5}, {-72.5, -28.0}, {72.0, 43.5},
         }) {
      add(PropKind::DarkBanner, x, y);
    }

    // --- 9. Procedural Waterfront Reeds & Floating Lily Pads (exact water-aligned!) ---
    for (int ty = 6; ty < Height - 6; ty += 2) {
      for (int tx = 6; tx < Width - 6; tx += 2) {
        if (outsideValley(tx, ty)) continue;
        const double dx = tx - CenterX + 0.5, dy = ty - CenterY + 0.5;
        if (onBridge(dx, dy) || std::hypot(dx - VillageX, dy - VillageY) < 21) continue;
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

    // --- 10. Sunlit Wildflower Clusters dotting the Meadow Glades & Town Yards ---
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
