#include "radiant/sdl_compat.hpp"

#include <cassert>
#include <cstdint>
#include <iostream>

int main(int argc, char** argv) {
  (void)argc;
  (void)argv;
  RRDisplay* display = rrOpenDisplay(nullptr);
  assert(display);
  RRWindow window = rrCreateWindow(display, rrRootWindow(display, 0), 0, 0,
                                   1280, 720, 0, 0, 0);
  assert(window && display->renderer);
  RRGC gc = rrCreateGC(display, window, 0, nullptr);
  assert(gc);

  // SDL startup can enqueue window events; discard them before testing translation.
  while (rrPollEvents(display)) {
    RRUiEvent ignored{};
    rrNextEvent(display, &ignored);
  }

  SDL_Event pushed{};
  pushed.type = SDL_KEYDOWN;
  pushed.key.keysym.sym = SDLK_w;
  assert(SDL_PushEvent(&pushed) == 1);
  pushed = {};
  pushed.type = SDL_MOUSEBUTTONDOWN;
  pushed.button.button = SDL_BUTTON_LEFT;
  pushed.button.x = 123;
  pushed.button.y = 234;
  assert(SDL_PushEvent(&pushed) == 1);
  assert(rrPollEvents(display) == 2);

  RRUiEvent translated{};
  rrNextEvent(display, &translated);
  assert(translated.type == KeyPress && translated.xkey.keycode == RRKey_w);
  rrNextEvent(display, &translated);
  assert(translated.type == ButtonPress);
  assert(translated.xbutton.button == Button1);
  assert(translated.xbutton.x == 123 && translated.xbutton.y == 234);

  // Both native platforms use the same SDL software rasterization and colors.
  rrSetColor(display, gc, 0x12ab34);
  rrFillRect(display, window, gc, 4, 5, 1, 1);
  std::uint32_t pixel{};
  const SDL_Rect pixelRect{4, 5, 1, 1};
  assert(SDL_RenderReadPixels(display->renderer, &pixelRect, SDL_PIXELFORMAT_ARGB8888,
                              &pixel, sizeof(pixel)) == 0);
  assert(((pixel >> 16) & 0xff) == 0x12);
  assert(((pixel >> 8) & 0xff) == 0xab);
  assert((pixel & 0xff) == 0x34);

  rrFreeGC(display, gc);
  rrDestroyWindow(display, window);
  rrCloseDisplay(display);
  std::cout << "SDL frontend smoke tests passed.\n";
  return 0;
}
