#pragma once

// Emberwick Vale: the handcrafted campaign map behind the Test Level.
//
// The vale is a 288 x 224 mountain-ringed basin. The player's campaign opens in
// Emberwick, a small village in the south-east; the Dreadspire and its outlying
// war-camps hold the north and west across the Emberflow. Everything here is
// deterministic layout data shared by the engine (terrain, roads, hills) and the
// frontend (handcrafted prop set dressing). Offsets are in tiles from the centre.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <initializer_list>
#include <string>
#include <utility>
#include <vector>

namespace radiant::frontier {

constexpr int Width = 288;
constexpr int Height = 224;
constexpr int CenterX = Width / 2;
constexpr int CenterY = Height / 2;

// Keep (village hall) centre; the plaza and starting buildings cluster around it.
constexpr double VillageX = 86.5;
constexpr double VillageY = 61.5;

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

// Organic mountain-ringed valley boundary; the corners become sheer cliffs.
inline bool outsideValley(int x, int y) {
  if (x < 3 || y < 3 || x >= Width - 3 || y >= Height - 3) return true;
  const double dx = x - CenterX, dy = y - CenterY;
  const double nx = dx / 140.0, ny = dy / 106.0;
  const double angle = std::atan2(ny, nx);
  const double rim = 1.0 + 0.018 * std::sin(angle * 5.0 + 0.7) +
                     0.012 * std::cos(angle * 9.0 - 0.4) +
                     0.008 * std::sin(angle * 13.0 + 1.1);
  return std::hypot(nx, ny) > rim;
}

// The Emberflow runs from Silvermere in the north-west across the vale to the
// eastern rim, separating Emberwick's southern meadows from the horde's camps.
inline const Stroke river{
    {-84, -62}, {-76, -54}, {-68, -46}, {-60, -40}, {-52, -34}, {-44, -29},
    {-36, -24}, {-26, -18}, {-14, -12}, {-2, -7},   {10, -2},   {22, 3},
    {32, 8},    {42, 14},   {52, 21},   {60, 25},   {72, 29},   {86, 30},
    {98, 28},   {110, 30},  {122, 34},  {136, 36}};

inline const std::vector<Oval> lakes{
    {-96, -58, 10.5, 7.5},  // Silvermere (north-west basin, the Emberflow's source)
    {-87, -63, 6.5, 4.8},   // Silvermere East Bay
    {-100, -52, 6.0, 5.0},  // Silvermere West Cove
    {-38, 50, 10.0, 6.5},   // Mirror Tarn (south-west meadow lake)
    {99, 38, 6.0, 4.2},     // Eastwater Pond (north-east of Emberwick)
    {18, -80, 7.5, 4.8},    // North Tarn below Highcrown Tor
    {-112, 34, 6.5, 4.8},   // Westwood Pond
};

// Small grassy islet in Silvermere.
inline bool silvermereIslet(double dx, double dy) {
  return std::hypot((dx + 96.0) / 2.4, (dy + 57.5) / 1.9) <= 1.0;
}

// Cobbled bridges: Kingsbridge (Emberwick High Street), Ember Bridge (north-east
// road to Grimfen Barrow) and Westmere Bridge (west road to Thornwatch Ridge).
inline const std::vector<BridgeSpan> bridges{
    {64.0, 32.0, 57.0, 16.0, 2.8},
    {89.5, 38.5, 86.5, 21.5, 2.7},
    {-76.8, -47.5, -73.2, -59.5, 2.6},
};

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
    best = std::min(best, ovalDistance(dx, dy, lake) * std::min(lake.rx, lake.ry));
  }
  return best;
}

// The open ground reserved around Emberwick (kept clear of wild trees and used by
// the scatter pass as the village bounds).
inline bool inVillageClearing(double dx, double dy) {
  return std::hypot((dx - VillageX) / 27.0, (dy - VillageY) / 20.0) <= 1.0;
}

// Emberwick's cobbled market green and the short lanes to its six buildings.
inline bool inCobblePlaza(double dx, double dy) {
  if (std::hypot((dx - 86.0) / 10.5, (dy - 61.0) / 6.4) <= 1.0) return true;
  if (std::abs(dy - 58.0) <= 1.6 && dx >= 76.0 && dx <= 92.0) return true;
  if (std::abs(dx - 81.0) <= 1.6 && dy >= 55.0 && dy <= 68.0) return true;
  if (std::abs(dx - 92.0) <= 1.6 && dy >= 60.0 && dy <= 69.0) return true;
  if (std::abs(dy - 65.0) <= 1.5 && dx >= 76.0 && dx <= 95.0) return true;
  // Timber-and-cobble aprons around the hall, barracks, lumber yard, windmill
  // and the two cottages, so every footprint is clean cobbles.
  const std::vector<Oval> aprons{
      {86.5, 61.5, 3.8, 3.5}, {76.5, 56.0, 3.8, 3.1}, {95.0, 51.0, 3.1, 2.9},
      {96.0, 63.0, 3.1, 3.0}, {79.0, 67.0, 3.1, 2.9}, {93.0, 68.0, 3.1, 2.9},
  };
  for (const auto& apron : aprons) {
    if (ovalDistance(dx, dy, apron) <= 0.0) return true;
  }
  return false;
}

