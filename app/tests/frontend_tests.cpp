#include "radiant/sdl_compat.hpp"

#include <cassert>
#include <cstdint>
#include <iostream>

int main(int argc, char** argv) {
  (void)argc;
  (void)argv;
  RRDisplay* display = rrOpenDisplay(nullptr);
  assert(display);
  const int defaultW = RRCanvasW * RRDefaultPixelScale;
  const int defaultH = RRCanvasH * RRDefaultPixelScale;
  assert(RRCanvasW == 960 && RRCanvasH == 540 && RRDefaultPixelScale == 2);
  RRWindow window = rrCreateWindow(display, rrRootWindow(display, 0), 0, 0,
                                   static_cast<unsigned>(defaultW),
                                   static_cast<unsigned>(defaultH), 0, 0, 0);
  assert(window && display->renderer);
  RRGC gc = rrCreateGC(display, window, 0, nullptr);
  assert(gc);

  // SDL startup can enqueue window events; discard them before testing translation.
  while (rrPollEvents(display)) {
    RRUiEvent ignored{};
    rrNextEvent(display, &ignored);
  }

  // SDL3 returns bool from the event and render entry points.
  SDL_Event pushed{};
  pushed.type = SDL_EVENT_KEY_DOWN;
  pushed.key.key = SDLK_W;
  assert(SDL_PushEvent(&pushed));
  pushed = {};
  pushed.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
  pushed.button.button = SDL_BUTTON_LEFT;
  pushed.button.x = 123;
  pushed.button.y = 234;
  assert(SDL_PushEvent(&pushed));
  assert(rrPollEvents(display) == 2);

  RRUiEvent translated{};
  rrNextEvent(display, &translated);
  assert(translated.type == KeyPress && translated.xkey.keycode == RRKey_w);
  rrNextEvent(display, &translated);
  assert(translated.type == ButtonPress);
  assert(translated.xbutton.button == Button1);
  assert(translated.xbutton.x == 123 && translated.xbutton.y == 234);

  // Both native platforms use the same SDL3 renderer path and color mapping.
  rrSetColor(display, gc, 0x12ab34);
  rrFillRect(display, window, gc, 4, 5, 1, 1);
  const SDL_Rect pixelRect{4, 5, 1, 1};
  // SDL3 returns a newly allocated SDL_Surface from SDL_RenderReadPixels.
  SDL_Surface* readback = SDL_RenderReadPixels(display->renderer, &pixelRect);
  assert(readback);
  std::uint8_t r{}, g{}, b{}, a{};
  assert(SDL_ReadSurfacePixel(readback, 0, 0, &r, &g, &b, &a));
  SDL_DestroySurface(readback);
  assert(r == 0x12 && g == 0xab && b == 0x34);

  // Verify fixed 960x540 integer-scaled viewport math across window sizes and
  // aspect ratios so wider/taller windows letterbox instead of revealing more map.
  {
    const auto vp1080 = rrComputeCanvasViewport(1920, 1080);
    assert(vp1080.x == 0 && vp1080.y == 0 && vp1080.w == 1920 &&
           vp1080.h == 1080 && vp1080.intScale == 2);
    const auto vp540 = rrComputeCanvasViewport(960, 540);
    assert(vp540.x == 0 && vp540.y == 0 && vp540.w == 960 &&
           vp540.h == 540 && vp540.intScale == 1);
    const auto vpUltra = rrComputeCanvasViewport(2560, 1080);
    assert(vpUltra.x == 320 && vpUltra.y == 0 && vpUltra.w == 1920 &&
           vpUltra.h == 1080 && vpUltra.intScale == 2);
    const auto vpTall = rrComputeCanvasViewport(1920, 1200);
    assert(vpTall.x == 0 && vpTall.y == 60 && vpTall.w == 1920 &&
           vpTall.h == 1080 && vpTall.intScale == 2);
    const auto vp1440 = rrComputeCanvasViewport(2560, 1440);
    assert(vp1440.x == 320 && vp1440.y == 180 && vp1440.w == 1920 &&
           vp1440.h == 1080 && vp1440.intScale == 2);
    const auto vp4k = rrComputeCanvasViewport(3840, 2160);
    assert(vp4k.x == 0 && vp4k.y == 0 && vp4k.w == 3840 &&
           vp4k.h == 2160 && vp4k.intScale == 4);

    int cx = -1, cy = -1;
    // All four real pixels of a 2x2 block map back to the same canvas pixel.
    for (int dy = 0; dy < 2; ++dy) {
      for (int dx = 0; dx < 2; ++dx) {
        assert(rrWindowToCanvas(dx, dy, 1920, 1080, 1920, 1080, vp1080, cx, cy));
        assert(cx == 0 && cy == 0);
        assert(rrWindowToCanvas(1918 + dx, 1078 + dy, 1920, 1080, 1920, 1080,
                                vp1080, cx, cy));
        assert(cx == 959 && cy == 539);
      }
    }
    // Pillarbox bars are reported outside the canvas.
    assert(!rrWindowToCanvas(319, 500, 2560, 1080, 2560, 1080, vpUltra, cx, cy));
    assert(rrWindowToCanvas(320, 0, 2560, 1080, 2560, 1080, vpUltra, cx, cy));
    assert(cx == 0 && cy == 0);
    // HiDPI 2x: 960x540 logical window backed by 1920x1080 real pixels.
    assert(rrWindowToCanvas(10, 20, 960, 540, 1920, 1080, vp1080, cx, cy));
    assert(cx == 10 && cy == 20);
  }

  // Verify the 960x540 nearest-neighbour canvas presents crisp 2x2 real pixels.
  {
    SDL_Texture* canvas =
        SDL_CreateTexture(display->renderer, SDL_PIXELFORMAT_ARGB8888,
                          SDL_TEXTUREACCESS_STREAMING, RRCanvasW, RRCanvasH);
    assert(canvas);
    assert(SDL_SetTextureScaleMode(canvas, SDL_SCALEMODE_NEAREST));
    assert(SDL_SetTextureBlendMode(canvas, SDL_BLENDMODE_NONE));
    std::vector<std::uint32_t> pixels(
        static_cast<size_t>(RRCanvasW) * RRCanvasH, 0xff000000u);
    pixels[0] = 0xffff0000u;
    pixels[1] = 0xff00ff00u;
    pixels[RRCanvasW] = 0xff0000ffu;
    pixels[RRCanvasW + 1] = 0xffffffffu;
    assert(SDL_UpdateTexture(canvas, nullptr, pixels.data(),
                             RRCanvasW * static_cast<int>(sizeof(std::uint32_t))));
    const auto vp =
        rrComputeCanvasViewport(display->pixelWidth, display->pixelHeight);
    assert(vp.intScale == 2 && vp.w == 1920 && vp.h == 1080);
    const SDL_FRect dst{static_cast<float>(vp.x), static_cast<float>(vp.y),
                        static_cast<float>(vp.w), static_cast<float>(vp.h)};
    assert(SDL_RenderTexture(display->renderer, canvas, nullptr, &dst));
    const SDL_Rect block{0, 0, 4, 4};
    SDL_Surface* out = SDL_RenderReadPixels(display->renderer, &block);
    assert(out);
    auto checkPixel = [&](int x, int y, Uint8 er, Uint8 eg, Uint8 eb) {
      Uint8 pr{}, pg{}, pb{}, pa{};
      assert(SDL_ReadSurfacePixel(out, x, y, &pr, &pg, &pb, &pa));
      assert(pr == er && pg == eg && pb == eb);
    };
    for (int dy = 0; dy < 2; ++dy) {
      for (int dx = 0; dx < 2; ++dx) {
        checkPixel(dx, dy, 255, 0, 0);
        checkPixel(2 + dx, dy, 0, 255, 0);
        checkPixel(dx, 2 + dy, 0, 0, 255);
        checkPixel(2 + dx, 2 + dy, 255, 255, 255);
      }
    }
    SDL_DestroySurface(out);
    SDL_DestroyTexture(canvas);
  }

  rrFreeGC(display, gc);
  rrDestroyWindow(display, window);
  rrCloseDisplay(display);
  std::cout << "SDL frontend smoke tests passed.\n";
  return 0;
}
