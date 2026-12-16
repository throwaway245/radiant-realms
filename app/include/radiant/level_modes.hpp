#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace radiant {

// High-level game modes from docs/PROJECT.md.
enum class GameMode { SinglePlayer, PvP };
enum class PvPFormat { None, FreeForAll, TeamsOfTwo, TeamsOfThree };

// Player clan chosen at the start of a level (Northgard-inspired).
enum class Clan { Dawnwardens, Ironbark, Sunforge, Frostwatch };

// The four abstract actor types present inside circular levels.
enum class ActorKind { Player, NonHumanFaction, ChallengeEvent, WildNpc };

// Non-human AI faction races using simplified mechanics (typically 1 building & 1 unit type).
enum class NonHumanRace { Orcs, Dwarves, Skeletons, Goblins };

// Dynamic challenges and scripted/recurring level events.
enum class EventKind { ZombieWave, BloodMoon, Blizzard, MerchantVisit, DragonAwakening };

// Wild animals and single unique NPCs.
enum class NpcRole { None, Wildlife, Merchant, Boss };

// Resource counter owned by an individual player or non-human faction actor.
// Includes food, stone, iron, copper alongside wood and gold.
struct ActorResources {
  int wood{0};
  int stone{0};
  int food{0};
  int iron{0};
  int copper{0};
  int gold{0};
};

// Trade entry offered by a visiting Wandering Merchant NPC.
struct MerchantOffer {
  enum class Currency { Wood, Stone, Food, Iron, Copper, Gold };
  int id{};
  const char* label{};
  Currency costKind{Currency::Gold};
  int costAmount{};
  Currency rewardKind{Currency::Food};
  int rewardAmount{};
};

// Descriptor for one actor participating in a circular level.
struct LevelActor {
  int id{};
  std::string name;
  ActorKind kind{ActorKind::Player};
  bool human{true};          // True for human-unit players; false for non-human races / monsters / animals.
  bool aiControlled{false};  // Players may be human or AI (SinglePlayer only); NonHumanFaction is always AI.
  int team{0};               // 0 = neutral / event / wild, 1..N = team or FFA slot.
  Clan clan{Clan::Dawnwardens};
  NonHumanRace race{NonHumanRace::Orcs};
  int primaryBuildingType{-1};  // Optional BuildingKind cast for simplified non-human factions.
  int primaryUnitType{-1};      // Optional UnitKind cast for simplified non-human factions.
  EventKind eventKind{EventKind::BloodMoon};
  double triggerTime{90.0};     // Seconds until first trigger (<= 0 means dormant/manual).
  double duration{25.0};        // Duration for timed events such as BloodMoon or Blizzard.
  double interval{120.0};       // Repeat interval in seconds (0 = one-shot).
  NpcRole npcRole{NpcRole::None};
  ActorResources resources{};
  int spawnX{-1};
  int spawnY{-1};
};

// Live simulation state tracking a ChallengeEvent actor.
struct ActorEventState {
  int actorId{};
  EventKind kind{EventKind::BloodMoon};
  bool active{false};
  int triggeredCount{0};
  double nextTrigger{0.0};
  double remainingDuration{0.0};
};

struct ClanSpec {
  Clan id;
  const char* name;
  const char* motto;
  const char* bonus;
  const char* accentHex;
  int startWood;
  int startStone;
  int startFood;
  int startIron;
  int startCopper;
  int startGold;
};

struct LevelDescriptor {
  const char* name;
  GameMode mode;
  PvPFormat pvpFormat;
  const char* summary;
  const char* nonHumanSummary;
  const char* eventSummary;
  const char* npcSummary;
  bool playable;
};