// The four dirt roads of the vale. Each river crossing lies on one of the three
// bridges above, so every corner of the map is reachable on foot.
inline const std::vector<Stroke> roads{
    // Emberwick High Street -> Kingsbridge -> the processional way up Dreadspire Mound.
    {{86, 61}, {80, 52}, {73, 42}, {66, 33}, {61, 26}, {57, 20}, {54, 14}, {50, 8},
     {46, 2},  {40, -8}, {32, -20}, {22, -32}, {10, -42}, {-4, -49}, {-18, -51},
     {-30, -51}, {-38, -51}, {-40, -52}},
    // Ember Bridge road -> Grimfen Barrow.
    {{93, 59}, {91, 52}, {89, 44}, {89.5, 38.5}, {86.5, 21.5}, {80, 12}, {72, 4},
     {62, -6}, {52, -18}, {44, -30}, {38, -42}, {38, -52}, {42, -55}, {46, -56}},
    // Southern west road: Emberwick -> Mirror Tarn -> Westwood.
    {{74, 68}, {64, 68}, {52, 64}, {40, 59}, {28, 54}, {14, 50}, {0, 48}, {-14, 44},
     {-28, 40}, {-42, 36}, {-56, 32}, {-70, 28}, {-86, 22}, {-100, 14}, {-112, 6}, {-118, -6}},
    // Westmere Bridge road -> Thornwatch Ridge.
    {{-70, 28}, {-72, 18}, {-74, 6}, {-76, -6}, {-78, -18}, {-77, -30}, {-76.9, -40},
     {-76.8, -47.5}, {-73.2, -59.5}, {-71.5, -62}, {-70, -63}},
};

// Short connecting lanes inside Emberwick (paved, so only used for walkability cues).
inline const std::vector<Stroke> townLanes{};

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
inline const std::vector<Oval> meadowGlades{
    {86, 61, 27, 20},    // Emberwick Green and its farm fields
    {58, 44, 10, 7},     // Western wood pastures
    {-10, 58, 13, 8},    // Southern meadow
    {-14, 32, 11, 8},    // Willow Rise pastures
    {20, -38, 11, 8},    // North bank meadow
    {58, -30, 11, 8},    // East bank meadow below Grimfen
    {-58, 4, 9, 7},      // Westmere pasture
    {-96, 38, 9, 7},     // Westwood glade
    {30, 58, 10, 7},     // South-west of the village
    {-24, 64, 10, 7},    // Mirror Tarn south shore
};

inline bool isMeadow(double dx, double dy) {
  for (const auto& g : meadowGlades) {
    const double n = (smoothValueNoise(dx * 0.14, dy * 0.14, 17u) - 0.5) * 0.28;
    if (ovalDistance(dx, dy, g) + n <= 0.0) return true;
  }
  const double base = smoothValueNoise(dx * 0.08, dy * 0.08, 31u) * 0.65 +
                      smoothValueNoise(dx * 0.19, dy * 0.19, 73u) * 0.35;
  return base > 0.62;
}

// Corrupted Dreadlands: Dreadspire Mound, the creeping tendrils south and west
// of it, Thornwatch Ridge and Grimfen Barrow.
inline const std::vector<Oval> corruptedZones{
    {-39.5, -63.0, 26.0, 19.0},  // Dreadspire Mound heart
    {-28.0, -40.0, 11.0, 8.0},   // Blight creeping toward the Kingsbridge road
    {-58.0, -46.0, 12.0, 9.0},   // Western blight spur toward Silvermere
    {-72.0, -69.0, 17.0, 12.0},  // Thornwatch Ridge
    {46.0, -62.0, 15.0, 11.0},   // Grimfen Barrow
    {30.0, -48.0, 9.5, 7.0},     // Grimfen tendril toward the river
};

inline bool isCorrupted(double dx, double dy) {
  for (const auto& z : corruptedZones) {
    const double n = (smoothValueNoise(dx * 0.16, dy * 0.16, 53u) - 0.5) * 0.32;
    if (ovalDistance(dx, dy, z) + n <= 0.0) return true;
  }
  return false;
}

// Handcrafted terraced hills, all north or west of the village. Each hill is a
// stack of rectangular terraces ('1'..'3') with one-tile ramps ('a' = 1, 'b' = 2,
// 'c' = 3) cut into the side facing the lower terrace. `dx`/`dy` locate the
// first character of the first row relative to the map centre.
struct HillTemplate {
  int dx, dy;
  std::vector<std::string> rows;
};

