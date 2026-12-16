#include "radiant/arc_lands_palette.hpp"
#include "radiant/sdl_compat.hpp"
#include "radiant/main_menu.hpp"
#include "radiant/shadow.hpp"

#include <algorithm>
#include <cassert>
#include <cstdint>
#include <iostream>
#include <string>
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

  // A drag pans the sheet and never activates a marker; right clicks and empty
  // space leave the map open; a click on a marker focuses it.
  {
    const auto locked = menu.map.screenPoint(1);
    menu.button(ButtonPress, Button1, locked.x, locked.y);
    menu.map.move(locked.x - 220, locked.y);
    menu.button(ButtonRelease, Button1, locked.x - 220, locked.y);
    assert(menu.choice == Choice::Map && menu.map.pressed == WorldMap::Outside);
    assert(menu.map.selected == WorldMap::TestLevel && menu.map.ix() == 100);
  }
  const auto start = menu.map.screenPoint(WorldMap::TestLevel);
  click(start.x, start.y, Button3);
  click(0, 0);
  assert(menu.choice == Choice::Map && menu.map.pressed == WorldMap::Outside);
  for (int i = 1; i < static_cast<int>(WorldMap::Levels.size()); ++i) {
    const auto point = menu.map.screenPoint(i);
    click(point.x, point.y);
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
  const auto testPoint = menu.map.screenPoint(WorldMap::TestLevel);
  click(testPoint.x, testPoint.y);
  assert(!menu.active() && menu.choice == Choice::TestLevel);
  menu = {};
  click(x, map);
  const auto label = menu.map.toScreen(WorldMap::TestLabel);
  click(label.x + 10, label.y + 10);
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

  // Procedural contact shadows must be horizontally stretched, symmetric,
  // palette-colored radial gradients that peak at the center and fade to zero
  // at the outer border, and scale monotonically with object size.
  {
    namespace shadow = radiant::shadow;
    assert(shadow::kTextureWidth > shadow::kTextureHeight);
    assert(shadow::falloff(0.0) == 1.0);
    assert(shadow::falloff(-0.5) == 1.0);
    assert(shadow::falloff(1.0) == 0.0);
    assert(shadow::falloff(2.0) == 0.0);
    double prev = shadow::falloff(0.0);
    for (int i = 1; i <= 20; ++i) {
      const double r = i / 20.0;
      const double cur = shadow::falloff(r * r);
      assert(cur < prev);
      prev = cur;
    }

    const int w = shadow::kTextureWidth;
    const int h = shadow::kTextureHeight;
    const auto tex = shadow::buildTexture(w, h);
    assert(tex.size() == static_cast<std::size_t>(w) * static_cast<std::size_t>(h));
    const auto pixel = [&](int px, int py) {
      return tex[static_cast<std::size_t>(py) * static_cast<std::size_t>(w) + static_cast<std::size_t>(px)];
    };
    const auto alpha = [&](int px, int py) { return (pixel(px, py) >> 24) & 0xffu; };

    assert(alpha(w / 2, h / 2) == 255u);
    assert(alpha(w / 2 - 1, h / 2 - 1) == 255u);
    for (int px = 0; px < w; ++px) {
      assert(alpha(px, 0) == 0u && alpha(px, h - 1) == 0u);
    }
    for (int py = 0; py < h; ++py) {
      assert(alpha(0, py) == 0u && alpha(w - 1, py) == 0u);
    }
    for (int py = 0; py < h; ++py) {
      for (int px = 0; px < w; ++px) {
        assert((pixel(px, py) & 0x00ffffffu) == shadow::kColor);
        assert(pixel(px, py) == pixel(w - 1 - px, py));
        assert(pixel(px, py) == pixel(px, h - 1 - py));
      }
    }
    // Alpha decreases monotonically outward along both axes and the diagonal.
    for (int px = w / 2 + 1; px < w; ++px) {
      assert(alpha(px, h / 2) <= alpha(px - 1, h / 2));
    }
    for (int py = h / 2 + 1; py < h; ++py) {
      assert(alpha(w / 2, py) <= alpha(w / 2, py - 1));
    }
    for (int step = 1; step < h / 2; ++step) {
      assert(alpha(w / 2 + step * 2, h / 2 + step) <= alpha(w / 2 + (step - 1) * 2, h / 2 + step - 1));
    }
    // Intermediate values verify a true gradient rather than a flat disc.
    const auto midAlpha = alpha(w / 2 + w / 4, h / 2);
    assert(midAlpha > 30u && midAlpha < 225u);

    // Odd, non-power-of-two sizes remain symmetric and invalid sizes return empty.
    const auto odd = shadow::buildTexture(15, 9);
    assert(odd.size() == 15u * 9u);
    for (int py = 0; py < 9; ++py) {
      for (int px = 0; px < 15; ++px) {
        assert(odd[static_cast<std::size_t>(py * 15 + px)] ==
               odd[static_cast<std::size_t>(py * 15 + (14 - px))]);
        assert(odd[static_cast<std::size_t>(py * 15 + px)] ==
               odd[static_cast<std::size_t>((8 - py) * 15 + px)]);
      }
    }
    assert(shadow::buildTexture(0, 10).empty());
    assert(shadow::buildTexture(10, -1).empty());

    const auto small = shadow::ellipseForWidth(100, 200, 16.0);
    const auto medium = shadow::ellipseForWidth(100, 200, 48.0);
    const auto large = shadow::ellipseForWidth(100, 200, 120.0);
    assert(small.cx == 100 && small.cy == 200);
    assert(small.width > small.height && small.height >= 1);
    assert(medium.width > small.width && medium.height > small.height);
    assert(large.width > medium.width && large.height > medium.height);
    assert(large.width > large.height);
    const auto tiny = shadow::ellipseForWidth(10, 20, 1.0, 1.0, 2.0, 1.5);
    assert(tiny.width > tiny.height && tiny.height >= 1 && tiny.opacity == 1.0);
    const auto empty = shadow::ellipseForWidth(10, 20, 0.0);
    assert(empty.width == 0 && empty.height == 0 && empty.opacity == 0.0);
  }

  // Verify clan selection cycling & level mode descriptors align with WorldMap.
  {
    MainMenu clanMenu;
    clanMenu.keyDown(RRKey_Return);
    assert(clanMenu.choice == Choice::Map && clanMenu.clan == radiant::Clan::Dawnwardens);
    clanMenu.keyDown(RRKey_C);
    assert(clanMenu.clan == radiant::Clan::Ironbark);
    clanMenu.keyDown(RRKey_C);
    assert(clanMenu.clan == radiant::Clan::Sunforge);
    clanMenu.keyDown(RRKey_C);
    assert(clanMenu.clan == radiant::Clan::Frostwatch);
    clanMenu.keyDown(RRKey_C);
    assert(clanMenu.clan == radiant::Clan::Dawnwardens);
    for (const auto& descriptor : radiant::kWorldLevelDescriptors) {
      bool found = false;
      for (const auto& level : WorldMap::Levels) found = found || std::string(descriptor.name) == level.name;
      assert(found);
    }
    assert(radiant::kWorldLevelDescriptors[0].playable);
    assert(radiant::kWorldLevelDescriptors[3].mode == radiant::GameMode::PvP);
  }

  // Campaign route: a fork offers both branches, a merge waits for every branch,
  // and every marker is reachable from the start.
  {
    using Status = WorldMap::Status;
    WorldMap route;
    const int count = static_cast<int>(WorldMap::Levels.size());
    assert(route.status(WorldMap::TestLevel) == Status::Open);
    for (int i = 1; i < count; ++i) assert(route.status(i) == Status::Locked);
    route.setCompleted(0);
    assert(route.status(0) == Status::Completed && route.status(1) == Status::Open);
    route.setCompleted(1);
    assert(route.unlocked(2) && route.unlocked(3) && !route.unlocked(4));
    route.setCompleted(2);
    assert(!route.unlocked(4));
    route.setCompleted(3);
    assert(route.unlocked(4) && !route.unlocked(8));
    route.setCompleted(4);
    assert(route.unlocked(5) && route.unlocked(7) && !route.unlocked(8));
    route.setCompleted(5);
    assert(route.unlocked(6) && !route.unlocked(8));
    route.setCompleted(6);
    assert(!route.unlocked(8));
    route.setCompleted(7);
    assert(route.unlocked(8) && !route.unlocked(11));
    route.setCompleted(8);
    assert(route.unlocked(9) && route.unlocked(10) && !route.unlocked(11));
    route.setCompleted(9);
    assert(!route.unlocked(11));
    route.setCompleted(10);
    assert(route.unlocked(11));

    std::uint32_t reached = 1u;
    for (bool grew = true; grew;) {
      grew = false;
      for (int i = 0; i < count; ++i) {
        if (!((reached >> i) & 1u)) continue;
        for (int next : WorldMap::Levels[static_cast<std::size_t>(i)].next)
          if (next >= 0 && !((reached >> next) & 1u)) {
            reached |= 1u << next;
            grew = true;
          }
      }
    }
    assert(reached == (1u << count) - 1u);
  }

  // World map frame, cut-out sprite atlas, and prop layout invariants.
  {
    namespace wma = radiant::world_map_art;
    assert(wma::kTerrainX >= 0 && wma::kTerrainY >= 0);
    assert(wma::kTerrainX + wma::kTerrainW <= WorldMap::Width);
    assert(wma::kTerrainY + wma::kTerrainH <= WorldMap::Height);
    assert((WorldMap::Width - 2 * wma::kCornerSize) % wma::kEdgeHLen == 0);
    assert((WorldMap::Height - 2 * wma::kCornerSize) % wma::kEdgeVLen == 0);

    std::unordered_set<std::string> keys;
    for (const auto& s : wma::kFrameSlices) {
      assert(s.x >= 0 && s.y >= 0 && s.w > 0 && s.h > 0);
      assert(keys.insert(s.key).second);
    }
    for (const auto& s : wma::kSprites) {
      assert(s.x >= 0 && s.y >= 0 && s.w > 0 && s.h > 0);
      assert(keys.insert(s.key).second);
    }

    std::array<bool, wma::kSprites.size()> used{};
    bool seenUpright = false;
    int prevY = -1;
    for (const auto& p : wma::kProps) {
      assert(p.sprite < wma::kSprites.size());
      used[p.sprite] = true;
      const auto& sp = wma::kSprites[p.sprite];
      assert(p.x - sp.w / 2 >= wma::kEdgeThickness);
      assert(p.x - sp.w / 2 + sp.w <= WorldMap::Width - wma::kEdgeThickness);
      assert(p.y - sp.h >= wma::kEdgeThickness);
      assert(p.y <= WorldMap::Height - wma::kEdgeThickness);
      if (p.ground) {
        assert(!seenUpright);
      } else if (!seenUpright) {
        seenUpright = true;
        prevY = -1;
      }
      assert(p.y >= prevY);
      prevY = p.y;
    }
    for (bool u : used) assert(u);

    for (int i = 0; i < static_cast<int>(WorldMap::Levels.size()); ++i) {
      const auto& lv = WorldMap::Levels[static_cast<std::size_t>(i)];
      assert(lv.x > wma::kCornerSize && lv.x < WorldMap::Width - wma::kCornerSize);
      assert(lv.y > wma::kCornerSize && lv.y < WorldMap::Height - wma::kCornerSize);
    }
  }

  rrCloseDisplay(display);
  std::cout << "SDL frontend smoke tests passed.\n";
  return 0;
}
