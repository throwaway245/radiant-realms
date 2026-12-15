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

// Emberbrook Village, the small southeastern settlement the player starts from.
constexpr int VillageX = 66;
constexpr int VillageY = 52;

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

// Organic mountain-ringed valley boundary for the larger 256x224 frontier.
inline bool outsideValley(int x, int y) {
  if (x < 3 || y < 3 || x >= Width - 3 || y >= Height - 3) return true;
  const double dx = x - CenterX, dy = y - CenterY;
  const double nx = dx / 120.5, ny = dy / 104.5;
  const double angle = std::atan2(ny, nx);
  const double rim = 1.0 + 0.032 * std::sin(angle * 5.0 + 0.4) +
                     0.020 * std::cos(angle * 9.0 - 0.8) +
                     0.012 * std::sin(angle * 13.0 + 1.5);
  return std::hypot(nx, ny) > rim;
}

// The Upper Azure flows south from the Northern Tarn into Mirrorpool; the
// Ember Outlet drains the lake southeast toward Ember Pool, while Fenbrook
// trickles west from Mirrorpool into the Blightfen mere.
inline const Stroke upperRiver{
    {-24, -84}, {-22, -68}, {-16, -52}, {-10, -36}, {-5, -22}, {-1, -8}};

inline const Stroke emberOutlet{
    {10, 4}, {16, 16}, {24, 30}, {34, 44}, {46, 56}, {60, 66}, {72, 66}, {82, 62}};

inline const Stroke fenbrook{
    {-12, -1}, {-26, 4}, {-40, 8}, {-56, 14}, {-70, 18}, {-84, 22}};

inline const std::array<Oval, 4> lakes{{
    {2, -2, 15.0, 9.5},   // Mirrorpool (central basin)
    {-24, -86, 8.0, 5.5}, // Northern Tarn (river source)
    {91, 57, 6.0, 4.2},   // Ember Pool (southeast fishing waters)
    {-92, 26, 6.5, 4.8},  // Blightfen Mere (western fen)
}};

// Small scenic islet inside Mirrorpool.
inline bool mirrorIslet(double dx, double dy) {
  return std::hypot((dx - 4.0) / 2.6, (dy + 3.0) / 2.0) <= 1.0;
}

