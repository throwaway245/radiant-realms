#include "radiant/editor_ui.hpp"

#include <algorithm>
#include <cassert>
#include <chrono>
#include <fstream>
#include <iostream>
#include <iterator>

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

void incrementalElevation() {
  LevelEditor editor(Level(48));
  for (int height = 1; height <= MaxElevation; ++height) {
    editor.begin(Tool::Raise, 0);
    assert(editor.paint(24, 24));
    editor.finish();
    assert(editor.level().cell(24, 24).elevation == height);
  }
  assert(!editor.level().preview(Tool::Raise, 24, 24).valid());
  editor.begin(Tool::Raise, 0);
  assert(!editor.paint(24, 24));
  editor.finish();
  for (int height = MaxElevation - 1; height >= 0; --height) {
    editor.begin(Tool::Lower, 0);
    assert(editor.paint(24, 24));
    editor.finish();
    assert(editor.level().cell(24, 24).elevation == height);
  }
  // Overlapping stamps within one drag step each tile only once.
  editor.begin(Tool::Raise, 1);
  assert(editor.paint(20, 20) && editor.paint(22, 20));
  assert(!editor.paint(21, 20));
  editor.finish();
  assert(editor.level().cell(21, 20).elevation == 1);
  editor.begin(Tool::Raise, 1);
  assert(editor.paint(20, 20) && editor.paint(22, 20));
  editor.finish();
  assert(editor.level().cell(21, 20).elevation == 2);
  editor.begin(Tool::Lower, 1);
  assert(editor.paint(20, 20) && editor.paint(22, 20));
  assert(!editor.paint(21, 20));
  editor.finish();
  assert(editor.level().cell(21, 20).elevation == 1);
}

void hillsAndFootprints() {
  LevelEditor editor(Level(48));
  editor.begin(Tool::Raise, 1);
  assert(editor.paint(21, 23) && editor.paint(26, 23) && editor.paint(26, 26));
  editor.finish();
  assert(editor.level().cell(24, 23).elevated());
  assert(!editor.level().cell(24, 25).elevated());
  editor.begin(Tool::Slope, 0);
  assert(editor.paint(22, 22) && editor.paint(25, 22));
  editor.finish();
  for (int x = 22; x <= 25; ++x) assert(editor.level().cell(x, 22).slope());
  assert(editor.undo() && !editor.level().cell(23, 22).slope());
  assert(editor.undo() && !editor.level().cell(23, 22).elevated());
  assert(editor.redo() && editor.redo());
  editor.begin(Tool::Lower, 0);
  assert(editor.paint(26, 24) && editor.paint(26, 26));
  editor.finish();
  assert(!editor.level().cell(26, 25).elevated());
  assert(editor.level().cell(25, 25).elevated());

  Level level = editor.level();
  assert(!level.apply(Tool::Raise, 3, 3));
  assert(!level.apply(Tool::Slope, 18, 23));  // plain
  assert(!level.apply(Tool::Slope, 22, 23));  // interior
  assert(!level.apply(Terrain::Water, 22, 22));
  assert(!level.apply(PropKind{UnitKind::Raider}, 22, 22));
  assert(!level.apply(PropKind{BuildingKind::Cottage}, 20, 24));
  assert(!level.apply(PropKind{BuildingKind::Cottage}, 22, 23));
  assert(level.apply(PropKind{BuildingKind::Cottage}, 22, 24));
  assert(!level.apply(PropKind{Deposit::Stone}, 21, 23));
  assert(!level.apply(Tool::Lower, 22, 23));
  assert(!level.apply(Tool::Slope, 21, 24));
  assert(level.apply(Tool::Erase, 21, 23) && level.props().empty());
  assert(level.apply(Tool::Raise, 22, 21));  // the opening became interior
  assert(!level.cell(22, 22).slope() && level.cell(22, 22).elevated());
  assert(level.apply(Tool::Raise, 23, 22));  // close just one opening
  assert(!level.cell(23, 22).slope() && level.cell(24, 22).slope());
  for (const auto ground : {Terrain::Dirt, Terrain::Sand, Terrain::Corrupted, Terrain::Water}) {
    assert(level.apply(ground, 24, 23));
    assert(level.apply(Tool::Lower, 24, 23));
    assert(level.terrain(24, 23) == ground && !level.cell(24, 23).elevated());
    assert(level.apply(Tool::Raise, 24, 23));
    assert(level.terrain(24, 23) == ground);
  }
  assert(!level.apply(PropKind{Deposit::Fir}, 24, 23));
  assert(!level.apply(Tool::Slope, 24, 23));
}

