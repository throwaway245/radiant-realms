#pragma once

#include "radiant/level_editor.hpp"
#include "radiant/sdl_compat.hpp"

#include <array>
#include <filesystem>
#include <string>
#include <vector>

namespace radiant {

enum class EditorAction {
  New, Open, Save, Undo, Redo, Grid, Test, Guide, Menu, Quit,
  Tab, Pick, Erase, Smaller, Larger, Create, Read, Write, Confirm, Cancel
};

struct EditorButton {
  SDL_Rect box;
  EditorAction action;
  std::string text;
  int index{};
  bool active{}, enabled{true};
};

struct Swatch {
  const char* label;
  Brush brush;
};

// Layout, shortcuts and pointer input share one set of editor actions. All
// rectangles here are in canvas pixels, just like the main menu.
struct EditorUI {
  enum class Dialog { None, New, Open, Save, Guide, Confirm };
  enum class Result { Stay, Center, Play, Menu, Quit };
  static constexpr SDL_Rect Title{6, 5, 178, 38}, Toolbar{188, 5, 516, 38};
  static constexpr SDL_Rect Dock{6, 446, 825, 89}, MapFrame{835, 416, 119, 119}, Map{842, 423, 105, 105};
  static constexpr SDL_Rect Back{811, 6, 142, 28}, Modal{288, 122, 384, 296};
  static bool hit(SDL_Rect rect, int x, int y);

  explicit EditorUI(std::filesystem::path directory) : directory_(std::move(directory)) {}
  LevelEditor document;
  Dialog dialog{};
  std::string title, message;
  bool grid{true}, erasing{}, testing{}, refresh{true};
  int tab{}, pick{1}, radius{}, slot{};
  unsigned strokeButton{};
  double savedX{}, savedY{}, savedZoom{};

  const Swatch& swatch(int index) const;
  const Swatch& selected() const { return swatch(pick); }
  Brush brush(bool right = false) const;
  int brushRadius() const;
  bool overWorld(int x, int y) const;
  std::vector<EditorButton> buttons() const;
  Result act(EditorAction action, int index = 0, bool confirmed = false);
  Result key(const RRKeyEvent& key);
  void finishStroke();

 private:
  std::filesystem::path directory_;
  std::array<std::string, 6> slots_;
  EditorAction pending_{};
  int pendingIndex_{};
  std::filesystem::path path(int number) const;
  void listSlots();
};

}  // namespace radiant