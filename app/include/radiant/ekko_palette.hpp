#pragma once

#include <array>
#include <cmath>
#include <cstdint>
#include <unordered_map>

// Ekko-64 master palette (https://lospec.com/palette-list/ekko-64), the palette
// chosen for all Radiant Realms pixel art (see docs/PROJECT.md).
//
// Artwork is snapped to this palette when it is loaded. Matching happens in
// CIELAB, whose Euclidean distance (CIE76 delta E) tracks perceived color
// difference far better than RGB distance, so each source pixel becomes the
// palette color a human would judge closest to it.
namespace radiant::ekko {

inline constexpr std::array<std::uint32_t, 64> kColors = {
    0xfffffa, 0xe5e3e3, 0xbab2b6, 0x948690, 0x6b606e, 0x504254, 0x322b3b, 0x1e1b27,
    0x0d0d0f, 0x4f4540, 0x695e57, 0x9a8d7a, 0xd5c9ab, 0xfbf2d0, 0xb5ae91, 0x83816c,
    0x5a5c58, 0x383849, 0x94a285, 0x738369, 0x546851, 0x374c46, 0x2a3941, 0x242832,
    0xc0d9d9, 0x789aac, 0x567183, 0x3e515e, 0xf5db93, 0xd9b56f, 0xbb9256, 0x9c7444,
    0x795636, 0x553b2c, 0x362a29, 0x262026, 0x38222d, 0x542434, 0x752b39, 0x96413d,
    0xb56246, 0xd88e4f, 0xefc15f, 0xc2b752, 0xa0a34b, 0x7e8940, 0x5e7745, 0x3d654d,
    0x517f4e, 0x719d50, 0x97bd56, 0x2d416e, 0x3b6992, 0x518da3, 0x83c5cf, 0xbefbfb,
    0x242849, 0x372b54, 0x4d3454, 0x67455f, 0x866170, 0xad827f, 0xe7b19e, 0xf2d3b5,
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

inline const std::array<Lab, 64>& paletteLab() {
  static const std::array<Lab, 64> table = [] {
    std::array<Lab, 64> result{};
    for (size_t i = 0; i < kColors.size(); ++i) {
      const std::uint32_t c = kColors[i];
      result[i] = rgbToLab(static_cast<std::uint8_t>(c >> 16), static_cast<std::uint8_t>(c >> 8),
                           static_cast<std::uint8_t>(c));
    }
    return result;
  }();
  return table;
}

// Returns the Ekko-64 color (0xRRGGBB) that is perceptually closest to the input.
// Results are memoised because sprite sheets reuse a small set of colors heavily.
inline std::uint32_t nearest(std::uint8_t r, std::uint8_t g, std::uint8_t b) {
  static std::unordered_map<std::uint32_t, std::uint32_t> cache;
  const std::uint32_t key = (static_cast<std::uint32_t>(r) << 16) | (static_cast<std::uint32_t>(g) << 8) | b;
  if (const auto found = cache.find(key); found != cache.end()) return found->second;

  const Lab target = rgbToLab(r, g, b);
  const auto& table = paletteLab();
  size_t best = 0;
  float bestDistance = 1e30f;
  for (size_t i = 0; i < table.size(); ++i) {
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

}  // namespace radiant::ekko
