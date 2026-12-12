#include "radiant/sdl_compat.hpp"
#include "radiant/main_menu.hpp"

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

  // Only a complete left click on a button (or Enter / E) can leave the menu:
  // Start opens the game, Level Editor opens the editor. Right clicks and
  // presses that slide off a button do nothing.
  using radiant::MainMenu;
  MainMenu menu;
  const int x = MainMenu::Start.x + MainMenu::Start.w / 2;
  const int start = MainMenu::Start.y + MainMenu::Start.h / 2;
  const int editor = MainMenu::Editor.y + MainMenu::Editor.h / 2;
  menu.keyDown(RRKey_space);
  menu.button(ButtonPress, Button3, x, start);
  menu.button(ButtonRelease, Button3, x, start);
  assert(menu.active && !menu.pressed && !menu.editor);
  menu.button(ButtonPress, Button1, x, start);
  assert(menu.active && menu.pressed);
  menu.button(ButtonRelease, Button1, x, editor);
  menu.button(ButtonRelease, Button1, x, start);
  assert(menu.active && !menu.pressed && !menu.editor);
  menu.button(ButtonPress, Button1, x, editor);
  menu.button(ButtonRelease, Button1, x, start);
  assert(menu.active && !menu.editor);
  menu.button(ButtonPress, Button1, x, editor);
  menu.button(ButtonRelease, Button1, x, editor);
  assert(!menu.active && menu.editor);
  menu = MainMenu{};
  menu.keyDown(RRKey_e);
  assert(!menu.active && menu.editor);
  menu = MainMenu{};
  menu.button(ButtonPress, Button1, x, start);
  menu.button(ButtonRelease, Button1, x, start);
  assert(!menu.active && !menu.editor);
  for (auto enter : {RRKey_Return, RRKey_KP_Enter}) {
    MainMenu keyboardMenu;
    keyboardMenu.keyDown(enter);
    assert(!keyboardMenu.active && !keyboardMenu.editor);
  }

  // Both native platforms use the same SDL3 renderer path and color mapping.
  rrSetColor(display, gc, 0x12ab34);
  rrFillRect(display, window, gc, 4, 5, 1, 1);
  const SDL_Rect pixelRect{4, 5, 1, 1};
  // SDL3 reads pixels through an SDL_Surface instead of a raw pointer.
  SDL_Surface* readback = SDL_RenderReadPixels(display->renderer, &pixelRect);
  assert(readback);
  std::uint8_t r{}, g{}, b{}, a{};
  assert(SDL_ReadSurfacePixel(readback, 0, 0, &r, &g, &b, &a));
  SDL_DestroySurface(readback);
  assert(r == 0x12 && g == 0xab && b == 0x34);

  rrFreeGC(display, gc);
  rrDestroyWindow(display, window);
  rrCloseDisplay(display);
  std::cout << "SDL frontend smoke tests passed.\n";
  return 0;
}
