#include "radiant/arc_lands_palette.hpp"
#include "radiant/sdl_compat.hpp"
#include "radiant/main_menu.hpp"

#include <algorithm>
#include <cassert>
#include <cstdint>
#include <iostream>
#include <unordered_set>

int main(int argc, char** argv) {
  (void)argc;
  (void)argv;
  RRDisplay* display = rrOpenDisplay(nullptr);
  assert(display);
  RRWindow window = rrCreateWindow(display, rrRootWindow(display, 0), 0, 0,
                                   1280, 720, 0, 0, 0);
  assert(!window || display->gpu);
  if (window) rrDestroyWindow(display, window);

  // SDL startup can enqueue window events; discard them before testing translation.
  while (rrPollEvents(display)) {
    RRUiEvent ignored{};
    rrNextEvent(display, &ignored);
  }

  // SDL3 returns bool when events are queued.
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

  // A close request polled during the splash must remain actionable afterward.
  pushed = {};
  pushed.type = SDL_EVENT_WINDOW_CLOSE_REQUESTED;
  assert(SDL_PushEvent(&pushed));
  assert(rrPollEvents(display) == 1);
  rrNextEvent(display, &translated);
  assert(translated.type == ClientMessage && translated.xclient.data.l[0] == 1);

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

  // Every Arc Lands palette entry must remain unchanged when snapped, and
  // off-palette inputs must clip strictly to a color in the palette.
  {
    using namespace radiant::arclands;
    std::unordered_set<std::uint32_t> uniqueColors(kColors.begin(), kColors.end());
    assert(uniqueColors.size() == 64);
    for (std::uint32_t color : kColors) {
      assert(nearest(static_cast<std::uint8_t>(color >> 16),
                     static_cast<std::uint8_t>(color >> 8),
                     static_cast<std::uint8_t>(color)) == color);
    }
    assert(nearest(0x6e, 0xad, 0x57) == 0x6ead57u);
    assert(nearest(0xb1, 0xc3, 0x4f) == 0xb1c34fu);
    for (std::uint32_t sample : {0x000000u, 0xffffffu, 0xff0000u, 0x00ff00u, 0x0000ffu, 0x808080u, 0x123456u}) {
      const std::uint32_t snapped = nearest(static_cast<std::uint8_t>(sample >> 16),
                                            static_cast<std::uint8_t>(sample >> 8),
                                            static_cast<std::uint8_t>(sample));
      assert(std::find(kColors.begin(), kColors.end(), snapped) != kColors.end());
    }
  }

  rrCloseDisplay(display);
  std::cout << "SDL frontend smoke tests passed.\n";
  return 0;
}
