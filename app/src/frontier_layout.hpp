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

// Starting settlement (Oakhaven Hamlet) tucked into a sunlit valley clearing in the southeast.
constexpr double VillageDx = 60.0;
constexpr double VillageDy = 48.0;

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

// Organic mountain-ringed valley boundary for the expanded 256 x 224 frontier.
inline bool outsideValley(int x, int y) {
  if (x < 3 || y < 3 || x >= Width - 3 || y >= Height - 3) return true;
  const double dx = x - CenterX, dy = y - CenterY;
  const double nx = dx / 119.5, ny = dy / 103.5;
  const double angle = std::atan2(ny, nx);
  const double rim = 1.0 + 0.030 * std::sin(angle * 4.0 + 0.7) +
                     0.022 * std::cos(angle * 7.0 - 1.1) +
                     0.012 * std::sin(angle * 11.0 + 0.3);
  return std::hypot(nx, ny) > rim;
}

// Moonwater River descending from Northspring Tarn through Heartland Lake down to Reedmere Pond.
inline const Stroke mainRiver{
    {-32, -64}, {-26, -52}, {-20, -38}, {-13, -22}, {-6, -4},
    {4, 8},     {2, 22},    {-8, 34},   {-26, 40},  {-44, 46},
    {-60, 52},  {-72, 57}};

// Whispering Brook branching east from Heartland Lake past the north flank of Oakhaven Valley.
inline const Stroke eastBrook{
    {4, 8},    {18, 12},  {34, 16},  {48, 20},  {62, 18},
    {74, 15},  {84, 14},  {98, 16}};

// Westfen Stream spilling southeast from Westfen Lagoon toward Heartland Lake.
inline const Stroke westStream{
    {-52, -26}, {-38, -20}, {-24, -12}, {-10, -4}};

// Six scenic lakes and highland tarns across the valley.
inline const std::array<Oval, 7> lakes{{
    {-6, -3, 13.5, 9.2},    // Heartland Lake (West main basin)
    {6, 4, 9.5, 6.8},       // Heartland Lake (East bay)
    {-33, -64, 8.8, 5.2},   // Northspring Tarn (alpine headwaters, west of Crownpeak Mesa)
    {84, 14, 10.5, 6.4},    // Amberpool Tarn (East fishing cove)
    {-72, 58, 9.2, 5.8},    // Reedmere Pond (Southwest lily pond)
    {-52, -26, 10.0, 6.8},  // Westfen Lagoon (NW moat lake)
    {36, 70, 7.6, 4.8},     // Southmere Pool (quiet pond SW of Oakhaven)
}};

// Scenic sanctuary islet resting inside Heartland Lake.
inline bool heartlandIslet(double dx, double dy) {
  return std::hypot((dx + 5.5) / 3.2, (dy + 3.0) / 2.4) <= 1.0;
}

