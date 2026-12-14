#include "radiant/engine.hpp"

namespace radiant {

std::string name(BuildingKind k) {
  switch (k) {
    case BuildingKind::Keep: return "Radiant Keep";
    case BuildingKind::Cottage: return "Timber Cottage";
    case BuildingKind::LumberCamp: return "Lumber Camp";
    case BuildingKind::Quarry: return "Stone Mason";
    case BuildingKind::Windmill: return "Windmill Farm";
    case BuildingKind::Barracks: return "Royal Barracks";
    case BuildingKind::ArcheryRange: return "Archery Range";
    case BuildingKind::Watchtower: return "Watchtower";
    case BuildingKind::Blacksmith: return "Royal Blacksmith";
    case BuildingKind::SunSanctum: return "Sun Sanctum";
    case BuildingKind::StoneWall: return "Stone Wall";
    case BuildingKind::Stronghold: return "Dread Stronghold";
    case BuildingKind::EnemyHut: return "Raider War-Hut";
    case BuildingKind::EnemyTower: return "Dread Watchspire";
  }
  return "Unknown";
}

std::string name(UnitKind k) {
  switch (k) {
    case UnitKind::Villager: return "Villager";
    case UnitKind::Warden: return "Radiant Warden";
    case UnitKind::Spearman: return "Royal Spearman";
    case UnitKind::Swordsman: return "Vanguard Knight";
    case UnitKind::Archer: return "Sunbow Archer";
    case UnitKind::Sunweaver: return "Sunweaver Mage";
    case UnitKind::PrismPaladin: return "Prism Paladin";
    case UnitKind::Raider: return "Goblin Raider";
    case UnitKind::OrcBrute: return "Orc War-Brute";
    case UnitKind::ShadowArcher: return "Shadow Cultist";
    case UnitKind::DreadWarlord: return "Dread Warlord";
  }
  return "Unknown";
}

std::string relicName(Relic r) {
  switch (r) {
    case Relic::VanguardBanner: return "Vanguard Banner";
    case Relic::SunfeatherQuiver: return "Sunfeather Quiver";
    case Relic::GoldenHarvest: return "Golden Harvest";
    case Relic::Hearthstone: return "Hearthstone";
    case Relic::LionheartCrest: return "Lionheart Crest";
    case Relic::ArclandsConduit: return "Arclands Conduit";
    case Relic::RadiantPrism: return "Radiant Prism";
  }
  return "Unknown Relic";
}

std::string relicDescription(Relic r) {
  switch (r) {
    case Relic::VanguardBanner: return "Spearmen and Knights deal +5 damage.";
    case Relic::SunfeatherQuiver: return "Archers, Mages and towers attack faster.";
    case Relic::GoldenHarvest: return "Villagers carry more from each resource node.";
    case Relic::Hearthstone: return "+8 population capacity.";
    case Relic::LionheartCrest: return "Melee troops regenerate health over time.";
    case Relic::ArclandsConduit: return "Solar Flare recharges faster.";
    case Relic::RadiantPrism: return "Your troops and towers deal bonus damage.";
  }
  return "";
}

}  // namespace radiant
