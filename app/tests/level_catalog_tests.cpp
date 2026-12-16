#include "radiant/level_catalog.hpp"
#include "radiant/main_menu.hpp"

#include <cassert>
#include <iostream>
#include <string>

using namespace radiant;

namespace {

// The briefs and the World Map markers must describe the same levels in the same order.
void catalogMatchesWorldMap() {
  const auto& levels = levelCatalog();
  assert(levels.size() == WorldMap::Levels.size());
  for (size_t i = 0; i < levels.size(); ++i) {
    assert(std::string(levels[i].name) == WorldMap::Levels[i].name);
  }
}

// The shipped catalog must obey the game-mode rules from docs/PROJECT.md.
void shippedCatalogIsValid() {
  const auto& levels = levelCatalog();
  assert(validateCatalog(levels) == nullptr);
  int playable = 0;
  for (size_t i = 0; i < levels.size(); ++i) {
    const auto& level = levels[i];
    playable += level.playable;
    assert(level.mode == GameMode::Campaign);
    assert(countActors(level, ActorKind::Player) == 1);
    assert(countActors(level, ActorKind::Faction) >= 1);
    assert(level.span >= MinLevelSpan && level.span <= MaxLevelSpan);
  }
  assert(playable == 1);
  assert(levels[WorldMap::TestLevel].playable);
  // Only the Test Level has simulated content today.
  assert(countActors(levels[WorldMap::TestLevel], ActorKind::Event) == 1);
}

LevelBrief sample() {
  return {"Sample", GameMode::Campaign, 88, true, "A sample valley",
          {{ActorKind::Player, Controller::Human, "Settlers", "Build.", true},
           {ActorKind::Faction, Controller::Ai, "Dwarves", "Dig.", true}}};
}

void acceptsWellFormedBriefs() {
  const LevelBrief good = sample();
  assert(validateLevel(good) == nullptr);

  LevelBrief pvp = good;
  pvp.mode = GameMode::Pvp;
  pvp.playable = false;
  assert(validateLevel(pvp) != nullptr);  // one player is not a PvP match
  pvp.actors.push_back({ActorKind::Player, Controller::Human, "Rival", "Fight.", true});
  assert(validateLevel(pvp) == nullptr);
}

void rejectsBrokenBriefs() {
  const LevelBrief good = sample();

  LevelBrief bad = good;
  bad.actors[1].controller = Controller::Human;  // only player actors are human
  assert(validateLevel(bad) != nullptr);

  bad = good;
  bad.actors[1].controller = Controller::World;  // factions must be AI-driven
  assert(validateLevel(bad) != nullptr);

  bad = good;
  bad.actors[0].controller = Controller::Ai;  // a campaign player is a real person
  assert(validateLevel(bad) != nullptr);

  bad = good;
  bad.actors.push_back({ActorKind::Player, Controller::Human, "Second", "Also here.", true});
  assert(validateLevel(bad) != nullptr);  // campaigns have exactly one player

  bad = good;
  bad.actors.erase(bad.actors.begin());
  assert(validateLevel(bad) != nullptr);  // no player at all

  bad = good;
  bad.span = MaxLevelSpan + 1;
  assert(validateLevel(bad) != nullptr);

  bad = good;
  bad.actors.clear();
  assert(validateLevel(bad) != nullptr);

  bad = good;
  bad.mode = GameMode::Pvp;  // PvP cannot be playable before the mode ships
  bad.actors.push_back({ActorKind::Player, Controller::Human, "Rival", "Fight.", true});
  assert(validateLevel(bad) != nullptr);
}

void catalogRejectsDuplicatesAndEmptyPlay() {
  const LevelBrief good = sample();
  assert(validateCatalog({good}) == nullptr);
  assert(validateCatalog({good, good}) != nullptr);  // names must be unique

  LevelBrief locked = good;
  locked.playable = false;
  assert(validateCatalog({locked}) != nullptr);  // something must be playable
}

}  // namespace

int main() {
  catalogMatchesWorldMap();
  shippedCatalogIsValid();
  acceptsWellFormedBriefs();
  rejectsBrokenBriefs();
  catalogRejectsDuplicatesAndEmptyPlay();
  std::cout << "level catalog tests passed\n";
  return 0;
}
