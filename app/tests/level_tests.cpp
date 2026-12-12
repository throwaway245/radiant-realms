#include "radiant/editor_ui.hpp"

#include <cassert>
#include <chrono>
#include <fstream>
#include <iostream>

using namespace radiant;

namespace {
void circleAndBrushes() {
  LevelEditor editor(Level(48));
  assert(!editor.dirty());
  assert(editor.level().terrain(0, 0) == Terrain::Void);
  assert(editor.level().terrain(24, 0) == Terrain::Grass);
  assert(!editor.level().preview(Terrain::Grass, -1, 24).valid());
  assert(!editor.level().preview(PropKind{BuildingKind::Keep}, 24, 0).valid());
  editor.begin(Terrain::Sand, 2);
  assert(editor.paint(24, 0));
  assert(!editor.paint(24, 0));
  editor.finish();
  assert(editor.level().terrain(23, 2) == Terrain::Sand);
  assert(editor.level().terrain(23, -1) == Terrain::Void);
  editor.begin(Terrain::Dirt, 0);
  assert(editor.paint(6, 23));
  assert(editor.paint(36, 23));
  editor.interrupt();  // A stroke that crosses the HUD must not bridge the gap.
  assert(editor.paint(40, 23));
  editor.finish();
  assert(editor.level().terrain(25, 23) == Terrain::Dirt);
  assert(editor.level().terrain(38, 23) == Terrain::Grass);
  assert(editor.undo());
  assert(editor.level().terrain(25, 23) == Terrain::Grass);
  assert(editor.undo() && !editor.dirty());
  assert(editor.redo());
  editor.begin(Terrain::Void, 0);
  assert(!editor.paint(20, 20));
  editor.finish();
  assert(editor.canRedo());
  editor.begin(PropKind{Deposit::Oak}, 0);
  assert(editor.paint(20, 20));
  editor.finish();
  assert(!editor.canRedo());
}

void hillsAndFootprints() {
  Level level(48);
  assert(!level.apply(Tool::Mesa, 3, 3));
  assert(level.apply(Terrain::Dirt, 22, 26));
  assert(level.apply(Tool::Plateau, 24, 24));
  assert(!level.apply(Tool::Knoll, 26, 26));
  assert(level.terrain(24, 24) == Terrain::Hill);
  assert(level.terrain(22, 26) == Terrain::Cliff);
  assert(!level.apply(Terrain::Water, 24, 29));
  assert(!level.apply(Terrain::Water, 22, 26));
  assert(!level.apply(PropKind{UnitKind::Raider}, 24, 28));
  assert(!level.apply(PropKind{BuildingKind::Cottage}, 21, 23));
  assert(level.apply(PropKind{BuildingKind::Cottage}, 22, 23));
  assert(!level.apply(PropKind{Deposit::Stone}, 21, 22));
  assert(level.apply(Tool::Stairs, 25, 22));
  for (int y = 25; y < 29; ++y) {
    assert(level.terrain(24, y) == Terrain::Cliff);
    assert(level.terrain(25, y) == Terrain::Ramp);
  }
  assert(!level.apply(PropKind{DecorationKind::Rock}, 25, 24));
  assert(level.apply(Tool::Lower, 25, 27));
  assert(level.terrain(22, 26) == Terrain::Dirt);
  assert(level.props().size() == 1);
  assert(level.apply(Tool::Erase, 21, 22) && level.props().empty());
  assert(level.apply(Terrain::Water, 24, 24));
  assert(!level.apply(Tool::Plateau, 24, 24));
  assert(!level.apply(PropKind{Deposit::Fir}, 24, 24));
}

void persistenceAndPlay(const std::filesystem::path& folder) {
  const auto file = folder / "roundtrip.rrlevel";
  const auto save = folder / "save.dat";
  Engine game;
  assert(game.save(save.string()));
  Level level;
  assert(level.apply(Terrain::Corrupted, 54, 30));
  assert(level.apply(Tool::Plateau, 36, 36));
  assert(level.apply(Tool::Stairs, 37, 36));
  assert(level.apply(PropKind{Deposit::Gold}, 34, 34));
  assert(level.apply(PropKind{Deposit::Oak}, 28, 26));
  assert(!level.apply(Terrain::Water, 28, 26));
  assert(level.apply(PropKind{DecorationKind::Wagon}, 31, 27));
  assert(level.apply(PropKind{BuildingKind::Keep}, 26, 30));
  assert(!level.apply(PropKind{BuildingKind::Keep}, 24, 18));
  assert(level.apply(PropKind{BuildingKind::Stronghold}, 54, 30));
  assert(level.apply(PropKind{UnitKind::Villager}, 25, 32));
  assert(level.apply(PropKind{UnitKind::ShadowArcher}, 52, 30));
  assert(level.save(file));
  LevelEditor editor(Level(48));
  assert(editor.open(file));
  const auto& copy = editor.level();
  assert(copy.diameter() == 72 && !editor.dirty());
  for (int y = 0; y < 72; ++y) for (int x = 0; x < 72; ++x)
    assert(copy.terrain(x, y) == level.terrain(x, y));
  game.startLevel(copy, LevelMode::Edit);
  assert(game.authored() && game.paused() && game.width() == game.height());
  assert(game.tile(1, 36).visible && !game.tile(0, 0).seen);
  assert(game.tile(37, 38).terrain == Terrain::Ramp);
  assert(game.walkable(37.5 * TileSize, 38.5 * TileSize));
  assert(!game.walkable(36.5 * TileSize, 38.5 * TileSize));
  assert(game.nodes().size() == 2 && game.nodes()[1].oak && game.nodes()[0].amount > 0);
  assert(game.decorations().size() == 1 && game.decorations()[0].kind == DecorationKind::Wagon);
  assert(game.units().size() == 2 && game.units()[1].faction == Faction::Enemy);
  assert(game.units()[1].ranged && game.units()[0].hp > 0);
  assert(game.buildings().size() == 2 && game.enemyBuildingsRemaining() == 1);
  assert(game.keepId() == game.buildings().front().id && game.selectedBuildingId() == -1);
  game.update(.05);
  assert(game.elapsed() == 0 && !game.won() && !game.defeated());
  assert(!game.save(save.string()));
  game.startLevel(copy, LevelMode::Play);
  assert(!game.paused() && !game.tile(54, 30).visible);
  game.update(.05);
  assert(game.elapsed() > 0 && !game.won() && !game.defeated());
  assert(!game.save(save.string()));
  game.restart();
  assert(!game.authored() && game.decorations().empty() && game.load(save.string()));

  // A damaged mask, invalid id or missing record cannot replace the open level.
  const auto broken = folder / "broken.rrlevel";
  std::ifstream original(file);
  std::string data((std::istreambuf_iterator<char>(original)), {});
  auto badMask = data;
  badMask[badMask.find('.')] = 'g';
  auto badId = data;
  badId.replace(badId.find("b 0 "), 4, "b 99 ");
  for (const auto& invalid : {badMask, badId, data.substr(0, data.size() - 8), data + "extra", std::string("RADIANT_LEVEL 1\n9999999")}) {
    std::ofstream(broken) << invalid;
    assert(!editor.open(broken));
    assert(editor.level().props().size() == level.props().size());
  }
}

void controls(const std::filesystem::path& folder) {
  using A = EditorAction;
  using R = EditorUI::Result;
  EditorUI ui(folder);
  assert(ui.overWorld(480, 270));
  for (const auto& b : ui.buttons()) assert(!ui.overWorld(b.box.x, b.box.y));
  assert(ui.act(A::Test) == R::Stay && !ui.message.empty());
  ui.act(A::New);
  assert(!ui.overWorld(480, 270));
  assert(ui.act(A::Create, 48) == R::Center);
  for (auto [tab, x] : {std::pair{4, 12}, std::pair{7, 34}}) {
    ui.act(A::Tab, tab);
    ui.document.begin(ui.brush(), ui.brushRadius());
    assert(ui.document.paint(x, 24));
    ui.finishStroke();
  }
  assert(ui.act(A::Test) == R::Play);
  ui.key({KeyPress, 'S', ControlMask});
  assert(ui.dialog == EditorUI::Dialog::Save);
  ui.key({KeyPress, '1'});
  assert(ui.slot == 1 && !ui.document.dirty());
  ui.key({KeyPress, 'Z', ControlMask});
  assert(ui.document.dirty() && ui.act(A::Menu) == R::Stay);
  assert(ui.dialog == EditorUI::Dialog::Confirm);
  ui.key({KeyPress, RRKey_Escape});
  ui.key({KeyPress, 'Y', ControlMask});
  assert(!ui.document.dirty());
  ui.act(A::Create, 96);
  ui.act(A::Save);
  ui.act(A::Write, 1);
  assert(ui.dialog == EditorUI::Dialog::Confirm);
  ui.act(A::Cancel);
  ui.act(A::Open);
  assert(ui.key({KeyPress, '1'}) == R::Center);
  assert(ui.document.level().diameter() == 48 && ui.document.level().props().size() == 2);
}
}  // namespace

int main() {
  const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
  const auto folder = std::filesystem::temp_directory_path() / ("rr-level-test-" + std::to_string(stamp));
  assert(std::filesystem::create_directory(folder));
  circleAndBrushes();
  hillsAndFootprints();
  persistenceAndPlay(folder);
  controls(folder);
  std::filesystem::remove_all(folder);
  std::cout << "Level editor tests passed\n";
}