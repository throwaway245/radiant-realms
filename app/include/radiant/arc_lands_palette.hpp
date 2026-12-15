#pragma once

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <unordered_map>

// Unofficial Arc Lands master palette (https://lospec.com/palette-list/arc-lands),
// the palette chosen for all Radiant Realms pixel art (see docs/PROJECT.md).
//
// Artwork is snapped to this palette when it is loaded. Matching happens in
// CIELAB, whose Euclidean distance (CIE76 delta E) tracks perceived color
// difference far better than RGB distance, so each source pixel becomes the
// palette color a human would judge closest to it.
namespace radiant::arclands {

inline constexpr std::array<std::uint32_t, 64> kColors = {
    0x14181e, 0x20212a, 0x3a4758, 0x787c7f, 0x848492, 0xb2c7d1, 0xd7e3cb, 0xe8e8e4,
    0xfaf0d7, 0x8b344e, 0x7c2935, 0x825356, 0xcc3838, 0xe0513e, 0xd8897a, 0xe19485,
    0xf0644b, 0xa86756, 0x69432f, 0xf8ceaf, 0x9d6532, 0xaa6f37, 0xca8d4c, 0xf1a632,
    0xf3c100, 0xf5d95c, 0x909436, 0xb1b642, 0xb1c34f, 0x6fa14a, 0x91cc6a, 0x6ead57,
    0x4c9046, 0x31523a, 0x16a56e, 0x477362, 0x518471, 0x528f86, 0x87d8dc, 0x47b7c7,
    0x126d80, 0x23b8e2, 0x0091d8, 0x2b74b9, 0x22598f, 0x9daec4, 0x2c7cdd, 0x435267,
    0x265ca9, 0x4c5c75, 0x4c6389, 0x2f3d5a, 0x30406c, 0x838cad, 0x67657e, 0x2a2644,
    0x443158, 0x76588c, 0xb395c8, 0xdb95d7, 0xac52a8, 0x722d6f, 0x933a65, 0x6b4551,
};

struct Lab {
  float l, a, b;
};

inline float srgbToLinear(float c) {
  return c <= 0.04045f ? c / 12.92f : std::pow((c + 0.055f) / 1.055f, 2.4f);
}

// sRGB (D65) -> CIELAB.
inline Lab rgbToLab(std::uint8_t r, std::uint8_t g, std::uint8_t b) {
  const float lr = srgbToLinear(r / 255.f);
  const float lg = srgbToLinear(g / 255.f);
  const float lb = srgbToLinear(b / 255.f);
  const float x = (0.4124564f * lr + 0.3575761f * lg + 0.1804375f * lb) / 0.95047f;
  const float y = (0.2126729f * lr + 0.7151522f * lg + 0.0721750f * lb);
  const float z = (0.0193339f * lr + 0.1191920f * lg + 0.9503041f * lb) / 1.08883f;
  const auto f = [](float t) { return t > 0.008856f ? std::cbrt(t) : 7.787f * t + 16.f / 116.f; };
  const float fx = f(x), fy = f(y), fz = f(z);
  return {116.f * fy - 16.f, 500.f * (fx - fy), 200.f * (fy - fz)};
}

inline const std::array<Lab, kColors.size()>& paletteLab() {
  static const std::array<Lab, kColors.size()> table = [] {
    std::array<Lab, kColors.size()> result{};
    for (std::size_t i = 0; i < kColors.size(); ++i) {
      const std::uint32_t c = kColors[i];
      result[i] = rgbToLab(static_cast<std::uint8_t>(c >> 16), static_cast<std::uint8_t>(c >> 8),
                           static_cast<std::uint8_t>(c));
    }
    return result;
  }();
  return table;
}

// Returns the Arc Lands color (0xRRGGBB) that is perceptually closest to the input.
// Results are memoised because sprite sheets reuse a small set of colors heavily.
inline std::uint32_t nearest(std::uint8_t r, std::uint8_t g, std::uint8_t b) {
  static std::unordered_map<std::uint32_t, std::uint32_t> cache;
  const std::uint32_t key = (static_cast<std::uint32_t>(r) << 16) | (static_cast<std::uint32_t>(g) << 8) | b;
  if (const auto found = cache.find(key); found != cache.end()) return found->second;

  const Lab target = rgbToLab(r, g, b);
  const auto& table = paletteLab();
  std::size_t best = 0;
  float bestDistance = 1e30f;
  for (std::size_t i = 0; i < table.size(); ++i) {
    const float dl = table[i].l - target.l;
    const float da = table[i].a - target.a;
    const float db = table[i].b - target.b;
    const float distance = dl * dl + da * da + db * db;
    if (distance < bestDistance) {
      bestDistance = distance;
      best = i;
    }
  }
  const std::uint32_t result = kColors[best];
  cache.emplace(key, result);
  return result;
}

}  // namespace radiant::arclands