inline std::vector<HillTemplate> hillTemplates() {
  struct Ramp {
    int x, y;
    char mark;
  };
  auto mesa = [](int dx, int dy, int w, int h, int inset2, int inset3,
                 std::initializer_list<Ramp> ramps) {
    HillTemplate hill{dx, dy, std::vector<std::string>(static_cast<size_t>(h), std::string(static_cast<size_t>(w), '.'))};
    auto put = [&](int x, int y, char mark) {
      if (x >= dx && x < dx + w && y >= dy && y < dy + h) {
        hill.rows[static_cast<size_t>(y - dy)][static_cast<size_t>(x - dx)] = mark;
      }
    };
    for (int y = dy; y < dy + h; ++y) {
      for (int x = dx; x < dx + w; ++x) put(x, y, '1');
    }
    int x0 = dx, x1 = dx + w - 1, y0 = dy, y1 = dy + h - 1;
    if (inset2 >= 0) {
      x0 += inset2; x1 -= inset2; y0 += inset2; y1 -= inset2;
      for (int y = y0; y <= y1; ++y) for (int x = x0; x <= x1; ++x) put(x, y, '2');
    }
    if (inset3 >= 0) {
      x0 += inset3; x1 -= inset3; y0 += inset3; y1 -= inset3;
      for (int y = y0; y <= y1; ++y) for (int x = x0; x <= x1; ++x) put(x, y, '3');
    }
    for (const auto& ramp : ramps) put(ramp.x, ramp.y, ramp.mark);
    return hill;
  };
  return {
      // 1. Dreadspire Mound (north-west of centre): the stronghold's two-tier seat.
      mesa(-54, -74, 30, 22, 6, -1, {{-40, -53, 'a'}, {-40, -59, 'b'}}),
      // 2. Thornwatch Ridge (far north-west): outlying war-camp on a low ridge.
      mesa(-78, -76, 18, 13, 5, -1, {{-70, -64, 'a'}, {-70, -69, 'b'}}),
      // 3. Grimfen Barrow (north-east): outlying war-camp across the Emberflow.
      mesa(34, -72, 22, 16, 5, -1, {{46, -57, 'a'}, {46, -62, 'b'}}),
      // 4. Highcrown Tor (far north): three-tier landmark visible from the village.
      mesa(-16, -84, 24, 18, 4, 3, {{-6, -67, 'a'}, {-6, -71, 'b'}, {-6, -74, 'c'}}),
      // 5. Willow Rise (south-west of centre): the player's near-side lookout.
      mesa(-24, 22, 18, 12, 5, -1, {{-14, 33, 'a'}, {-15, 28, 'b'}}),
      // 6. Goldenspire Down (just west of Emberwick): starter hill with rich veins.
      mesa(36, 70, 20, 14, 5, -1, {{55, 76, 'a'}, {50, 76, 'b'}}),
  };
}

