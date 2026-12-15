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
constexpr double RimRx = 117.0;
constexpr double RimRy = 101.0;

// Player starting village center ("Sunbrook") in the sheltered southeast cove,
// expressed as a tile offset from (CenterX, CenterY).
constexpr double StartDX = 68.5;
constexpr double StartDY = 48.5;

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

// Organic mountain-ringed valley boundary enclosing the 256x224 basin, with
// gentle outward coves cradling Sunbrook (SE) and Dreadspire (NW).
inline bool outsideValley(int x, int y) {
  if (x < 3 || y < 3 || x >= Width - 3 || y >= Height - 3) return true;
  const double dx = x - CenterX, dy = y - CenterY;
  const double nx = dx / RimRx, ny = dy / RimRy;
  const double angle = std::atan2(ny, nx);
  const double rim = 1.0 + 0.028 * std::sin(angle * 4.0 - 0.9) +
                     0.018 * std::cos(angle * 7.0 + 1.1) +
                     0.012 * std::sin(angle * 11.0 - 0.5);
  return std::hypot(nx, ny) > rim;
}

// Three-branch waterway meeting at central Emerald Mere:
//  - Mistfall Stream flows southwest from alpine Mistmere Lake.
//  - Alder River drains south-southeast from Emerald Mere to the southern rim.
//  - Ashen Brook winds eastward from Westmire Pond into Emerald Mere's west cove.
inline const std::array<Stroke, 3> rivers{{
    {{46, -54}, {39, -40}, {34, -26}, {24, -14}, {14, -4}, {8, 2}},
    {{4, 13}, {15, 22}, {26, 33}, {35, 46}, {33, 62}, {25, 78}, {17, 94}, {12, 106}},
    {{-108, 28}, {-92, 26}, {-76, 25}, {-60, 21}, {-46, 17}, {-32, 13}, {-22, 12}},
}};

inline const std::array<Oval, 8> lakes{{
    {-6, 6, 14.5, 9.2},    // Emerald Mere (central main basin)
    {-19, 11, 9.2, 6.2},   // Emerald Mere West Cove
    {8, 2, 8.2, 5.2},      // Emerald Mere East Bay
    {48, -60, 12.0, 8.2},  // Mistmere Lake (northeast main basin)
    {38, -64, 8.2, 5.8},   // Mistmere West Bay
    {-86, 26, 7.6, 5.2},   // Westmire Pond (far west)
    {-24, 76, 8.0, 4.8},   // Sunken Tarn (deep south)
    {84, 62, 5.2, 3.8},    // Willowpond (Sunbrook southeast cove)
}};

// Scenic islets resting inside Emerald Mere and Mistmere Lake.
inline bool onIslet(double dx, double dy) {
  if (std::hypot((dx + 6.0) / 3.6, (dy - 6.0) / 2.6) <= 1.0) return true;
  if (std::hypot((dx - 47.5) / 2.8, (dy + 60.0) / 2.1) <= 1.0) return true;
  return false;
}

