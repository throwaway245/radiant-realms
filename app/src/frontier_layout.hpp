#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string_view>
#include <utility>
#include <vector>

namespace radiant::frontier {

// Expanded Arc Lands test level ("Aldermere Reach").
// Even dimensions keep CenterX/CenterY aligned with width * 0.5 / height * 0.5.
constexpr int Width = 280;
constexpr int Height = 240;
constexpr int CenterX = Width / 2;
constexpr int CenterY = Height / 2;

// Semi-axes of the organic mountain-ringed valley (kept inside the outer cliff border).
constexpr double ValleyRx = 127.5;
constexpr double ValleyRy = 108.5;

// Starting hamlet (Oakhaven) Keep center, offset in tiles from (CenterX, CenterY).
// +x is east, +y is south, placing the village cleanly in the southeast quadrant.
constexpr double HomeDx = 76.5;
constexpr double HomeDy = 56.5;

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

inline double valleyRimRadius(double angle) {
  // Four gentle outward lobes shelter the diagonal corners (including SE & NW).
  return 1.0 + 0.032 * std::cos(4.0 * (angle - 0.72)) +
         0.020 * std::sin(7.0 * angle + 0.9) +
         0.012 * std::cos(11.0 * angle - 0.4);
}

// Organic mountain-ringed valley boundary.
inline bool outsideValley(int x, int y) {
  if (x < 3 || y < 3 || x >= Width - 3 || y >= Height - 3) return true;
  const double dx = x - CenterX, dy = y - CenterY;
  const double nx = dx / ValleyRx, ny = dy / ValleyRy;
  return std::hypot(nx, ny) > valleyRimRadius(std::atan2(ny, nx));
}

// Five winding waterways radiating from central Heartmere Lake across the valley.
inline const std::array<Stroke, 5> rivers{{
    // 1. Alder River: meanders from Heartmere south-southeast past Oakhaven's western flank.
    {{-2, -1}, {4, 10}, {14, 17}, {23, 25}, {31, 31}, {41, 38}, {43, 47}, {39, 56},
     {41, 66}, {35, 76}, {29, 86}, {31, 98}, {24, 114}},
    // 2. Eastwater Creek: bends east from Heartmere into Mossmere Pond, north of Oakhaven.
    {{14, -8}, {25, -7}, {35, 0}, {46, 9}, {54, 15}, {65, 16}, {76, 22}, {88, 23}, {98, 19}, {104, 20}},
    // 3. Skyglass Brook: alpine feed winding from Skyglass Tarn southwest into Heartmere.
    {{42, -70}, {36, -59}, {27, -51}, {20, -44}, {17, -34}, {9, -27}, {5, -21}},
    // 4. Duskwash River: curving barrier separating the NW Dreadlands from the heartland.
    {{-40, -72}, {-42, -62}, {-38, -54}, {-34, -44}, {-39, -34}, {-35, -24}, {-28, -17}, {-20, -8}},
    // 5. Fenbrook: lazy S-curving stream flowing southwest from Heartmere to Whispering Fen.
    {{-23, -4}, {-33, 2}, {-44, 3}, {-54, 11}, {-63, 18}, {-75, 17}, {-86, 22}},
}};

inline const std::array<Oval, 16> lakes{{
    {-4, -10, 14.5, 9.8},  // Heartmere Lake (main basin)
    {-17, -7, 9.0, 6.2},   // Heartmere West Cove
    {2, -18, 9.2, 5.8},    // Heartmere North Bay
    {9, -9, 8.2, 5.5},     // Heartmere East Reach
    {42, -74, 11.0, 6.4},  // Skyglass Tarn (NNE main)
    {51, -78, 6.2, 4.4},   // Skyglass Tarn east cove
    {-40, -76, 9.2, 5.6},  // Cinder Pool (NNW main)
    {-47, -80, 5.6, 4.0},  // Cinder Pool west bay
    {-12, 72, 10.0, 5.8},  // Southmere Pond (S main)
    {-21, 75, 6.2, 4.2},   // Southmere Pond west cove
    {-93, 23, 8.2, 5.2},   // Whispering Fen (SW main)
    {-100, 27, 5.4, 3.8},  // Whispering Fen south lobe
    {103, 19, 8.5, 5.4},   // Mossmere Pond (E main)
    {109, 14, 5.2, 3.8},   // Mossmere Pond north cove
    {98, 55, 5.4, 3.9},    // Willow Pond (cozy SE pond near Oakhaven, tucked inside cliff rim)
    {95, 58, 3.6, 2.7},    // Willow Pond southwest cove
}};

// Scenic sanctuary island resting in the heart of Heartmere Lake.
inline bool heartmereIslet(double dx, double dy) {
  return std::hypot((dx + 4.0) / 5.8, (dy + 10.0) / 4.4) <= 1.0;
}

// Ten wide cobbled bridges linking every province and the Heartmere Sanctuary Islet.
inline const std::array<BridgeSpan, 10> bridges{{
    {37.5, 48.0, 47.5, 48.0, 2.50},    // Alderford Bridge (Oakhaven -> South)
    {20.0, 30.0, 28.5, 22.0, 2.45},    // Heartland Crossing (Alder River mid-span)
    {45.5, 16.5, 53.5, 7.5, 2.50},     // Eastwater Bridge (Oakhaven -> Center)
    {76.0, 27.0, 79.0, 17.0, 2.50},    // Greenridge Bridge (Oakhaven -> East/North)
    {15.5, -48.5, 24.5, -40.5, 2.45},  // Skyglass Bridge (perpendicular across Skyglass Brook)
    {-40.5, -25.0, -29.5, -23.0, 2.55},// Westgate Bridge (Center -> Ashcrown NW)
    {-43.5, -55.0, -32.5, -55.0, 2.45},// Northwatch Ford (North -> Ashcrown flank)
    {-57.5, 6.5, -50.5, 16.0, 2.45},   // Fenbrook Bridge (West -> SW)
    {-4.0, -6.2, -4.0, 2.2, 2.25},     // Heartmere South Causeway (to Islet)
    {-4.0, -24.4, -4.0, -13.6, 2.25},  // Heartmere North Causeway (from Islet)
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
  const double wobble = std::sin(dx * 0.22 + dy * 0.16) * 0.24;
  double best = 1e30;
  for (size_t i = 0; i < rivers.size(); ++i) {
    const double halfWidth = (i == 0 ? 2.15 : i == 4 ? 1.80 : 1.95) + wobble;
    const double d = std::sqrt(segmentDistanceSquared(dx, dy, rivers[i])) - halfWidth;
    best = std::min(best, d);
  }
  return best;
}

inline double waterSignedDistance(double dx, double dy) {
  if (heartmereIslet(dx, dy)) return 1.5;
  double best = riverSignedDistance(dx, dy);
  const double shoreNoise = (smoothValueNoise(dx * 0.14, dy * 0.14, 53u) - 0.5) * 1.65;
  for (const auto& lake : lakes) {
    const double d = ovalDistance(dx, dy, lake) * std::min(lake.rx, lake.ry) + shoreNoise;
    best = std::min(best, d);
  }
  return best;
}

// Modest cobbled hearthyard in Oakhaven plus ancient summit & sanctuary stone circles.
inline bool inCobblePlaza(double dx, double dy) {
  // Small Oakhaven village green right around the Keep and well (no grand castle avenues).
  if (std::hypot((dx - HomeDx) / 3.9, (dy - HomeDy) / 3.2) <= 1.0) return true;
  // Heartmere Sanctuary Islet stone circle.
  if (std::hypot((dx + 4.0) / 2.7, (dy + 10.0) / 2.1) <= 1.0) return true;
  // Frostcrest Crown L3 royal sun-shrine (North).
  if (std::hypot((dx + 1.5) / 3.0, (dy + 83.5) / 2.2) <= 1.0) return true;
  // Amber Bluff L2 overlook shrine (South).
  if (std::hypot((dx + 4.5) / 2.4, (dy - 40.0) / 1.9) <= 1.0) return true;
  // Sunken Crossroads central waystone ring.
  if (std::hypot((dx - 24.0) / 2.3, (dy - 10.0) / 1.9) <= 1.0) return true;
  return false;
}

// Winding dirt road network radiating outward from Oakhaven across the whole reach.
inline const std::vector<Stroke> roads{
    // West Southroad: exits Oakhaven neatly between the two western cottages -> Alderford -> Bramble Hollow (SW)
    {{73.5, 57.5}, {65, 57.5}, {55, 51}, {47.5, 48.0}, {37.5, 48.0}, {24, 52}, {10, 52}, {-8, 53},
     {-28, 51}, {-46, 48}, {-58, 48}, {-66, 48}},
    // Amber Bluff Spur (Southroad -> Amber Bluff south ramp)
    {{-4, 53}, {-4, 46}},
    // Northwest Frontier Road: Oakhaven -> Eastwater Bridge -> Skyglass Bridge
    {{75, 54}, {71, 44}, {66, 39}, {54, 38}, {49, 28}, {45.5, 16.5}, {53.5, 7.5}, {50, -4},
     {38, -14}, {28, -24}, {26, -33}, {24.5, -40.5}},
    // Heartland Spur: Eastwater south bank -> Sunken Crossroads -> Heartland Crossing -> Southroad
    {{45.5, 16.5}, {36, 13}, {24, 10}, {28.5, 22.0}, {20.0, 30.0}, {12, 36}, {8, 44}, {10, 52}},
    // North Highland Trail: Oakhaven -> Greenridge Bridge -> Alderwatch -> Emberfall (NE)
    {{77, 54}, {77, 42}, {77, 32}, {76.0, 27.0}, {79.0, 17.0}, {76, 6}, {68, -6}, {63, -18},
     {62, -26}, {64, -40}, {67, -50}, {70, -54}},
    // Greenridge Terraces Spur (East quarry/gold road)
    {{76, 4}, {82, -2}, {91, -5}},
    // Northern Cross-Valley Road: Alderwatch -> Skyglass Bridge -> Frostcrest South Ramp
    {{62, -26}, {50, -39}, {36, -40}, {24.5, -40.5}, {15.5, -48.5}, {6, -48}, {-2, -55},
     {-2, -65}, {-2, -74}},
    // Heartmere Sanctuary Crossing: South of Heartmere -> Islet -> North -> Cross-Valley Road
    {{12, 36}, {0, 22}, {-4, 10}, {-4.0, 2.2}, {-4.0, -6.2}, {-4.0, -13.6}, {-4.0, -24.4},
     {-4, -36}, {-2, -55}},
    // Westgate War Road: Heartmere North -> Westgate Bridge -> Ashcrown South Ramp
    {{-4, -30}, {-18, -26}, {-29.5, -23.0}, {-40.5, -25.0}, {-52, -27}, {-62, -33}, {-72, -39},
     {-73, -42}},
    // Ashcrown East Assault Road: Westgate -> Ashcrown East Ramp -> Northwatch Ford
    {{-45, -26}, {-48, -38}, {-49, -51}, {-53, -51}},
    {{-49, -51}, {-46, -55}, {-43.5, -55.0}, {-32.5, -55.0}, {-20, -58}, {-2, -62}},
    // Ashcrown inner-bailey worn dirt lanes linking the L1 ramps to the L2 bastion ramps
    {{-53, -51}, {-61, -54}, {-65, -59}},
    {{-73, -43}, {-73, -50}, {-72, -53}},
    // Western Woods Trail: Westgate -> Mirkwood Watch -> Ironveil Mesa
    {{-40.5, -25.0}, {-50, -20}, {-62, -16}, {-72, -16}, {-82, -10}, {-90, -8}},
    // Fenbrook Trail: Heartland South -> Thornback -> Fenbrook Bridge -> Mirkwood Watch
    {{-28, 51}, {-40, 44}, {-52, 39}, {-56, 26}, {-50.5, 16.0}, {-57.5, 6.5}, {-64, -4}, {-70, -14}},
    // Southwatch Spur: Southroad -> Southmere shore -> Southwatch Knoll
    {{10, 52}, {12, 64}, {13, 74}},
    // Sunmeadow Overlook Trail: branches gently off the NW road near Oakhaven
    {{66, 39}, {62, 36}},
};

// Cozy footpaths inside Oakhaven linking the Keep, cottages, windmill, and barracks tent.
inline const std::vector<Stroke> villageLanes{
    {{73.5, 56.5}, {71.0, 56.5}, {71.0, 58.2}, {70.0, 59.0}},
    {{79.5, 56.5}, {82.2, 55.8}, {82.8, 55.0}},
    {{76.5, 59.2}, {79.0, 60.2}, {81.2, 60.2}},
    {{80.5, 56.5}, {80.5, 60.0}},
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

// Sunlit meadow clearings stitched organically into the base meadow grass.
inline const std::array<Oval, 15> meadowGlades{{
    {76.5, 56.5, 22.0, 18.0},  // Oakhaven home valley lawn (generous starter build space)
    {58, 48, 12.0, 9.0},       // Alderford east pasture
    {61, 31, 9.5, 7.5},        // Sunmeadow Overlook lawn
    {91, -10, 12.0, 9.0},      // Greenridge alpine pasture
    {74, 4, 11.0, 9.0},        // Greenridge south meadow
    {26, 8, 13.0, 10.0},       // Sunken Crossroads glade
    {-4, -10, 5.2, 4.0},       // Heartmere Sanctuary Islet
    {18, 46, 13.0, 9.5},       // Amber Meadow east
    {-5, 40, 12.0, 9.0},       // Amber Bluff plateau meadow
    {-26, 56, 14.0, 10.0},     // Southmere northwest pasture
    {13, 78, 10.0, 8.0},       // Southwatch Knoll glade
    {-44, 31, 10.0, 8.0},      // Thornback Ridge clearing
    {41, -31, 10.0, 8.0},      // Cinderwatch Ridge glade
    {-1, -83, 15.0, 10.0},     // Frostcrest Crown summit meadow
    {-98, -8, 11.0, 8.0},      // Ironveil Mesa plateau
}};

inline bool isMeadow(double dx, double dy) {
  for (const auto& g : meadowGlades) {
    const double n = (smoothValueNoise(dx * 0.13, dy * 0.13, 19u) - 0.5) * 0.26;
    if (ovalDistance(dx, dy, g) + n <= 0.0) return true;
  }
  const double base = smoothValueNoise(dx * 0.075, dy * 0.075, 37u) * 0.65 +
                      smoothValueNoise(dx * 0.18, dy * 0.18, 79u) * 0.35;
  return base > 0.63;
}

// Corrupted Dreadlands surrounding Ashcrown Bastion and the four outlying enemy camps.
inline const std::array<Oval, 7> corruptedZones{{
    {-70, -56, 26.0, 22.0},  // Ashcrown Bastion heart (NW)
    {-54, -50, 13.0, 11.0},  // Ashcrown East blight tendril
    {-72, -41, 12.0, 10.0},  // Ashcrown South blight tendril
    {70, -54, 13.5, 10.5},   // Emberfall Outpost (NE)
    {-68, 48, 13.5, 10.5},   // Bramble Hollow (SW)
    {-72, -16, 10.5, 8.5},   // Mirkwood Watch (W)
    {62, -22, 10.0, 8.5},    // Alderwatch Raider Post (E-NE forward camp)
}};

inline bool isCorrupted(double dx, double dy) {
  for (const auto& z : corruptedZones) {
    const double n = (smoothValueNoise(dx * 0.15, dy * 0.15, 103u) - 0.5) * 0.30;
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
      // 1. Sunmeadow Overlook (SE-Central): Cozy L1 lookout hill north-northwest of Oakhaven.
      {55, 27, {
          "...1111111...",
          "..111111111..",
          ".11111111111.",
          "a111111111111",
          "a111111111111",
          ".11111111111.",
          "..111111111..",
          "...111aa11...",
      }},
      // 2. Greenridge Terraces (E): L1 stone quarry shelf + beveled L2 gold crown.
      {82, -16, {
          ".....1111111111.....",
          "...11111111111111...",
          "..1111111222211111..",
          ".111111222222221111.",
          ".11111b222222221111.",
          "a11111b222222221111.",
          "a111111222222221111.",
          ".111111122222211111.",
          "..1111111111111111..",
          "...11111111111111...",
          ".....1111aa1111.....",
      }},
      // 3. Frostcrest Crown (N): Grand 3-tier royal highland plateau (L1 -> L2 -> L3).
      {-17, -92, {
          ".......111111111111111111.......",
          ".....1111111111111111111111.....",
          "...11111111111111111111111111...",
          "..1111111222222222222222111111..",
          ".111111122222222222222222111111.",
          ".111111222223333333332222211111.",
          ".111111222233333333333222221111.",
          "a1111112222333333333332222b1111.",
          "a1111112222333333333332222b1111.",
          "a111111222233333333333222221111.",
          ".111111222223333ccc332222211111.",
          ".111111122222222222222222111111.",
          "..1111111222222222222222111111..",
          "...11111111111111111111111111...",
          "....111111111111111111111111....",
          "......111111111aaa11111111......",
      }},
      // 4. Cinderwatch Ridge (Central-NE): Rolling L1 stone bluff overlooking Skyglass Brook.
      {34, -36, {
          "....11111111....",
          "..111111111111..",
          ".11111111111111.",
          "a111111111111111",
          "a111111111111111",
          ".11111111111111.",
          ".11111111111111.",
          "..111111111111..",
          "....111aa111....",
      }},
      // 5. Amber Bluff (South): Stepped L1 -> L2 sunlit plateau guarding central-south mines.
      {-14, 34, {
          ".....1111111111.....",
          "...11111111111111...",
          "..1111112222221111..",
          ".111111222222221111.",
          ".11111b222222221111.",
          ".11111b222222221111a",
          ".111111222222221111a",
          ".111111122222211111.",
          "..1111111111111111..",
          "...11111111111111...",
          ".....1111aa1111.....",
      }},
      // 6. Thornback Ridge (SW): Forested L1 ridge overlooking Bramble Hollow.
      {-52, 26, {
          "....1111aa1111...",
          "..1111111111111..",
          ".111111111111111.",
          ".111111111111111a",
          ".111111111111111a",
          ".111111111111111.",
          "..1111111111111..",
          "....1111111111...",
      }},
      // 7. Ironveil Mesa (Far West): Rugged L1 -> L2 highland ridge with rich veins.
      {-108, -14, {
          "....11111111111....",
          "..111111111111111..",
          ".11111122222111111.",
          ".11111222222b11111.",
          ".11111222222b11111a",
          ".11111222222111111a",
          ".11111122222111111.",
          "..111111111111111..",
          "....11111aa1111....",
      }},
      // 8. Southwatch Knoll (Deep South): Scenic L1 meadow bluff east of Southmere Pond.
      {6, 74, {
          "....1111aaa1111...",
          "..11111111111111..",
          ".1111111111111111.",
          ".1111111111111111.",
          ".1111111111111111.",
          ".1111111111111111.",
          "..11111111111111..",
          "....1111111111....",
      }},
      // 9. Ashcrown Bastion (NW): Commanding 2-tier corrupted enemy citadel!
      //    Stronghold at (-70.5, -59.5) crowns the L2 inner keep (rows 7..19, cols 11..24).
      //    Huts at (-59.0, -62.0), (-82.0, -51.0) and Towers at (-57.0, -49.0),
      //    (-69.0, -46.0) defend the wide L1 outer bailey.
      {-88, -72, {
          "......111111111111111111111111......",
          "....1111111111111111111111111111....",
          "..11111111111111111111111111111111..",
          ".1111111111111111111111111111111111.",
          ".1111111111111111111111111111111111.",
          ".1111111111111111111111111111111111.",
          ".1111111111111111111111111111111111.",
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
          ".1111111111222222222222221111111111.",
          ".1111111111122222222222211111111111.",
          ".111111111111222bbb2222111111111111.",
          ".1111111111111111111111111111111111a",
          ".1111111111111111111111111111111111a",
          ".1111111111111111111111111111111111a",
          ".1111111111111111111111111111111111.",
          ".1111111111111111111111111111111111.",
          ".1111111111111111111111111111111111.",
          ".111111111111111111111111111111111..",
          "..1111111111111111111111111111111...",
          "...11111111111111111111111111111....",
          ".....111111111aaa1111111111111......",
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
             // Oakhaven hamlet hearthyard & lanes
             {74.4, 58.6}, {78.6, 58.6}, {73.4, 53.6}, {80.2, 58.8},
             // Willow Pond landing
             {90.8, 56.5},
             // Sunken Crossroads waystone braziers
             {22.0, 8.2}, {26.0, 11.8},
             // Heartmere Sanctuary Islet
             {-6.4, -10.0}, {-1.6, -10.0},
             // Bridgehead braziers across all 10 crossings
             {47.5, 45.2}, {47.5, 50.8}, {37.5, 45.2}, {37.5, 50.8},       // Alderford
             {26.6, 20.2}, {30.4, 23.8}, {18.2, 28.2}, {21.8, 31.8},       // Heartland Crossing
             {44.0, 14.5}, {47.8, 18.2}, {51.5, 5.8},  {55.5, 9.2},        // Eastwater
             {73.4, 27.0}, {78.8, 27.0}, {76.4, 17.0}, {81.8, 17.0},       // Greenridge
             {22.6, -38.6}, {26.4, -42.4}, {13.6, -46.6}, {17.4, -50.4},   // Skyglass
             {-29.0, -25.8}, {-27.0, -21.2}, {-40.5, -27.8}, {-40.5, -22.2}, // Westgate
             {-32.5, -57.8}, {-32.5, -52.2}, {-43.5, -57.8}, {-43.5, -52.2}, // Northwatch
             {-50.5, 18.4}, {-48.2, 14.8}, {-59.6, 7.8}, {-55.4, 4.8},     // Fenbrook
             {-5.8, 2.2}, {-2.2, 2.2}, {-5.8, -24.4}, {-2.2, -24.4},     // Heartmere causeways
         }) {
      add(PropKind::Brazier, x, y);
    }

    // --- 2. Oakhaven Village Well & Roadside Waystation Well ---
    add(PropKind::StoneWell, 73.6, 56.8);
    add(PropKind::StoneWell, 24.0, 10.0);

    // --- 3. Timber Bridge Railings / Posts along all 10 Crossings ---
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
    // Small fishing jetty posts jutting into Willow Pond beside Oakhaven.
    for (auto [x, y] : std::initializer_list<Point>{
             {91.6, 56.8}, {92.9, 57.2}, {91.3, 58.2}, {92.6, 58.6},
         }) {
      add(PropKind::BridgePost, x, y);
    }

    // --- 4. Rustic Wooden Fences around Oakhaven's Cottages & Windmill Plot ---
    for (auto [x, y] : std::initializer_list<Point>{
             // Windmill wheat garden borders
             {85.4, 51.2}, {86.4, 51.2}, {87.4, 51.2}, {88.4, 51.2},
             {85.4, 57.6}, {86.4, 57.6}, {87.4, 57.6}, {88.4, 57.6},
             // Behind the two western cottages (clear of the west village road)
             {68.2, 53.6}, {68.2, 54.6},
             {67.6, 59.6}, {67.6, 60.6}, {67.6, 61.6},
             // Beside the barracks tent yard
             {84.6, 61.6}, {85.6, 61.6},
         }) {
      add(PropKind::Fence, x, y);
    }

    // --- 5. Golden Wheat Beds beside Oakhaven's Windmill ---
    for (auto [x, y] : std::initializer_list<Point>{
             {86.0, 52.8}, {87.8, 52.8},
             {86.0, 54.5}, {87.8, 54.5},
             {86.0, 56.2}, {87.8, 56.2},
         }) {
      add(PropKind::WheatBed, x, y);
    }

    // --- 6. Market Handcarts in Oakhaven & along the Frontier Roads ---
    for (auto [x, y] : std::initializer_list<Point>{
             {72.4, 58.6}, {84.6, 57.2}, {79.6, 52.4},
             {49.5, 46.5}, {21.5, 11.5}, {74.5, 15.0}, {90.4, 58.2},
         }) {
      add(PropKind::Handcart, x, y);
    }

    // --- 7. Ancient Standing Stones on Frostcrest L3, Heartmere Islet & Amber Bluff L2 ---
    for (auto [x, y] : std::initializer_list<Point>{
             // Frostcrest Crown L3 royal shrine (clear of the south L3 ramp)
             {-4.2, -85.4}, {1.4, -85.4}, {-4.2, -83.2}, {2.4, -83.2}, {-1.4, -86.3},
             // Heartmere Sanctuary Islet
             {-6.0, -11.6}, {-2.0, -11.6}, {-6.0, -8.4}, {-2.0, -8.4},
             // Amber Bluff L2 overlook
             {-6.5, 38.6}, {-2.5, 38.6}, {-6.5, 41.4}, {-2.5, 41.4},
             // Southwatch Knoll waystones
             {11.5, 78.2}, {15.5, 78.2},
         }) {
      add(PropKind::StandingStone, x, y);
    }

    // --- 8. Dread Horde War-Braziers & Dark Banners at Enemy Camps & Bastion Ramps ---
    for (auto [x, y] : std::initializer_list<Point>{
             // Ashcrown Bastion Stronghold & L2/L1 Ramps
             {-73.5, -56.5}, {-67.5, -56.5}, {-73.5, -62.5}, {-67.5, -62.5},
             {-63.0, -61.0}, {-63.0, -57.0}, {-74.0, -52.2}, {-69.0, -52.2},
             {-52.5, -53.2}, {-52.5, -48.8}, {-76.2, -41.6}, {-70.8, -41.6},
             // Emberfall Outpost (NE)
             {67.5, -56.5}, {72.5, -52.0}, {61.5, -47.2},
             // Bramble Hollow (SW)
             {-70.5, 49.5}, {-64.5, 50.5}, {-58.2, 46.2},
             // Mirkwood Watch (W)
             {-74.5, -14.5}, {-69.5, -14.5},
             // Alderwatch Raider Post (E-NE)
             {59.8, -20.5}, {64.2, -20.5},
         }) {
      add(PropKind::WarBrazier, x, y);
    }
    for (auto [x, y] : std::initializer_list<Point>{
             {-74.8, -58.5}, {-66.2, -58.5}, {-54.2, -52.6}, {-54.2, -49.4},
             {-75.0, -43.2}, {-71.8, -43.2}, {72.5, -56.5}, {-70.8, 46.0},
             {-72.0, -18.8}, {62.0, -24.8},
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
        if (wd > 0.35 && wd < 1.35 && (h % 5u == 0u) && roadDistance(dx, dy) > 1.3) {
          const double rx = dx + (static_cast<int>((h >> 4) % 7u) - 3) * 0.12;
          const double ry = dy + (static_cast<int>((h >> 8) % 7u) - 3) * 0.12;
          const int rtx = static_cast<int>(std::floor(CenterX + rx));
          const int rty = static_cast<int>(std::floor(CenterY + ry));
          if (!outsideValley(rtx, rty) && waterSignedDistance(rtx - CenterX + 0.5, rty - CenterY + 0.5) > 0.0) {
            add(PropKind::Reed, rx, ry, static_cast<int>(h & 3u));
          }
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
        // Keep wildflowers off the tight cluster of Oakhaven's 5 starting buildings & wheat.
        if (dx > 84.5 && dx < 89.2 && dy > 50.8 && dy < 57.8) continue;
        if (std::hypot(dx - 71.0, dy - 55.0) < 1.9 || std::hypot(dx - 70.0, dy - 60.0) < 1.9 ||
            std::hypot(dx - 83.0, dy - 54.0) < 1.9 || std::hypot(dx - 82.5, dy - 60.0) < 2.1)
          continue;
        const std::uint32_t h = coordHash(tx, ty, 541u);
        if (h % 4u == 0u) {
          const double fx = dx + (static_cast<int>((h >> 5) % 9u) - 4) * 0.15;
          const double fy = dy + (static_cast<int>((h >> 10) % 9u) - 4) * 0.15;
          const int ftx = static_cast<int>(std::floor(CenterX + fx));
          const int fty = static_cast<int>(std::floor(CenterY + fy));
          if (outsideValley(ftx, fty)) continue;
          bool onHillSlope = false;
          for (const auto& hill : hillTemplates()) {
            const int r = (fty - CenterY) - hill.dy, c = (ftx - CenterX) - hill.dx;
            if (r >= 0 && r < static_cast<int>(hill.rows.size()) &&
                c >= 0 && c < static_cast<int>(hill.rows[static_cast<size_t>(r)].size())) {
              const char m = hill.rows[static_cast<size_t>(r)][static_cast<size_t>(c)];
              if (m >= 'a' && m <= 'c') { onHillSlope = true; break; }
            }
          }
          if (!onHillSlope) add(PropKind::Wildflower, fx, fy, static_cast<int>((h >> 2) % 3u));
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
