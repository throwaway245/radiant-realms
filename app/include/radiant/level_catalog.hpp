#pragma once

#include <string>
#include <vector>

namespace radiant {

// Level briefs describe how each campaign level is built from the abstract actor
// types in docs/PROJECT.md ("Game modes"). They are pure data: the simulation does
// not read them yet, so the World Map and tests can rely on them without touching
// the engine.

// Single-player campaign levels are playable now. PvP is recorded so a brief can
// already state how a level will be played once the mode ships.
enum class GameMode { Campaign, Pvp };

// Every level is populated by these four abstract actor types.
enum class ActorKind { Player, Faction, Event, Wildlife, Npc };

// Who drives an actor: a real person, an AI heuristic, or authored world rules.
enum class Controller { Human, Ai, World };

struct LevelActor {
  ActorKind kind;
  Controller controller;
  const char* name;
  const char* summary;
  bool implemented;  // false: described by the brief but not simulated yet
};

struct LevelBrief {
  const char* name;
  GameMode mode;
  int span;  // authored size in tiles (largest dimension of the map)
  bool playable;
  const char* tagline;
  std::vector<LevelActor> actors;
};

inline constexpr int MinLevelSpan = 48;
inline constexpr int MaxLevelSpan = 264;

inline const char* gameModeName(GameMode mode) {
  return mode == GameMode::Campaign ? "Campaign" : "PvP";
}

inline const char* actorKindName(ActorKind kind) {
  switch (kind) {
    case ActorKind::Player: return "Player";
    case ActorKind::Faction: return "Faction";
    case ActorKind::Event: return "Event";
    case ActorKind::Wildlife: return "Wildlife";
    case ActorKind::Npc: return "NPC";
  }
  return "Actor";
}

inline int countActors(const LevelBrief& level, ActorKind kind) {
  int count = 0;
  for (const auto& actor : level.actors) count += actor.kind == kind;
  return count;
}

// Returns nullptr when the brief follows the game-mode rules, otherwise the first problem.
inline const char* validateLevel(const LevelBrief& level) {
  if (!level.name || !*level.name) return "A level needs a name";
  if (level.span < MinLevelSpan || level.span > MaxLevelSpan) return "Level span is outside the supported range";
  if (level.actors.empty()) return "A level needs at least one actor";
  for (const auto& actor : level.actors) {
    if (!actor.name || !*actor.name) return "An actor needs a name";
    if (actor.kind == ActorKind::Player && actor.controller != Controller::Human)
      return "Player actors are always human-controlled";
    if (actor.kind != ActorKind::Player && actor.controller == Controller::Human)
      return "Only player actors can be human-controlled";
    if (actor.kind == ActorKind::Faction && actor.controller != Controller::Ai)
      return "Factions are always played by an AI";
  }
  const int players = countActors(level, ActorKind::Player);
  if (level.mode == GameMode::Campaign && players != 1) return "A campaign level has exactly one player";
  if (level.mode == GameMode::Pvp && players < 2) return "A PvP level seats at least two players";
  if (level.playable && level.mode != GameMode::Campaign) return "Only campaign levels can be playable yet";
  return nullptr;
}

// Checks the whole catalog: every brief is valid, names are unique, and at least
// one level can be played right now.
inline const char* validateCatalog(const std::vector<LevelBrief>& levels) {
  bool anyPlayable = false;
  for (size_t i = 0; i < levels.size(); ++i) {
    if (const char* error = validateLevel(levels[i])) return error;
    for (size_t j = 0; j < i; ++j)
      if (std::string(levels[i].name) == levels[j].name) return "Level names must be unique";
    anyPlayable = anyPlayable || levels[i].playable;
  }
  return anyPlayable ? nullptr : "The catalog needs at least one playable level";
}

// Briefs in the same order as WorldMap::Levels (see main_menu.hpp).
inline const std::vector<LevelBrief>& levelCatalog() {
  using K = ActorKind;
  using C = Controller;
  static const std::vector<LevelBrief> levels{
      {"Test Level", GameMode::Campaign, 264, true, "The Frontier's Azure Ford valley",
       {{K::Player, C::Human, "Amberbrook settlers", "Build the Keep, lumber camp and barracks, then hold the ford.", true},
        {K::Faction, C::Ai, "Dread Horde", "Raiders, orc brutes and shadow archers hold the north and east.", true},
        {K::Event, C::World, "Raid waves", "A raid marches on a timer, with a Dread Warlord every fifth wave.", true},
        {K::Wildlife, C::World, "Forest wolves", "Wolves nest in the timber and harass lone woodcutters.", false},
        {K::Npc, C::World, "Wandering merchant", "A trader stops at the Keep with goods to sell.", false}}},
      {"Amber Dunes", GameMode::Campaign, 88, false, "Oases and amber trade in the dunes",
       {{K::Player, C::Human, "Dune clan", "Settle the oases and trade amber with passing caravans.", false},
        {K::Faction, C::Ai, "Scarab swarm", "One hive, one unit type, tunnelling beneath the sand.", false},
        {K::Event, C::World, "Sandstorm", "Storms bury roads and cut vision for a full minute.", false},
        {K::Npc, C::World, "Caravan trader", "A camel caravan visits the oases with goods to sell.", false}}},
      {"Dreadspire", GameMode::Campaign, 104, false, "A blood-red spire above the dead",
       {{K::Player, C::Human, "Spire wardens", "Hold the spire summit and guard the roads below.", false},
        {K::Faction, C::Ai, "Skeleton legion", "Skeletal soldiers march from the spire, one unit type only.", false},
        {K::Event, C::World, "Blood moon", "Zombie waves rise around your town when the moon turns red.", false},
        {K::Wildlife, C::World, "Ember dragon", "The end boss sleeps on the summit and wakes when provoked.", false}}},
      {"Frostfall", GameMode::Campaign, 88, false, "Frozen lakes and a dwarven clan",
       {{K::Player, C::Human, "Frostfall hearth", "Survive the winter with fuel, food and walls.", false},
        {K::Faction, C::Ai, "Frost dwarves", "Dwarven clans dig in around the frozen lakes.", false},
        {K::Event, C::World, "Blizzard", "Snowfall cuts vision and freezes the rivers solid.", false},
        {K::Wildlife, C::World, "Brown bears", "Bears wander the frozen shores and avoid settlements.", false}}},
      {"Pinewatch", GameMode::Campaign, 72, false, "A dark forest where rangers keep watch",
       {{K::Player, C::Human, "Pinewatch rangers", "Clear the timber and light watchfires before nightfall.", false},
        {K::Faction, C::Ai, "Skeleton legion", "Skeletal soldiers creep out of the pines at night.", false},
        {K::Event, C::World, "Blood moon", "Zombie waves gather in the pines when the moon turns red.", false},
        {K::Wildlife, C::World, "Foxes", "Foxes raid henhouses and dart between the trees.", false}}},
      {"Windmill Vale", GameMode::Campaign, 72, false, "Farmland under the windmills",
       {{K::Player, C::Human, "Vale millers", "Grow wheat, mill flour and feed the valley.", false},
        {K::Faction, C::Ai, "Bandit clans", "Human bandits raid fields and steal grain.", false},
        {K::Event, C::World, "Zombie waves", "Undead rise from the old graves beside the fields.", false},
        {K::Npc, C::World, "Travelling miller", "A miller arrives with grain seed and fresh gossip.", false}}},
      {"Tidehaven", GameMode::Campaign, 104, false, "A harbour on a restless coast",
       {{K::Player, C::Human, "Tidehaven harbour", "Build boats and a harbour before the sea turns.", false},
        {K::Faction, C::Ai, "Tide raiders", "Raiders land from longboats along the shore.", false},
        {K::Event, C::World, "Tidal flood", "Spring tides flood the low ground for a while.", false},
        {K::Wildlife, C::World, "Giant crabs", "Crabs scuttle over the rocks and pinch at passers-by.", false}}},
  };
  return levels;
}

}  // namespace radiant