// Seven wide cobbled bridges spanning all three river branches.
inline const std::array<BridgeSpan, 7> bridges{{
    {29.5, 47.0, 40.5, 45.0, 2.50},     // Alderford Bridge (Sunbrook main west crossing)
    {16.0, 32.0, 25.0, 23.0, 2.40},     // Meregate Bridge (upper Alder River)
    {23.5, 68.0, 34.5, 72.0, 2.35},     // Southmarch Bridge (lower Alder River)
    {19.5, -18.5, 28.5, -9.5, 2.50},    // King's Crossing (lower Mistfall Stream)
    {31.8, -36.5, 42.2, -31.5, 2.40},   // Mistwood Bridge (upper Mistfall Stream)
    {-47.5, 11.5, -44.5, 22.5, 2.45},   // Westwatch Bridge (Ashen Brook east)
    {-71.5, 18.0, -68.5, 29.0, 2.35},   // Ironford Bridge (Ashen Brook west)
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
  double best = 1e30;
  for (const auto& branch : rivers) {
    best = std::min(best, segmentDistanceSquared(dx, dy, branch));
  }
  const double wobble = std::sin(dx * 0.22 - dy * 0.19) * 0.26;
  return std::sqrt(best) - (2.05 + wobble);
}

inline double waterSignedDistance(double dx, double dy) {
  if (onIslet(dx, dy)) return 1.5;
  double best = riverSignedDistance(dx, dy);
  for (const auto& lake : lakes) {
    const double d = ovalDistance(dx, dy, lake) * std::min(lake.rx, lake.ry);
    best = std::min(best, d);
  }
  return best;
}

// Cozy Sunbrook village well-square, central crossroads waystone, and ancient summit shrines.
inline bool inCobblePlaza(double dx, double dy) {
  if (std::hypot((dx - StartDX) / 3.9, (dy - StartDY) / 3.3) <= 1.0) return true;  // Sunbrook square
  if (std::hypot((dx + 4.0) / 2.6, (dy + 20.0) / 2.2) <= 1.0) return true;         // Central crossroads
  if (std::hypot((dx + 2.0) / 2.8, (dy + 82.0) / 2.2) <= 1.0) return true;         // Skycrown L3 shrine
  if (std::hypot((dx + 5.0) / 2.2, (dy - 44.0) / 1.8) <= 1.0) return true;         // Goldenspire L2 shrine
  if (std::hypot((dx + 6.0) / 1.6, (dy - 6.0) / 1.2) <= 1.0) return true;          // Emerald Mere islet
  return false;
}

// Organic winding dirt road network linking Sunbrook to every crossing, terrace, and camp.
inline const std::vector<Stroke> roads{
    // Alderford Road: Sunbrook west -> Alderford Bridge -> south of Goldenspire -> Thornhollow Camp (SW)
    {{64.8, 48.5}, {52, 48.5}, {40.5, 45.0}, {29.5, 47.0}, {20, 49}, {12, 54},
     {-4, 58}, {-24, 60}, {-42, 60}, {-56, 56}, {-64, 52}},
    // Goldenspire east ramp spur
    {{12, 54}, {8, 46}, {5, 44}},
    // Eastvale Trail: Sunbrook north -> Suncrest Knoll -> Mistwood Bridge -> Skycrown Mesa South Ramp
    {{68.5, 45.2}, {68.5, 34}, {66, 26}, {60, 14}, {57, -2}, {52, -18}, {42.2, -31.5},
     {31.8, -36.5}, {20, -44}, {10, -54}, {0, -64}, {-2, -74}},
    // Emerald Causeway: forks NW off Eastvale -> King's Crossing -> Central Crossroads -> Ashen Gate -> Dreadspire
    {{68.0, 35.0}, {56, 30}, {44, 24}, {32, 16}, {29, 2}, {28.5, -9.5}, {19.5, -18.5},
     {8, -22}, {-4, -20}, {-16, -32}, {-24, -39}, {-34, -44}, {-43, -46}, {-53, -47}},
    // Suncrest Knoll south ramp spur
    {{66, 26}, {74, 24}, {75, 21}},
    // Hollowpine Track: Eastvale -> Hollowpine Camp (NE) -> north around Mistmere -> Skycrown
    {{52, -18}, {62, -26}, {68, -36}, {68.5, -47.0}},
    {{68.5, -47.0}, {65, -58}, {54, -74}, {36, -78}, {18, -74}, {6, -68}, {0, -64}},
    // Central-North Road: Central Crossroads -> Skycrown Mesa
    {{-4, -20}, {-5, -36}, {-4, -52}, {-2, -64}},
    // Central-West Highway: Central Crossroads -> Westwatch Bridge -> SW meadowlands
    {{-4, -20}, {-18, -14}, {-28, -4}, {-34, 4}, {-47.5, 11.5}, {-44.5, 22.5},
     {-46, 36}, {-44, 50}, {-42, 60}},
    // Heartwood Rise east ramp spur
    {{-28, -4}, {-34, -9}, {-37, -11}},
    // Westmarch Flank: Thornhollow -> Ironford Bridge -> Ironcrag pass -> Dreadspire South Ramp
    {{-64, 52}, {-68, 40}, {-68.5, 29.0}, {-71.5, 18.0}, {-74, 6}, {-77, -8},
     {-74, -22}, {-69, -32}},
    // Meregate Trail: Emerald Causeway -> Meregate Bridge -> north of Goldenspire -> Westwatch
    {{32, 16}, {25.0, 23.0}, {16.0, 32.0}, {4, 34}, {-14, 30}, {-30, 28}, {-44.5, 22.5}},
    // Southmarch Loop: Sunbrook south -> Southmarch Bridge -> Sunken Tarn north bank
    {{68.5, 51.8}, {67.0, 57.5}, {56, 66}, {44, 72}, {34.5, 72.0}, {23.5, 68.0},
     {8, 66}, {-12, 66}, {-24, 60}},
    // Willowpond lane: short rustic track from Sunbrook south road toward Willowpond & starter gold
    {{67.8, 55.2}, {72.5, 56.5}, {75.0, 57.5}},
    // Mistmere fishing trail
    {{31.8, -36.5}, {36, -48}, {37.5, -55.0}},
};

// Narrower unpaved garden lanes tying Sunbrook's cottages, windmill, and tent to the square.
inline const std::vector<Stroke> villageLanes{
    {{64.5, 48.0}, {64.5, 45.2}},
    {{59.5, 48.0}, {59.5, 46.2}},
    {{63.5, 49.0}, {63.5, 51.6}},
    {{71.6, 46.8}, {73.4, 45.2}},
    {{71.6, 50.4}, {73.6, 51.6}},
};

inline double roadDistance(double dx, double dy) {
  double best = 1e30;
  for (const auto& route : roads) best = std::min(best, segmentDistanceSquared(dx, dy, route));
  double d = std::sqrt(best) - 1.18;
  for (const auto& lane : villageLanes) {
    d = std::min(d, std::sqrt(segmentDistanceSquared(dx, dy, lane)) - 0.62);
  }
  return d;
}

// Sunlit meadow clearings (smoothly stitched onto Grass via the 3x3 patch atlas).
inline const std::array<Oval, 15> meadowGlades{{
    {StartDX, StartDY, 22, 17},  // Sunbrook Cove (starting village)
    {75, 16, 11, 8},             // Suncrest Knoll summit & apron
    {45, 0, 10, 8},              // Briarhill meadow
    {52, 66, 12, 9},             // Southmarch pastures
    {-5, 44, 14, 9},             // Goldenspire highland meadow
    {18, 48, 10, 8},             // Alderford west glade
    {-26, 44, 12, 9},            // Amberwood central clearing
    {-45, 72, 10, 7},            // Amberwood Bluff lawn
    {-4, -20, 14, 10},           // Central Crossroads glade
    {16, -34, 11, 8},            // Mistwood west meadow
    {62, -10, 12, 9},            // Eastvale highland glade
    {82, -21, 10, 7},            // Eastpine meadow
    {-2, -82, 14, 9},            // Skycrown alpine meadow
    {-45, -11, 10, 7},           // Heartwood Rise meadow
    {-94, -5, 10, 7},            // Ironcrag meadow
}};

inline bool isMeadow(double dx, double dy) {
  for (const auto& g : meadowGlades) {
    const double n = (smoothValueNoise(dx * 0.14, dy * 0.14, 17u) - 0.5) * 0.26;
    if (ovalDistance(dx, dy, g) + n <= 0.0) return true;
  }
  const double base = smoothValueNoise(dx * 0.08, dy * 0.08, 31u) * 0.65 +
                      smoothValueNoise(dx * 0.19, dy * 0.19, 73u) * 0.35;
  return base > 0.63;
}

// Corrupted Dreadlands blanketing Dreadspire Citadel (NW) and the three outlying camps.
inline const std::array<Oval, 6> corruptedZones{{
    {-71, -49, 25.5, 20.5},  // Dreadspire Citadel heart (NW)
    {-54, -44, 12.5, 10.5},  // Dreadspire eastern blight tendril
    {-72, -32, 11.5, 9.5},   // Dreadspire southern blight tendril
    {-30, -46, 11.5, 9.0},   // Ashen Gate Outpost (NW-central)
    {-65, 50, 12.5, 9.5},    // Thornhollow Camp (far SW)
    {70, -48, 11.5, 9.0},    // Hollowpine Camp (far NE)
}};

inline bool isCorrupted(double dx, double dy) {
  for (const auto& z : corruptedZones) {
    const double n = (smoothValueNoise(dx * 0.16, dy * 0.16, 97u) - 0.5) * 0.30;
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
      // 1. Suncrest Knoll (SE-E): friendly L1 -> L2 bluff just north of Sunbrook
      {66, 10, {
          "....111111111111....",
          "..1111111111111111..",
          ".111111122221111111.",
          ".111111222222111111.",
          "a11111b222222111111.",
          "a11111b222222111111.",
          ".111111222222111111.",
          ".111111122221111111.",
          "..1111111111111111..",
          "...11111111111111...",
          ".....111aaa1111.....",
      }},
      // 2. Briarhill (E-Central): rolling L1 meadow ridge beside Emerald Causeway
      {38, -6, {
          "...1111111111...",
          ".11111111111111.",
          ".11111111111111.",
          ".11111111111111a",
          "a11111111111111a",
          "a11111111111111.",
          ".11111111111111.",
          "..111111111111..",
          "....111aa111....",
      }},
      // 3. Goldenspire Terraces (S-Central): stepped L1 -> L2 highland rich in stone & gold
      {-16, 38, {
          ".....11111aaa11111....",
          "...1111111111111111...",
          "..111111222222111111..",
          ".11111122222222111111.",
          ".11111122222222b11111.",
          ".11111122222222b11111a",
          ".11111122222222111111a",
          ".11111122222222111111.",
          "..111111222222111111..",
          "...1111111111111111...",
          ".....111111111111.....",
      }},
      // 4. Amberwood Bluff (Deep South): rugged L1 overlook west of Sunken Tarn
      {-54, 68, {
          "....1111aa1111....",
          "..11111111111111..",
          ".1111111111111111.",
          ".1111111111111111.",
          ".1111111111111111a",
          ".1111111111111111a",
          "..11111111111111..",
          "....1111111111....",
      }},
      // 5. Skycrown Mesa (North-Central): grand 3-tier royal plateau (L1 -> L2 -> L3)
      {-17, -91, {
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
          ".....1111111111aaa1111111.....",
      }},
      // 6. Eastpine Ridge (Far NE): stepped L1 -> L2 highland south of Hollowpine Camp
      {74, -26, {
          "....1111111111....",
          "..11111111111111..",
          ".1111122222111111.",
          ".1111b22222211111.",
          "a1111b22222211111.",
          "a1111122222211111.",
          ".1111122222111111.",
          "..11111111111111..",
          "....1111aa1111....",
      }},
      // 7. Heartwood Rise (Central-West): tactical L1 -> L2 bluff west of Emerald Mere
      {-54, -16, {
          "....1111111111....",
          "..11111111111111..",
          ".1111122222111111.",
          ".11111222222b1111.",
          ".11111222222b1111a",
          ".1111122222211111a",
          ".1111122222111111.",
          "..11111111111111..",
          "....1111aa1111....",
      }},
      // 8. Ironcrag Mesa (Far West): rugged L1 flanking terrace north of Westmire Pond
      {-102, -10, {
          "...11111111111...",
          ".111111111111111.",
          ".111111111111111.",
          ".111111111111111a",
          ".111111111111111a",
          ".111111111111111.",
          ".111111111111111.",
          "..1111111111111..",
          "....1111aa111....",
      }},
      // 9. Dreadspire Citadel (Northwest): commanding 2-tier corrupted enemy stronghold.
      //    Stronghold at (-71.5, -50.5) crowns L2; Huts at (-59, -54), (-81, -42) and
      //    Towers at (-59, -40), (-74, -37) guard the L1 outer bailey.
      {-90, -64, {
          ".......111111111111111111111111.......",
          ".....1111111111111111111111111111.....",
          "...11111111111111111111111111111111...",
          "..1111111111111111111111111111111111..",
          ".111111111111111111111111111111111111.",
          ".111111111111111111111111111111111111.",
          ".111111111111111111111111111111111111.",
          ".111111111111111111111111111111111111.",
          ".111111111111122222222221111111111111.",
          ".111111111111222222222222111111111111.",
          ".111111111112222222222222211111111111.",
          ".111111111112222222222222211111111111.",
          ".111111111112222222222222211111111111.",
          ".111111111112222222222222211111111111.",
          ".1111111111122222222222222b1111111111.",
          ".1111111111122222222222222b1111111111.",
          ".1111111111122222222222222b1111111111a",
          ".111111111112222222222222211111111111a",
          ".111111111112222222222222211111111111a",
          ".111111111112222222222222211111111111.",
          ".111111111111222222222222111111111111.",
          ".11111111111112222bbb2221111111111111.",
          ".111111111111111111111111111111111111.",
          ".111111111111111111111111111111111111.",
          ".111111111111111111111111111111111111.",
          ".111111111111111111111111111111111111.",
          ".111111111111111111111111111111111111.",
          ".111111111111111111111111111111111111.",
          "..1111111111111111111111111111111111..",
          "...11111111111111111111111111111111...",
          ".....111111111111111aaa1111111111.....",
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

    // --- 1. Sunbrook Village Lantern Braziers, Bridgehead Braziers & Mistmere Jetty ---
    for (auto [x, y] : std::initializer_list<Point>{
             // Humble Sunbrook square & flanking lane entrances
             {66.2, 50.6}, {70.8, 50.6}, {66.2, 46.2}, {70.8, 46.2},
             {56.2, 46.4}, {56.2, 50.6}, {66.6, 42.6}, {70.4, 42.6},
             // Alderford Bridge
             {29.0, 44.2}, {30.0, 49.8}, {40.0, 42.2}, {41.0, 47.8},
             // Meregate Bridge
             {14.0, 30.0}, {18.0, 34.0}, {23.0, 21.0}, {27.0, 25.0},
             // Southmarch Bridge
             {24.5, 65.5}, {22.5, 70.5}, {35.5, 69.5}, {33.5, 74.5},
             // King's Crossing
             {17.5, -16.5}, {21.5, -20.5}, {26.5, -7.5}, {30.5, -11.5},
             // Mistwood Bridge
             {30.5, -34.0}, {33.0, -39.0}, {41.0, -29.0}, {43.5, -34.0},
             // Westwatch Bridge
             {-50.2, 12.2}, {-44.8, 10.8}, {-47.2, 23.2}, {-41.8, 21.8},
             // Ironford Bridge
             {-74.0, 18.8}, {-69.0, 17.2}, {-71.0, 29.8}, {-66.0, 28.2},
             // Mistmere Fishing Jetty
             {37.5, -55.2},
         }) {
      add(PropKind::Brazier, x, y);
    }

    // --- 2. Sunbrook Village Well ---
    add(PropKind::StoneWell, 65.8, 50.1);

    // --- 3. Timber Bridge Railings / Posts along all 7 River Crossings + Mistmere Jetty ---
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
    for (auto [x, y] : std::initializer_list<Point>{
             {38.0, -57.6}, {39.4, -58.2}, {37.6, -59.0}, {39.0, -59.6},
         }) {
      add(PropKind::BridgePost, x, y);
    }

    // --- 4. Rustic Wooden Fences around Sunbrook's Cottage Gardens & Wheat Plot ---
    for (auto [x, y] : std::initializer_list<Point>{
             // Windmill wheat plot border
             {76.8, 49.6}, {77.8, 49.6}, {78.8, 49.6}, {79.8, 49.6},
             {76.8, 54.4}, {77.8, 54.4}, {78.8, 54.4}, {79.8, 54.4},
             // Cottage 1 & 2 tiny garden rails
             {62.8, 42.6}, {63.8, 42.6}, {64.8, 42.6},
             {61.8, 54.6}, {62.8, 54.6}, {63.8, 54.6},
             // Cottage 3 north garden rail
             {73.0, 42.6}, {74.0, 42.6}, {75.0, 42.6},
             // Watch-tent sparring rail
             {58.0, 43.2}, {59.0, 43.2},
         }) {
      add(PropKind::Fence, x, y);
    }

    // --- 5. Golden Wheat Beds beside Sunbrook's Windmill ---
    for (auto [x, y] : std::initializer_list<Point>{
             {77.4, 51.0}, {79.2, 51.0}, {81.0, 51.0},
             {77.4, 52.8}, {79.2, 52.8}, {81.0, 52.8},
         }) {
      add(PropKind::WheatBed, x, y);
    }

    // --- 6. Rustic Handcarts in Sunbrook & Along Crossroads / Fishing Camp ---
    for (auto [x, y] : std::initializer_list<Point>{
             {66.0, 47.0}, {73.2, 53.8}, {43.0, 43.2}, {36.8, -55.0}, {-1.8, -18.2},
         }) {
      add(PropKind::Handcart, x, y);
    }

    // --- 7. Ancient Standing Stones on Skycrown (L3), Goldenspire (L2), Crossroads & Islet ---
    for (auto [x, y] : std::initializer_list<Point>{
             {-4.5, -83.5}, {0.5, -83.5}, {-4.5, -80.5}, {0.5, -80.5}, {-2.0, -84.6},
             {-7.2, 42.6},  {-2.8, 42.6}, {-7.2, 45.4},  {-2.8, 45.4},
             {-4.0, -20.0},
             {-7.4, 5.2},   {-4.6, 5.2},  {-6.0, 7.2},
             {74.5, 14.2},  {77.5, 14.2},
         }) {
      add(PropKind::StandingStone, x, y);
    }

    // --- 8. Dread Horde War-Braziers & Dark Banners around Enemy Camps ---
    for (auto [x, y] : std::initializer_list<Point>{
             // Dreadspire Citadel (NW) L2 stronghold & ramps
             {-74.5, -47.0}, {-68.5, -47.0}, {-74.5, -53.5}, {-68.5, -53.5},
             {-63.5, -51.5}, {-63.5, -46.5}, {-74.0, -41.8}, {-68.0, -41.8},
             {-51.8, -49.2}, {-51.8, -44.8}, {-71.8, -32.2}, {-66.2, -32.2},
             // Ashen Gate Outpost (NW-Central)
             {-35.0, -47.0}, {-29.0, -49.5}, {-22.8, -42.0},
             // Thornhollow Camp (SW)
             {-71.0, 53.0}, {-64.8, 54.2}, {-58.8, 46.2},
             // Hollowpine Camp (NE)
             {69.0, -51.2}, {75.0, -49.0}, {63.8, -43.2},
         }) {
      add(PropKind::WarBrazier, x, y);
    }
    for (auto [x, y] : std::initializer_list<Point>{
             {-75.5, -49.5}, {-67.5, -49.5}, {-54.2, -49.0}, {-54.2, -45.0},
             {-71.5, -34.2}, {-66.5, -34.2}, {-33.5, -45.2}, {-69.5, 50.0}, {73.5, -52.2},
         }) {
      add(PropKind::DarkBanner, x, y);
    }

    // --- 9. Procedural Waterfront Reeds & Floating Lily Pads (exact water-aligned) ---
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
        } else if (wd < -0.9 && wd > -3.6 && (h % 11u == 0u)) {
          add(PropKind::LilyPad, dx, dy, static_cast<int>((h >> 3) & 3u));
        }
      }
    }

    // --- 10. Sunlit Wildflower Clusters dotting Meadow Glades & Village Margins ---
    for (int ty = 8; ty < Height - 8; ty += 3) {
      for (int tx = 8; tx < Width - 8; tx += 3) {
        if (outsideValley(tx, ty)) continue;
        const double dx = tx - CenterX + 0.5, dy = ty - CenterY + 0.5;
        if (isCorrupted(dx, dy) || inCobblePlaza(dx, dy) || onBridge(dx, dy)) continue;
        if (std::hypot((dx - StartDX) / 9.8, (dy - StartDY) / 7.5) < 1.0) continue;
        if (waterSignedDistance(dx, dy) < 1.8 || roadDistance(dx, dy) < 1.3) continue;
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
