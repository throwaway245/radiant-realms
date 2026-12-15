#pragma once

#include "radiant/arc_lands_palette.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace radiant::shadow {

// Atlas key and dimensions for the procedural radial-gradient shadow sprite.
// It is wider than tall to match the horizontally stretched contact shadows
// drawn beneath world objects, and uses the darkest Arc Lands palette color.
inline constexpr const char* kAtlasKey = "shadow_ellipse";
inline constexpr int kTextureWidth = 256;
inline constexpr int kTextureHeight = 128;
inline constexpr std::uint32_t kColor = arclands::kColors[0];
inline constexpr double kDefaultOpacity = 0.54;
inline constexpr double kDefaultAspect = 0.42;

struct Ellipse {
  int cx{};
  int cy{};
  int width{};
  int height{};
  double opacity{kDefaultOpacity};
};

// Smooth radial falloff in [0, 1] from squared normalized radius r^2.
// Peaks at 1 in the center, decreases monotonically outward, and reaches 0
// with zero slope at r = 1 so the quad border never shows a hard edge.
inline double falloff(double radiusSquared) {
  if (radiusSquared <= 0.0) return 1.0;
  if (radiusSquared >= 1.0) return 0.0;
  const double t = 1.0 - radiusSquared;
  return t * t;
}

// Builds an ARGB8888 (0xAARRGGBB) elliptical radial-gradient image matching
// Frontend::ArtImage and GpuCanvas::ImageView.
inline std::vector<std::uint32_t> buildTexture(int width = kTextureWidth,
                                               int height = kTextureHeight,
                                               std::uint32_t rgb = kColor) {
  if (width <= 0 || height <= 0) return {};
  const std::uint32_t color = rgb & 0x00ffffffu;
  std::vector<std::uint32_t> pixels(static_cast<std::size_t>(width) * static_cast<std::size_t>(height), color);
  for (int y = 0; y < height; ++y) {
    // Symmetric numerator keeps mirrored rows/columns identical for any size.
    const double ny = (2.0 * y + 1.0 - height) / height;
    const double ny2 = ny * ny;
    for (int x = 0; x < width; ++x) {
      const double nx = (2.0 * x + 1.0 - width) / width;
      const auto alpha = static_cast<std::uint32_t>(std::lround(falloff(nx * nx + ny2) * 255.0));
      pixels[static_cast<std::size_t>(y) * static_cast<std::size_t>(width) + static_cast<std::size_t>(x)] =
          (alpha << 24) | color;
    }
  }
  return pixels;
}

// Computes a horizontally stretched shadow ellipse centered at (cx, footY)
// and scaled proportionally to the rendered width of an object or sprite.
inline Ellipse ellipseForWidth(int cx, int footY, double objectWidth,
                               double widthScale = 1.25,
                               double aspect = kDefaultAspect,
                               double opacity = kDefaultOpacity) {
  if (objectWidth <= 0.0 || widthScale <= 0.0 || aspect <= 0.0 || opacity <= 0.0) {
    return {cx, footY, 0, 0, 0.0};
  }
  const double clampedAspect = std::min(aspect, 0.9);
  const int width = std::max(2, static_cast<int>(std::lround(objectWidth * widthScale)));
  const int height = std::clamp(static_cast<int>(std::lround(width * clampedAspect)), 1, width - 1);
  return {cx, footY, width, height, std::clamp(opacity, 0.0, 1.0)};
}

}  // namespace radiant::shadow
