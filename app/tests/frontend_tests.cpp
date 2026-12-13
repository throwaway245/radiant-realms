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

  // A complete left click must start and end on the same menu item.
  using radiant::MainMenu;
  using radiant::WorldMap;
  using Choice = MainMenu::Choice;
  MainMenu menu;
  const int x = MainMenu::Map.x + MainMenu::Map.w / 2;
  const int map = MainMenu::Map.y + MainMenu::Map.h / 2;
  const int editor = MainMenu::Editor.y + MainMenu::Editor.h / 2;
  menu.keyDown(RRKey_space);
  menu.button(ButtonPress, Button1, x, editor);
  menu.button(ButtonRelease, Button1, x, map);
  menu.button(ButtonPress, Button3, x, map);
  menu.button(ButtonRelease, Button3, x, map);
  assert(menu.active() && menu.pressed == Choice::None);
  menu.button(ButtonPress, Button1, x, map);
  assert(menu.active() && menu.pressed == Choice::Map);
  menu.button(ButtonRelease, Button1, x, editor);
  menu.button(ButtonRelease, Button1, x, map);
  assert(menu.active() && menu.pressed == Choice::None);
  const auto click = [&](int cx, int cy, unsigned button = Button1) {
    menu.button(ButtonPress, button, cx, cy);
    menu.button(ButtonRelease, button, cx, cy);
  };
  click(x, map);
  assert(menu.active() && menu.choice == Choice::Map);

  // A drag, a right click, and all the locked markers must leave the map open.
  const auto& test = WorldMap::Levels[WorldMap::TestLevel];
  const auto& locked = WorldMap::Levels[1];
  menu.button(ButtonPress, Button1, locked.x, locked.y);
  menu.button(ButtonRelease, Button1, test.x, test.y);
  click(test.x, test.y, Button3);
  click(0, 0);
  assert(menu.choice == Choice::Map && menu.map.pressed == WorldMap::Outside);
  for (int i = 1; i < static_cast<int>(WorldMap::Levels.size()); ++i) {
    const auto& level = WorldMap::Levels[i];
    click(level.x, level.y);
    assert(menu.map.selected == i);
    menu.keyDown(RRKey_Return);
    assert(menu.active() && menu.choice == Choice::Map);
  }
  menu.keyDown(RRKey_e);
  assert(menu.choice == Choice::Map);
  click(WorldMap::BackButton.x + 10, WorldMap::BackButton.y + 10);
  assert(menu.choice == Choice::None);
  click(x, map);
  assert(menu.map.focus() == WorldMap::TestLevel);
  click(test.x, test.y);
  assert(!menu.active() && menu.choice == Choice::TestLevel);
  menu = {};
  click(x, map);
  click(WorldMap::TestLabel.x + 10, WorldMap::TestLabel.y + 10);
  assert(menu.choice == Choice::TestLevel);

  MainMenu editorMenu;
  editorMenu.button(ButtonPress, Button1, x, editor);
  editorMenu.button(ButtonRelease, Button1, x, editor);
  assert(editorMenu.choice == Choice::Editor);
  MainMenu editorKey;
  editorKey.keyDown(RRKey_e);
  assert(editorKey.choice == Choice::Editor);
  for (auto enter : {RRKey_Return, RRKey_KP_Enter}) {
    MainMenu keyboardMenu;
    keyboardMenu.keyDown(enter);
    assert(keyboardMenu.active() && keyboardMenu.choice == Choice::Map);
    keyboardMenu.keyDown(RRKey_Left);
    assert(keyboardMenu.map.focus() == static_cast<int>(WorldMap::Levels.size()) - 1);
    keyboardMenu.keyDown(enter);
    assert(keyboardMenu.choice == Choice::Map);
    keyboardMenu.keyDown(RRKey_Tab);
    assert(keyboardMenu.map.focus() == WorldMap::TestLevel);
    keyboardMenu.keyDown(RRKey_Right);
    keyboardMenu.keyDown(RRKey_Escape);
    assert(keyboardMenu.choice == Choice::None);
    keyboardMenu.keyDown(enter);
    keyboardMenu.keyDown(enter);
    assert(!keyboardMenu.active() && keyboardMenu.choice == Choice::TestLevel);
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