// Five wide cobbled stone bridges tying together every quadrant of the valley.
inline const std::array<BridgeSpan, 5> bridges{{
    {55.0, 14.2, 57.5, 23.2, 2.45},     // Oakhaven North Bridge (over Whispering Brook)
    {26.0, 10.0, 29.0, 19.6, 2.40},     // Meadowbrook Bridge (West road from Oakhaven)
    {-4.2, 20.4, 7.2, 24.4, 2.55},      // Heartland South Bridge (spans Moonwater River)
    {-25.8, -36.5, -14.2, -40.5, 2.40}, // Northspring Bridge (spans upper Moonwater River)
    {-40.5, -24.5, -35.5, -16.0, 2.45}  // Westfen Crossing (approach to Blackmire)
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
  const double wobble = std::sin(dx * 0.22 + dy * 0.19) * 0.24;
  double d = std::sqrt(segmentDistanceSquared(dx, dy, mainRiver)) - (2.15 + wobble);
  d = std::min(d, std::sqrt(segmentDistanceSquared(dx, dy, eastBrook)) - (1.85 + wobble * 0.8));
  d = std::min(d, std::sqrt(segmentDistanceSquared(dx, dy, westStream)) - (1.85 + wobble * 0.7));
  return d;
}

inline double waterSignedDistance(double dx, double dy) {
  if (heartlandIslet(dx, dy)) return 1.8;
  double best = riverSignedDistance(dx, dy);
  for (const auto& lake : lakes) {
    const double d = ovalDistance(dx, dy, lake) * std::min(lake.rx, lake.ry);
    best = std::min(best, d);
  }
  return best;
}

// Cozy village cobble square in Oakhaven + ancient hilltop stone shrines.
inline bool inCobblePlaza(double dx, double dy) {
  // Small rustic village well-square directly south of the Village Hall.
  if (std::hypot((dx - VillageDx) / 3.8, (dy - (VillageDy + 1.5)) / 3.2) <= 1.0) return true;
  // Ancient summit shrines atop Crownpeak Mesa (L3) and Southhaven Bluff (L1).
  if (std::hypot((dx + 2.0) / 2.6, (dy + 70.0) / 2.1) <= 1.0) return true;
  if (std::hypot((dx - 6.0) / 2.5, (dy - 68.0) / 2.0) <= 1.0) return true;
  // Stone ring on Heartland Islet.
  if (std::hypot((dx + 5.5) / 1.4, (dy + 3.0) / 1.2) <= 1.0) return true;
  return false;
}

// Organic winding dirt road network linking Oakhaven to every region, ramp, and stronghold.
inline const std::vector<Stroke> roads{
    // Oakhaven North Road -> Oakhaven North Bridge -> Ironridge Pass -> Ashen Watch (NE)
    {{60, 46}, {59, 36}, {57.5, 23.2}, {55.0, 14.2}, {50, 2}, {44, -14}, {48, -32}, {54, -46}, {58, -54}},
    // Spur from Ironridge Pass eastward to Amberpool Fishing Jetty
    {{52, 6}, {65, 8}, {76, 10}},
    // Oakhaven West Road -> Meadowbrook Bridge -> Heartland South Bridge -> Westvale
    {{58, 48}, {46, 44}, {36, 34}, {30, 24}, {29.0, 19.6}, {26.0, 10.0}, {16, 18}, {7.2, 24.4}, {-4.2, 20.4}},
    // Southern King's Trail -> Southhaven Bluff & Mirefang Camp (SW)
    {{48, 48}, {36, 54}, {20, 56}, {8, 56}, {6, 63}},
    {{8, 56}, {-14, 54}, {-34, 50}, {-54, 48}, {-65, 43}, {-71, 41}},
    // Heartland South Bridge -> Western Valley Road -> Mosswood Rise & Blightcairn Outpost (W)
    {{-4.2, 20.4}, {-16, 22}, {-28, 18}, {-32, 8}, {-38, -2}, {-54, -6}, {-70, -6}, {-78, -5}},
    // Western Valley Road -> Westfen Crossing -> Blackmire Citadel South Ramp (NW)
    {{-32, 8}, {-30, -4}, {-35.5, -16.0}, {-40.5, -24.5}, {-48, -34}, {-62, -36}, {-70, -37}},
    // Alternate approach from Northspring Bridge -> Blackmire East Approach
    {{-25.8, -36.5}, {-38, -42}, {-48, -48}, {-54, -50}},
    // Northern Trade Road -> Northspring Bridge -> Crownpeak Mesa (L3) & NE Trail
    {{-14.2, -40.5}, {-8, -48}, {-6, -56}, {-3, -62}, {-2, -66}},
    // Northern Ridge Road linking Crownpeak approach to Ashen Watch (NE)
    {{8, -58}, {24, -56}, {40, -56}, {54, -54}},
    // Dawnspire Plateau spur connecting Ironridge Pass & Crownpeak approach
    {{44, -14}, {36, -24}, {30, -28}, {24, -38}, {24, -56}},
};

// Cozy narrower dirt lanes inside Oakhaven Hamlet linking the cottages, hall, and windmill.
inline const std::vector<Stroke> townLanes{
    {{54, 45.5}, {60, 48}, {67, 47.5}},
    {{60, 48}, {53.5, 53}},
    {{60, 48}, {64, 55.5}},
};

inline double roadDistance(double dx, double dy) {
  double best = 1e30;
  for (const auto& route : roads) best = std::min(best, segmentDistanceSquared(dx, dy, route));
  double d = std::sqrt(best) - 1.18;
  for (const auto& lane : townLanes) {
    d = std::min(d, std::sqrt(segmentDistanceSquared(dx, dy, lane)) - 0.65);
  }
  return d;
}

// Sunlit meadow clearings stitched organically onto the base grass.
inline const std::array<Oval, 13> meadowGlades{{
    {VillageDx, VillageDy, 20, 17},  // Oakhaven Hamlet sunlit clearing
    {82, 42, 10, 8},                 // Oakhaven Overlook hilltop meadow
    {22, 48, 15, 11},                // Southmeadow pastures
    {6, 68, 11, 8},                  // Southhaven Bluff sanctuary meadow
    {30, 30, 12, 9},                 // Meadowbrook glade
    {60, -14, 13, 10},               // Ironridge sunlit plateau
    {28, -34, 13, 10},               // Dawnspire alpine clearing
    {-2, -70, 14, 10},               // Crownpeak Mesa royal summit meadow
    {-32, 4, 13, 10},                // Westvale crossroads glade
    {-44, 18, 11, 9},                // Mosswood Rise clearing
    {74, 4, 10, 8},                  // Amberpool cove meadow
    {-28, -50, 11, 8},               // Northspring vale
    {-48, 52, 10, 8},                // Reedmere north shore glade
}};

inline bool isMeadow(double dx, double dy) {
  for (const auto& g : meadowGlades) {
    const double n = (smoothValueNoise(dx * 0.13, dy * 0.13, 19u) - 0.5) * 0.28;
    if (ovalDistance(dx, dy, g) + n <= 0.0) return true;
  }
  const double base = smoothValueNoise(dx * 0.075, dy * 0.075, 41u) * 0.65 +
                      smoothValueNoise(dx * 0.18, dy * 0.18, 83u) * 0.35;
  return base > 0.63;
}

// Corrupted Dreadlands creeping outward around Blackmire Citadel and the three enemy outposts.
inline const std::array<Oval, 6> corruptedZones{{
    {-74, -52, 26.0, 22.0},  // Blackmire Citadel heart (NW)
    {-60, -38, 13.5, 11.0},  // Blackmire Eastern blight tendril
    {-84, -36, 13.0, 10.5},  // Blackmire Southern blight tendril
    {58, -56, 13.5, 10.5},   // Ashen Watch (NE)
    {-72, 42, 12.5, 10.0},   // Mirefang Camp (SW)
    {-78, -6, 12.0, 9.5},    // Blightcairn Outpost (W)
}};

inline bool isCorrupted(double dx, double dy) {
  for (const auto& z : corruptedZones) {
    const double n = (smoothValueNoise(dx * 0.15, dy * 0.15, 107u) - 0.5) * 0.32;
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
      // 1. Oakhaven Overlook (SE): Low L1 scenic bluff east of the starting village.
      {76, 32, {
          "....111111111...",
          "..111111111111..",
          ".11111111111111.",
          "a11111111111111.",
          "a11111111111111.",
          ".11111111111111.",
          "..111111111111..",
          "....111aa1111...",
      }},
      // 2. Southhaven Bluff (S): Pastoral L1 sanctuary terrace with ancient shrine & standing stones.
      {-3, 62, {
          "....1111aaa11111..",
          "..111111111111111.",
          ".1111111111111111.",
          ".1111111111111111.",
          ".1111111111111111.",
          ".1111111111111111.",
          "..11111111111111..",
          "....11111111111...",
      }},
      // 3. Mosswood Rise (SW-Central): Broad L1 wooded terrace with stone outcrops.
      {-52, 12, {
          "....1111111111....",
          "..11111111111111..",
          ".1111111111111111.",
          ".1111111111111111a",
          ".1111111111111111a",
          ".1111111111111111.",
          "..11111111111111..",
          "....1111aa11111...",
      }},
      // 4. Ironridge Bastion (East-Central): Stepped L1 -> beveled L2 quarry mesa north of Oakhaven.
      {51, -21, {
          "....111111111111....",
          "..1111111111111111..",
          ".111111222222111111.",
          ".111112222222211111.",
          "a11111b222222211111.",
          "a11111b222222211111.",
          ".111112222222211111.",
          ".111111222222111111.",
          "..1111111111111111..",
          "....1111aa111111....",
      }},
      // 5. Dawnspire Plateau (NE-Central): L1 terrace with beveled L2 golden crest overlooking Heartland Lake.
      {19, -41, {
          "....111111111111....",
          "..1111111111111111..",
          ".111111122222111111.",
          ".111111222222211111.",
          ".11111b222222211111.",
          "a11111b222222211111.",
          "a111111222222211111.",
          ".111111122222111111.",
          "..1111111111111111..",
          "....11111aa11111....",
      }},
      // 6. Crownpeak Mesa (Far North): Grand 3-tier royal plateau (L1 -> L2 -> L3!) crowning the map.
      {-17, -79, {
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
      // 7. Blackmire Citadel (NW): Towering 2-tier corrupted enemy acropolis!
      //    Stronghold at (-74, -52) sits on L2; Huts at (-86, -42), (-62, -62) &
      //    Towers at (-66, -40), (-80, -37) command the L1 rampart shelves!
      {-94, -68, {
          "......11111111111111111111111111......",
          "....111111111111111111111111111111....",
          "..1111111111111111111111111111111111..",
          ".111111111111111111111111111111111111.",
          ".111111111111111111111111111111111111.",
          ".111111111111111111111111111111111111.",
          ".111111111111111122222222221111111111.",
          ".111111111111111222222222222111111111.",
          ".111111111111112222222222222211111111.",
          ".111111111111112222222222222211111111.",
          ".111111111111112222222222222211111111.",
          ".111111111111112222222222222211111111.",
          ".1111111111111122222222222222b1111111.",
          ".1111111111111122222222222222b1111111.",
          ".1111111111111122222222222222b1111111.",
          ".111111111111112222222222222211111111.",
          ".111111111111111222222222222111111111.",
          ".1111111111111111222bbb22221111111111.",
          ".11111111111111111111111111111111111a.",
          ".11111111111111111111111111111111111a.",
          ".11111111111111111111111111111111111a.",
          ".111111111111111111111111111111111111.",
          ".111111111111111111111111111111111111.",
          ".111111111111111111111111111111111111.",
          ".111111111111111111111111111111111111.",
          ".111111111111111111111111111111111111.",
          ".111111111111111111111111111111111111.",
          ".11111111111111111111111111111111111..",
          "..111111111111111111111111111111111...",
          "...1111111111111111111111111111111....",
          ".....1111111111111111111aaa111111.....",
          "........111111111111111.....111.......",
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

    // --- 1. Oakhaven Village Lanterns & Bridgehead Braziers ---
    for (auto [x, y] : std::initializer_list<Point>{
             // Village square around the Hall
             {57.6, 46.8}, {62.4, 46.8}, {57.6, 50.8}, {62.4, 50.8},
             // Crossroads lanterns leaving the village
             {57.5, 41.0}, {62.5, 41.0}, {49.5, 46.0}, {49.5, 50.0},
             // Oakhaven North Bridge
             {52.2, 14.5}, {57.8, 14.5}, {54.8, 23.0}, {60.4, 23.0},
             // Meadowbrook Bridge
             {23.2, 10.4}, {28.8, 10.4}, {26.2, 19.2}, {31.8, 19.2},
             // Heartland South Bridge
             {-5.2, 17.6}, {-3.2, 23.4}, {6.2, 21.6},  {8.2, 27.2},
             // Northspring Bridge
             {-27.0, -33.8}, {-25.0, -39.4}, {-15.0, -37.6}, {-13.0, -43.2},
             // Westfen Crossing
             {-42.0, -29.4}, {-37.8, -27.0}, {-37.5, -13.5}, {-33.0, -13.5},
             // Amberpool Fishing Pier
             {73.8, 10.6},
         }) {
      add(PropKind::Brazier, x, y);
    }

    // --- 2. Village Stone Wells ---
    for (auto [x, y] : std::initializer_list<Point>{
             {56.5, 49.5}, {69.0, 50.5},
         }) {
      add(PropKind::StoneWell, x, y);
    }

    // --- 3. Timber Bridge Railings / Posts along all 5 Bridges + Amberpool Pier ---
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
    // Amberpool fishing pier posts
    for (auto [x, y] : std::initializer_list<Point>{
             {76.2, 11.8}, {77.6, 12.2}, {76.0, 13.4}, {77.4, 13.8},
         }) {
      add(PropKind::BridgePost, x, y);
    }

    // --- 4. Rustic Village & Farmstead Wooden Fences ---
    for (auto [x, y] : std::initializer_list<Point>{
             // Windmill farmstead fences (SE of village hall)
             {61.5, 58.6}, {62.6, 58.6}, {63.7, 58.6}, {64.8, 58.6}, {65.9, 58.6},
             {67.0, 58.6}, {68.1, 58.6}, {69.2, 58.6},
             {69.2, 54.4}, {69.2, 55.6}, {69.2, 56.8},
             // West cottage garden fence
             {50.8, 43.0}, {51.9, 43.0}, {50.8, 44.2}, {50.8, 45.4},
             // South orchard paddock fence
             {50.5, 55.5}, {51.6, 55.5}, {52.7, 55.5},
             // Outlying pasture fence near Southmeadow
             {24.0, 46.5}, {25.1, 46.5}, {26.2, 46.5}, {27.3, 46.5},
             {24.0, 52.0}, {25.1, 52.0}, {26.2, 52.0},
         }) {
      add(PropKind::Fence, x, y);
    }

    // --- 5. Golden Wheat & Crop Beds around Oakhaven's Windmill & Southmeadow ---
    for (auto [x, y] : std::initializer_list<Point>{
             // Windmill fields
             {66.6, 55.2}, {68.0, 55.2}, {66.6, 57.0}, {68.0, 57.0},
             {62.4, 57.2}, {64.0, 57.2},
             {66.5, 51.4}, {68.0, 51.4},
             // Southmeadow homestead plots
             {24.6, 48.2}, {26.4, 48.2}, {28.2, 48.2},
             {24.6, 50.2}, {26.4, 50.2}, {28.2, 50.2},
         }) {
      add(PropKind::WheatBed, x, y);
    }

    // --- 6. Market & Farm Handcarts ---
    for (auto [x, y] : std::initializer_list<Point>{
             {63.4, 49.0}, {52.5, 48.2}, {61.5, 55.0}, {55.0, 26.5},
             {33.5, 29.0}, {73.5, 9.8},  {21.5, 52.0}, {-10.5, -42.5},
         }) {
      add(PropKind::Handcart, x, y);
    }

    // --- 7. Ancient Standing Stones on Crownpeak Mesa (L3), Southhaven Bluff (L1) & Heartland Islet ---
    for (auto [x, y] : std::initializer_list<Point>{
             {-4.5, -71.5}, {0.5, -71.5}, {-4.5, -68.5}, {0.5, -68.5}, {-2.0, -72.8},
             {3.5, 66.5},   {8.5, 66.5},  {3.5, 69.5},   {8.5, 69.5},  {6.0, 65.2},
             {-5.5, -3.5},
             {27.5, -33.5}, {31.5, -33.5},
         }) {
      add(PropKind::StandingStone, x, y);
    }

    // --- 8. Dread Horde War-Braziers & Dark Banners around Blackmire & Outposts ---
    for (auto [x, y] : std::initializer_list<Point>{
             // Blackmire Citadel L2 Stronghold & L1 ramparts
             {-77.0, -49.5}, {-71.0, -49.5}, {-77.0, -54.5}, {-71.0, -54.5},
             {-65.5, -55.0}, {-65.5, -51.5}, {-76.5, -45.5}, {-71.0, -45.5},
             {-57.5, -50.2}, {-57.5, -46.8}, {-72.5, -36.5}, {-67.5, -36.5},
             // Ashen Watch (NE)
             {54.5, -54.5},  {61.5, -54.5},  {48.5, -50.0},
             // Mirefang Camp (SW)
             {-74.5, 43.5},  {-69.5, 43.5},  {-62.5, 40.5},
             // Blightcairn Outpost (W)
             {-80.5, -4.5},  {-75.5, -4.5},
         }) {
      add(PropKind::WarBrazier, x, y);
    }
    for (auto [x, y] : std::initializer_list<Point>{
             {-78.2, -52.0}, {-69.8, -52.0}, {-59.2, -49.5}, {-59.2, -47.0},
             {-73.2, -37.2}, {-66.8, -37.2}, {60.5, -57.5},  {-74.5, 40.0}, {-80.5, -8.5},
         }) {
      add(PropKind::DarkBanner, x, y);
    }

    // --- 9. Procedural Waterfront Reeds & Floating Lily Pads (water-aligned) ---
    for (int ty = 6; ty < Height - 6; ty += 2) {
      for (int tx = 6; tx < Width - 6; tx += 2) {
        if (outsideValley(tx, ty)) continue;
        const double dx = tx - CenterX + 0.5, dy = ty - CenterY + 0.5;
        if (onBridge(dx, dy)) continue;
        const double wd = waterSignedDistance(dx, dy);
        const std::uint32_t h = coordHash(tx, ty, 431u);
        if (wd > 0.18 && wd < 1.35 && (h % 5u == 0u) && roadDistance(dx, dy) > 1.2) {
          add(PropKind::Reed, dx + (static_cast<int>((h >> 4) % 7u) - 3) * 0.12,
              dy + (static_cast<int>((h >> 8) % 7u) - 3) * 0.12, static_cast<int>(h & 3u));
        } else if (wd < -0.95 && wd > -3.6 && (h % 11u == 0u)) {
          add(PropKind::LilyPad, dx, dy, static_cast<int>((h >> 3) & 3u));
        }
      }
    }

    // --- 10. Sunlit Wildflower Clusters dotting Meadow Glades & Oakhaven ---
    for (int ty = 8; ty < Height - 8; ty += 3) {
      for (int tx = 8; tx < Width - 8; tx += 3) {
        if (outsideValley(tx, ty)) continue;
        const double dx = tx - CenterX + 0.5, dy = ty - CenterY + 0.5;
        if (isCorrupted(dx, dy) || inCobblePlaza(dx, dy) || onBridge(dx, dy)) continue;
        if (waterSignedDistance(dx, dy) < 1.8 || roadDistance(dx, dy) < 1.2) continue;
        if (!isMeadow(dx, dy)) continue;
        const std::uint32_t h = coordHash(tx, ty, 547u);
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
