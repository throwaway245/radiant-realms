#include "radiant/gpu_canvas.hpp"

#ifdef RR_HAS_SDL
#include <algorithm>
#include <array>
#include <cstring>
#include <fstream>
#include <iostream>
#include <limits>

namespace radiant {
namespace {
std::vector<Uint8> readBinary(const std::string& path) {
  std::ifstream file(path, std::ios::binary | std::ios::ate);
  if (!file) return {};
  const auto size = file.tellg();
  if (size <= 0) return {};
  std::vector<Uint8> bytes(static_cast<std::size_t>(size));
  file.seekg(0);
  file.read(reinterpret_cast<char*>(bytes.data()), size);
  return file ? bytes : std::vector<Uint8>{};
}

bool loadShaderPair(SDL_GPUDevice* device, const std::string& directory,
                    const char* suffix, SDL_GPUShaderFormat format,
                    SDL_GPUShader*& vertex, SDL_GPUShader*& fragment) {
  auto vs = readBinary(directory + "/scene.vs." + suffix);
  auto ps = readBinary(directory + "/scene.ps." + suffix);
  if (vs.empty() || ps.empty()) return false;
  SDL_GPUShaderCreateInfo info{};
  info.code = vs.data(); info.code_size = vs.size(); info.entrypoint = "VSMain";
  info.format = format; info.stage = SDL_GPU_SHADERSTAGE_VERTEX;
  vertex = SDL_CreateGPUShader(device, &info);
  if (!vertex) return false;
  info.code = ps.data(); info.code_size = ps.size(); info.entrypoint = "PSMain";
  info.stage = SDL_GPU_SHADERSTAGE_FRAGMENT; info.num_samplers = 1;
  fragment = SDL_CreateGPUShader(device, &info);
  if (!fragment) { SDL_ReleaseGPUShader(device, vertex); vertex = nullptr; return false; }
  return true;
}
}

GpuCanvas::GpuCanvas(SDL_GPUDevice* device) : device_(device) { instances_.reserve(instanceCapacity_); }
GpuCanvas::~GpuCanvas() { shutdown(); }

bool GpuCanvas::initialize(const std::unordered_map<std::string, ImageView>& images,
                           int width, int height, SDL_Window* window, const char* shaderDirectory,
                           bool directToWindow) {
  if (!device_ || !shaderDirectory) return false;
  directToWindow_ = directToWindow;
  width_ = std::max(1, width); height_ = std::max(1, height);
  if (!createPipeline(shaderDirectory, window) || !createAtlas(images) ||
      !ensureInstanceCapacity(instanceCapacity_) || !createQuadBuffer() ||
      (!directToWindow_ && (!createCanvasTarget() || !createPresentationBuffer()))) {
    shutdown();
    return false;
  }
  ready_ = true;
  return true;
}

bool GpuCanvas::createPipeline(const char* shaderDirectory, SDL_Window* window) {
  SDL_GPUShader *vs = nullptr, *ps = nullptr;
  const SDL_GPUShaderFormat supported = SDL_GetGPUShaderFormats(device_);
  bool loaded = false;
  if ((supported & SDL_GPU_SHADERFORMAT_MSL) &&
      loadShaderPair(device_, shaderDirectory, "msl", SDL_GPU_SHADERFORMAT_MSL, vs, ps)) loaded = true;
  if ((supported & SDL_GPU_SHADERFORMAT_SPIRV) &&
      !loaded && loadShaderPair(device_, shaderDirectory, "spv", SDL_GPU_SHADERFORMAT_SPIRV, vs, ps)) loaded = true;
  if (!loaded && (supported & SDL_GPU_SHADERFORMAT_DXIL) &&
      loadShaderPair(device_, shaderDirectory, "dxil", SDL_GPU_SHADERFORMAT_DXIL, vs, ps)) loaded = true;
  if (!loaded) { SDL_Log("No compatible Radiant Realms SDL_GPU shaders in %s", shaderDirectory); return false; }

  const SDL_GPUVertexBufferDescription buffers[] = {
    {0, sizeof(QuadVertex), SDL_GPU_VERTEXINPUTRATE_VERTEX, 0},
    {1, sizeof(Instance), SDL_GPU_VERTEXINPUTRATE_INSTANCE, 0}
  };
  const SDL_GPUVertexAttribute attributes[] = {
    {0, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2, static_cast<Uint32>(offsetof(QuadVertex, x))},
    {1, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2, static_cast<Uint32>(offsetof(QuadVertex, u))},
    {2, 1, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4, static_cast<Uint32>(offsetof(Instance, x0))},
    {3, 1, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4, static_cast<Uint32>(offsetof(Instance, u0))},
    {4, 1, SDL_GPU_VERTEXELEMENTFORMAT_UBYTE4_NORM, static_cast<Uint32>(offsetof(Instance, r))}
  };
  SDL_GPUColorTargetBlendState blend{};
  blend.src_color_blendfactor = SDL_GPU_BLENDFACTOR_SRC_ALPHA;
  blend.dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
  blend.color_blend_op = SDL_GPU_BLENDOP_ADD;
  blend.src_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
  blend.dst_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
  blend.alpha_blend_op = SDL_GPU_BLENDOP_ADD;
  blend.enable_blend = true;
  SDL_GPUColorTargetDescription target{};
  target.format = SDL_GetGPUSwapchainTextureFormat(device_, window);
  if (target.format == SDL_GPU_TEXTUREFORMAT_INVALID) target.format = SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM;
  targetFormat_ = target.format;
  target.blend_state = blend;
  SDL_GPUGraphicsPipelineCreateInfo create{};
  create.vertex_shader = vs; create.fragment_shader = ps;
  create.vertex_input_state = {buffers, 2, attributes, 5};
  create.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLESTRIP;
  create.rasterizer_state.fill_mode = SDL_GPU_FILLMODE_FILL;
  create.rasterizer_state.cull_mode = SDL_GPU_CULLMODE_NONE;
  create.rasterizer_state.front_face = SDL_GPU_FRONTFACE_COUNTER_CLOCKWISE;
  create.multisample_state.sample_count = SDL_GPU_SAMPLECOUNT_1;
  create.target_info.color_target_descriptions = &target;
  create.target_info.num_color_targets = 1;
  pipeline_ = SDL_CreateGPUGraphicsPipeline(device_, &create);
  SDL_ReleaseGPUShader(device_, vs); SDL_ReleaseGPUShader(device_, ps);
  if (!pipeline_) { SDL_Log("SDL_GPU pipeline creation failed: %s", SDL_GetError()); return false; }

  SDL_GPUSamplerCreateInfo sampler{};
  const SDL_GPUFilter filter = directToWindow_ ? SDL_GPU_FILTER_LINEAR : SDL_GPU_FILTER_NEAREST;
  sampler.min_filter = sampler.mag_filter = filter;
  sampler.mipmap_mode = SDL_GPU_SAMPLERMIPMAPMODE_NEAREST;
  sampler.address_mode_u = sampler.address_mode_v = sampler.address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
  sampler.max_anisotropy = 1.0f; sampler.compare_op = SDL_GPU_COMPAREOP_ALWAYS;
  sampler_ = SDL_CreateGPUSampler(device_, &sampler);
  return sampler_ != nullptr;
}

bool GpuCanvas::createAtlas(const std::unordered_map<std::string, ImageView>& images) {
  constexpr Uint32 atlasSize = 2048;
  constexpr Uint32 gutter = 1;
  std::vector<Uint8> pixels(static_cast<std::size_t>(atlasSize) * atlasSize * 4, 0);
  // A solid white texel lets rectangles and bitmap text share the sprite batch.
  pixels[0] = pixels[1] = pixels[2] = pixels[3] = 255;
  // Pack tallest images first so shelf layout is compact and deterministic
  // across standard-library unordered_map iteration orders.
  std::vector<const std::pair<const std::string, ImageView>*> ordered;
  ordered.reserve(images.size());
  for (const auto& item : images) ordered.push_back(&item);
  std::sort(ordered.begin(), ordered.end(), [](const auto* a, const auto* b) {
    if (a->second.height != b->second.height) return a->second.height > b->second.height;
    if (a->second.width != b->second.width) return a->second.width > b->second.width;
    return a->first < b->first;
  });
  Uint32 x = 2, y = 1, rowHeight = 0;
  for (const auto* entry : ordered) {
    const auto& item = *entry;
    const auto& image = item.second;
    if (!image.pixels || image.width <= 0 || image.height <= 0 || image.width + 2 > static_cast<int>(atlasSize)) continue;
    if (x + static_cast<Uint32>(image.width) + gutter > atlasSize) { x = 1; y += rowHeight + 2; rowHeight = 0; }
    if (y + static_cast<Uint32>(image.height) + gutter > atlasSize) { SDL_Log("SDL_GPU atlas is full; omitted art '%s'", item.first.c_str()); continue; }
    atlasRects_[item.first] = {static_cast<float>(x) / atlasSize, static_cast<float>(y) / atlasSize,
      static_cast<float>(x + image.width) / atlasSize, static_cast<float>(y + image.height) / atlasSize};
    for (int iy = 0; iy < image.height; ++iy) for (int ix = 0; ix < image.width; ++ix) {
      const std::uint32_t p = image.pixels[static_cast<std::size_t>(iy) * image.width + ix];
      const auto offset = (static_cast<std::size_t>(y + iy) * atlasSize + x + ix) * 4;
      pixels[offset] = static_cast<Uint8>(p >> 16); pixels[offset + 1] = static_cast<Uint8>(p >> 8);
      pixels[offset + 2] = static_cast<Uint8>(p); pixels[offset + 3] = static_cast<Uint8>(p >> 24);
    }
    x += static_cast<Uint32>(image.width) + 2; rowHeight = std::max(rowHeight, static_cast<Uint32>(image.height));
  }
  SDL_GPUTextureCreateInfo textureInfo{};
  textureInfo.type = SDL_GPU_TEXTURETYPE_2D; textureInfo.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
  textureInfo.usage = SDL_GPU_TEXTUREUSAGE_SAMPLER; textureInfo.width = textureInfo.height = atlasSize;
  textureInfo.layer_count_or_depth = textureInfo.num_levels = 1; textureInfo.sample_count = SDL_GPU_SAMPLECOUNT_1;
  atlas_ = SDL_CreateGPUTexture(device_, &textureInfo);
  SDL_GPUTransferBufferCreateInfo transferInfo{};
  transferInfo.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD; transferInfo.size = static_cast<Uint32>(pixels.size());
  SDL_GPUTransferBuffer* transfer = SDL_CreateGPUTransferBuffer(device_, &transferInfo);
  if (!atlas_ || !transfer) { if (transfer) SDL_ReleaseGPUTransferBuffer(device_, transfer); return false; }
  auto* mapped = static_cast<Uint8*>(SDL_MapGPUTransferBuffer(device_, transfer, false));
  if (!mapped) { SDL_ReleaseGPUTransferBuffer(device_, transfer); return false; }
  std::memcpy(mapped, pixels.data(), pixels.size()); SDL_UnmapGPUTransferBuffer(device_, transfer);
  SDL_GPUCommandBuffer* command = SDL_AcquireGPUCommandBuffer(device_);
  if (!command) { SDL_ReleaseGPUTransferBuffer(device_, transfer); return false; }
  SDL_GPUCopyPass* copy = SDL_BeginGPUCopyPass(command);
  SDL_GPUTextureTransferInfo source{transfer, 0, atlasSize, atlasSize};
  SDL_GPUTextureRegion destination{atlas_, 0, 0, 0, 0, 0, atlasSize, atlasSize, 1};
  SDL_UploadToGPUTexture(copy, &source, &destination, false);
  SDL_EndGPUCopyPass(copy);
  const bool submitted = SDL_SubmitGPUCommandBuffer(command);
  SDL_ReleaseGPUTransferBuffer(device_, transfer);
  return submitted;
}

bool GpuCanvas::createCanvasTarget() {
  if (canvasTexture_) SDL_ReleaseGPUTexture(device_, canvasTexture_);
  SDL_GPUTextureCreateInfo info{};
  info.type = SDL_GPU_TEXTURETYPE_2D;
  info.format = targetFormat_;
  info.usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER;
  info.width = static_cast<Uint32>(width_);
  info.height = static_cast<Uint32>(height_);
  info.layer_count_or_depth = info.num_levels = 1;
  info.sample_count = SDL_GPU_SAMPLECOUNT_1;
  canvasTexture_ = SDL_CreateGPUTexture(device_, &info);
  return canvasTexture_ != nullptr;
}

bool GpuCanvas::createQuadBuffer() {
  const QuadVertex quad[] = {
    {0, 0, 0, 0}, {1, 0, 1, 0}, {0, 1, 0, 1}, {1, 1, 1, 1}
  };
  const Uint32 byteSize = static_cast<Uint32>(sizeof(quad));
  SDL_GPUBufferCreateInfo bufferInfo{};
  bufferInfo.usage = SDL_GPU_BUFFERUSAGE_VERTEX;
  bufferInfo.size = byteSize;
  quadBuffer_ = SDL_CreateGPUBuffer(device_, &bufferInfo);
  SDL_GPUTransferBufferCreateInfo transferInfo{};
  transferInfo.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
  transferInfo.size = byteSize;
  SDL_GPUTransferBuffer* transfer = SDL_CreateGPUTransferBuffer(device_, &transferInfo);
  if (!quadBuffer_ || !transfer) {
    if (transfer) SDL_ReleaseGPUTransferBuffer(device_, transfer);
    return false;
  }
  void* memory = SDL_MapGPUTransferBuffer(device_, transfer, false);
  if (!memory) { SDL_ReleaseGPUTransferBuffer(device_, transfer); return false; }
  std::memcpy(memory, quad, byteSize);
  SDL_UnmapGPUTransferBuffer(device_, transfer);
  SDL_GPUCommandBuffer* command = SDL_AcquireGPUCommandBuffer(device_);
  if (!command) { SDL_ReleaseGPUTransferBuffer(device_, transfer); return false; }
  SDL_GPUCopyPass* copy = SDL_BeginGPUCopyPass(command);
  SDL_GPUTransferBufferLocation source{transfer, 0};
  SDL_GPUBufferRegion destination{quadBuffer_, 0, byteSize};
  SDL_UploadToGPUBuffer(copy, &source, &destination, false);
  SDL_EndGPUCopyPass(copy);
  const bool submitted = SDL_SubmitGPUCommandBuffer(command);
  SDL_ReleaseGPUTransferBuffer(device_, transfer);
  return submitted;
}

bool GpuCanvas::createPresentationBuffer() {
  const Instance presentation{-1, 1, 1, -1, 0, 0, 1, 1, 255, 255, 255, 255};
  const Uint32 byteSize = static_cast<Uint32>(sizeof(presentation));
  SDL_GPUBufferCreateInfo bufferInfo{SDL_GPU_BUFFERUSAGE_VERTEX, byteSize, 0};
  presentationBuffer_ = SDL_CreateGPUBuffer(device_, &bufferInfo);
  SDL_GPUTransferBufferCreateInfo transferInfo{SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD, byteSize, 0};
  SDL_GPUTransferBuffer* transfer = SDL_CreateGPUTransferBuffer(device_, &transferInfo);
  if (!presentationBuffer_ || !transfer) {
    if (transfer) SDL_ReleaseGPUTransferBuffer(device_, transfer);
    return false;
  }
  void* memory = SDL_MapGPUTransferBuffer(device_, transfer, false);
  if (!memory) { SDL_ReleaseGPUTransferBuffer(device_, transfer); return false; }
  std::memcpy(memory, &presentation, byteSize);
  SDL_UnmapGPUTransferBuffer(device_, transfer);
  SDL_GPUCommandBuffer* command = SDL_AcquireGPUCommandBuffer(device_);
  if (!command) { SDL_ReleaseGPUTransferBuffer(device_, transfer); return false; }
  SDL_GPUCopyPass* copy = SDL_BeginGPUCopyPass(command);
  SDL_GPUTransferBufferLocation source{transfer, 0};
  SDL_GPUBufferRegion destination{presentationBuffer_, 0, byteSize};
  SDL_UploadToGPUBuffer(copy, &source, &destination, false);
  SDL_EndGPUCopyPass(copy);
  const bool submitted = SDL_SubmitGPUCommandBuffer(command);
  SDL_ReleaseGPUTransferBuffer(device_, transfer);
  return submitted;
}

bool GpuCanvas::ensureInstanceCapacity(std::size_t instances) {
  const Uint32 maxCapacity = std::numeric_limits<Uint32>::max() / sizeof(Instance);
  if (instances > maxCapacity) return false;
  Uint32 desired = instanceCapacity_;
  while (desired < instances) {
    desired = desired > maxCapacity / 2 ? maxCapacity : desired * 2;
    if (desired == 0) return false;
  }
  if (instanceBuffer_ && desired == instanceCapacity_) return true;
  const Uint32 byteSize = desired * static_cast<Uint32>(sizeof(Instance));
  SDL_GPUBufferCreateInfo bufferInfo{SDL_GPU_BUFFERUSAGE_VERTEX, byteSize, 0};
  SDL_GPUTransferBufferCreateInfo transferInfo{SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD, byteSize, 0};
  SDL_GPUBuffer* newBuffer = SDL_CreateGPUBuffer(device_, &bufferInfo);
  SDL_GPUTransferBuffer* newUpload = SDL_CreateGPUTransferBuffer(device_, &transferInfo);
  if (!newBuffer || !newUpload) {
    if (newBuffer) SDL_ReleaseGPUBuffer(device_, newBuffer);
    if (newUpload) SDL_ReleaseGPUTransferBuffer(device_, newUpload);
    return false;
  }
  if (instanceBuffer_) SDL_ReleaseGPUBuffer(device_, instanceBuffer_);
  if (instanceUpload_) SDL_ReleaseGPUTransferBuffer(device_, instanceUpload_);
  instanceBuffer_ = newBuffer;
  instanceUpload_ = newUpload;
  instanceCapacity_ = desired;
  return true;
}

void GpuCanvas::resize(int width, int height) {
  width = std::max(1, width); height = std::max(1, height);
  if (width == width_ && height == height_) return;
  if (directToWindow_) {
    width_ = width; height_ = height;
    return;
  }
  SDL_WaitForGPUIdle(device_);
  width_ = width; height_ = height;
  createCanvasTarget();
}
void GpuCanvas::beginFrame(std::uint32_t clearColor) {
  instances_.clear();
  lastFill_.valid = false;
  clearColor_ = clearColor;
}
void GpuCanvas::appendQuad(float x0, float y0, float x1, float y1,
                           float u0, float v0, float u1, float v1,
                           std::uint32_t argb, Uint8 opacity) {
  if (!ready_ && !pipeline_) return;
  const float nx0 = x0 * (2.0f / width_) - 1.0f, nx1 = x1 * (2.0f / width_) - 1.0f;
  const float ny0 = 1.0f - y0 * (2.0f / height_), ny1 = 1.0f - y1 * (2.0f / height_);
  const Uint8 a = static_cast<Uint8>(((argb >> 24) & 255) * opacity / 255);
  const Uint8 r = static_cast<Uint8>(argb >> 16), g = static_cast<Uint8>(argb >> 8), b = static_cast<Uint8>(argb);
  instances_.push_back({nx0, ny0, nx1, ny1, u0, v0, u1, v1, r, g, b, a});
}
void GpuCanvas::fill(int x, int y, int width, int height, std::uint32_t color, Uint8 opacity) {
  if (width <= 0 || height <= 0 || !pipeline_) return;
  if(lastFill_.valid&&lastFill_.y==y&&lastFill_.height==height&&lastFill_.color==color&&lastFill_.opacity==opacity&&
     (x==lastFill_.x+lastFill_.width||x+width==lastFill_.x)){
    const int left=std::min(x,lastFill_.x),right=std::max(x+width,lastFill_.x+lastFill_.width);
    lastFill_.x=left;lastFill_.width=right-left;
    const float nx0=left*(2.0f/width_)-1.0f,nx1=right*(2.0f/width_)-1.0f;
    Instance& instance=instances_[lastFill_.firstInstance];
    instance.x0=nx0;
    instance.x1=nx1;
    return;
  }
  const float u = 0.5f / 2048.0f, v = 0.5f / 2048.0f;
  const std::size_t firstInstance=instances_.size();
  appendQuad(static_cast<float>(x), static_cast<float>(y), static_cast<float>(x + width), static_cast<float>(y + height), u, v, u, v, color, opacity);
  lastFill_={x,y,width,height,color,opacity,firstInstance,true};
}
bool GpuCanvas::sprite(const std::string& key, int x, int y, int width, int height, bool flip, Uint8 opacity) {
  const auto it = atlasRects_.find(key);
  if (it == atlasRects_.end() || width <= 0 || height <= 0 || opacity == 0) return false;
  lastFill_.valid=false;
  const auto& r = it->second;
  appendQuad(static_cast<float>(x), static_cast<float>(y), static_cast<float>(x + width), static_cast<float>(y + height),
    flip ? r.u1 : r.u0, r.v0, flip ? r.u0 : r.u1, r.v1, 0xffffffffu, opacity);
  return true;
}
bool GpuCanvas::spriteMasked(const std::string& key, int x, int y, int width, int height,
                             bool flip, Uint8 opacity, const Uint8* fogMask,
                             int fogWidth, int fogHeight) {
  const auto it = atlasRects_.find(key);
  if (it == atlasRects_.end() || width <= 0 || height <= 0 || opacity == 0) return false;
  if (!fogMask || fogWidth <= 0 || fogHeight <= 0) return true;
  lastFill_.valid = false;
  const int x0 = std::max(0, x), y0 = std::max(0, y);
  const int x1 = std::min({width_, fogWidth, x + width});
  const int y1 = std::min({height_, fogHeight, y + height});
  if (x0 >= x1 || y0 >= y1) return true;

  const auto& rect = it->second;
  const float du = rect.u1 - rect.u0, dv = rect.v1 - rect.v0;
  const float inverseWidth = 1.0f / width, inverseHeight = 1.0f / height;
  // Split each scanline at fog boundaries while retaining the sprite's atlas UVs.
  for (int py = y0; py < y1; ++py) {
    const float v0 = rect.v0 + (py - y) * inverseHeight * dv;
    const float v1 = rect.v0 + (py + 1 - y) * inverseHeight * dv;
    int runStart = -1;
    for (int px = x0; px <= x1; ++px) {
      const bool visible = px < x1 && fogMask[static_cast<std::size_t>(py) * fogWidth + px] == 0;
      if (visible && runStart < 0) runStart = px;
      if (!visible && runStart >= 0) {
        const float start = (runStart - x) * inverseWidth;
        const float end = (px - x) * inverseWidth;
        const float u0 = flip ? rect.u1 - start * du : rect.u0 + start * du;
        const float u1 = flip ? rect.u1 - end * du : rect.u0 + end * du;
        appendQuad(static_cast<float>(runStart), static_cast<float>(py), static_cast<float>(px),
                   static_cast<float>(py + 1), u0, v0, u1, v1, 0xffffffffu, opacity);
        runStart = -1;
      }
    }
  }
  return true;
}

bool GpuCanvas::present(SDL_Window* window, std::uint32_t letterboxColor) {
  if (!ready_ || directToWindow_ || !window) return false;
  SDL_GPUCommandBuffer* command = SDL_AcquireGPUCommandBuffer(device_);
  if (!command) return false;
  SDL_GPUTexture* swapchain = nullptr; Uint32 pixelWidth = 0, pixelHeight = 0;
  if (!SDL_AcquireGPUSwapchainTexture(command, window, &swapchain, &pixelWidth, &pixelHeight)) {
    SDL_CancelGPUCommandBuffer(command); return false;
  }
  if (!swapchain) return SDL_SubmitGPUCommandBuffer(command);
  if (!instances_.empty()) {
    if (!ensureInstanceCapacity(instances_.size())) { SDL_CancelGPUCommandBuffer(command); return false; }
    void* memory = SDL_MapGPUTransferBuffer(device_, instanceUpload_, true);
    if (!memory) { SDL_CancelGPUCommandBuffer(command); return false; }
    const Uint32 byteSize = static_cast<Uint32>(instances_.size() * sizeof(Instance));
    std::memcpy(memory, instances_.data(), byteSize);
    SDL_UnmapGPUTransferBuffer(device_, instanceUpload_);
    SDL_GPUCopyPass* copy = SDL_BeginGPUCopyPass(command);
    SDL_GPUTransferBufferLocation source{instanceUpload_, 0};
    SDL_GPUBufferRegion destination{instanceBuffer_, 0, byteSize};
    SDL_UploadToGPUBuffer(copy, &source, &destination, true);
    SDL_EndGPUCopyPass(copy);
  }
  SDL_GPUColorTargetInfo canvasTarget{};
  canvasTarget.texture = canvasTexture_;
  canvasTarget.clear_color = {static_cast<float>((clearColor_ >> 16) & 255) / 255.0f,
                              static_cast<float>((clearColor_ >> 8) & 255) / 255.0f,
                              static_cast<float>(clearColor_ & 255) / 255.0f,
                              static_cast<float>((clearColor_ >> 24) & 255) / 255.0f};
  canvasTarget.load_op = SDL_GPU_LOADOP_CLEAR; canvasTarget.store_op = SDL_GPU_STOREOP_STORE;
  canvasTarget.cycle = true;
  SDL_GPURenderPass* pass = SDL_BeginGPURenderPass(command, &canvasTarget, 1, nullptr);
  if (!pass) { SDL_CancelGPUCommandBuffer(command); return false; }
  if (!instances_.empty()) {
    SDL_BindGPUGraphicsPipeline(pass, pipeline_);
    const SDL_GPUBufferBinding bindings[] = {{quadBuffer_, 0}, {instanceBuffer_, 0}};
    SDL_BindGPUVertexBuffers(pass, 0, bindings, 2);
    const SDL_GPUTextureSamplerBinding atlasSampler{atlas_, sampler_};
    SDL_BindGPUFragmentSamplers(pass, 0, &atlasSampler, 1);
    SDL_DrawGPUPrimitives(pass, 4, static_cast<Uint32>(instances_.size()), 0, 0);
  }
  SDL_EndGPURenderPass(pass);

  // The scene and HUD are now a single fixed-resolution image. Sample that
  // image with a nearest filter into a centered 16:9 viewport on the window.
  SDL_GPUColorTargetInfo outputTarget{};
  outputTarget.texture = swapchain;
  outputTarget.clear_color = {static_cast<float>((letterboxColor >> 16) & 255) / 255.0f,
                              static_cast<float>((letterboxColor >> 8) & 255) / 255.0f,
                              static_cast<float>(letterboxColor & 255) / 255.0f,
                              static_cast<float>((letterboxColor >> 24) & 255) / 255.0f};
  outputTarget.load_op = SDL_GPU_LOADOP_CLEAR; outputTarget.store_op = SDL_GPU_STOREOP_STORE;
  SDL_GPURenderPass* output = SDL_BeginGPURenderPass(command, &outputTarget, 1, nullptr);
  if (!output) { SDL_CancelGPUCommandBuffer(command); return false; }
  const float scale = std::min(static_cast<float>(pixelWidth) / width_, static_cast<float>(pixelHeight) / height_);
  const SDL_GPUViewport viewport{(pixelWidth - width_ * scale) * .5f,
                                 (pixelHeight - height_ * scale) * .5f,
                                 width_ * scale, height_ * scale, 0.0f, 1.0f};
  SDL_SetGPUViewport(output, &viewport);
  SDL_BindGPUGraphicsPipeline(output, pipeline_);
  const SDL_GPUBufferBinding presentBindings[] = {{quadBuffer_, 0}, {presentationBuffer_, 0}};
  SDL_BindGPUVertexBuffers(output, 0, presentBindings, 2);
  const SDL_GPUTextureSamplerBinding presentSampler{canvasTexture_, sampler_};
  SDL_BindGPUFragmentSamplers(output, 0, &presentSampler, 1);
  SDL_DrawGPUPrimitives(output, 4, 1, 0, 0);
  SDL_EndGPURenderPass(output);
  return SDL_SubmitGPUCommandBuffer(command);
}

bool GpuCanvas::presentDirect(SDL_Window* window, std::uint32_t clearColor) {
  if (!ready_ || !directToWindow_ || !window) return false;
  SDL_GPUCommandBuffer* command = SDL_AcquireGPUCommandBuffer(device_);
  if (!command) return false;
  SDL_GPUTexture* swapchain = nullptr;
  Uint32 pixelWidth = 0, pixelHeight = 0;
  if (!SDL_AcquireGPUSwapchainTexture(command, window, &swapchain, &pixelWidth, &pixelHeight)) {
    SDL_CancelGPUCommandBuffer(command);
    return false;
  }
  if (!swapchain) return SDL_SubmitGPUCommandBuffer(command);

  if (!instances_.empty()) {
    if (!ensureInstanceCapacity(instances_.size())) {
      SDL_CancelGPUCommandBuffer(command);
      return false;
    }
    void* memory = SDL_MapGPUTransferBuffer(device_, instanceUpload_, true);
    if (!memory) {
      SDL_CancelGPUCommandBuffer(command);
      return false;
    }
    const Uint32 byteSize = static_cast<Uint32>(instances_.size() * sizeof(Instance));
    std::memcpy(memory, instances_.data(), byteSize);
    SDL_UnmapGPUTransferBuffer(device_, instanceUpload_);
    SDL_GPUCopyPass* copy = SDL_BeginGPUCopyPass(command);
    if (!copy) {
      SDL_CancelGPUCommandBuffer(command);
      return false;
    }
    const SDL_GPUTransferBufferLocation source{instanceUpload_, 0};
    const SDL_GPUBufferRegion destination{instanceBuffer_, 0, byteSize};
    SDL_UploadToGPUBuffer(copy, &source, &destination, true);
    SDL_EndGPUCopyPass(copy);
  }

  SDL_GPUColorTargetInfo target{};
  target.texture = swapchain;
  target.clear_color = {static_cast<float>((clearColor >> 16) & 255) / 255.0f,
                        static_cast<float>((clearColor >> 8) & 255) / 255.0f,
                        static_cast<float>(clearColor & 255) / 255.0f,
                        static_cast<float>((clearColor >> 24) & 255) / 255.0f};
  target.load_op = SDL_GPU_LOADOP_CLEAR;
  target.store_op = SDL_GPU_STOREOP_STORE;
  SDL_GPURenderPass* pass = SDL_BeginGPURenderPass(command, &target, 1, nullptr);
  if (!pass) {
    SDL_CancelGPUCommandBuffer(command);
    return false;
  }
  if (!instances_.empty()) {
    const SDL_GPUViewport viewport{0.0f, 0.0f, static_cast<float>(pixelWidth),
                                   static_cast<float>(pixelHeight), 0.0f, 1.0f};
    SDL_SetGPUViewport(pass, &viewport);
    SDL_BindGPUGraphicsPipeline(pass, pipeline_);
    const SDL_GPUBufferBinding bindings[] = {{quadBuffer_, 0}, {instanceBuffer_, 0}};
    SDL_BindGPUVertexBuffers(pass, 0, bindings, 2);
    const SDL_GPUTextureSamplerBinding atlasSampler{atlas_, sampler_};
    SDL_BindGPUFragmentSamplers(pass, 0, &atlasSampler, 1);
    SDL_DrawGPUPrimitives(pass, 4, static_cast<Uint32>(instances_.size()), 0, 0);
  }
  SDL_EndGPURenderPass(pass);
  return SDL_SubmitGPUCommandBuffer(command);
}

bool GpuCanvas::readPixels(std::vector<Uint8>& pixels, SDL_PixelFormat& format) {
  if (!ready_ || !canvasTexture_) return false;
  format = SDL_GetPixelFormatFromGPUTextureFormat(targetFormat_);
  if (format == SDL_PIXELFORMAT_UNKNOWN) return false;

  const std::size_t byteSize = static_cast<std::size_t>(width_) * height_ * 4;
  if (byteSize > std::numeric_limits<Uint32>::max()) return false;
  SDL_GPUTransferBufferCreateInfo transferInfo{};
  transferInfo.usage = SDL_GPU_TRANSFERBUFFERUSAGE_DOWNLOAD;
  transferInfo.size = static_cast<Uint32>(byteSize);
  SDL_GPUTransferBuffer* transfer = SDL_CreateGPUTransferBuffer(device_, &transferInfo);
  if (!transfer) return false;

  SDL_GPUCommandBuffer* command = SDL_AcquireGPUCommandBuffer(device_);
  if (!command) { SDL_ReleaseGPUTransferBuffer(device_, transfer); return false; }
  SDL_GPUCopyPass* copy = SDL_BeginGPUCopyPass(command);
  if (!copy) {
    SDL_CancelGPUCommandBuffer(command);
    SDL_ReleaseGPUTransferBuffer(device_, transfer);
    return false;
  }
  const SDL_GPUTextureRegion source{canvasTexture_, 0, 0, 0, 0, 0,
    static_cast<Uint32>(width_), static_cast<Uint32>(height_), 1};
  const SDL_GPUTextureTransferInfo destination{transfer, 0, 0, 0};
  SDL_DownloadFromGPUTexture(copy, &source, &destination);
  SDL_EndGPUCopyPass(copy);
  if (!SDL_SubmitGPUCommandBuffer(command)) {
    SDL_ReleaseGPUTransferBuffer(device_, transfer);
    return false;
  }

  SDL_WaitForGPUIdle(device_);
  const void* mapped = SDL_MapGPUTransferBuffer(device_, transfer, false);
  if (!mapped) { SDL_ReleaseGPUTransferBuffer(device_, transfer); return false; }
  pixels.resize(byteSize);
  std::memcpy(pixels.data(), mapped, byteSize);
  SDL_UnmapGPUTransferBuffer(device_, transfer);
  SDL_ReleaseGPUTransferBuffer(device_, transfer);
  return true;
}

void GpuCanvas::shutdown() {
  if (!device_) return;
  if (instanceUpload_) SDL_ReleaseGPUTransferBuffer(device_, instanceUpload_);
  if (instanceBuffer_) SDL_ReleaseGPUBuffer(device_, instanceBuffer_);
  if (quadBuffer_) SDL_ReleaseGPUBuffer(device_, quadBuffer_);
  if (atlas_) SDL_ReleaseGPUTexture(device_, atlas_);
  if (canvasTexture_) SDL_ReleaseGPUTexture(device_, canvasTexture_);
  if (presentationBuffer_) SDL_ReleaseGPUBuffer(device_, presentationBuffer_);
  if (sampler_) SDL_ReleaseGPUSampler(device_, sampler_);
  if (pipeline_) SDL_ReleaseGPUGraphicsPipeline(device_, pipeline_);
  instanceUpload_ = nullptr; instanceBuffer_ = nullptr; quadBuffer_ = nullptr;
  atlas_ = nullptr; canvasTexture_ = nullptr;
  presentationBuffer_ = nullptr; sampler_ = nullptr; pipeline_ = nullptr;
  ready_ = false; atlasRects_.clear(); instances_.clear();
}

} // namespace radiant
#endif
