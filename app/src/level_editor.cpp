#include "radiant/level_editor.hpp"

#include <algorithm>
#include <cmath>

namespace radiant {

LevelEditor::LevelEditor(Level level) { history_.push_back(std::move(level)); }

void LevelEditor::begin(Brush brush, int radius) {
  finish();
  brush_ = brush;
  stroke_ = level();
  const auto* prop = std::get_if<PropKind>(&brush);
  const bool paint = !prop && brush != Brush{Tool::Erase};
  continuous_ = !prop || std::holds_alternative<Deposit>(*prop) || std::holds_alternative<DecorationKind>(*prop) ||
                *prop == PropKind{BuildingKind::StoneWall};
  radius_ = paint ? std::clamp(radius, 0, 3) : 0;
  visited_.clear();
}

bool LevelEditor::paint(int x, int y) {
  if (!stroke_ || (!continuous_ && changed_)) return false;
  if (level().terrain(x, y) == Terrain::Void) {
    interrupt();
    return false;
  }
  if (last_ == std::make_pair(x, y)) return false;
  const auto [sx, sy] = last_.value_or(std::make_pair(x, y));
  last_ = {x, y};
  const int steps = std::max({1, std::abs(sx - x), std::abs(sy - y)});
  bool painted = false;
  for (int i = 1; i <= steps; ++i) {
    const int cx = sx + static_cast<int>(std::lround((x - sx) * i / double(steps)));
    const int cy = sy + static_cast<int>(std::lround((y - sy) * i / double(steps)));
    for (int dy = -radius_; dy <= radius_; ++dy)
      for (int dx = -radius_; dx <= radius_; ++dx) {
        const std::pair tile{cx + dx, cy + dy};
        if (visited_.insert(tile).second) painted |= stroke_->apply(brush_, tile.first, tile.second);
      }
    if (!continuous_ && painted) break;
  }
  changed_ |= painted;
  return painted;
}

void LevelEditor::finish() {
  if (changed_) {
    if (saved_ > position_) saved_ = -1;
    history_.erase(history_.begin() + position_ + 1, history_.end());
    history_.push_back(std::move(*stroke_));
    ++position_;
    constexpr int MaxUndo = 32;
    if (position_ > MaxUndo) {
      history_.pop_front();
      --position_;
      if (saved_ >= 0) --saved_;
    }
  }
  changed_ = false;
  stroke_.reset();
  last_.reset();
  visited_.clear();
}

bool LevelEditor::undo() {
  finish();
  if (!canUndo()) return false;
  --position_;
  return true;
}

bool LevelEditor::redo() {
  finish();
  if (!canRedo()) return false;
  ++position_;
  return true;
}

bool LevelEditor::save(const std::filesystem::path& path) {
  finish();
  if (!level().save(path)) return false;
  saved_ = position_;
  return true;
}

bool LevelEditor::open(const std::filesystem::path& path) {
  auto loaded = Level::load(path);
  if (!loaded) return false;
  *this = LevelEditor(std::move(*loaded));
  return true;
}

}  // namespace radiant