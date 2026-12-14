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
  bool uploadFogTexture(const std::uint32_t* pixels);
  void fogOverlay();
  bool sprite(const std::string& key, int x, int y, int width, int height,
              bool flip = false, Uint8 opacity = 255);
  bool spriteMasked(const std::string& key, int x, int y, int width, int height,
                    bool flip, Uint8 opacity, const std::uint32_t* fogPixels,
                    int fogWidth, int fogHeight);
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
  bool createFogTexture();
  bool createPresentationBuffer();
  bool ensureVertexCapacity(std::size_t vertices);
  void appendQuad(float x0, float y0, float x1, float y1,
                  float u0, float v0, float u1, float v1,
                  std::uint32_t argb, Uint8 opacity);

  SDL_GPUDevice* device_{};
  SDL_GPUGraphicsPipeline* pipeline_{};
  SDL_GPUSampler* sampler_{};
  SDL_GPUTexture* atlas_{};
  SDL_GPUTexture* canvasTexture_{};
  SDL_GPUTexture* fogTexture_{};
  SDL_GPUTransferBuffer* fogUpload_{};
  SDL_GPUBuffer* vertexBuffer_{};
  SDL_GPUTransferBuffer* vertexUpload_{};
  SDL_GPUBuffer* presentationBuffer_{};
  SDL_GPUTextureFormat targetFormat_{SDL_GPU_TEXTUREFORMAT_INVALID};
  Uint32 vertexCapacity_{65536};
  int width_{}, height_{};
  std::uint32_t clearColor_{0xff10151b};
  bool ready_{};
  bool hasFogOverlay_{};
  std::size_t fogOverlayStart_{}, fogOverlayEnd_{};
  FillMerge lastFill_{};
  std::unordered_map<std::string, AtlasRect> atlasRects_;
  std::vector<Vertex> vertices_;
};

} // namespace radiant
#endif
