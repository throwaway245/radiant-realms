#pragma once

#include "radiant/level.hpp"

#include <deque>
#include <set>

namespace radiant {

// One undo step per pointer stroke, regardless of brush size or event rate.
class LevelEditor {
 public:
  explicit LevelEditor(Level level = Level{});
  const Level& strokeBase() const { return history_[position_]; }
  const Level& level() const { return stroke_ ? *stroke_ : strokeBase(); }
  bool painting() const { return stroke_.has_value(); }
  bool dirty() const { return changed_ || position_ != saved_; }
  bool canUndo() const { return position_ > 0 || changed_; }
  bool canRedo() const { return !changed_ && position_ + 1 < static_cast<int>(history_.size()); }

  void begin(Brush brush, int radius);
  bool paint(int x, int y);
  void interrupt() { last_.reset(); }
  void finish();
  bool undo();
  bool redo();
  bool save(const std::filesystem::path& path);
  bool open(const std::filesystem::path& path);

 private:
  std::deque<Level> history_;
  int position_{}, saved_{};
  std::optional<Level> stroke_;
  std::optional<std::pair<int, int>> last_;
  bool changed_{}, continuous_{};
  Brush brush_;
  int radius_{};
  // Tiles already touched by the current Raise/Lower stroke. Raise and Lower
  // step the height by exactly one level per stroke, so overlapping brush
  // footprints must not stack twice within a single drag.
  std::set<std::pair<int, int>> strokePainted_;
};

}  // namespace radiant