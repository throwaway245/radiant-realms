#pragma once

// Radiant Realms — Ekko-64 palette enforcement.
//
// PROJECT.md requires every pixel-art asset (troops, buildings, tiles, UI,
// effects, ...) to use the Ekko-64 palette:
//   https://lospec.com/palette-list/ekko-64
//
// All graphical files under app/assets are therefore remapped at load time to
// their perceptually nearest Ekko-64 entry. "Perceptual" means the nearest
// neighbour search runs in CIELAB (a human-perception uniform space) rather
// than in raw sRGB: each source colour is converted sRGB -> linear RGB ->
// CIE XYZ (D65) -> CIE Lab, and the palette entry with the smallest DeltaE
// (Euclidean distance in Lab, i.e. CIE76) wins. Alpha is never altered — fully
// transparent texels stay transparent (0) and translucent edges keep their
// coverage while their RGB snaps to the palette.

#include <array>
#include <cmath>
#include <cstdint>
#include <unordered_map>
#include <vector>

namespace radiant::palette {

// The 64 Ekko-64 entries in the canonical lospec order (see
// app/tools/quantize_menu_background.py). Each entry is {R, G, B} in sRGB.
constexpr std::array<std::array<std::uint8_t, 3>, 64> kEkko64 = {{
    {255, 255, 250}, {229, 227, 227}, {186, 178, 182}, {148, 134, 144},
    {107, 96, 110},  {80, 66, 84},    {50, 43, 59},    {30, 27, 39},
    {13, 13, 15},    {79, 69, 64},    {105, 94, 87},   {154, 141, 122},
    {213, 201, 171}, {251, 242, 208}, {181, 174, 145}, {131, 129, 108},
    {90, 92, 88},    {56, 56, 73},    {148, 162, 133}, {115, 131, 105},
    {84, 104, 81},   {55, 76, 70},    {42, 57, 65},    {36, 40, 50},
    {192, 217, 217}, {120, 154, 172}, {86, 113, 131},  {62, 81, 94},
    {245, 219, 147}, {217, 181, 111}, {187, 146, 86},  {156, 116, 68},
    {121, 86, 54},   {85, 59, 44},    {54, 42, 41},    {38, 32, 38},
    {56, 34, 45},    {84, 36, 52},    {117, 43, 57},   {150, 65, 61},
    {181, 98, 70},   {216, 142, 79},  {239, 193, 95},  {194, 183, 82},
    {160, 163, 75},  {126, 137, 64},  {94, 119, 69},   {61, 101, 77},
    {81, 127, 78},   {113, 157, 80},  {151, 189, 86},  {45, 65, 110},
    {59, 105, 146},  {81, 141, 163},  {131, 197, 207}, {190, 251, 251},
    {36, 40, 73},    {55, 43, 84},    {77, 52, 84},    {103, 69, 95},
    {134, 97, 112},  {173, 130, 127}, {231, 177, 158}, {242, 211, 181},
}};

struct Lab {
  double l = 0.0;
  double a = 0.0;
  double b = 0.0;
};

// sRGB (0-255) -> CIELAB (D65, 2-degree observer). The inverse-gamma step is
// what makes the subsequent distance perceptual instead of naive-RGB.
inline Lab srgbToLab(std::uint8_t r8, std::uint8_t g8, std::uint8_t b8) {
  auto toLinear = [](std::uint8_t c8) {
    const double c = static_cast<double>(c8) / 255.0;
    return c <= 0.04045 ? c / 12.92 : std::pow((c + 0.055) / 1.055, 2.4);
  };
  const double r = toLinear(r8);
  const double g = toLinear(g8);
  const double b = toLinear(b8);
  // Linear sRGB -> CIE XYZ (D65 matrix).
  const double x = 0.4124564 * r + 0.3575761 * g + 0.1804375 * b;
  const double y = 0.2126729 * r + 0.7151522 * g + 0.0721750 * b;
  const double z = 0.0193339 * r + 0.1191920 * g + 0.9503041 * b;
  auto f = [](double t) {
    return t > 0.008856 ? std::cbrt(t) : (7.787 * t + 16.0 / 116.0);
  };
  const double fx = f(x / 0.95047);
  const double fy = f(y / 1.00000);
  const double fz = f(z / 1.08883);
  return Lab{116.0 * fy - 16.0, 500.0 * (fx - fy), 200.0 * (fy - fz)};
}

// Lazily computed Lab coordinates of the 64 palette entries. Computed once on
// first use; loading happens on a single thread at startup.
inline const std::array<Lab, 64>& ekkoLabs() {
  static const std::array<Lab, 64> labs = [] {
    std::array<Lab, 64> out{};
    for (std::size_t i = 0; i < kEkko64.size(); ++i)
      out[i] = srgbToLab(kEkko64[i][0], kEkko64[i][1], kEkko64[i][2]);
    return out;
  }();
  return labs;
}

// Nearest Ekko-64 entry for an sRGB triple, returned as packed 0xRRGGBB.
// Results are memoised: sprites reuse a small set of source colours, so the
// per-pixel cost is one hash lookup after the first occurrence.
inline std::uint32_t nearestEkkoRgb(std::uint8_t r, std::uint8_t g, std::uint8_t b) {
  static std::unordered_map<std::uint32_t, std::uint32_t> cache;
  // Reserve on first call so rehashes never invalidate the load-time pass.
  static const bool primed = [] {
    cache.reserve(8192);
    return true;
  }();
  (void)primed;
  const std::uint32_t key =
      (static_cast<std::uint32_t>(r) << 16) | (static_cast<std::uint32_t>(g) << 8) | b;
  const auto hit = cache.find(key);
  if (hit != cache.end()) return hit->second;

  const Lab src = srgbToLab(r, g, b);
  const auto& labs = ekkoLabs();
  std::size_t best = 0;
  double bestDist = -1.0;
  for (std::size_t i = 0; i < labs.size(); ++i) {
    const double dl = src.l - labs[i].l;
    const double da = src.a - labs[i].a;
    const double db = src.b - labs[i].b;
    const double dist = dl * dl + da * da + db * db;  // CIE76 (squared)
    if (bestDist < 0.0 || dist < bestDist) {
      bestDist = dist;
      best = i;
      if (dist == 0.0) break;  // exact palette hit
    }
  }
  const auto& c = kEkko64[best];
  const std::uint32_t packed = (static_cast<std::uint32_t>(c[0]) << 16) |
                               (static_cast<std::uint32_t>(c[1]) << 8) |
                               static_cast<std::uint32_t>(c[2]);
  cache.emplace(key, packed);
  return packed;
}

// Map one ARGB texel (as stored in Frontend::ArtImage, 0xAARRGGBB) to Ekko-64.
// Alpha is preserved; fully transparent texels collapse to 0 so keyed-out
// grass and cliff cutouts never leave coloured halos.
inline std::uint32_t quantizeArgb(std::uint32_t argb) {
  const std::uint32_t alpha = argb >> 24;
  if (alpha == 0) return 0u;
  const auto r = static_cast<std::uint8_t>((argb >> 16) & 255u);
  const auto g = static_cast<std::uint8_t>((argb >> 8) & 255u);
  const auto b = static_cast<std::uint8_t>(argb & 255u);
  return (alpha << 24) | nearestEkkoRgb(r, g, b);
}

// Convenience for opaque sRGB triples: returns 0xFFRRGGBB in the palette.
inline std::uint32_t quantizeOpaque(std::uint8_t r, std::uint8_t g, std::uint8_t b) {
  return 0xff000000u | nearestEkkoRgb(r, g, b);
}

}  // namespace radiant::palette
