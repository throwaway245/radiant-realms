#pragma once

#ifdef RR_HAS_SDL
#include <SDL3/SDL.h>
#include <cstddef>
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
                  int width, int height, SDL_Window* window, const char* shaderDirectory,
                  bool directToWindow = false);
  void resize(int width, int height);
  void beginFrame(std::uint32_t clearColor);
  void fill(int x, int y, int width, int height, std::uint32_t argb, Uint8 opacity = 255);
  bool sprite(const std::string& key, int x, int y, int width, int height,
              bool flip = false, Uint8 opacity = 255);
  bool spriteMasked(const std::string& key, int x, int y, int width, int height,
                    bool flip, Uint8 opacity, const Uint8* fogMask,
                    int fogWidth, int fogHeight);
  bool present(SDL_Window* window, std::uint32_t letterboxColor = 0xff080a10u);
  bool presentDirect(SDL_Window* window, std::uint32_t clearColor);
  bool readPixels(std::vector<Uint8>& pixels, SDL_PixelFormat& format);
  void shutdown();
  bool ready() const { return ready_; }

private:
  struct AtlasRect { float u0{}, v0{}, u1{}, v1{}; };
  struct QuadVertex { float x{}, y{}, u{}, v{}; };
  struct Instance {
    float x0{}, y0{}, x1{}, y1{};
    float u0{}, v0{}, u1{}, v1{};
    Uint8 r{}, g{}, b{}, a{};
  };
  struct FillMerge { int x{}, y{}, width{}, height{}; std::uint32_t color{}; Uint8 opacity{}; std::size_t firstInstance{}; bool valid{}; };

  bool createPipeline(const char* shaderDirectory, SDL_Window* window);
  bool createAtlas(const std::unordered_map<std::string, ImageView>& images);
  bool createQuadBuffer();
  bool createCanvasTarget();
  bool createPresentationBuffer();
  bool ensureInstanceCapacity(std::size_t instances);
  void appendQuad(float x0, float y0, float x1, float y1,
                  float u0, float v0, float u1, float v1,
                  std::uint32_t argb, Uint8 opacity);

  SDL_GPUDevice* device_{};
  SDL_GPUGraphicsPipeline* pipeline_{};
  SDL_GPUSampler* sampler_{};
  SDL_GPUTexture* atlas_{};
  SDL_GPUTexture* canvasTexture_{};
  SDL_GPUBuffer* quadBuffer_{};
  SDL_GPUBuffer* instanceBuffer_{};
  SDL_GPUTransferBuffer* instanceUpload_{};
  SDL_GPUBuffer* presentationBuffer_{};
  SDL_GPUTextureFormat targetFormat_{SDL_GPU_TEXTUREFORMAT_INVALID};
  Uint32 instanceCapacity_{16384};
  int width_{}, height_{};
  std::uint32_t clearColor_{0xff10151b};
  bool ready_{};
  bool directToWindow_{};
  FillMerge lastFill_{};
  std::unordered_map<std::string, AtlasRect> atlasRects_;
  std::vector<Instance> instances_;
};

} // namespace radiant
#endif