// Four cobbled bridges spanning the frontier's waterways.
inline const std::array<BridgeSpan, 4> bridges{{
    {30.0, 40.0, 38.0, 48.0, 2.35},   // Ember Ford (village road over the Outlet)
    {-15.0, -40.0, -5.0, -32.0, 2.35},// Northspan (north road over the Upper Azure)
    {-44.0, 12.0, -36.0, 4.0, 2.25},  // Fenbridge (west road over Fenbrook)
    {11.5, 15.5, 17.5, 10.5, 2.20},   // Eastgate Bridge (east road over the Outlet)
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
  double best = segmentDistanceSquared(dx, dy, upperRiver);
  best = std::min(best, segmentDistanceSquared(dx, dy, emberOutlet));
  best = std::min(best, segmentDistanceSquared(dx, dy, fenbrook));
  return std::sqrt(best) - (2.05 + wobble);
}

inline double waterSignedDistance(double dx, double dy) {
  if (mirrorIslet(dx, dy)) return 1.5;
  double best = riverSignedDistance(dx, dy);
  for (const auto& lake : lakes) {
    const double d = ovalDistance(dx, dy, lake) * std::min(lake.rx, lake.ry);
    best = std::min(best, d);
  }
  return best;
}

// Emberbrook village green, its cross lanes, and ancient summit shrines.
inline bool inCobblePlaza(double dx, double dy) {
  if (std::hypot((dx - VillageX) / 6.2, (dy - VillageY) / 5.0) <= 1.0) return true;
  if (std::abs(dx - VillageX) <= 1.5 && dy >= VillageY - 9.0 && dy <= VillageY + 9.0) return true;
  if (std::abs(dy - VillageY) <= 1.5 && dx >= VillageX - 11.0 && dx <= VillageX + 11.0) return true;
  // Ancient cobble shrines on the Highcrown Mesa L3 summit & Southguard Knoll.
  if (std::hypot((dx - 30.0) / 2.4, (dy + 88.0) / 1.9) <= 1.0) return true;
  if (std::hypot((dx + 13.0) / 2.3, (dy - 78.0) / 1.9) <= 1.0) return true;
  return false;
}

// Organic winding dirt road network connecting Emberbrook to every region.
inline const std::vector<Stroke> roads{
    // Emberbrook Main Road -> Ember Ford -> Mirrorpool shore hub
    {{66, 52}, {54, 50}, {42, 48}, {34, 44}, {26, 38}, {18, 28}, {12, 18}, {6, 10}, {-4, 10}},
    // West Fen Road -> Fenbridge -> Blightfen Outpost
    {{-4, 10}, {-18, 11}, {-30, 11}, {-40, 8}, {-52, 8}, {-66, 10}, {-82, 13}},
    // North Road -> Northspan -> crossroads below the Dreadspire fork
    {{-4, 10}, {-8, -4}, {-12, -18}, {-13, -30}, {-10, -36}, {-10, -44}},
    // Northwest War Road -> Dreadspire south ramp
    {{-10, -44}, {-22, -46}, {-36, -46}, {-50, -44}, {-58, -38}, {-66, -34}, {-72, -34}},
    // North Branch -> Morgate Warcamp
    {{-10, -44}, {-6, -54}, {0, -62}, {8, -68}, {18, -72}},
    // Highcrown Mesa spur -> south ramp of the royal plateau
    {{0, -62}, {10, -72}, {20, -78}, {29, -79}},
    // South Road -> Cinder Watch
    {{-4, 10}, {-8, 22}, {-14, 34}, {-22, 46}, {-30, 56}},
    // East Road -> Eastgate Bridge -> Goldenspire west ramp
    {{-4, 10}, {10, 12}, {14, 13}, {24, 12}, {38, 4}, {50, -4}, {55, -13}},
    // Emberbrook fishing lane to Ember Pool
    {{66, 52}, {76, 54}, {82, 55}},
};

// Narrow lanes inside Emberbrook connecting homesteads to the village green.
inline const std::vector<Stroke> townLanes{
    {{63, 49}, {60.5, 46.5}},
    {{69, 49}, {71.5, 46.5}},
    {{63, 55}, {59.5, 56.5}},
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
inline const std::array<Oval, 10> meadowGlades{{
    {66, 52, 16, 13},  // Emberbrook village lawn
    {-6, 24, 12, 9},   // Mirrorpool hub glade
    {26, 20, 10, 8},   // Eastshore Glade
    {-56, -2, 10, 9},  // Western Pastures
    {0, -56, 11, 8},   // Northern Vale
    {-14, 68, 10, 8},  // South Meadowlands
    {30, -76, 9, 7},   // Highcrown approach meadow
    {44, -52, 9, 7},   // Morgate foothill meadow
    {86, 48, 8, 7},    // Ember Pool upland meadow
    {-30, 30, 9, 8},   // Southwest Glade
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

// Corrupted Dreadlands around the four entrenched Dread Horde camps. The horde
// never raids Emberbrook; it simply holds this blighted ground.
inline const std::array<Oval, 6> corruptedZones{{
    {-72, -50, 24.0, 20.0}, // Dreadspire Acropolis heart (NW)
    {-56, -38, 12.0, 10.0}, // Dreadspire Southern Blight Tendril
    {18, -72, 16.0, 13.0},  // Morgate Warcamp (N)
    {42, -62, 10.0, 8.0},   // Morgate Ridge Blight Tendril
    {-86, 16, 12.0, 9.0},   // Blightfen Outpost (W)
    {-36, 62, 11.0, 8.5},   // Cinder Watch (SW)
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
      // 1. Dreadspire Acropolis (NW): commanding 2-tier corrupted fortress.
      //    Stronghold at (-72, -50) sits on L2; Huts at (-84, -56), (-60, -56)
      //    and Towers at (-82, -42), (-61, -41) sit on the L1 ring.
      {-89, -65, {
          ".....1111111111111111111111111.....",
          "...11111111111111111111111111111...",
          ".1111111111111111111111111111111111.",
          ".1111111111111111111111111111111111.",
          ".1111111111111111111111111111111111.",
          ".1111111111111111111111111111111111.",
          ".1111111111111111111111111111111111.",
          ".1111111111111111111111111111111111.",
          ".1111111111111111111111111111111111.",
          ".1111111111122222222222221111111111.",
          ".1111111112222222222222222111111111.",
          ".1111111112222222222222222111111111.",
          ".1111111112222222222222222111111111.",
          ".111111111b222222222222222111111111.",
          ".111111111b222222222222222111111111.",
          ".111111111b222222222222222111111111.",
          ".111111111b222222222222222111111111.",
          ".111111111b222222222222222111111111.",
          ".1111111112222222222222222111111111.",
          ".1111111112222222222222222111111111.",
          ".1111111112222222222222222111111111.",
          ".1111111112222222222222222111111111.",
          ".111111111111111bbb1111111111111111.",
          ".1111111111111111111111111111111111.",
          ".1111111111111111111111111111111111.",
          ".1111111111111111111111111111111111.",
          "...11111111111111111111111111111...",
          "....11111111111aaa1111111111111111..",
          "....11111111111...1111111111111111..",
      }},
      // 2. Highcrown Mesa (N): grand 3-tier royal plateau (L1 -> L2 -> L3!)
      //    with a cobble shrine, standing stones and the realm's richest gold.
      {15, -96, {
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
      // 3. Westwatch Ridge (W): organic L1 bluff with a beveled L2 gold crown.
      {-60, -16, {
          "....11111111111....",
          "..111111111111111..",
          ".11111122221111111.",
          ".11111222222b11111.",
          ".11111222222b11111a",
          ".11111222222111111a",
          ".11111122221111111.",
          ".11111111111111111.",
          "..111111111111111..",
          "....1111aa1111.....",
          "......11..11.......",
      }},
      // 4. Goldenspire Terraces (E): stepped L1 -> beveled L2 highland mines.
      {56, -24, {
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
      // 5. Ember Bluff (SE): rolling L1 orchard knoll north of Emberbrook.
      {38, 26, {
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
      // 6. Southguard Knoll (Deep South): scenic L1 meadow sanctuary bluff.
      {-22, 74, {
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
      // 7. Morgate Ridge (NE): rugged L1 ridge looming behind the warcamp.
      {34, -66, {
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

    // --- 1. Emberbrook village green, bridgeheads & Ember Pool brazier ---
    for (auto [x, y] : std::initializer_list<Point>{
             {63.8, 49.8}, {68.2, 49.8}, {63.8, 54.2}, {68.2, 54.2}, // Keep green corners
             {64.0, 43.5}, {68.0, 43.5},                               // North village entrance
             {29.0, 38.0}, {39.0, 50.0},                               // Ember Ford bridgeheads
             {-16.0, -42.0}, {-4.0, -30.0},                            // Northspan bridgeheads
             {-45.0, 14.0}, {-35.0, 2.0},                              // Fenbridge bridgeheads
             {8.5, 17.5}, {20.0, 8.5},                                 // Eastgate Bridge
             {83.0, 54.0},                                             // Ember Pool fishing shore
         }) {
      add(PropKind::Brazier, x, y);
    }

    // --- 2. Emberbrook village well ---
    add(PropKind::StoneWell, 62, 50.5);

    // --- 3. Timber bridge railings along all four crossings ---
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

    // --- 4. Village fences around the kitchen garden & eastern wheat field ---
    for (auto [x, y] : std::initializer_list<Point>{
             {54.0, 60.5}, {55.0, 60.5}, {56.0, 60.5}, {57.0, 60.5}, // kitchen garden
             {77.5, 49.5}, {77.5, 55.5},                              // east field gate posts
             {78.0, 48.5}, {79.0, 48.5}, {78.0, 56.5}, {79.0, 56.5}, // east field borders
         }) {
      add(PropKind::Fence, x, y);
    }

    // --- 5. Emberbrook wheat beds (kitchen garden + eastern field) ---
    for (auto [x, y] : std::initializer_list<Point>{
             {55.0, 62.0}, {57.0, 62.0},
             {78.5, 50.5}, {78.5, 52.5}, {78.5, 54.5},
         }) {
      add(PropKind::WheatBed, x, y);
    }

    // --- 6. Handcarts along the trade roads ---
    for (auto [x, y] : std::initializer_list<Point>{
             {70.0, 55.5}, {-8.0, 13.0}, {83.5, 52.5}, {-70.0, -33.5}, {16.0, -68.0}, {-80.0, 12.0},
         }) {
      add(PropKind::Handcart, x, y);
    }

    // --- 7. Ancient Standing Stones on Highcrown Mesa & Goldenspire Terraces ---
    for (auto [x, y] : std::initializer_list<Point>{
             {26.0, -84.0}, {34.0, -84.0}, {27.0, -90.0}, {33.0, -90.0}, {30.0, -91.5},
             {65.0, -16.5}, {69.0, -16.5},
         }) {
      add(PropKind::StandingStone, x, y);
    }

    // --- 8. Dread Horde war-braziers & dark banners around the entrenched camps ---
    for (auto [x, y] : std::initializer_list<Point>{
             // Dreadspire Acropolis (NW): L2 stronghold ring + L1 gate + roadhead
             {-76.0, -54.0}, {-68.0, -54.0}, {-76.0, -46.0}, {-68.0, -46.0},
             {-86.0, -47.0}, {-58.0, -45.0}, {-74.0, -33.0}, {-70.0, -33.0},
             // Morgate Warcamp (N)
             {12.0, -70.0}, {24.0, -70.0}, {15.0, -77.0}, {21.0, -77.0},
             // Blightfen Outpost (W)
             {-82.0, 14.0}, {-90.0, 18.0},
             // Cinder Watch (SW)
             {-40.0, 60.0}, {-32.0, 64.0},
         }) {
      add(PropKind::WarBrazier, x, y);
    }
    for (auto [x, y] : std::initializer_list<Point>{
             {-74.0, -52.0}, {-70.0, -48.0}, {-87.0, -53.0}, {-57.0, -53.0},
             {9.0, -73.0}, {27.0, -75.0}, {-80.5, 18.0}, {-39.0, 65.0},
         }) {
      add(PropKind::DarkBanner, x, y);
    }

    // --- 9. Procedural waterfront reeds & floating lily pads (water-aligned) ---
    for (int ty = 6; ty < Height - 6; ty += 2) {
      for (int tx = 6; tx < Width - 6; tx += 2) {
        if (outsideValley(tx, ty)) continue;
        const double dx = tx - CenterX + 0.5, dy = ty - CenterY + 0.5;
        if (onBridge(dx, dy) || (std::abs(dx - VillageX) < 13 && std::abs(dy - VillageY) < 11)) continue;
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

    // --- 10. Sunlit wildflower clusters dotting the meadow glades ---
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