inline constexpr std::array<ClanSpec, 4> kClans{{
    {Clan::Dawnwardens, "Clan Dawnwarden", "Shield of the First Sun",
     "+40 Gold, balanced frontier start", "#e8bf79", 240, 150, 220, 25, 20, 150},
    {Clan::Ironbark, "Clan Ironbark", "Roots Deep, Axes Sharp",
     "+90 Wood, +50 Food woodland stock", "#8ec477", 330, 150, 270, 20, 25, 110},
    {Clan::Sunforge, "Clan Sunforge", "Hammers of the High Ridge",
     "+80 Stone, +45 Iron, +40 Copper", "#c8a978", 220, 230, 210, 70, 60, 120},
    {Clan::Frostwatch, "Clan Frostwatch", "Vigilant Through the Long Night",
     "+60 Food, +60 Gold, winter hardy", "#88c2d9", 230, 160, 280, 30, 30, 170},
}};

inline const ClanSpec& clanSpec(Clan clan) {
  const size_t idx = static_cast<size_t>(clan);
  return kClans[idx < kClans.size() ? idx : 0];
}

inline Clan nextClan(Clan current, int step) {
  const int count = static_cast<int>(kClans.size());
  const int raw = (static_cast<int>(current) + step) % count;
  return static_cast<Clan>(raw < 0 ? raw + count : raw);
}

inline constexpr std::array<LevelDescriptor, 7> kWorldLevelDescriptors{{
    {"Test Level", GameMode::SinglePlayer, PvPFormat::None,
     "Verdant Frontier: build Amberbrook against Dread Horde & wilds.",
     "Dread Horde (Orcs) + Ironhollow Dwarves",
     "Blood Moon & Zombie Waves",
     "Wolves, Bears, Foxes, Merchant & Elder Dragon", true},
    {"Amber Dunes", GameMode::SinglePlayer, PvPFormat::None,
     "Sun-scorched mesa basin with rival desert clan.",
     "Dune Skeletons & Goblin Scavengers",
     "Sandstorm & Blood Moon",
     "Oasis Merchant & Canyon Wyrm", false},
    {"Dreadspire", GameMode::SinglePlayer, PvPFormat::None,
     "Corrupted citadel siege across three terraced rims.",
     "Dread Horde & Crypt Undead",
     "Relentless Zombie Waves",
     "Elder Dragon Perched at Summit", false},
    {"Frostfall", GameMode::PvP, PvPFormat::TeamsOfTwo,
     "2v2 frozen highland battle (human players only).",
     "Frost Dwarves & Ice Undead",
     "Long Blizzard & Blood Moon",
     "Arctic Wolves, Bears & Trade Wagon", false},
    {"Pinewatch", GameMode::SinglePlayer, PvPFormat::None,
     "Deep dark forest survival alongside an AI ally.",
     "Woodland Goblins",
     "Midnight Zombie Ambush",
     "Wolf Packs, Foxes & Bear Dens", false},
    {"Windmill Vale", GameMode::PvP, PvPFormat::FreeForAll,
     "Free-for-all circular valley for human clans.",
     "Hill Dwarves guarding mines",
     "Harvest Fair & Blood Moon",
     "Wandering Merchant on trade road", false},
    {"Tidehaven", GameMode::PvP, PvPFormat::TeamsOfThree,
     "3v3 coastal archipelago with central shrine.",
     "Sunken Undead Raiders",
     "Crimson Tide & Storms",
     "Merchant & Elder Dragon", false},
}};

inline const char* gameModeName(GameMode mode) {
  return mode == GameMode::PvP ? "PvP" : "Single Player";
}

inline const char* pvpFormatName(PvPFormat format) {
  switch (format) {
    case PvPFormat::FreeForAll: return "Free for All";
    case PvPFormat::TeamsOfTwo: return "Teams of 2";
    case PvPFormat::TeamsOfThree: return "Teams of 3";
    case PvPFormat::None: break;
  }
  return "Campaign";
}

inline const char* clanName(Clan clan) { return clanSpec(clan).name; }

inline const char* actorKindName(ActorKind kind) {
  switch (kind) {
    case ActorKind::Player: return "Player";
    case ActorKind::NonHumanFaction: return "Non-Human Faction";
    case ActorKind::ChallengeEvent: return "Challenge / Event";
    case ActorKind::WildNpc: return "Wild / NPC";
  }
  return "Actor";
}