// World-wide handcrafted set dressing rendered by the frontend (sorted by Y,
// elevation-aware, fog-aware and frustum-culled). Emberwick's braziers, wells,
// fences, wheat beds and bridge posts are just as important as the horde's
// war-braziers and dark banners.
inline const std::vector<FrontierProp>& frontierProps() {
  static const std::vector<FrontierProp> props = [] {
    std::vector<FrontierProp> out;
    auto add = [&](PropKind kind, double dx, double dy, int variant = 0) {
      out.push_back({kind, dx, dy, variant});
    };

    // --- 1. Emberwick's market green: braziers, wells, cart and farm props ---
    for (auto [x, y] : std::initializer_list<Point>{
             {82.0, 58.4}, {90.8, 58.4}, {82.0, 64.6}, {90.8, 64.6},
             {78.2, 59.2}, {94.2, 59.4}, {74.4, 58.6}, {96.6, 54.6}}) {
      add(PropKind::Brazier, x, y);
    }
    for (auto [x, y] : std::initializer_list<Point>{
             {88.2, 66.2}, {-10.2, 60.4}, {-66.4, -62.2}, {44.6, -55.2}}) {
      add(PropKind::StoneWell, x, y);
    }
    for (auto [x, y] : std::initializer_list<Point>{
             {73.2, 62.6}, {99.4, 58.8}, {-65.2, -60.4}, {50.4, -55.2}}) {
      add(PropKind::Handcart, x, y);
    }
    // A row of fence posts around the cottage wheat plots south of the village.
    for (int i = 0; i <= 20; ++i) add(PropKind::Fence, 76.0 + i, 73.6);
    for (int j = 0; j < 3; ++j) {
      add(PropKind::Fence, 75.0, 70.8 + j);
      add(PropKind::Fence, 97.0, 70.8 + j);
    }
    for (auto [x, y] : std::initializer_list<Point>{
             {78.0, 71.6}, {82.0, 71.6}, {88.0, 71.6}, {92.0, 71.6}}) {
      add(PropKind::WheatBed, x, y);
    }

    // --- 2. Timber railings on all three bridges ---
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

    // --- 3. Bridgehead braziers at Kingsbridge, Ember Bridge and Westmere Bridge ---
    for (auto [x, y] : std::initializer_list<Point>{
             {63.0, 33.6}, {66.6, 31.0}, {55.0, 15.6}, {58.8, 18.0},
             {88.0, 40.4}, {91.6, 40.6}, {84.8, 20.4}, {88.4, 20.8},
             {-79.6, -46.2}, {-75.2, -45.2}, {-75.6, -61.0}, {-70.6, -61.4}}) {
      add(PropKind::Brazier, x, y);
    }

    // --- 4. Lily pads and reeds on the lakes and along the Emberflow ---
    for (size_t i = 0; i < lakes.size(); ++i) {
      const auto& l = lakes[i];
      add(PropKind::LilyPad, l.x - l.rx * 0.34, l.y - l.ry * 0.12, static_cast<int>(i));
      add(PropKind::LilyPad, l.x + l.rx * 0.30, l.y + l.ry * 0.20, static_cast<int>(i) + 1);
      add(PropKind::LilyPad, l.x + l.rx * 0.05, l.y - l.ry * 0.38, static_cast<int>(i) + 2);
      add(PropKind::Reed, l.x + l.rx * 0.95, l.y + l.ry * 0.55, static_cast<int>(i));
      add(PropKind::Reed, l.x - l.rx * 0.92, l.y + l.ry * 0.40, static_cast<int>(i) + 1);
    }
    add(PropKind::Reed, 30.0, 10.4, 1);
    add(PropKind::Reed, 4.4, -2.0, 2);
    add(PropKind::Reed, -46.0, -26.0, 0);
    add(PropKind::Reed, 72.0, 32.6, 1);
    add(PropKind::LilyPad, 36.0, 10.6, 0);
    add(PropKind::LilyPad, 10.0, -3.4, 1);
    add(PropKind::LilyPad, -22.0, -15.8, 0);
    add(PropKind::LilyPad, 62.0, 26.8, 1);

    // --- 5. Wildflowers in the meadows (avoiding all hills and the village core) ---
    for (auto [x, y, v] : std::initializer_list<std::tuple<double, double, int>>{
             {70.0, 47.0, 0}, {66.0, 62.0, 1}, {104.0, 66.0, 2}, {66.0, 70.0, 0},
             {76.0, 76.0, 1}, {30.0, 46.0, 2}, {20.0, 60.0, 0}, {0.0, 60.0, 1},
             {-20.0, 38.0, 2}, {-56.0, 20.0, 0}, {-88.0, 26.0, 1}, {-20.0, 66.0, 2},
             {10.0, 70.0, 0}, {36.0, 62.0, 1}, {-8.0, 44.0, 2}, {62.0, 4.0, 0}}) {
      add(PropKind::Wildflower, x, y, v);
    }

    // --- 6. Standing stones on Highcrown Tor's summit ---
    add(PropKind::StandingStone, -8.4, -76.4);
    add(PropKind::StandingStone, -1.6, -75.4);

    // --- 7. The Dreadspire and its outlying war-camps ---
    for (auto [x, y] : std::initializer_list<Point>{
             {-45.4, -60.6}, {-34.6, -60.6}, {-73.6, -65.6}, {-62.6, -65.4},
             {41.4, -63.6}, {48.6, -63.6}, {38.4, -59.4}, {50.6, -45.4}}) {
      add(PropKind::DarkBanner, x, y);
    }
    for (auto [x, y] : std::initializer_list<Point>{
             {-46.6, -57.4}, {-33.4, -57.4}, {-72.6, -63.4}, {-69.6, -61.2},
             {40.4, -57.2}, {51.4, -57.2}, {44.4, -53.4}, {36.2, -54.2}}) {
      add(PropKind::WarBrazier, x, y);
    }
    for (auto [x, y] : std::initializer_list<Point>{
             {-50.6, -55.4}, {-27.4, -55.4}, {-75.6, -66.4}, {-64.6, -68.4},
             {36.6, -64.6}, {53.4, -68.4}, {35.4, -59.4}, {53.4, -75.4}}) {
      add(PropKind::Fence, x, y);
    }

    std::stable_sort(out.begin(), out.end(), [](const FrontierProp& a, const FrontierProp& b) {
      if (a.dy != b.dy) return a.dy < b.dy;
      if (a.dx != b.dx) return a.dx < b.dx;
      return static_cast<int>(a.kind) < static_cast<int>(b.kind);
    });
    return out;
  }();
  return props;
}

}  // namespace radiant::frontier
