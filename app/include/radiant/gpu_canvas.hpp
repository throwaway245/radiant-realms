#pragma once

#ifdef RR_HAS_SDL
#include <SDL3/SDL.h>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace radiant {

class GpuCanvas {
public:
  struct ImageView { const std::uint32_t* pixels{}; int width{}, height{}; };

  explicit GpuCanvas(SDL_GPUDevice* device);
  ~GpuCanvas();
  GpuCanvas(const GpuCanvas&) = delete;
  GpuCanvas& operator=(const GpuCanvas&) = delete;

  bool initialize(const std::unordered_map<std::string, ImageView>& images,
                  int width, int height, SDL_Window* window, const char* shaderDirectory);
  void resize(int width, int height);
  void beginFrame(std::uint32_t clearColor);
  void fill(int x, int y, int width, int height, std::uint32_t argb, Uint8 opacity = 255);
  bool sprite(const std::string& key, int x, int y, int width, int height,
              bool flip = false, Uint8 opacity = 255);
  // Canvas-sized ARGB layer holding the frame's fog. While set, fill() and
  // sprite() emit geometry only for pixels whose fog alpha is exactly zero, so
  // a fog-hidden object is cut per pixel instead of merely covered afterwards.
  void setFogMask(const std::uint32_t* argb, int width, int height);
  void clearFogMask();
  bool present(SDL_Window* window);
  void shutdown();
  bool ready() const { return ready_; }

private:
  struct AtlasRect { float u0{}, v0{}, u1{}, v1{}; };
  struct Vertex { float x{}, y{}, u{}, v{}; Uint8 r{}, g{}, b{}, a{}; };
  struct FillMerge { int x{}, y{}, width{}, height{}; std::uint32_t color{}; Uint8 opacity{}; std::size_t firstVertex{}; bool valid{}; };

  bool createPipeline(const char* shaderDirectory, SDL_Window* window);
  bool createAtlas(const std::unordered_map<std::string, ImageView>& images);
  bool createCanvasTarget();
  bool createPresentationBuffer();
  bool ensureVertexCapacity(std::size_t vertices);
  bool fogMaskActive() const;
  void appendQuad(float x0, float y0, float x1, float y1,
                  float u0, float v0, float u1, float v1,
                  std::uint32_t argb, Uint8 opacity);

  SDL_GPUDevice* device_{};
  SDL_GPUGraphicsPipeline* pipeline_{};
  SDL_GPUSampler* sampler_{};
  SDL_GPUTexture* atlas_{};
  SDL_GPUTexture* canvasTexture_{};
  SDL_GPUBuffer* vertexBuffer_{};
  SDL_GPUTransferBuffer* vertexUpload_{};
  SDL_GPUBuffer* presentationBuffer_{};
  SDL_GPUTextureFormat targetFormat_{SDL_GPU_TEXTUREFORMAT_INVALID};
  Uint32 vertexCapacity_{65536};
  int width_{}, height_{};
  std::uint32_t clearColor_{0xff10151b};
  bool ready_{};
  FillMerge lastFill_{};
  const std::uint32_t* fogMask_{};
  int fogMaskWidth_{}, fogMaskHeight_{};
  std::unordered_map<std::string, AtlasRect> atlasRects_;
  std::vector<Vertex> vertices_;
};

} // namespace radiant
#endif