inline const char* raceName(NonHumanRace race) {
  switch (race) {
    case NonHumanRace::Orcs: return "Orcs";
    case NonHumanRace::Dwarves: return "Dwarves";
    case NonHumanRace::Skeletons: return "Skeletons";
    case NonHumanRace::Goblins: return "Goblins";
  }
  return "Unknown";
}

inline const char* eventName(EventKind kind) {
  switch (kind) {
    case EventKind::ZombieWave: return "Zombie Wave";
    case EventKind::BloodMoon: return "Blood Moon";
    case EventKind::Blizzard: return "Blizzard";
    case EventKind::MerchantVisit: return "Merchant Visit";
    case EventKind::DragonAwakening: return "Dragon Awakening";
  }
  return "Event";
}

inline const char* npcRoleName(NpcRole role) {
  switch (role) {
    case NpcRole::Wildlife: return "Wild Animal";
    case NpcRole::Merchant: return "Wandering Merchant";
    case NpcRole::Boss: return "Boss NPC";
    case NpcRole::None: break;
  }
  return "NPC";
}

inline std::vector<MerchantOffer> defaultMerchantOffers() {
  using C = MerchantOffer::Currency;
  return {
      {1, "Buy 60 Food (35 Gold)", C::Gold, 35, C::Food, 60},
      {2, "Buy 50 Stone (40 Wood)", C::Wood, 40, C::Stone, 50},
      {3, "Buy 25 Iron (45 Gold)", C::Gold, 45, C::Iron, 25},
      {4, "Buy 25 Copper (45 Gold)", C::Gold, 45, C::Copper, 25},
      {5, "Sell 60 Wood (35 Gold)", C::Wood, 60, C::Gold, 35},
  };
}

// Validates level actor composition against docs/PROJECT.md rules:
// - SinglePlayer: exactly 1 real (non-AI) human Player; AI players, non-human
//   factions, events and wild/NPCs are all allowed.
// - PvP: zero AI-controlled human Players and at least 2 real human Players;
//   non-human factions, events and wild/NPCs are still allowed.
// - NonHumanFaction must always be AI-controlled.
inline bool validateLevelActors(GameMode mode, PvPFormat format,
                                const std::vector<LevelActor>& actors,
                                std::string* errorOut = nullptr) {
  int realPlayers = 0;
  int aiPlayers = 0;
  for (const auto& actor : actors) {
    if (actor.kind == ActorKind::NonHumanFaction && !actor.aiControlled) {
      if (errorOut) *errorOut = "Non-human factions must be AI-controlled.";
      return false;
    }
    if (actor.kind == ActorKind::Player) {
      if (!actor.human) {
        if (errorOut) *errorOut = "Player actors must use human troops.";
        return false;
      }
      if (actor.aiControlled) ++aiPlayers;
      else ++realPlayers;
    }
  }
  if (mode == GameMode::SinglePlayer) {
    if (realPlayers != 1) {
      if (errorOut) *errorOut = "Single player levels need exactly 1 real player.";
      return false;
    }
  } else {
    if (aiPlayers > 0) {
      if (errorOut) *errorOut = "PvP levels cannot contain AI-controlled player factions.";
      return false;
    }
    if (realPlayers < 2) {
      if (errorOut) *errorOut = "PvP levels need at least 2 real players.";
      return false;
    }
    if (format == PvPFormat::None) {
      if (errorOut) *errorOut = "PvP levels need a match format (FFA, 2v2, or 3v3).";
      return false;
    }
  }
  return true;
}

inline int countActorsByKind(const std::vector<LevelActor>& actors, ActorKind kind) {
  return static_cast<int>(std::count_if(actors.begin(), actors.end(),
                                        [&](const LevelActor& a) { return a.kind == kind; }));
}

}  // namespace radiant