void persistenceAndPlay(const std::filesystem::path& folder) {
  const auto file = folder / "roundtrip.rrlevel";
  const auto save = folder / "save.dat";
  Engine game;
  const auto defaultDecorations = game.decorations().size();
  assert(game.save(save.string()));
  Level level;
  assert(level.apply(Terrain::Corrupted, 54, 30));
  for (int y = 34; y <= 38; ++y) for (int x = 34; x <= 38; ++x)
    if (x != 38 || y != 38) assert(level.apply(Tool::Raise, x, y));
  assert(level.apply(Tool::Raise, 35, 35));
  assert(level.apply(Tool::Raise, 35, 35));
  assert(level.cell(35, 35).elevation == MaxElevation);
  assert(level.apply(Terrain::Dirt, 37, 38));
  assert(level.apply(Tool::Slope, 37, 38));
  assert(level.apply(Tool::Slope, 34, 35));
  assert(level.apply(PropKind{Deposit::Gold}, 34, 34));
  assert(level.apply(PropKind{Deposit::Oak}, 28, 26));
  assert(!level.apply(Terrain::Water, 28, 26));
  assert(level.apply(PropKind{DecorationKind::Wagon}, 31, 27));
  assert(level.apply(PropKind{BuildingKind::Keep}, 26, 30));
  assert(!level.apply(PropKind{BuildingKind::Keep}, 24, 18));
  assert(level.apply(PropKind{BuildingKind::Stronghold}, 54, 30));
  assert(level.apply(PropKind{UnitKind::Villager}, 25, 32));
  assert(level.apply(PropKind{UnitKind::ShadowArcher}, 52, 30));
  level.setMode(GameMode::SinglePlayer);
  LevelActor playerActor; playerActor.id = 1; playerActor.name = "Amberbrook"; playerActor.kind = ActorKind::Player; playerActor.clan = Clan::Ironbark;
  LevelActor dwarfActor; dwarfActor.id = 2; dwarfActor.name = "Ironhollow Dwarves"; dwarfActor.kind = ActorKind::NonHumanFaction; dwarfActor.race = NonHumanRace::Dwarves;
  dwarfActor.primaryBuildingType = static_cast<int>(BuildingKind::DwarfHall);
  dwarfActor.primaryUnitType = static_cast<int>(UnitKind::DwarfWarrior);
  dwarfActor.resources.stone = 120;
  LevelActor moonEvent; moonEvent.id = 3; moonEvent.name = "Blood Moon"; moonEvent.kind = ActorKind::ChallengeEvent; moonEvent.eventKind = EventKind::BloodMoon; moonEvent.triggerTime = 95.0; moonEvent.duration = 24.0;
  LevelActor dragonNpc; dragonNpc.id = 4; dragonNpc.name = "Ashwing Dragon"; dragonNpc.kind = ActorKind::WildNpc; dragonNpc.npcRole = NpcRole::Boss;
  level.addActor(playerActor);
  level.addActor(dwarfActor);
  level.addActor(moonEvent);
  level.addActor(dragonNpc);
  assert(level.validForMode());
  assert(level.save(file));
  const auto version2File = folder / "version2.rrlevel";
  Level oldLevel(48);
  assert(oldLevel.apply(Tool::Raise, 24, 24));
  assert(oldLevel.apply(Tool::Slope, 24, 24));
  const auto version2Source = folder / "version2-source.rrlevel";
  assert(oldLevel.save(version2Source));
  std::ifstream savedVersion3(version2Source);
  std::string version2Data((std::istreambuf_iterator<char>(savedVersion3)), {});
  const std::string version4Header = "RADIANT_LEVEL 4";
  assert(!version2Data.empty() && version2Data.rfind(version4Header, 0) == 0);
  version2Data.replace(0, version4Header.size(), "RADIANT_LEVEL 2");
  std::replace(version2Data.begin(), version2Data.end(), 'a', 's');
  // Drop the trailing v4 mode/format/actors line so legacy v2 stops cleanly after props.
  if (const auto tail = version2Data.rfind("\n0 0 0\n"); tail != std::string::npos) {
    version2Data.resize(tail + 1);
  }
  std::ofstream(version2File) << version2Data;
  const auto reopenedVersion2 = Level::load(version2File);
  assert(reopenedVersion2 && reopenedVersion2->cell(24, 24).elevation == 1 && reopenedVersion2->cell(24, 24).slope());
  LevelEditor editor(Level(48));
  assert(editor.open(file));
  const auto& copy = editor.level();
  assert(copy.diameter() == 72 && !editor.dirty());
  for (int y = 0; y < 72; ++y) for (int x = 0; x < 72; ++x) {
    assert(copy.terrain(x, y) == level.terrain(x, y));
    assert(copy.cell(x, y).elevation == level.cell(x, y).elevation);
    assert(copy.cell(x, y).slope() == level.cell(x, y).slope());
  }
  assert(copy.cell(35, 35).elevation == MaxElevation);
  assert(copy.mode() == GameMode::SinglePlayer && copy.actors().size() == 4);
  assert(copy.actors()[1].name == "Ironhollow Dwarves" && copy.actors()[1].resources.stone == 120);
  assert(copy.actors()[2].eventKind == EventKind::BloodMoon && copy.actors()[3].npcRole == NpcRole::Boss);
  game.startLevel(copy, LevelMode::Edit);
  assert(game.authored() && game.paused() && game.width() == game.height());
  assert(game.tile(1, 36).visible && !game.tile(0, 0).seen);
  assert(game.tile(37, 38).terrain == Terrain::Dirt && game.tile(37, 38).slope());
  assert(game.walkable(37.5 * TileSize, 39 * TileSize));
  assert(!game.walkable(36.5 * TileSize, 39 * TileSize));
  assert(game.walkable(36.5 * TileSize, 39.5 * TileSize));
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
  assert(!game.authored() && game.decorations().size() == defaultDecorations && game.load(save.string()));

  // A damaged mask, invalid id or missing record cannot replace the open level.
  const auto broken = folder / "broken.rrlevel";
  std::ifstream original(file);
  std::string data((std::istreambuf_iterator<char>(original)), {});
  auto badMask = data;
  badMask[badMask.find('.')] = 'g';
  auto badId = data;
  badId.replace(badId.find("b 0 "), 4, "b 99 ");
  auto badHeight = data, interiorSlope = data;
  const auto heights = data.find("\n00000") + 1;
  badHeight[heights] = '1';  // outside the realm
  interiorSlope[heights + 36 * 73 + 36] = 'a';
  for (const auto& invalid : {badMask, badId, badHeight, interiorSlope, data.substr(0, data.size() - 24), data + " extra", std::string("RADIANT_LEVEL 1\n9999999")}) {
    std::ofstream(broken) << invalid;
    assert(!editor.open(broken));
    assert(editor.level().props().size() == level.props().size());
  }

  const auto legacy = folder / "legacy.rrlevel";
  std::ofstream(legacy) << "RADIANT_LEVEL 1\n" << data.substr(data.find('\n') + 1, heights - data.find('\n') - 1)
                        << "1\n34 34 5 9 37\n1\nn 4 34 34\n";
  assert(editor.open(legacy));
  assert(editor.level().cell(37, 38).slope() && editor.level().cell(34, 34).elevated());
  assert(!editor.level().cell(36, 39).elevated() && editor.level().props().size() == 1);
  assert(editor.save(legacy) && editor.open(legacy) && editor.level().cell(37, 38).slope());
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
  ui.act(A::Tab, 1);
  assert(ui.brush() == Brush{Tool::Raise} && ui.brush(true) == Brush{Tool::Lower});
  ui.act(A::Larger);
  ui.act(A::Pick, 1);
  assert(ui.brushRadius() == 1 && ui.brush() == Brush{Tool::Slope});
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
  incrementalElevation();
  hillsAndFootprints();
  persistenceAndPlay(folder);
  controls(folder);
  std::filesystem::remove_all(folder);
  std::cout << "Level editor tests passed\n";
}