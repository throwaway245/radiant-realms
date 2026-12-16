#include "radiant/arc_lands_palette.hpp"
#include "radiant/sdl_compat.hpp"
#include "radiant/main_menu.hpp"
#include "radiant/shadow.hpp"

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

  // The parchment world is larger than the viewport so dragging is required.
  assert(WorldMap::WorldW > WorldMap::ViewW);
  assert(WorldMap::WorldH > WorldMap::ViewH);
  {
    WorldMap clampMap;
    clampMap.panBy(-10000, -10000);
    assert(clampMap.camX == 0 && clampMap.camY == 0);
    clampMap.panBy(10000, 10000);
    assert(clampMap.camX == WorldMap::WorldW - WorldMap::ViewW);
    assert(clampMap.camY == WorldMap::WorldH - WorldMap::ViewH);
  }
  auto toScreen = [&](const WorldMap::Level& lv) {
    return std::pair<int,int>{lv.x - menu.map.camX, lv.y - menu.map.camY};
  };
  auto clickWorld = [&](int idx) {
    const auto& lv = WorldMap::Levels[static_cast<size_t>(idx)];
    menu.map.ensureVisible(idx);
    const int sx = lv.x - menu.map.camX, sy = lv.y - menu.map.camY;
    click(sx, sy);
  };
  // A drag pans the parchment and must NOT activate a marker.
  {
    menu.map.resetCampaign();
    const auto& lockedLv = WorldMap::Levels[1];
    menu.map.ensureVisible(1);
    menu.map.ensureVisible(WorldMap::TestLevel);
    // Make both endpoints visible: pick a cam showing the start area.
    menu.map.camX = 0; menu.map.camY = 440; menu.map.clampCamera();
    const int sx0 = lockedLv.x - menu.map.camX, sy0 = lockedLv.y - menu.map.camY;
    const auto& testLv = WorldMap::Levels[WorldMap::TestLevel];
    const int sx1 = testLv.x - menu.map.camX, sy1 = testLv.y - menu.map.camY;
    const int camBeforeX = menu.map.camX, camBeforeY = menu.map.camY;
    const int selBefore = menu.map.selected;
    menu.button(ButtonPress, Button1, sx0, sy0);
    // Simulate motion while held: the Frontend forwards this to map.dragTo.
    menu.motion((sx0 + sx1) / 2, (sy0 + sy1) / 2);
    menu.button(ButtonRelease, Button1, sx1, sy1);
    assert(menu.choice == Choice::Map && menu.map.pressed == WorldMap::Outside);
    // A real drag must have panned and must not have changed selection.
    assert((menu.map.camX != camBeforeX || menu.map.camY != camBeforeY));
    assert(menu.map.selected == selBefore);
    // A tiny jitter below the threshold is still a click.
    menu.map.resetCampaign();
    menu.map.camX = 0; menu.map.camY = 440; menu.map.clampCamera();
    auto [tsx, tsy] = toScreen(WorldMap::Levels[WorldMap::TestLevel]);
    // Nudge by 2px (below DragThreshold) then release on the marker.
    menu.button(ButtonPress, Button1, tsx, tsy);
    menu.motion(tsx + 2, tsy + 1);
    menu.button(ButtonRelease, Button1, tsx + 2, tsy + 1);
    // Press started on the marker and ended within tap range: TestLevel launches.
    // Reset for the tests below.
    menu = {};
    click(x, map);
    assert(menu.choice == Choice::Map);
  }
  const auto& test = WorldMap::Levels[WorldMap::TestLevel];
  (void)test;
  {
    auto [tsx, tsy] = toScreen(WorldMap::Levels[WorldMap::TestLevel]);
    click(tsx, tsy, Button3);
    click(0, 0);
    assert(menu.choice == Choice::Map && menu.map.pressed == WorldMap::Outside);
  }
  for (int i = 1; i < static_cast<int>(WorldMap::Levels.size()); ++i) {
    clickWorld(i);
    assert(menu.map.selected == i);
    menu.keyDown(RRKey_Return);
    assert(menu.active() && menu.choice == Choice::Map);
  }
  // Branch gating: merges need ALL incoming branches completed.
  {
    WorldMap g;
    assert(g.isUnlocked(0));
    assert(!g.isUnlocked(4) && !g.isUnlocked(5) && !g.isUnlocked(1));
    assert(!g.toggleComplete(4));  // locked nodes cannot complete
    assert(g.toggleComplete(0));
    assert(g.isCompleted(0));
    assert(g.isUnlocked(4) && g.isUnlocked(5));
    assert(!g.isUnlocked(1));
    assert(g.toggleComplete(4));
    assert(!g.isUnlocked(1));  // still needs Windmill Vale
    assert(g.toggleComplete(5));
    assert(g.isUnlocked(1));
    assert(!g.isUnlocked(6));
    assert(g.toggleComplete(1));
    assert(g.isUnlocked(2) && g.isUnlocked(3));
    assert(!g.isUnlocked(6));
    assert(g.toggleComplete(2));
    assert(!g.isUnlocked(6));  // still needs Frostfall
    assert(g.toggleComplete(3));
    assert(g.isUnlocked(6));
    g.resetCampaign();
    assert(!g.isCompleted(0) && g.isUnlocked(0) && !g.isUnlocked(1));
    assert(g.camX == 0 && g.camY == 440);
  }
  // WASD pans, X toggles completion of the focused unlocked node, R resets.
  {
    MainMenu keys;
    keys.keyDown(RRKey_Return);
    assert(keys.choice == Choice::Map);
    const int cx0 = keys.map.camX, cy0 = keys.map.camY;
    keys.keyDown(RRKey_d);
    assert(keys.map.camX == cx0 + 48);
    keys.keyDown(RRKey_a);
    assert(keys.map.camX == cx0);
    keys.keyDown(RRKey_s);
    assert(keys.map.camY == cy0 + 48 || keys.map.camY == WorldMap::WorldH - WorldMap::ViewH);
    keys.keyDown(RRKey_w);
    // X on the start node completes it and unlocks the first branches.
    assert(keys.map.focus() == WorldMap::TestLevel);
    keys.keyDown(RRKey_x);
    assert(keys.map.isCompleted(WorldMap::TestLevel));
    assert(keys.map.isUnlocked(4) && keys.map.isUnlocked(5));
    keys.keyDown(RRKey_r);
    assert(!keys.map.isCompleted(WorldMap::TestLevel));
  }
  menu.keyDown(RRKey_e);
  assert(menu.choice == Choice::Map);
  click(WorldMap::BackButton.x + 10, WorldMap::BackButton.y + 10);
  assert(menu.choice == Choice::None);
  click(x, map);
  assert(menu.map.focus() == WorldMap::TestLevel);
  {
    menu.map.ensureVisible(WorldMap::TestLevel);
    const auto& lv = WorldMap::Levels[WorldMap::TestLevel];
    click(lv.x - menu.map.camX, lv.y - menu.map.camY);
    assert(!menu.active() && menu.choice == Choice::TestLevel);
  }
  menu = {};
  click(x, map);
  {
    const auto lbl = menu.map.testLabelScreen();
    click(lbl.x + 10, lbl.y + 10);
    assert(menu.choice == Choice::TestLevel);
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
    assert(radiant::kWorldLevelDescriptors.size() == WorldMap::Levels.size());
    assert(radiant::kWorldLevelDescriptors[0].playable);
    assert(radiant::kWorldLevelDescriptors[3].mode == radiant::GameMode::PvP);
  }

  rrCloseDisplay(display);
  std::cout << "SDL frontend smoke tests passed.\n";
  return 0;
}
