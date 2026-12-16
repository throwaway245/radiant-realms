#include "radiant/engine.hpp"
#include "radiant/hill_tiles.hpp"
#include "radiant/level.hpp"
#include "frontier_layout.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <functional>
#include <iomanip>
#include <initializer_list>
#include <limits>
#include <numeric>
#include <random>
#include <sstream>
#include <string_view>
#include <tuple>

namespace radiant {
namespace {
constexpr double Pi = 3.14159265358979323846;
struct UnitSpec { double hp, damage, armor, speed, range; bool ranged; Faction faction; BuildingKind host; double time; Resources cost; };
struct BuildingSpec { int width, height; double hp, time; Resources cost; int pop; };
double dist(double ax,double ay,double bx,double by){return std::hypot(ax-bx,ay-by);}
bool withinReach(const Engine& map, const Unit& u, double x, double y, double radius) {
  return dist(u.x, u.y, x, y) <= radius && map.tileAt(u.x, u.y).elevation == map.tileAt(x, y).elevation;
}
int index(WorkerRole r){return static_cast<int>(r);}
bool footprintVisible(const Engine&engine,const Building&b){const double hx=b.width*TileSize*.5-3,hy=b.height*TileSize*.5-3;return engine.tile(static_cast<int>(b.x/TileSize),static_cast<int>(b.y/TileSize)).visible||engine.tile(static_cast<int>((b.x-hx)/TileSize),static_cast<int>((b.y-hy)/TileSize)).visible||engine.tile(static_cast<int>((b.x+hx)/TileSize),static_cast<int>((b.y-hy)/TileSize)).visible||engine.tile(static_cast<int>((b.x-hx)/TileSize),static_cast<int>((b.y+hy)/TileSize)).visible||engine.tile(static_cast<int>((b.x+hx)/TileSize),static_cast<int>((b.y+hy)/TileSize)).visible;}
bool footprintSeen(const Engine&engine,const Building&b){const double hx=b.width*TileSize*.5-3,hy=b.height*TileSize*.5-3;return engine.tile(static_cast<int>(b.x/TileSize),static_cast<int>(b.y/TileSize)).seen||engine.tile(static_cast<int>((b.x-hx)/TileSize),static_cast<int>((b.y-hy)/TileSize)).seen||engine.tile(static_cast<int>((b.x+hx)/TileSize),static_cast<int>((b.y-hy)/TileSize)).seen||engine.tile(static_cast<int>((b.x-hx)/TileSize),static_cast<int>((b.y+hy)/TileSize)).seen||engine.tile(static_cast<int>((b.x+hx)/TileSize),static_cast<int>((b.y+hy)/TileSize)).seen;}
UnitSpec spec(UnitKind k) {
  using U=UnitKind; const auto none=Resources{0,0,0,0};
  switch(k){
    case U::Villager:return {75,6,0,78,28,false,Faction::Player,BuildingKind::Keep,5,{0,0,40,0}};
    case U::Warden:return {340,26,4,88,38,false,Faction::Player,BuildingKind::Keep,12,none};
    case U::Spearman:return {135,15,2,80,34,false,Faction::Player,BuildingKind::Barracks,6,{25,0,45,0}};
    case U::Swordsman:return {215,23,5,74,34,false,Faction::Player,BuildingKind::Barracks,8,{0,0,65,30}};
    case U::Archer:return {95,17,1,84,195,true,Faction::Player,BuildingKind::ArcheryRange,6.5,{35,0,45,0}};
    case U::Sunweaver:return {120,22,2,78,205,true,Faction::Player,BuildingKind::SunSanctum,9,{0,0,55,45}};
    case U::PrismPaladin:return {360,34,6,90,40,false,Faction::Player,BuildingKind::SunSanctum,12,{0,0,60,120}};
    case U::Raider:return {95,11,1,82,30,false,Faction::Enemy,BuildingKind::EnemyHut,5,none};
    case U::OrcBrute:return {210,20,3,68,34,false,Faction::Enemy,BuildingKind::Stronghold,8,none};
    case U::ShadowArcher:return {85,14,0,78,180,true,Faction::Enemy,BuildingKind::EnemyTower,6,none};
    case U::DreadWarlord:return {680,32,5,66,42,false,Faction::Enemy,BuildingKind::Stronghold,15,none};
    case U::Skeleton:return {72,10,0,72,28,false,Faction::Enemy,BuildingKind::Crypt,4.5,none};
    case U::DwarfWarrior:return {175,18,4,66,32,false,Faction::Enemy,BuildingKind::DwarfHall,7,none};
    case U::Wolf:return {68,12,0,98,26,false,Faction::Wildlife,BuildingKind::WildDen,5,none};
    case U::Bear:return {240,22,3,68,32,false,Faction::Wildlife,BuildingKind::WildDen,8,none};
    case U::Fox:return {36,0,0,104,0,false,Faction::Wildlife,BuildingKind::WildDen,4,none};
    case U::WanderingMerchant:return {260,0,2,58,0,false,Faction::Merchant,BuildingKind::Keep,10,none};
    case U::ElderDragon:return {1150,42,6,72,185,true,Faction::Boss,BuildingKind::Stronghold,20,none};
  }
  return {70,8,0,60,24,false,Faction::Enemy,BuildingKind::EnemyHut,6,none};
}
BuildingSpec spec(BuildingKind k) {
  using B=BuildingKind;
  switch(k){
    case B::Keep:return {3,3,1400,20,{250,200,0,0},10};
    case B::Cottage:return {2,2,380,8,{65,0,0,0},6};
    case B::LumberCamp:return {2,2,420,8,{55,0,0,0},0};
    case B::Quarry:return {2,2,480,10,{75,25,0,0},0};
    case B::Windmill:return {2,2,440,10,{85,20,0,0},0};
    case B::Barracks:return {3,2,680,12,{110,55,0,0},0};
    case B::ArcheryRange:return {3,2,580,12,{115,45,0,0},0};
    case B::Watchtower:return {2,2,650,11,{70,85,0,0},0};
    case B::Blacksmith:return {2,2,560,12,{95,80,0,0},0};
    case B::SunSanctum:return {3,2,720,15,{120,110,0,60},0};
    case B::StoneWall:return {1,1,340,3,{0,12,0,0},0};
    case B::Stronghold:return {3,3,1650,1,{0,0,0,0},0};
    case B::EnemyHut:return {2,2,580,1,{0,0,0,0},0};
    case B::EnemyTower:return {2,2,520,1,{0,0,0,0},0};
    case B::DwarfHall:return {3,2,1100,1,{0,0,0,0},0};
    case B::Crypt:return {2,2,720,1,{0,0,0,0},0};
    case B::WildDen:return {2,2,360,1,{0,0,0,0},0};
  }
  return {2,2,300,6,{0,0,0,0},0};
}
struct TechSpec { Resources cost; int tier; const char* label; };
TechSpec spec(Technology t) {
  using T=Technology;
  switch(t){
    case T::Archery:return {{80,0,40,0},1,"Fletching Guild"};
    case T::WatchtowerBlueprint:return {{70,60,0,0},1,"Masonry Fortifications"};
    case T::BlacksmithBlueprint:return {{85,70,0,0},1,"Royal Ironworks"};
    case T::KnightTraining:return {{0,0,80,45},1,"Chivalric Order"};
    case T::SanctumBlueprint:return {{0,90,0,65},2,"Arcane Sanctification"};
    case T::TemperedBlades:return {{60,0,0,60},1,"Tempered Sun-Steel"};
    case T::PlateArmor:return {{0,75,0,60},1,"Radiant Plate Mail"};
    case T::ForesterAxes:return {{65,45,0,0},1,"Gilded Steel Tools"};
    case T::PrismaticRites:return {{0,110,0,110},2,"Prismatic Rites"};
  }
  return {{0,0,0,0},1,"Unknown"};
}
bool isMilitary(UnitKind k){return k!=UnitKind::Villager&&k!=UnitKind::Fox&&k!=UnitKind::WanderingMerchant;}
// Defenders never stray further than this from their post while picking
// targets, so a garrison cannot be baited across the map one raider at a time.
constexpr double DefendLeash = 320;
// Wildlife guards its forest den tightly so beasts roam nearby without chasing across the map.
constexpr double WildLeash = 140, WildAggroRadius = 135;
// Villagers bolt for shelter when an enemy comes this close, and stay away from
// work for a short while after the last threat was seen.
constexpr double FleeRadius = 150, FleeDuration = 6.0;
// Repairs are free but run at half construction speed per villager.
constexpr double RepairRate = .5;
double attackCooldown(UnitKind k){switch(k){case UnitKind::Villager:return 1.1;case UnitKind::Warden:return .95;case UnitKind::Spearman:return 1.0;case UnitKind::Swordsman:return 1.05;case UnitKind::Archer:return 1.15;case UnitKind::Sunweaver:return 1.35;case UnitKind::PrismPaladin:return .9;case UnitKind::Raider:return 1.05;case UnitKind::OrcBrute:return 1.2;case UnitKind::ShadowArcher:return 1.3;case UnitKind::DreadWarlord:return 1.1;case UnitKind::Skeleton:return 1.15;case UnitKind::DwarfWarrior:return 1.05;case UnitKind::Wolf:return .9;case UnitKind::Bear:return 1.35;case UnitKind::Fox:return 9.0;case UnitKind::WanderingMerchant:return 9.0;case UnitKind::ElderDragon:return 1.5;}return 1.0;}
}

std::pair<int, int> buildingFootprint(BuildingKind kind) {
  const auto building = spec(kind);
  return {building.width, building.height};
}

Engine::Engine(int width,int height,std::uint32_t seed)
    : width_(width==0?frontier::Width:width), height_(height==0?frontier::Height:height),
      originalWidth_(width_), originalHeight_(height_),
      defaultWorld_(width==0&&height==0), seed_(seed) {
  if((width==0)!=(height==0)||width<0||height<0||(width>0&&(width<8||height<8)))
    throw std::invalid_argument("dimensions must both be zero or at least 8x8");
  restart();
}

void Engine::resetState(){
  weatherSeed_=seed_^0xa53c9e17u;if(weatherSeed_==0)weatherSeed_=1;
  const auto& clan = clanSpec(playerClan_);
  resources_={clan.startWood,clan.startStone,clan.startFood,110};
  // Keep default Dawnwarden wood/stone/food/gold exact for baseline tests while exposing iron/copper.
  if (playerClan_ == Clan::Dawnwardens) resources_={240,150,220,110};
  playerExtendedResources_={resources_.wood,resources_.stone,resources_.food,clan.startIron,clan.startCopper,resources_.gold};
  nextId_=1;keepId_=-1;selectedBuildingId_=-1;selectedNodeIndex_=-1;keepTier_=1;
  elapsed_=0;seasonTimer_=180;weatherTimer_=55;raidTimer_=105;fogTimer_=0;passiveTimer_=0;wave_=0;kills_=0;
  campsRazed_=0;trainedSoldiers_=0;builtLumberCamp_=false;heroReviveTimer_=0;stance_=ArmyStance::Defend;
  weather_=Weather::Clear;speed_=1;winter_=paused_=defeated_=won_=false;techs_.clear();relics_.clear();
  relicChoices_.clear();relicChoicePending_=false;workerRoles_.fill(0);banner_.clear();bannerTimer_=0;
  actors_.clear();eventStates_.clear();merchantOffers_=defaultMerchantOffers();
  bloodMoonActive_=blizzardActive_=merchantPresent_=false;merchantDepartTimer_=0.0;
  gameMode_=GameMode::SinglePlayer;pvpFormat_=PvPFormat::None;
  buildings_.clear();units_.clear();nodes_.clear();projectiles_.clear();particles_.clear();floatingTexts_.clear();
  groundEffects_.clear();effectSequence_=0;
  homeX_=width_*TileSize/2.0;homeY_=height_*TileSize/2.0;
  decorations_.clear();
}

void Engine::setPlayerClan(Clan clan) {
  playerClan_ = clan;
  const auto& cs = clanSpec(clan);
  if (elapsed_ == 0) {
    resources_ = {cs.startWood, cs.startStone, cs.startFood, clan == Clan::Dawnwardens ? 110 : cs.startGold};
    playerExtendedResources_ = {resources_.wood, resources_.stone, resources_.food, cs.startIron, cs.startCopper, resources_.gold};
    for (auto& actor : actors_) {
      if (actor.id == 1 && actor.kind == ActorKind::Player) {
        actor.clan = clan;
        actor.name = cs.name;
        actor.resources = playerExtendedResources_;
      }
    }
  }
}

const LevelActor* Engine::findActor(int actorId) const {
  for (const auto& a : actors_) if (a.id == actorId) return &a;
  return nullptr;
}

LevelActor* Engine::findActor(int actorId) {
  for (auto& a : actors_) if (a.id == actorId) return &a;
  return nullptr;
}

void Engine::setupDefaultActors() {
  actors_.clear();
  eventStates_.clear();
  gameMode_ = GameMode::SinglePlayer;
  pvpFormat_ = PvPFormat::None;
  const auto& cs = clanSpec(playerClan_);

  LevelActor player;
  player.id = 1;
  player.name = cs.name;
  player.kind = ActorKind::Player;
  player.human = true;
  player.aiControlled = false;
  player.team = 1;
  player.clan = playerClan_;
  player.resources = {resources_.wood, resources_.stone, resources_.food, cs.startIron, cs.startCopper, resources_.gold};
  actors_.push_back(player);

  LevelActor dread;
  dread.id = 2;
  dread.name = "Dread Horde";
  dread.kind = ActorKind::NonHumanFaction;
  dread.human = false;
  dread.aiControlled = true;
  dread.team = 2;
  dread.race = NonHumanRace::Orcs;
  dread.primaryBuildingType = static_cast<int>(BuildingKind::EnemyHut);
  dread.primaryUnitType = static_cast<int>(UnitKind::Raider);
  dread.resources = {160, 120, 180, 40, 20, 60};
  actors_.push_back(dread);

  LevelActor wild;
  wild.id = 3;
  wild.name = "Timberlands Wildlife";
  wild.kind = ActorKind::WildNpc;
  wild.human = false;
  wild.aiControlled = true;
  wild.team = 0;
  wild.npcRole = NpcRole::Wildlife;
  actors_.push_back(wild);

  LevelActor merchant;
  merchant.id = 4;
  merchant.name = "Wandering Peddler";
  merchant.kind = ActorKind::WildNpc;
  merchant.human = true;
  merchant.aiControlled = true;
  merchant.team = 0;
  merchant.npcRole = NpcRole::Merchant;
  actors_.push_back(merchant);

  LevelActor dragon;
  dragon.id = 5;
  dragon.name = "Skycrown Dragon";
  dragon.kind = ActorKind::WildNpc;
  dragon.human = false;
  dragon.aiControlled = true;
  dragon.team = 0;
  dragon.npcRole = NpcRole::Boss;
  actors_.push_back(dragon);

  // Northgard-inspired challenge events attached to the realm.
  // On the default test map (wavesEnabled_ == false), timers remain dormant (triggerTime = 0)
  // so idle test simulations stay calm unless triggered manually via triggerEvent().
  auto addEventActor = [&](int id, const char* label, EventKind ev, double first, double dur, double repeat) {
    LevelActor e;
    e.id = id;
    e.name = label;
    e.kind = ActorKind::ChallengeEvent;
    e.human = false;
    e.aiControlled = true;
    e.eventKind = ev;
    e.triggerTime = wavesEnabled_ ? first : 0.0;
    e.duration = dur;
    e.interval = wavesEnabled_ ? repeat : 0.0;
    actors_.push_back(e);
    eventStates_.push_back({id, ev, false, 0, e.triggerTime, 0.0});
  };
  addEventActor(6, "Blood Moon", EventKind::BloodMoon, 130.0, 28.0, 165.0);
  addEventActor(7, "Zombie Wave", EventKind::ZombieWave, 110.0, 0.0, 150.0);
  addEventActor(8, "Merchant Caravan", EventKind::MerchantVisit, 60.0, 45.0, 140.0);
}

void Engine::setupLevelActors(const Level& level) {
  actors_.clear();
  eventStates_.clear();
  gameMode_ = level.mode();
  pvpFormat_ = level.pvpFormat();
  if (!level.actors().empty()) {
    actors_ = level.actors();
    for (const auto& a : actors_) {
      if (a.kind == ActorKind::ChallengeEvent) {
        eventStates_.push_back({a.id, a.eventKind, false, 0, a.triggerTime, 0.0});
      }
      if (a.kind == ActorKind::Player && !a.aiControlled && a.id == 1) {
        playerExtendedResources_ = a.resources;
      }
    }
  } else {
    setupDefaultActors();
  }
  merchantPresent_ = std::any_of(units_.begin(), units_.end(), [](const Unit& u) {
    return u.kind == UnitKind::WanderingMerchant;
  });
}

void Engine::startLevel(const Level& level, LevelMode mode) {
  width_ = height_ = level.diameter();
  authored_ = true;
  wavesEnabled_ = true;
  resetState();
  paused_ = mode == LevelMode::Edit;
  tiles_.resize(width_ * height_);
  for (int y = 0; y < height_; ++y) {
    for (int x = 0; x < width_; ++x) {
      const auto& cell = level.cell(x, y);
      const bool reveal = paused_ && cell.terrain != Terrain::Void;
      tiles_[y * width_ + x] = {cell, reveal, reveal};
    }
  }
  // Use the same stats, ids, rally points and worker bookkeeping as a new game.
  for (const auto& prop : level.props()) {
    const auto area = prop.bounds();
    const double x = area.centerX(), y = area.centerY();
    if (const auto* b = std::get_if<BuildingKind>(&prop.kind)) {
      addBuilding(*b, defaultBuildingFaction(*b), x, y);
      if (*b == BuildingKind::Keep && keepId_ < 0) {
        keepId_ = buildings_.back().id;
        homeX_ = x;
        homeY_ = y;
      }
      if (*b == BuildingKind::LumberCamp) builtLumberCamp_ = true;
    } else if (const auto* u = std::get_if<UnitKind>(&prop.kind)) {
      addUnit(*u, defaultUnitFaction(*u), x, y);
      if (*u == UnitKind::Villager) ++workerRoles_[index(WorkerRole::Auto)];
    } else if (const auto* d = std::get_if<DecorationKind>(&prop.kind)) {
      decorations_.push_back({*d, x, y});
    } else {
      const auto deposit = std::get<Deposit>(prop.kind);
      const auto kind = deposit == Deposit::Stone ? NodeKind::Stone : deposit == Deposit::Gold ? NodeKind::Gold :
                        deposit == Deposit::Berries ? NodeKind::Berry : NodeKind::Tree;
      const int amount = kind == NodeKind::Stone ? 250 : kind == NodeKind::Gold ? 260 : 180;
      nodes_.push_back({nextId_++, kind, x, y, amount, deposit == Deposit::Oak});
    }
  }
  setupLevelActors(level);
  if (!paused_) {
    selectedBuildingId_ = keepId_;
    updateFog();
  }
}

void Engine::restart(){
  width_ = originalWidth_;
  height_ = originalHeight_;
  authored_ = false;
  wavesEnabled_ = !defaultWorld_;
  resetState();
  generateWorld();
  const double cx=width_*TileSize/2.0,cy=height_*TileSize/2.0,t=TileSize;
  if(defaultWorld_){
    // Amberbrook: a humble starting frontier village tucked in the South East
    // of the campaign valley, with room to expand outward across the realm.
    homeX_=cx+frontier::VillageDx*t;
    homeY_=cy+frontier::VillageDy*t;
    addBuilding(BuildingKind::Keep,Faction::Player,homeX_,homeY_);
    keepId_=buildings_.back().id;
    selectedBuildingId_=keepId_;
    const std::pair<BuildingKind,std::pair<double,double>> village[]={
      {BuildingKind::Cottage,{60.0,49.0}},
      {BuildingKind::Cottage,{71.0,56.5}},
      {BuildingKind::Windmill,{72.5,48.5}},
      {BuildingKind::Barracks,{59.5,56.5}},
    };
    for(const auto&entry:village){
      addBuilding(entry.first,Faction::Player,cx+entry.second.first*t,cy+entry.second.second*t);
      if(entry.first==BuildingKind::Barracks){
        buildings_.back().rallyX=cx+62.5*t;
        buildings_.back().rallyY=cy+54.0*t;
      }
    }
    // Four distinct Dread Horde encampments across the North, West, and North East
    // (11 enemy structures total). Enemies defend their camps rather than sending waves.
    // 1. Dreadhollow Acropolis (Far NW): Stronghold on L2 summit, 2 Huts + 2 Towers on L1.
    addBuilding(BuildingKind::Stronghold,Faction::Enemy,cx-65.5*t,cy-49.5*t);
    addBuilding(BuildingKind::EnemyHut,Faction::Enemy,cx-76.0*t,cy-46.0*t);
    addBuilding(BuildingKind::EnemyHut,Faction::Enemy,cx-55.0*t,cy-56.0*t);
    addBuilding(BuildingKind::EnemyTower,Faction::Enemy,cx-53.0*t,cy-43.0*t);
    addBuilding(BuildingKind::EnemyTower,Faction::Enemy,cx-71.0*t,cy-39.0*t);
    // 2. Redridge Watch (NE): Hut on L2 highland crown, Tower guarding L1 approach.
    addBuilding(BuildingKind::EnemyHut,Faction::Enemy,cx+74.0*t,cy-44.0*t);
    addBuilding(BuildingKind::EnemyTower,Faction::Enemy,cx+64.0*t,cy-39.0*t);
    // 3. Gloamfen Camp (SW): Corrupted marsh outpost past Willow Ford.
    addBuilding(BuildingKind::EnemyHut,Faction::Enemy,cx-68.0*t,cy+48.0*t);
    addBuilding(BuildingKind::EnemyTower,Faction::Enemy,cx-59.0*t,cy+43.0*t);
    // 4. Thornwall Raider Camp (W): Guarding the western war road.
    addBuilding(BuildingKind::EnemyHut,Faction::Enemy,cx-62.0*t,cy+12.0*t);
    addBuilding(BuildingKind::EnemyTower,Faction::Enemy,cx-54.0*t,cy+15.0*t);
  }else{
    addBuilding(BuildingKind::Keep,Faction::Player,cx,cy);
    keepId_=buildings_.back().id;
    selectedBuildingId_=keepId_;
    addBuilding(BuildingKind::Cottage,Faction::Player,cx-4.25*t,cy-.85*t);
    addBuilding(BuildingKind::Cottage,Faction::Player,cx-4.85*t,cy+2.13*t);
    addBuilding(BuildingKind::Windmill,Faction::Player,cx+4.65*t,cy-.70*t);
    addBuilding(BuildingKind::Barracks,Faction::Player,cx+3.98*t,cy+2.38*t);
    buildings_.back().rallyX=cx+2.05*t;buildings_.back().rallyY=cy+2.1*t;
    addBuilding(BuildingKind::Stronghold,Faction::Enemy,cx+width_*TileSize*.24,cy-height_*TileSize*.21);
    addBuilding(BuildingKind::EnemyHut,Faction::Enemy,cx-width_*TileSize*.20,cy+height_*TileSize*.18);
  }
  if(defaultWorld_){
    const WorkerRole roles[]={
      WorkerRole::Food,WorkerRole::Wood,WorkerRole::Wood,
      WorkerRole::Stone,WorkerRole::Auto};
    const double posts[][2]={
      {69.5,51.5},{62.5,48.0},{63.5,57.5},
      {73.5,54.0},{67.5,55.5}};
    for(size_t i=0;i<std::size(roles);++i){
      addUnit(UnitKind::Villager,Faction::Player,cx+posts[i][0]*t,cy+posts[i][1]*t);
      units_.back().role=roles[i];
      workerRoles_[index(roles[i])]++;
    }
    addUnit(UnitKind::Warden,Faction::Player,cx+66.0*t,cy+55.2*t);
    const std::pair<UnitKind,std::pair<double,double>> watch[]={
      {UnitKind::Spearman,{65.5,46.5}},
      {UnitKind::Spearman,{56.5,52.0}},
    };
    for(const auto&g:watch)addUnit(g.first,Faction::Player,cx+g.second.first*t,cy+g.second.second*t);
  }else{
    const WorkerRole roles[]={WorkerRole::Wood,WorkerRole::Wood,WorkerRole::Food,WorkerRole::Stone};
    const double posts[][2]={{-6.18,-.40},{-7.30,1.30},{6.52,.56},{-1.52,-3.13}};
    for(int i=0;i<4;++i){addUnit(UnitKind::Villager,Faction::Player,cx+posts[i][0]*t,cy+posts[i][1]*t);units_.back().role=roles[i];workerRoles_[index(roles[i])]++;}
    addUnit(UnitKind::Warden,Faction::Player,cx+10,cy+108);
    addUnit(UnitKind::Spearman,Faction::Player,cx-70,cy+100);
    addUnit(UnitKind::Spearman,Faction::Player,cx+108,cy+67);
  }
  for(const auto&b:buildings_)if(b.faction==Faction::Enemy){
    const double below=b.y+b.height*TileSize*.5;
    if(b.kind==BuildingKind::Stronghold){
      addUnit(UnitKind::OrcBrute,Faction::Enemy,b.x-48,below+24,&b);
      addUnit(UnitKind::OrcBrute,Faction::Enemy,b.x+48,below+24,&b);
      addUnit(UnitKind::ShadowArcher,Faction::Enemy,b.x,below+38,&b);
      if(defaultWorld_)addUnit(UnitKind::ShadowArcher,Faction::Enemy,b.x-28,below+42,&b);
    }else if(b.kind==BuildingKind::EnemyHut){
      addUnit(UnitKind::Raider,Faction::Enemy,b.x-26,below+20,&b);
      addUnit(UnitKind::Raider,Faction::Enemy,b.x+26,below+20,&b);
      if(defaultWorld_)addUnit(UnitKind::OrcBrute,Faction::Enemy,b.x,below+32,&b);
    }else if(defaultWorld_&&b.kind==BuildingKind::EnemyTower){
      addUnit(UnitKind::ShadowArcher,Faction::Enemy,b.x,below+22,&b);
    }
  }
  // Remove any resource node or decoration that happened to land inside a building clearance.
  const auto overlapsBuilding=[&](double px,double py,double pad){
    for(const auto&b:buildings_)
      if(std::abs(px-b.x)<b.width*TileSize*.5+pad&&std::abs(py-b.y)<b.height*TileSize*.5+pad)return true;
    return false;
  };
  if(defaultWorld_){
    nodes_.erase(std::remove_if(nodes_.begin(),nodes_.end(),[&](const Node&n){return overlapsBuilding(n.x,n.y,22);}),nodes_.end());
    decorations_.erase(std::remove_if(decorations_.begin(),decorations_.end(),[&](const Decoration&d){return overlapsBuilding(d.x,d.y,14);}),decorations_.end());
    // Spawn the four abstract actor archetypes into the 264x224 frontier valley.
    setupDefaultActors();
    // Wild animals tucked in distant glades (outside Amberbrook aggro range).
    const std::pair<UnitKind,std::pair<double,double>> wilds[]={
      {UnitKind::Fox,{44.0,25.0}},
      {UnitKind::Fox,{18.0,42.0}},
      {UnitKind::Wolf,{-32.0,6.0}},
      {UnitKind::Wolf,{-30.0,8.0}},
      {UnitKind::Wolf,{44.0,-14.0}},
      {UnitKind::Bear,{-18.0,-60.0}},
      {UnitKind::Bear,{39.0,-24.0}},
    };
    for(const auto&w:wilds){
      const auto pos=nearestOpenPoint(cx+w.second.first*t,cy+w.second.second*t);
      addUnit(w.first,Faction::Wildlife,pos.first,pos.second,nullptr,3);
    }
    // Single peaceful Wandering Merchant beside Amberbrook's village green.
    {
      const auto pos=nearestOpenPoint(cx+67.8*t,cy+50.2*t);
      if(addUnit(UnitKind::WanderingMerchant,Faction::Merchant,pos.first,pos.second,nullptr,4))
        merchantPresent_=true;
    }
    // Elder Dragon end-boss perched atop Skycrown Mesa (L3 alpine summit shrine).
    {
      const auto pos=nearestOpenPoint(cx+10.0*t,cy-62.5*t);
      addUnit(UnitKind::ElderDragon,Faction::Boss,pos.first,pos.second,nullptr,5);
    }
  } else {
    setupDefaultActors();
  }
  updateFog();
}

void Engine::generateWorld(){
  tiles_.assign(static_cast<size_t>(width_*height_),{});
  nodes_.clear();
  decorations_.clear();
  const int cx=width_/2,cy=height_/2;

  if(defaultWorld_){
    // -------------------------------------------------------------------
    // Redesigned Arc Lands Test Level (264 x 224):
    // Mountain-ringed Twin-River Valley starting from a small SE village
    // (Amberbrook) with Starlight Lake & islet, Silvervein & Amberbrook
    // rivers crossed by six cobbled bridges, winding country roads,
    // 9 multi-level terraced hills (elevations 1-3), four Dread Horde
    // strongholds across NW/NE/W/SW, multi-biome forests, orchards,
    // quarries, highland gold mines, and handcrafted world props.
    // -------------------------------------------------------------------
    for(int y=0;y<height_;++y)for(int x=0;x<width_;++x){
      auto&cell=tiles_[static_cast<size_t>(y*width_+x)];
      if(frontier::outsideValley(x,y)){cell.terrain=Terrain::Cliff;continue;}
      const double dx=x-cx+0.5,dy=y-cy+0.5;
      const double wd=frontier::waterSignedDistance(dx,dy);
      if(frontier::onBridge(dx,dy)){
        cell.terrain=Terrain::Cobble;
      }else if(wd<=0.0){
        cell.terrain=Terrain::Water;
      }else if(frontier::inCobblePlaza(dx,dy)){
        cell.terrain=Terrain::Cobble;
      }else if(frontier::roadDistance(dx,dy)<=0.0){
        cell.terrain=Terrain::Dirt;
      }else if(frontier::isCorrupted(dx,dy)){
        cell.terrain=Terrain::Corrupted;
      }else if(wd<=1.55&&frontier::smoothValueNoise(dx*0.23,dy*0.23,13u)>0.28){
        cell.terrain=Terrain::Sand;
      }else if(frontier::isMeadow(dx,dy)){
        cell.terrain=Terrain::Meadow;
      }else{
        cell.terrain=Terrain::Grass;
      }
    }

    // Apply all 9 multi-level terraced hills (levels 1, 2, 3 and ramps a, b, c).
    for(const auto&hill:frontier::hillTemplates()){
      int y=cy+hill.dy;
      for(const auto row:hill.rows){
        int x=cx+hill.dx;
        for(const char mark:row){
          if(mark!='.'&&x>=4&&y>=4&&x<width_-4&&y<height_-4){
            auto&cell=tiles_[static_cast<size_t>(y*width_+x)];
            if(cell.dry()){
              if(mark>='1'&&mark<='3'){cell.elevation=mark-'0';cell.ramp=false;}
              else if(mark>='a'&&mark<='c'){cell.elevation=(mark-'a')+1;cell.ramp=true;}
            }
          }
          ++x;
        }
        ++y;
      }
    }

    // Blend ramp approaches onto dirt while keeping corrupted hills dark.
    for(int y=4;y<height_-4;++y)for(int x=4;x<width_-4;++x){
      auto&cell=tiles_[static_cast<size_t>(y*width_+x)];
      if(cell.slope()&&cell.terrain==Terrain::Grass)cell.terrain=Terrain::Dirt;
    }

    // Safety pass: close any ramp tile whose neighborhood violates clean stitching
    // (must connect to elevation-1 dry tile and produce zero rim artifacts).
    for(int y=4;y<height_-4;++y)for(int x=4;x<width_-4;++x){
      auto&cell=tiles_[static_cast<size_t>(y*width_+x)];
      if(!cell.slope())continue;
      const auto lowerDry=[&](int nx,int ny){const auto&n=tile(nx,ny);return n.dry()&&n.elevation==cell.elevation-1;};
      const bool hasLower=lowerDry(x-1,y)||lowerDry(x+1,y)||lowerDry(x,y-1)||lowerDry(x,y+1);
      if(!hasLower||hills::rim(*this,x,y)!=0)cell.ramp=false;
    }

    auto cellClearForNode=[&](int x,int y,bool allowMeadowOnly=false){
      if(x<5||y<5||x>=width_-5||y>=height_-5)return false;
      const auto&c=tile(x,y);
      if(!c.dry()||c.slope()||c.terrain==Terrain::Dirt||c.terrain==Terrain::Cobble||c.terrain==Terrain::Sand)return false;
      if(allowMeadowOnly&&c.terrain!=Terrain::Meadow)return false;
      const double dx=x-cx+0.5,dy=y-cy+0.5;
      // Keep Amberbrook Village's immediate green, wheat plots, and starter buildable meadow clear.
      if(std::hypot(dx-frontier::VillageDx,dy-frontier::VillageDy)<13.5)return false;
      // Keep all 4 enemy camp building hearts clear of forest trees.
      if(std::hypot(dx+65.5,dy+49.5)<7.5||std::hypot(dx+76.0,dy+46.0)<5.0||std::hypot(dx+55.0,dy+56.0)<5.0)return false;
      if(std::hypot(dx+53.0,dy+43.0)<5.0||std::hypot(dx+71.0,dy+39.0)<5.0)return false;
      if(std::hypot(dx-74.0,dy+44.0)<6.0||std::hypot(dx-64.0,dy+39.0)<5.0)return false;
      if(std::hypot(dx+68.0,dy-48.0)<6.0||std::hypot(dx+59.0,dy-43.0)<5.0)return false;
      if(std::hypot(dx+62.0,dy-12.0)<6.0||std::hypot(dx+54.0,dy-15.0)<5.0)return false;
      // Avoid crowding trees directly onto sheer cliff edges.
      if(c.elevated()){
        if(c.cliffTo(tile(x-1,y))||c.cliffTo(tile(x+1,y))||c.cliffTo(tile(x,y-1))||c.cliffTo(tile(x,y+1)))return false;
      }
      return true;
    };

    // 1. Multi-biome organic woodland belts (northern alpine pinewoods, sunlit
    //    southern & SE oaklands bordering Amberbrook, dense mountain-rim deepwoods,
    //    and sparse twisted timber in the corrupted Dreadlands).
    for(int y=5;y<height_-5;y+=2)for(int x=5;x<width_-5;x+=2){
      const std::uint32_t h=frontier::coordHash(x,y,107u);
      const int tx=x+static_cast<int>(h&1u);
      const int ty=y+static_cast<int>((h>>1)&1u);
      if(!cellClearForNode(tx,ty))continue;
      const double dx=tx-cx+0.5,dy=ty-cy+0.5;
      if(frontier::roadDistance(dx,dy)<1.8)continue;
      const double rimDist=std::hypot(dx/119.0,dy/99.0);
      const double forestNoise=frontier::smoothValueNoise(dx*0.088,dy*0.088,223u)*0.65+
                               frontier::smoothValueNoise(dx*0.20,dy*0.20,313u)*0.35;
      const bool borderWood=rimDist>0.83;
      const bool corrupted=tile(tx,ty).terrain==Terrain::Corrupted;
      const bool meadow=tile(tx,ty).terrain==Terrain::Meadow;
      const double threshold=borderWood?0.44:corrupted?0.79:meadow?0.79:0.54;
      if(forestNoise<threshold)continue;
      const bool northern=dy<-12||rimDist>0.86;
      const bool oak=northern?((h>>4)%4u==0u):((h>>4)%3u!=0u);
      nodes_.push_back({nextId_++,NodeKind::Tree,(tx+.5)*TileSize,(ty+.5)*TileSize,180,oak});
    }
    // Scenic lone ancient oak on Starlight Lake's central islet!
    nodes_.push_back({nextId_++,NodeKind::Tree,(cx-19.0)*TileSize,(cy-34.5)*TileSize,180,true});

    // 2. Village berry orchards near Amberbrook + wild meadow & highland berry glades.
    const int berryGroves[][2]={
      {75,38},{53,63},{72,66},{50,41},      // accessible starter orchards near Amberbrook (SE)
      {34,60},{19,45},{-4,56},{10,19},      // Southvale & Centerwatch berry groves
      {44,24},{75,-4},{46,-13},{39,-24},    // Eastern valley & Sunspire glades
      {-4,-36},{-32,6},{-78,-5},{10,-59},   // Starlight, Western Riverlands & Skycrown berries
      {-18,-60},{35,32},                    // Northern pine vale & central trade meadow
    };
    const int berryOffsets[][2]={{-2,-1},{0,-2},{2,-1},{-2,1},{0,1},{2,1},{-1,3},{1,3}};
    for(size_t g=0;g<std::size(berryGroves);++g)for(size_t i=0;i<std::size(berryOffsets);++i){
      const int bx=cx+berryGroves[g][0]+berryOffsets[i][0];
      const int by=cy+berryGroves[g][1]+berryOffsets[i][1];
      if(!cellClearForNode(bx,by))continue;
      const double wx=(bx+.5)*TileSize,wy=(by+.5)*TileSize;
      nodes_.erase(std::remove_if(nodes_.begin(),nodes_.end(),[&](const Node&n){return n.kind==NodeKind::Tree&&dist(n.x,n.y,wx,wy)<TileSize*1.4;}),nodes_.end());
      if(std::any_of(nodes_.begin(),nodes_.end(),[&](const Node&n){return dist(n.x,n.y,wx,wy)<TileSize*1.2;}))continue;
      nodes_.push_back({nextId_++,NodeKind::Berry,wx,wy,180,false});
    }

    // 3. Stone Quarries & Gold Veins (starter deposits near Amberbrook + rich contested highland mines).
    auto addMineral=[&](int dx,int dy,NodeKind kind,int amount){
      const int tx=cx+dx,ty=cy+dy;
      if(tx<5||ty<5||tx>=width_-5||ty>=height_-5)return;
      const auto&c=tile(tx,ty);
      if(!c.dry()||c.slope()||c.terrain==Terrain::Dirt||c.terrain==Terrain::Cobble)return;
      const double wx=(tx+.5)*TileSize,wy=(ty+.5)*TileSize;
      nodes_.erase(std::remove_if(nodes_.begin(),nodes_.end(),[&](const Node&n){return dist(n.x,n.y,wx,wy)<TileSize*1.4;}),nodes_.end());
      nodes_.push_back({nextId_++,kind,wx,wy,amount,false});
    };
    // Starter Stone & Gold cleanly placed right outside Amberbrook Village
    for(auto [dx,dy]:std::initializer_list<std::pair<int,int>>{
          {78,57},{80,55},{79,59},{51,46},{49,48},{68,36},{70,35}})
      addMineral(dx,dy,NodeKind::Stone,260);
    for(auto [dx,dy]:std::initializer_list<std::pair<int,int>>{
          {79,36},{81,37},{50,61},{48,62}})
      addMineral(dx,dy,NodeKind::Gold,280);
    // Mid-map Quarries across the 9 hills and river coves
    for(auto [dx,dy]:std::initializer_list<std::pair<int,int>>{
          {30,61},{32,63},{38,61},                // Ambercrest Knoll
          {70,-7},{71,-3},{72,-1},{81,-2},        // Eastfall Overlook L1 Quarry Shelf
          {7,18},{12,21},{14,17},                 // Centerwatch Tor
          {-13,54},{-12,58},{0,57},               // Southvale Crest L1
          {36,-25},{41,-23},{43,-26},             // Sunspire Rise
          {-84,-8},{-82,-2},{-85,-4},{-74,-1},    // Ironwood Ridge L1
          {0,-65},{19,-65},{-12,-54},{-10,-52},   // Skycrown & Northern Tarn quarries
          {-36,-41},{-34,-40},{46,-22},{48,-21},  // Starlight Cove & Eastern Frontier stone
        })
      addMineral(dx,dy,NodeKind::Stone,300);
    // Rich Contested Highland Gold Veins!
    for(auto [dx,dy]:std::initializer_list<std::pair<int,int>>{
          {8,-65},{10,-66},{12,-65},              // Skycrown Mesa L3 Royal Summit!
          {75,-5},{77,-4},{76,-6},{78,-5},        // Eastfall Overlook L2 Crown!
          {-8,56},{-4,56},{-6,58},                // Southvale Crest L2 Shrine Veins!
          {-80,-6},{-78,-6},{-79,-4},             // Ironwood Ridge L2 Mines!
          {79,-46},{81,-44},{62,-48},             // Redridge Bastion Highland Veins
          {-32,-70},{-30,-69},                    // Glacier Pool Alpine Vein
          {-73,-57},{-71,-58},{-58,-50},          // Dreadhollow Treasury Veins
          {-72,41},{-70,42},                      // Gloamfen Border Vein
        })
      addMineral(dx,dy,NodeKind::Gold,320);

    // 4. World-wide handcrafted Arc Lands Decorations (Wagons, Crates, Jars, Mushrooms, Saplings, Rocks).
    auto addDeco=[&](DecorationKind kind,double dx,double dy){
      const int tx=static_cast<int>(std::floor(cx+dx)),ty=static_cast<int>(std::floor(cy+dy));
      if(tx<5||ty<5||tx>=width_-5||ty>=height_-5)return;
      const auto&c=tile(tx,ty);
      if(!c.dry()||c.slope())return;
      const double wx=(cx+dx)*TileSize,wy=(cy+dy)*TileSize;
      if(std::any_of(nodes_.begin(),nodes_.end(),[&](const Node&n){return dist(n.x,n.y,wx,wy)<TileSize*0.85;}))return;
      decorations_.push_back({kind,wx,wy});
    };
    // Amberbrook Village Supply Yards, Starlight Fishing Pier & Enemy Camps
    for(auto [dx,dy]:std::initializer_list<std::pair<double,double>>{
          {63.4,53.2},{70.2,49.8},{56.5,24.8},{-4.2,-28.6},
          {-60.5,-48.5},{70.5,-42.5},{-65.0,50.5},{-59.5,14.5}})
      addDeco(DecorationKind::Wagon,dx,dy);
    for(auto [dx,dy]:std::initializer_list<std::pair<double,double>>{
          {68.4,53.2},{69.0,52.8},{62.4,50.0},{58.2,51.2},{73.8,49.8},{74.4,50.4},
          {61.8,56.8},{69.4,56.8},{57.5,22.8},{62.0,8.2},{28.0,12.8},{-8.2,29.0},
          {-6.2,-29.8},{-5.4,-29.4},{10.8,-62.2},
          {-74.0,-44.8},{-56.8,-54.6},{-62.2,-47.5},{72.5,-41.8},{-66.2,46.2},{-60.2,10.8}})
      addDeco(DecorationKind::Crate,dx,dy);
    for(auto [dx,dy]:std::initializer_list<std::pair<double,double>>{
          {64.0,53.8},{69.2,51.0},{61.6,48.6},{73.2,56.4},{58.0,55.2},
          {-6.5,-28.2},{-18.6,-34.0},{-74.8,-44.2},{75.8,-43.2},{-69.5,47.2},{-63.8,11.6}})
      addDeco(DecorationKind::Jar,dx,dy);
    // Ornamental saplings tucked around Amberbrook's cottages & green
    for(auto [dx,dy]:std::initializer_list<std::pair<double,double>>{
          {62.8,46.8},{70.2,46.8},{74.2,53.8},{67.8,58.8},{57.5,58.2},{56.8,48.8}})
      addDeco(DecorationKind::Sapling,dx,dy);
    // Scattered Woodland Mushrooms, Young Saplings & Scenic Rocks across the entire 264x224 valley!
    for(int y=6;y<height_-6;y+=3)for(int x=6;x<width_-6;x+=3){
      const std::uint32_t h=frontier::coordHash(x,y,719u);
      const int tx=x+static_cast<int>(h%3u);
      const int ty=y+static_cast<int>((h>>2)%3u);
      const auto&c=tile(tx,ty);
      if(!c.dry()||c.slope()||c.terrain==Terrain::Cobble)continue;
      const double dx=tx-cx+0.5,dy=ty-cy+0.5;
      if(std::hypot(dx-frontier::VillageDx,dy-frontier::VillageDy)<10.5)continue;
      if(frontier::roadDistance(dx,dy)<1.2)continue;
      const bool nearWater=frontier::waterSignedDistance(dx,dy)<2.2;
      const bool onHill=c.elevated();
      const bool corrupted=c.terrain==Terrain::Corrupted;
      const unsigned roll=(h>>5)%29u;
      if(nearWater&&roll<4u){
        addDeco(DecorationKind::Rock,dx,dy);
      }else if(onHill&&roll<3u){
        addDeco(DecorationKind::Rock,dx,dy);
      }else if(corrupted&&roll<3u){
        addDeco((h&1u)?DecorationKind::Rock:DecorationKind::Mushroom,dx,dy);
      }else if(c.terrain==Terrain::Grass&&roll==0u){
        addDeco(DecorationKind::Mushroom,dx,dy);
      }else if((c.terrain==Terrain::Grass||c.terrain==Terrain::Meadow)&&roll==1u){
        addDeco(DecorationKind::Sapling,dx,dy);
      }else if(c.terrain==Terrain::Sand&&roll<3u){
        addDeco(DecorationKind::Rock,dx,dy);
      }
    }
    return;
  }

  // Compact procedural fixture for explicit-dimension engine tests (e.g. 56x40, 80x72).
  for(int y=0;y<height_;++y)for(int x=0;x<width_;++x){
    auto&t=tiles_[static_cast<size_t>(y*width_+x)];t.terrain=((x/11+y/9)%4==0)?Terrain::Meadow:Terrain::Grass;
    if(x<2||y<2||x>=width_-2||y>=height_-2)t.terrain=Terrain::Cliff;
  }
  struct Oval{int x,y,rx,ry;};
  const Oval lakes[]={{cx-42,cy-30,9,6},{cx+43,cy-25,10,7},{cx-46,cy+22,8,11},{cx+43,cy+28,9,7},{cx-2,cy+47,14,5}};
  for(const auto&lake:lakes)for(int y=std::max(2,lake.y-lake.ry-1);y<=std::min(height_-3,lake.y+lake.ry+1);++y)
    for(int x=std::max(2,lake.x-lake.rx-1);x<=std::min(width_-3,lake.x+lake.rx+1);++x){
      const double d=std::hypot(static_cast<double>(x-lake.x)/lake.rx,static_cast<double>(y-lake.y)/lake.ry);
      if(d<=1.0)tiles_[static_cast<size_t>(y*width_+x)].terrain=Terrain::Water;
      else if(d<=1.18)tiles_[static_cast<size_t>(y*width_+x)].terrain=Terrain::Sand;
    }
  auto plot=[&](int left,int top,int w,int h){for(int y=top;y<top+h;++y)for(int x=left;x<left+w;++x)
    if(x>1&&y>1&&x<width_-2&&y<height_-2&&tiles_[static_cast<size_t>(y*width_+x)].terrain!=Terrain::Water)
      tiles_[static_cast<size_t>(y*width_+x)].terrain=((x-left)%5==0||(y-top)%5==0)?Terrain::Dirt:Terrain::Meadow;};
  plot(cx-34,cy-36,17,12);plot(cx+19,cy-37,16,13);plot(cx-35,cy+23,18,14);plot(cx+19,cy+24,18,14);
  const int roads[][4]={{cx-53,cy-1,107,3},{cx-1,cy-48,3,96},{cx-19,cy-15,39,2},{cx-19,cy+13,39,2},{cx-19,cy-15,2,30},{cx+18,cy-15,2,30}};
  for(const auto&r:roads)for(int y=std::max(2,r[1]);y<std::min(height_-2,r[1]+r[3]);++y)for(int x=std::max(2,r[0]);x<std::min(width_-2,r[0]+r[2]);++x)
    if(tiles_[static_cast<size_t>(y*width_+x)].terrain!=Terrain::Water)tiles_[static_cast<size_t>(y*width_+x)].terrain=Terrain::Dirt;
  for(int y=std::max(2,cy-3);y<std::min(height_-2,cy+4);++y)for(int x=std::max(2,cx-3);x<std::min(width_-2,cx+4);++x)tiles_[static_cast<size_t>(y*width_+x)].terrain=Terrain::Cobble;
  auto paintHeights = [&](int dx, int dy, std::initializer_list<std::string_view> rows) {
    int y = cy + dy;
    for (const auto row : rows) {
      int x = cx + dx;
      for (const char mark : row) {
        if (mark != '.' && tile(x, y).dry()) {
          auto& hill = tiles_[y * width_ + x];
          hill.elevation = 1;
          hill.ramp = mark == 's';
        }
        ++x;
      }
      ++y;
    }
  };
  constexpr std::string_view ridge = "11111111";
  if (width_ >= 40 && height_ >= 35) {
    paintHeights(-15, -11, {ridge, ridge, ridge, ridge, ridge, ridge, "1111s11s", ".11..11."});
  }
  const int groves[][2]={{-49,-39},{-34,-45},{-12,-44},{18,-46},{42,-42},{52,-20},
    {-53,-8},{-47,10},{-43,39},{-22,46},{9,47},{32,45},{51,36},{52,7},{-26,-25},{28,-25}};
  const int treeOffsets[][2]={{-2,-1},{0,-2},{2,-1},{-3,1},{-1,1},{1,1},{3,1},{-2,3},{0,3},{2,3}};
  for(size_t g=0;g<std::size(groves);++g)for(size_t i=0;i<std::size(treeOffsets);++i){
    const int x=cx+groves[g][0]+treeOffsets[i][0],y=cy+groves[g][1]+treeOffsets[i][1];
    if(x<3||y<3||x>=width_-3||y>=height_-3)continue;
    const Terrain ground=tiles_[static_cast<size_t>(y*width_+x)].terrain;
    if(ground==Terrain::Water||ground==Terrain::Dirt||ground==Terrain::Cobble||ground==Terrain::Cliff||tile(x,y).slope())continue;
    nodes_.push_back({nextId_++,NodeKind::Tree,(x+.5)*TileSize,(y+.5)*TileSize,180,(g+i)%3==0});
  }
  const int fields[][2]={{cx-27,cy-30},{cx+26,cy-31},{cx-28,cy+30},{cx+28,cy+31}};
  for(const auto&field:fields)for(int row=0;row<4;++row)for(int col=0;col<4;++col){
    const int x=field[0]+col*2,y=field[1]+row*2;if(x>=0&&y>=0&&x<width_&&y<height_&&tiles_[static_cast<size_t>(y*width_+x)].terrain==Terrain::Meadow)
      nodes_.push_back({nextId_++,NodeKind::Berry,(x+.5)*TileSize,(y+.5)*TileSize,180});
  }
  const int resources[][3]={{cx-20,cy-19,1},{cx+20,cy-20,1},{cx-22,cy+18,2},{cx+22,cy+19,2},{cx-42,cy-19,3},{cx+41,cy+16,3}};
  for(const auto&r:resources){const int x=r[0],y=r[1];if(x>=0&&y>=0&&x<width_&&y<height_){const auto terrain=tiles_[static_cast<size_t>(y*width_+x)].terrain;if(terrain!=Terrain::Water)nodes_.push_back({nextId_++,r[2]==1?NodeKind::Stone:NodeKind::Gold,(x+.5)*TileSize,(y+.5)*TileSize,r[2]==1?250:260});}}
}

const Tile& Engine::tile(int x,int y)const{static const Tile out{{Terrain::Void}};if(x<0||y<0||x>=width_||y>=height_)return out;return tiles_[static_cast<size_t>(y*width_+x)];}
const Tile& Engine::tileAt(double x, double y) const {
  return tile(static_cast<int>(std::floor(x / TileSize)), static_cast<int>(std::floor(y / TileSize)));
}
void Engine::addBuilding(BuildingKind k,Faction f,double x,double y,double progress,int actorId){const auto s=spec(k);Building b;b.id=nextId_++;b.kind=k;b.faction=f;b.actorId=actorId>=0?actorId:(f==Faction::Player?1:f==Faction::Enemy?2:f==Faction::Wildlife?3:f==Faction::Merchant?4:f==Faction::Boss?5:9);b.x=x;b.y=y;b.width=s.width;b.height=s.height;b.maxHp=s.hp;b.buildProgress=progress>=1?1:.05;b.hp=progress>=1?s.hp:s.hp*.25;b.tier=k==BuildingKind::Keep?keepTier_:1;b.rallyX=x;b.rallyY=y+b.height*TileSize*.5+34;buildings_.push_back(b);}
bool Engine::unitSpace(double x, double y) const {
  if (!walkable(x, y)) return false;
  for (const auto& b : buildings_)
    if (std::abs(x - b.x) < b.width * TileSize * .5 + 7 && std::abs(y - b.y) < b.height * TileSize * .5 + 7)
      return false;
  return true;
}

// Construction normally nudges occupants to the nearest side. Try another
// side rather than dropping a unit off a cliff, or reject a trapped footprint.
std::optional<std::pair<double, double>> Engine::placementExit(const Unit& u, double x, double y,
                                                               double halfW, double halfH) const {
  const double hx = halfW + 11, hy = halfH + 11;
  if (std::abs(u.x - x) >= hx || std::abs(u.y - y) >= hy) return std::pair{u.x, u.y};
  const std::pair<double, double> exits[] = {{x - hx, u.y}, {x + hx, u.y}, {u.x, y - hy}, {u.x, y + hy}};
  std::optional<std::pair<double, double>> best;
  for (const auto& [px, py] : exits) {
    if (tileAt(px, py).elevation != tileAt(u.x, u.y).elevation || !unitSpace(px, py)) continue;
    if (!best || dist(u.x, u.y, px, py) < dist(u.x, u.y, best->first, best->second)) best = {px, py};
  }
  return best;
}

bool Engine::addUnit(UnitKind k, Faction f, double x, double y, const Building* source, int actorId) {
  // A blocked exit must not place a recruit on the other side of a cliff.
  const auto available = [&](double px, double py) {
    if (!unitSpace(px, py)) return false;
    if (!source) return true;
    const int height = tileAt(source->x, source->y).elevation;
    if (tileAt(px, py).elevation != height) return false;
    return height == 0 || (std::abs(px - source->x) <= (source->width * .5 + 1) * TileSize &&
                           std::abs(py - source->y) <= (source->height * .5 + 1) * TileSize);
  };
  if (!available(x, y)) {
    const int tx = int(x / TileSize), ty = int(y / TileSize);
    double best = 1e30, bx = x, by = y;
    for (int r = 0; r <= 12 && best == 1e30; ++r) {
      for (int dy = -r; dy <= r; ++dy) for (int dx = -r; dx <= r; ++dx) {
        if (std::max(std::abs(dx), std::abs(dy)) != r) continue;
        const double px = (tx + dx + .5) * TileSize, py = (ty + dy + .5) * TileSize;
        const double d = dist(x, y, px, py);
        if (d < best && available(px, py)) { best = d; bx = px; by = py; }
      }
    }
    if (source && best == 1e30) return false;
    x = bx;
    y = by;
  }
  const auto s=spec(k);Unit u;u.id=nextId_++;u.kind=k;u.faction=f;u.actorId=actorId>=0?actorId:(f==Faction::Player?1:f==Faction::Enemy?2:f==Faction::Wildlife?3:f==Faction::Merchant?4:f==Faction::Boss?5:9);u.x=x;u.y=y;u.hp=u.maxHp=s.hp;u.damage=s.damage;u.armor=s.armor;u.speed=s.speed;u.range=s.range;u.ranged=s.ranged;u.stance=stance_;if(f==Faction::Enemy||f==Faction::Rival)u.stance=ArmyStance::Aggressive;else if(f==Faction::Wildlife||f==Faction::Boss)u.stance=ArmyStance::Defend;
  if(f==Faction::Player&&isMilitary(k)){if(researched(Technology::TemperedBlades))u.damage=std::round(u.damage*1.25);if(researched(Technology::PlateArmor)){u.maxHp+=std::round(u.maxHp*.25);u.hp=u.maxHp;u.armor+=3;}}if(f==Faction::Player&&k==UnitKind::Villager&&researched(Technology::ForesterAxes))u.speed*=1.15;
  u.postX=x;u.postY=y;
  units_.push_back(u);
  return true;
}

bool Engine::walkable(double x, double y) const {
  const int tx = int(std::floor(x / TileSize)), ty = int(std::floor(y / TileSize));
  const auto& cell = tile(tx, ty);
  if (!cell.passable(winter_)) return false;
  constexpr int margin = 10;
  const double fx = x - tx * TileSize, fy = y - ty * TileSize;
  return !((fx < margin && cell.cliffTo(tile(tx - 1, ty))) ||
           (fx > TileSize - margin && cell.cliffTo(tile(tx + 1, ty))) ||
           (fy < margin && cell.cliffTo(tile(tx, ty - 1))) ||
           (fy > TileSize - margin && cell.cliffTo(tile(tx, ty + 1))));
}

bool Engine::canStep(int x, int y, int nx, int ny) const {
  const auto& from = tile(x, y);
  const auto& to = tile(nx, ny);
  if (!from.passable(winter_) || !to.passable(winter_) || std::abs(nx - x) > 1 || std::abs(ny - y) > 1) return false;
  if (x == nx || y == ny) return !from.cliffTo(to);
  // Cross a change of level through a shared edge, never by cutting a corner.
  const auto& a = tile(nx, y);
  const auto& b = tile(x, ny);
  return a.passable(winter_) && b.passable(winter_) && from.elevation == to.elevation &&
         from.elevation == a.elevation && from.elevation == b.elevation;
}

bool Engine::researched(Technology t)const{return std::find(techs_.begin(),techs_.end(),t)!=techs_.end();}
bool Engine::isBuildingUnlocked(BuildingKind k)const{if(k==BuildingKind::ArcheryRange)return researched(Technology::Archery);if(k==BuildingKind::Watchtower||k==BuildingKind::StoneWall)return researched(Technology::WatchtowerBlueprint);if(k==BuildingKind::Blacksmith)return researched(Technology::BlacksmithBlueprint);if(k==BuildingKind::SunSanctum)return researched(Technology::SanctumBlueprint);return k!=BuildingKind::Keep&&k!=BuildingKind::Stronghold&&k!=BuildingKind::EnemyHut&&k!=BuildingKind::EnemyTower;}
bool Engine::canPlace(BuildingKind k,double x,double y)const{
  if(!isBuildingUnlocked(k)||defeated_||won_||(k==BuildingKind::SunSanctum&&keepTier_<2))return false;
  const auto s=spec(k);const double halfW=s.width*TileSize*.5,halfH=s.height*TileSize*.5,left=x-halfW,right=x+halfW,top=y-halfH,bottom=y+halfH;
  if(left<TileSize||top<TileSize||right>(width_-1)*TileSize||bottom>(height_-1)*TileSize)return false;
  const auto height = tileAt(x, y).elevation;
  const int tx0=static_cast<int>(std::floor(left/TileSize)),tx1=static_cast<int>(std::floor((right-.01)/TileSize));
  const int ty0=static_cast<int>(std::floor(top/TileSize)),ty1=static_cast<int>(std::floor((bottom-.01)/TileSize));
  for(int ty=ty0;ty<=ty1;++ty)for(int tx=tx0;tx<=tx1;++tx){
    const auto& t = tile(tx, ty);
    if (!t.seen || !t.dry() || t.terrain == Terrain::Corrupted || t.slope() || t.elevation != height) return false;
  }
  for(const auto&b:buildings_)if(left<b.x+b.width*TileSize*.5&&right>b.x-b.width*TileSize*.5&&top<b.y+b.height*TileSize*.5&&bottom>b.y-b.height*TileSize*.5)return false;
  for(const auto&n:nodes_)if(n.amount>0){const double dx=std::max({left-n.x,0.0,n.x-right}),dy=std::max({top-n.y,0.0,n.y-bottom});if(std::hypot(dx,dy)<17)return false;}
  for (const auto& u : units_) if (!placementExit(u, x, y, halfW, halfH)) return false;
  return true;
}
bool Engine::canRepair(int buildingId)const{const auto it=std::find_if(buildings_.begin(),buildings_.end(),[&](const Building&b){return b.id==buildingId;});return it!=buildings_.end()&&it->faction==Faction::Player&&it->buildProgress>=1&&it->hp<it->maxHp-.5;}
bool Engine::canAfford(BuildingKind k)const{const auto s=spec(k);return resources_.wood>=s.cost.wood&&resources_.stone>=s.cost.stone&&resources_.food>=s.cost.food&&resources_.gold>=s.cost.gold;}
bool Engine::place(BuildingKind k,double x,double y){if(!isBuildingUnlocked(k)){showBanner("Unlock this blueprint in the Royal Codex first.",3.0);return false;}if(!canAfford(k)){showBanner("Not enough resources to construct that building!",3.0);return false;}if(!canPlace(k,x,y)){showBanner("Cannot build here: blocked, out of bounds, or unexplored.",3.0);return false;}const auto s=spec(k);resources_.wood-=s.cost.wood;resources_.stone-=s.cost.stone;resources_.food-=s.cost.food;resources_.gold-=s.cost.gold;addBuilding(k,Faction::Player,x,y,0);selectedBuildingId_=buildings_.back().id;selectedNodeIndex_=-1;
  // Send the nearest available villager to start the new structure.
  Unit* worker=nullptr;double best=1e9;for(auto& u:units_)if(u.kind==UnitKind::Villager&&u.faction==Faction::Player&&u.order!=UnitOrder::Build){double d=dist(x,y,u.x,u.y);if(d<best){best=d;worker=&u;}}
  if(worker){worker->gatherTargetSet=false;worker->attackMove=false;worker->order=UnitOrder::Build;worker->targetId=buildings_.back().id;worker->targetX=x;worker->targetY=y;}
  for (auto& u : units_) {
    const auto exit = placementExit(u, x, y, s.width * TileSize * .5, s.height * TileSize * .5);
    if (!exit || *exit == std::pair{u.x, u.y}) continue;
    std::tie(u.x, u.y) = *exit;
    u.postX = u.x;  // The old post now lies under the footprint.
    u.postY = u.y;
    u.path.clear();
    u.pathIndex = 0;
  }
  sound_.playBuildPlace();showBanner("Construction started: "+name(k));return true;}

int Engine::population()const{return static_cast<int>(std::count_if(units_.begin(),units_.end(),[](const Unit&u){return u.faction==Faction::Player;}));}
int Engine::populationCap()const{int cap=keepTier_>=2?16:10;for(const auto&b:buildings_)if(b.faction==Faction::Player&&b.buildProgress>=1&&b.kind!=BuildingKind::Keep)cap+=spec(b.kind).pop;for(auto r:relics_)if(r==Relic::Hearthstone)cap+=8;return cap;}
int Engine::enemyBuildingsRemaining()const{return static_cast<int>(std::count_if(buildings_.begin(),buildings_.end(),[](const Building&b){return b.faction==Faction::Enemy||b.faction==Faction::Rival;}));}
int Engine::remainingHostileActors()const{int count=enemyBuildingsRemaining();for(const auto&u:units_)if(u.faction==Faction::Boss&&u.hp>0)++count;return count;}

bool Engine::tradeWithMerchant(int offerIndex) {
  if (!merchantPresent_ || defeated_ || won_ || offerIndex < 0 ||
      offerIndex >= static_cast<int>(merchantOffers_.size())) return false;
  const auto& offer = merchantOffers_[static_cast<size_t>(offerIndex)];
  using C = MerchantOffer::Currency;
  auto slot = [&](C kind) -> int* {
    switch (kind) {
      case C::Wood: return &resources_.wood;
      case C::Stone: return &resources_.stone;
      case C::Food: return &resources_.food;
      case C::Gold: return &resources_.gold;
      case C::Iron: return &playerExtendedResources_.iron;
      case C::Copper: return &playerExtendedResources_.copper;
    }
    return nullptr;
  };
  int* cost = slot(offer.costKind);
  int* reward = slot(offer.rewardKind);
  if (!cost || !reward || *cost < offer.costAmount) {
    showBanner("Not enough resources for this trade.", 2.8);
    return false;
  }
  *cost -= offer.costAmount;
  *reward += offer.rewardAmount;
  playerExtendedResources_.wood = resources_.wood;
  playerExtendedResources_.stone = resources_.stone;
  playerExtendedResources_.food = resources_.food;
  playerExtendedResources_.gold = resources_.gold;
  sound_.playBuildComplete();
  showBanner(std::string("Merchant trade complete: ") + offer.label, 3.2);
  return true;
}

bool Engine::triggerEvent(EventKind kind) {
  if (defeated_ || won_) return false;
  switch (kind) {
    case EventKind::BloodMoon: {
      bloodMoonActive_ = true;
      for (auto& st : eventStates_) if (st.kind == EventKind::BloodMoon) {
        st.active = true;
        st.remainingDuration = 28.0;
        ++st.triggeredCount;
      }
      sound_.playWaveHorn();
      showBanner("Blood Moon rises! Monsters grow fierce (+25% damage).", 6.0);
      return true;
    }
    case EventKind::ZombieWave: {
      const double cx = homeX_, cy = homeY_;
      int spawned = 0;
      std::mt19937 rng(seed_ + static_cast<unsigned>(elapsed_ * 10) + static_cast<unsigned>(wave_ * 31) + 77u);
      for (int i = 0; i < 4; ++i) {
        const double angle = (Pi * 2.0 * i) / 4.0 + static_cast<double>(rng() % 100) * 0.01;
        const auto pos = nearestOpenPoint(cx + std::cos(angle) * TileSize * 11.0,
                                          cy + std::sin(angle) * TileSize * 11.0);
        if (addUnit(UnitKind::Skeleton, Faction::Enemy, pos.first, pos.second, nullptr, 2)) {
          auto& u = units_.back();
          u.order = UnitOrder::Move;
          u.attackMove = true;
          u.targetX = cx;
          u.targetY = cy;
          ++spawned;
        }
      }
      for (auto& st : eventStates_) if (st.kind == EventKind::ZombieWave) {
        st.active = false;
        ++st.triggeredCount;
      }
      sound_.playWaveHorn();
      showBanner("Zombie Wave! " + std::to_string(spawned) + " skeletons rise near your town!", 5.5);
      return spawned > 0;
    }
    case EventKind::Blizzard: {
      blizzardActive_ = true;
      weather_ = Weather::Snow;
      for (auto& st : eventStates_) if (st.kind == EventKind::Blizzard) {
        st.active = true;
        st.remainingDuration = 32.0;
        ++st.triggeredCount;
      }
      sound_.playWaveHorn();
      showBanner("A harsh Blizzard sweeps across the realm! Vision sharply reduced.", 5.5);
      updateFog();
      return true;
    }
    case EventKind::MerchantVisit: {
      const bool already = std::any_of(units_.begin(), units_.end(), [](const Unit& u) {
        return u.kind == UnitKind::WanderingMerchant;
      });
      if (!already) {
        const auto pos = nearestOpenPoint(homeX_ + TileSize * 1.8, homeY_ - TileSize * 1.8);
        addUnit(UnitKind::WanderingMerchant, Faction::Merchant, pos.first, pos.second, nullptr, 4);
      }
      merchantPresent_ = true;
      merchantDepartTimer_ = 45.0;
      for (auto& st : eventStates_) if (st.kind == EventKind::MerchantVisit) {
        st.active = true;
        st.remainingDuration = 45.0;
        ++st.triggeredCount;
      }
      showBanner("The Wandering Merchant has arrived with goods to trade! [L]", 5.5);
      return true;
    }
    case EventKind::DragonAwakening: {
      const bool alive = std::any_of(units_.begin(), units_.end(), [](const Unit& u) {
        return u.kind == UnitKind::ElderDragon;
      });
      if (!alive) {
        const auto pos = nearestOpenPoint(homeX_ - TileSize * 14.0, homeY_ - TileSize * 12.0);
        addUnit(UnitKind::ElderDragon, Faction::Boss, pos.first, pos.second, nullptr, 5);
      }
      sound_.playWaveHorn();
      showBanner("The Elder Dragon awakens! Steel your forces!", 6.5);
      return true;
    }
  }
  return false;
}
double Engine::heroCooldown()const{for(const auto&u:units_)if(u.kind==UnitKind::Warden&&u.faction==Faction::Player)return u.abilityTimer;return 0;}
int Engine::selectedCount()const{return static_cast<int>(std::count_if(units_.begin(),units_.end(),[](const Unit&u){return u.selected;}));}

bool Engine::queueTraining(int buildingId,UnitKind k){auto host=std::find_if(buildings_.begin(),buildings_.end(),[&](const Building&b){return b.id==buildingId&&b.faction==Faction::Player&&b.buildProgress>=1;});if(host==buildings_.end())return false;const auto s=spec(k);if(k==UnitKind::Warden||s.faction!=Faction::Player||s.host!=host->kind)return false;if(host->queue.size()>=5){showBanner("Training queue is full (max 5)!",3.0);return false;}int queued=0;for(const auto&b:buildings_)if(b.faction==Faction::Player)queued+=static_cast<int>(b.queue.size());if(population()+queued>=populationCap()){showBanner("Population cap reached! Build a Timber Cottage (+6 Pop).",3.0);return false;}
  Technology required=Technology::Archery;bool hasRequirement=true;if(k==UnitKind::Swordsman)required=Technology::KnightTraining;else if(k==UnitKind::Archer)required=Technology::Archery;else if(k==UnitKind::Sunweaver)required=Technology::SanctumBlueprint;else if(k==UnitKind::PrismPaladin)required=Technology::PrismaticRites;else hasRequirement=false;if(hasRequirement&&!researched(required)){showBanner("Requires "+std::string(spec(required).label)+"!",3.0);return false;}
  if(resources_.wood<s.cost.wood||resources_.stone<s.cost.stone||resources_.food<s.cost.food||resources_.gold<s.cost.gold){showBanner("Insufficient resources to train unit!",3.0);return false;}
  resources_.wood-=s.cost.wood;resources_.stone-=s.cost.stone;resources_.food-=s.cost.food;resources_.gold-=s.cost.gold;
  host->queue.push_back({k,s.time});sound_.playClick();showBanner("Training queued: "+name(k));return true;}
bool Engine::recruit(UnitKind k){const auto s=spec(k);auto selected=std::find_if(buildings_.begin(),buildings_.end(),[&](const Building&b){return b.id==selectedBuildingId_&&b.faction==Faction::Player&&b.kind==s.host;});if(selected!=buildings_.end())return queueTraining(selected->id,k);for(auto&b:buildings_)if(b.faction==Faction::Player&&b.kind==s.host)return queueTraining(b.id,k);return false;}

bool Engine::research(Technology t){if(researched(t))return false;const auto s=spec(t);if(keepTier_<s.tier){showBanner("Upgrade Radiant Keep to Citadel Tier II first!",3.0);return false;}if(resources_.wood<s.cost.wood||resources_.stone<s.cost.stone||resources_.food<s.cost.food||resources_.gold<s.cost.gold){showBanner("Not enough resources to unlock this technology!",3.0);return false;}resources_.wood-=s.cost.wood;resources_.stone-=s.cost.stone;resources_.food-=s.cost.food;resources_.gold-=s.cost.gold;techs_.push_back(t);
  if(t==Technology::PlateArmor)for(auto&u:units_)if(u.faction==Faction::Player&&isMilitary(u.kind)){const double boost=std::round(u.maxHp*.25);u.maxHp+=boost;u.hp=std::min(u.maxHp,u.hp+boost);u.armor+=3;}
  if(t==Technology::TemperedBlades)for(auto&u:units_)if(u.faction==Faction::Player&&isMilitary(u.kind))u.damage=std::round(u.damage*1.25);
  if(t==Technology::ForesterAxes)for(auto&u:units_)if(u.kind==UnitKind::Villager)u.speed*=1.15;
  sound_.playBuildComplete();showBanner("Researched: "+std::string(s.label));return true;}
bool Engine::upgradeKeep(){if(keepTier_>=2)return false;if(resources_.wood<160||resources_.stone<140||resources_.gold<80){showBanner("Need 160 Wood, 140 Stone, 80 Gold for Citadel Tier II!",3.0);return false;}resources_.wood-=160;resources_.stone-=140;resources_.gold-=80;keepTier_=2;for(auto&b:buildings_)if(b.id==keepId_){b.tier=2;b.maxHp+=600;b.hp+=600;}sound_.playAscend();showBanner("Citadel Tier II: +6 population and expanded vision");return true;}
void Engine::assignWorkerRole(WorkerRole role,int delta){if(role==WorkerRole::Auto)return;if(delta>0){auto candidate=std::find_if(units_.begin(),units_.end(),[](const Unit&u){return u.faction==Faction::Player&&u.kind==UnitKind::Villager&&u.role==WorkerRole::Auto;});if(candidate==units_.end())candidate=std::find_if(units_.begin(),units_.end(),[&](const Unit&u){return u.faction==Faction::Player&&u.kind==UnitKind::Villager&&u.role!=role;});if(candidate!=units_.end()){candidate->role=role;candidate->order=UnitOrder::Idle;candidate->targetId=-1;candidate->gatherTargetSet=false;sound_.playClick();}}else if(delta<0){auto candidate=std::find_if(units_.begin(),units_.end(),[&](const Unit&u){return u.faction==Faction::Player&&u.kind==UnitKind::Villager&&u.role==role;});if(candidate!=units_.end()){candidate->role=WorkerRole::Auto;candidate->order=UnitOrder::Idle;candidate->targetId=-1;candidate->gatherTargetSet=false;sound_.playClick();}}}
void Engine::adjustWorkerRole(WorkerRole role,int delta){assignWorkerRole(role,delta);}
void Engine::setArmyStance(ArmyStance stance){sound_.playCommand();stance_=stance;for(auto&u:units_)if(u.faction==Faction::Player&&isMilitary(u.kind)){u.stance=stance;u.postX=u.x;u.postY=u.y;}showBanner(stance==ArmyStance::Hold?"Army stance: Hold position":stance==ArmyStance::Aggressive?"Army stance: Aggressive":"Army stance: Defend settlement");}

bool Engine::solarFlare(double x,double y){Unit* hero=nullptr;for(auto&u:units_)if(u.kind==UnitKind::Warden&&u.faction==Faction::Player){hero=&u;break;}if(!hero||hero->abilityTimer>0)return false;hero->abilityTimer=hasRelic(Relic::ArclandsConduit)?14.0*.65:14.0;addGroundEffect(GroundEffectKind::SolarFlare,x,y,118,"#f5da78",.85);spawnBurst(x,y,"#ffe17a",24);
  for(auto&u:units_)if(dist(x,y,u.x,u.y)<=118){if(isHostileFaction(Faction::Player,u.faction))u.hp-=std::max(2.0,85.0-u.armor);else if(u.faction==Faction::Player)u.hp=std::min(u.maxHp,u.hp+55);}
  for(auto&b:buildings_)if(isHostileFaction(Faction::Player,b.faction)&&dist(x,y,b.x,b.y)<=135)b.hp-=65;
  sound_.playSolarFlare();showBanner("Solar Flare!");return true;}
void Engine::callWaveEarly(){if(defeated_||won_||!wavesEnabled_)return;sound_.playWaveHorn();resources_.gold+=60;spawnRaid();}

bool Engine::hasRelic(Relic r)const{return std::find(relics_.begin(),relics_.end(),r)!=relics_.end();}
void Engine::offerRelics(){if(relicChoicePending_)return;std::vector<Relic> pool={Relic::VanguardBanner,Relic::SunfeatherQuiver,Relic::GoldenHarvest,Relic::Hearthstone,Relic::LionheartCrest,Relic::ArclandsConduit,Relic::RadiantPrism};pool.erase(std::remove_if(pool.begin(),pool.end(),[&](Relic r){return hasRelic(r);}),pool.end());if(pool.empty()){resources_.gold+=80;return;}std::mt19937 rng(seed_+wave_*97+kills_);std::shuffle(pool.begin(),pool.end(),rng);relicChoices_.assign(pool.begin(),pool.begin()+std::min<size_t>(3,pool.size()));relicChoicePending_=true;paused_=true;sound_.playAscend();}
void Engine::chooseRelic(Relic r){if(!relicChoicePending_||std::find(relicChoices_.begin(),relicChoices_.end(),r)==relicChoices_.end())return;relics_.push_back(r);relicChoices_.clear();relicChoicePending_=false;paused_=false;showBanner("Relic claimed: "+relicName(r));}

void Engine::selectAt(double x,double y,bool add,bool selectSameKind){if(!add){for(auto&u:units_)u.selected=false;selectedBuildingId_=-1;selectedNodeIndex_=-1;}Unit*choice=nullptr;double best=24;for(auto&u:units_)if(u.faction==Faction::Player){const double d=dist(x,y,u.x,u.y);if(d<best){best=d;choice=&u;}}if(choice){if(selectSameKind){for(auto&u:units_)if(u.faction==Faction::Player&&u.kind==choice->kind)u.selected=true;}else choice->selected=!choice->selected;selectedBuildingId_=-1;selectedNodeIndex_=-1;return;}for(auto&u:units_)u.selected=false;selectedBuildingId_=-1;selectedNodeIndex_=-1;for(const auto&b:buildings_)if((b.faction==Faction::Player||footprintVisible(*this,b))&&std::abs(x-b.x)<b.width*TileSize*.5&&std::abs(y-b.y)<b.height*TileSize*.5){selectedBuildingId_=b.id;return;}for(size_t i=0;i<nodes_.size();++i){const auto&n=nodes_[i];if(n.amount>0&&tile(static_cast<int>(n.x/TileSize),static_cast<int>(n.y/TileSize)).seen&&dist(x,y,n.x,n.y)<24){selectedNodeIndex_=static_cast<int>(i);return;}}}
void Engine::selectRectangle(double x1,double y1,double x2,double y2,bool add){if(!add){for(auto&u:units_)u.selected=false;selectedBuildingId_=-1;selectedNodeIndex_=-1;}const double left=std::min(x1,x2),right=std::max(x1,x2),top=std::min(y1,y2),bottom=std::max(y1,y2);
  for (auto& u : units_) if (u.faction == Faction::Player && u.x >= left && u.x <= right) {
    const double center = hills::surfaceY(*this, u.x, u.y) - 12;
    if (center >= top && center <= bottom) u.selected = true;
  }
}
bool Engine::canSetRallyPoint(int buildingId)const{const auto it=std::find_if(buildings_.begin(),buildings_.end(),[&](const Building&b){return b.id==buildingId&&b.faction==Faction::Player&&b.buildProgress>=1;});if(it==buildings_.end())return false;for(int k=0;k<=static_cast<int>(UnitKind::PrismPaladin);++k){const auto s=spec(static_cast<UnitKind>(k));if(s.faction==Faction::Player&&s.host==it->kind)return true;}return false;}
bool Engine::setRallyPoint(int buildingId,double x,double y){auto it=std::find_if(buildings_.begin(),buildings_.end(),[&](const Building&b){return b.id==buildingId&&b.faction==Faction::Player&&b.buildProgress>=1;});if(it==buildings_.end()||!canSetRallyPoint(buildingId))return false;if(x<0||y<0||x>=width_*TileSize||y>=height_*TileSize||!walkable(x,y)||!tile(static_cast<int>(x/TileSize),static_cast<int>(y/TileSize)).seen||std::any_of(buildings_.begin(),buildings_.end(),[&](const Building&b){return std::abs(x-b.x)<b.width*TileSize*.5+8&&std::abs(y-b.y)<b.height*TileSize*.5+8;})){showBanner("Set your rally point on explored, walkable ground.",3.0);return false;}it->rallyX=x;it->rallyY=y;it->rallySet=true;showBanner("Rally point set.",2.4);return true;}
void Engine::command(double x,double y,bool attack,bool forceMove){
  int id=-1;double nearestUnit=28;
  for(const auto&u:units_)if(!forceMove&&isHostileFaction(Faction::Player,u.faction)&&tile(static_cast<int>(u.x/TileSize),static_cast<int>(u.y/TileSize)).visible){const double d=dist(x,y,u.x,u.y);if(d<nearestUnit){nearestUnit=d;id=u.id;}}
  auto buildingVisible=[&](const Building&b){return footprintVisible(*this,b);};
  if(id<0&&!forceMove)for(const auto&b:buildings_)if(isHostileFaction(Faction::Player,b.faction)&&buildingVisible(b)&&x>=b.x-b.width*TileSize*.5&&x<=b.x+b.width*TileSize*.5&&y>=b.y-b.height*TileSize*.5-36&&y<=b.y+b.height*TileSize*.5){id=b.id;break;}
  const Building*unfinished=nullptr;
  // Unfinished and damaged structures both take villagers: build or repair.
  if(id<0&&!forceMove)for(const auto&b:buildings_)if(b.faction==Faction::Player&&(b.buildProgress<1||canRepair(b.id))&&x>=b.x-b.width*TileSize*.5-12&&x<=b.x+b.width*TileSize*.5+12&&y>=b.y-b.height*TileSize*.5-12&&y<=b.y+b.height*TileSize*.5+12){unfinished=&b;break;}
  const Node*node=nullptr;
  if(id<0&&!unfinished&&!forceMove){double nearNode=28;for(const auto&n:nodes_)if(n.amount>0&&tile(static_cast<int>(n.x/TileSize),static_cast<int>(n.y/TileSize)).seen){const double d=dist(x,y,n.x,n.y);if(d<nearNode){nearNode=d;node=&n;}}}
  auto resolveDestination = [&](double px, double py) { return nearestOpenPoint(px, py); };
  int moverCount=0;for(const auto&u:units_)if(u.selected&&!(id<0&&((node||unfinished)&&u.kind==UnitKind::Villager)))++moverCount;const int cols=std::max(1,static_cast<int>(std::ceil(std::sqrt(static_cast<double>(moverCount)))));const int rows=std::max(1,(moverCount+cols-1)/cols);int moverIndex=0;
  for(auto&u:units_)if(u.selected){u.gatherTargetSet=false;u.path.clear();u.pathIndex=0;u.pathRetry=0;u.fleeTimer=0;u.postX=x;u.postY=y;if(id>=0){u.targetX=x;u.targetY=y;u.targetId=id;u.order=UnitOrder::Attack;u.attackMove=false;continue;}if(u.kind==UnitKind::Villager&&unfinished){u.targetX=unfinished->x;u.targetY=unfinished->y;u.targetId=unfinished->id;u.order=UnitOrder::Build;u.attackMove=false;continue;}if(u.kind==UnitKind::Villager&&node){u.role=node->kind==NodeKind::Tree?WorkerRole::Wood:node->kind==NodeKind::Stone?WorkerRole::Stone:node->kind==NodeKind::Gold?WorkerRole::Gold:WorkerRole::Food;u.carryKind=node->kind;u.gatherX=node->x;u.gatherY=node->y;u.gatherTargetSet=true;u.targetX=node->x;u.targetY=node->y;u.targetId=-1;u.order=UnitOrder::Gather;u.attackMove=false;continue;}const int col=moverIndex%cols,row=moverIndex/cols;++moverIndex;const double offsetX=(col-(cols-1)*.5)*28,offsetY=(row-(rows-1)*.5)*26;const auto destination=resolveDestination(x+offsetX,y+offsetY);u.targetX=destination.first;u.targetY=destination.second;u.postX=destination.first;u.postY=destination.second;u.targetId=-1;u.order=UnitOrder::Move;u.attackMove=attack;}
  if(selectedCount()>0){const bool attackRing=id>=0||attack;const double fx=node?node->x:unfinished?unfinished->x:x,fy=node?node->y:unfinished?unfinished->y:y;addGroundEffect(attackRing?GroundEffectKind::AttackRing:GroundEffectKind::MoveRing,fx,fy,attackRing?24:20,attackRing?"#ed6b69":"#8dd778",attackRing?.45:.4);}
}
std::pair<double, double> Engine::nearestOpenPoint(double px, double py) const {
  px = std::clamp(px, TileSize * .5, (width_ - .5) * TileSize);
  py = std::clamp(py, TileSize * .5, (height_ - .5) * TileSize);
  if (unitSpace(px, py)) return std::pair{px, py};
  const int tx = int(px / TileSize), ty = int(py / TileSize);
  // A click in the margin of a cliff still refers to that tile, not its neighbor.
  for (int r = 0; r < 8; ++r) for (int oy = -r; oy <= r; ++oy) for (int ox = -r; ox <= r; ++ox) {
    if (std::max(std::abs(ox), std::abs(oy)) != r) continue;
    const double nx = (tx + ox + .5) * TileSize, ny = (ty + oy + .5) * TileSize;
    if (tile(tx + ox, ty + oy).elevation == tile(tx, ty).elevation && unitSpace(nx, ny)) return std::pair{nx, ny};
  }
  return std::pair{px, py};
}
void Engine::selectArmy(){sound_.playClick();selectedBuildingId_=-1;selectedNodeIndex_=-1;for(auto&u:units_)u.selected=u.faction==Faction::Player&&isMilitary(u.kind);}
void Engine::clearSelection(){for(auto&u:units_)u.selected=false;selectedBuildingId_=-1;selectedNodeIndex_=-1;}
void Engine::togglePause(){paused_=!paused_;}
void Engine::showBanner(std::string text,double seconds){banner_=std::move(text);bannerTimer_=seconds;}
void Engine::toggleSpeed(){speed_=speed_==1?2:1;}

void Engine::reveal(double x,double y,int radius){const int tx=static_cast<int>(x/TileSize),ty=static_cast<int>(y/TileSize),r2=radius*radius;for(int dy=-radius;dy<=radius;++dy)for(int dx=-radius;dx<=radius;++dx)if(dx*dx+dy*dy<=r2){int px=tx+dx,py=ty+dy;if(px>=0&&py>=0&&px<width_&&py<height_){auto&t=tiles_[static_cast<size_t>(py*width_+px)];t.seen=t.visible=true;}}}
void Engine::updateFog(){
  for(auto&t:tiles_)t.visible=false;
  const double vision=blizzardActive_?.58:weather_==Weather::Rain?.72:weather_==Weather::Snow?.82:1.0;
  for(const auto&u:units_)if(u.faction==Faction::Player){
    int base=6;switch(u.kind){case UnitKind::Warden:base=9;break;case UnitKind::ElderDragon:base=10;break;case UnitKind::Spearman:case UnitKind::Swordsman:case UnitKind::DwarfWarrior:case UnitKind::Wolf:case UnitKind::Bear:base=7;break;case UnitKind::Archer:case UnitKind::Sunweaver:case UnitKind::PrismPaladin:base=8;break;case UnitKind::ShadowArcher:case UnitKind::DreadWarlord:base=8;break;case UnitKind::Raider:case UnitKind::OrcBrute:case UnitKind::Skeleton:base=7;break;case UnitKind::Villager:case UnitKind::Fox:case UnitKind::WanderingMerchant:break;}
    const auto& cell = tileAt(u.x, u.y);
    const int high = cell.elevated() && !cell.slope() ? 2 : 0;
    reveal(u.x,u.y,std::max(2,static_cast<int>(std::lround((base+high)*vision))));
  }
  for(const auto&b:buildings_)if(b.faction==Faction::Player){
    int base=5;switch(b.kind){case BuildingKind::Keep:base=19+(keepTier_>=2?2:0);break;case BuildingKind::Windmill:case BuildingKind::Barracks:case BuildingKind::ArcheryRange:base=6;break;case BuildingKind::Watchtower:base=11;break;case BuildingKind::SunSanctum:base=7;break;case BuildingKind::StoneWall:base=3;break;default:base=5;break;}
    if(b.buildProgress<1)base=std::min(base,4);else if(tileAt(b.x, b.y).elevated())base+=2;
    reveal(b.x,b.y,std::max(2,static_cast<int>(std::lround(base*vision))));
  }
}

void Engine::updateBuildings(double dt){
  for(auto&b:buildings_){
    if(b.buildProgress<1){int builders=0;for(const auto&u:units_)if(u.kind==UnitKind::Villager&&u.faction==Faction::Player&&u.order==UnitOrder::Build&&u.targetId==b.id&&withinReach(*this,u,b.x,b.y,std::max(b.width,b.height)*TileSize*.62+22))++builders;if(builders){const double rate=dt*builders*(researched(Technology::ForesterAxes)?1.35:1.0)/spec(b.kind).time;b.buildProgress=std::min(1.0,b.buildProgress+rate);b.hp=std::min(b.maxHp,b.hp+b.maxHp*rate*.8);}if(b.buildProgress>=1){b.hp=b.maxHp;if(b.kind==BuildingKind::LumberCamp)builtLumberCamp_=true;showBanner(name(b.kind)+" complete");for(auto&u:units_)if(u.targetId==b.id&&u.order==UnitOrder::Build){u.targetId=-1;u.order=UnitOrder::Idle;}}continue;}
    if(b.faction==Faction::Player){
      // Villagers ordered onto a finished structure mend it, then stand down once it is whole.
      int assigned=0,builders=0;
      for(const auto&u:units_)if(u.kind==UnitKind::Villager&&u.faction==Faction::Player&&u.order==UnitOrder::Build&&u.targetId==b.id){++assigned;if(withinReach(*this,u,b.x,b.y,std::max(b.width,b.height)*TileSize*.62+22))++builders;}
      if(assigned){
        if(builders&&b.hp<b.maxHp){const double rate=dt*builders*RepairRate*(researched(Technology::ForesterAxes)?1.35:1.0)/spec(b.kind).time;b.hp=std::min(b.maxHp,b.hp+b.maxHp*rate);if(b.hp>=b.maxHp)showBanner(name(b.kind)+" repaired");}
        if(b.hp>=b.maxHp-.5){b.hp=b.maxHp;for(auto&u:units_)if(u.order==UnitOrder::Build&&u.targetId==b.id){u.targetId=-1;u.order=UnitOrder::Idle;}}
      }
    }
    b.attackTimer=std::max(0.0,b.attackTimer-dt);
    if(b.kind==BuildingKind::Keep||b.kind==BuildingKind::Watchtower||b.kind==BuildingKind::EnemyTower||b.kind==BuildingKind::Stronghold){
      const bool high = tileAt(b.x, b.y).elevated();
      const double baseRange=b.kind==BuildingKind::Keep?250:b.kind==BuildingKind::Stronghold?255:b.kind==BuildingKind::Watchtower?275:250;
      const double reach=baseRange+(high?48:0);Unit*target=nullptr;double d0=reach;
      for(auto&u:units_)if(isHostileFaction(b.faction,u.faction)){const double d=dist(b.x,b.y,u.x,u.y);if(d<d0){d0=d;target=&u;}}
      if(target&&b.attackTimer<=0){double dmg=b.kind==BuildingKind::Keep?16:b.kind==BuildingKind::Watchtower?22:b.kind==BuildingKind::Stronghold?20:18;if(b.faction==Faction::Player){const double multiplier=(researched(Technology::TemperedBlades)?1.25:1.0)*(hasRelic(Relic::RadiantPrism)?1.15:1.0);dmg=std::round(dmg*multiplier);}projectiles_.push_back({target->id,b.id,b.faction,UnitKind::Archer,b.x,b.y,target->x,target->y,dist(b.x,b.y,target->x,target->y)/.28,dmg,0});const double cooldown=b.kind==BuildingKind::Keep?1.3:b.kind==BuildingKind::Watchtower?1.15:b.kind==BuildingKind::Stronghold?1.4:1.35;b.attackTimer=cooldown*(hasRelic(Relic::SunfeatherQuiver)&&b.faction==Faction::Player?.8:1.0);}
    }
    if(b.kind==BuildingKind::LumberCamp||b.kind==BuildingKind::Quarry||b.kind==BuildingKind::Windmill||b.kind==BuildingKind::Cottage||b.kind==BuildingKind::Blacksmith){b.timer+=dt;const double interval=b.kind==BuildingKind::Windmill?5.0:(b.kind==BuildingKind::Cottage||b.kind==BuildingKind::Blacksmith)?8.0:6.0;if(b.timer>=interval){b.timer=0;if(b.kind==BuildingKind::LumberCamp)resources_.wood+=4;else if(b.kind==BuildingKind::Quarry)resources_.stone+=3;else if(b.kind==BuildingKind::Windmill)resources_.food+=7;else if(b.kind==BuildingKind::Cottage||b.kind==BuildingKind::Blacksmith)resources_.gold+=2;}}
    if(b.kind==BuildingKind::SunSanctum&&b.faction==Faction::Player){b.timer+=dt;if(b.timer>=2.2){b.timer=0;for(auto&u:units_)if(u.faction==Faction::Player&&u.hp<u.maxHp&&dist(u.x,u.y,b.x,b.y)<=230)u.hp=std::min(u.maxHp,u.hp+10);}}
    if (!b.queue.empty()) {
      b.queue.front().remaining -= dt;
      const auto kind = b.queue.front().kind;
      if (b.queue.front().remaining <= 0 && population() < populationCap() &&
          addUnit(kind, Faction::Player, b.x, b.y + b.height * TileSize * .5 + 18, &b)) {
        b.queue.erase(b.queue.begin());
        if (kind != UnitKind::Villager) ++trainedSoldiers_;
        auto& recruit = units_.back();
        if ((b.rallySet || tileAt(b.x, b.y).elevation == tileAt(b.rallyX, b.rallyY).elevation) &&
            dist(recruit.x, recruit.y, b.rallyX, b.rallyY) > 30) {
          recruit.targetX = b.rallyX;
          recruit.targetY = b.rallyY;
          recruit.order = UnitOrder::Move;
        }
      }
    }
    if(b.faction==Faction::Enemy&&(b.kind==BuildingKind::EnemyHut||b.kind==BuildingKind::Stronghold||b.kind==BuildingKind::DwarfHall||b.kind==BuildingKind::Crypt)){
      b.timer+=dt;
      const double spawnInterval=(b.kind==BuildingKind::Crypt)?30.0:(b.kind==BuildingKind::DwarfHall)?42.0:38.0;
      if(b.timer>=spawnInterval){
        b.timer=0;
        int idleGuards=0;
        for(const auto&u:units_)if(u.faction==Faction::Enemy&&u.actorId==b.actorId&&u.order==UnitOrder::Idle&&dist(u.x,u.y,b.x,b.y)<280)++idleGuards;
        const int cap=b.kind==BuildingKind::Stronghold?4:b.kind==BuildingKind::Crypt?3:2;
        if(idleGuards<cap){
          UnitKind guard=UnitKind::Raider;
          if(b.kind==BuildingKind::Stronghold)guard=(static_cast<int>(elapsed_)+b.id)%5<2?UnitKind::ShadowArcher:UnitKind::OrcBrute;
          else if(b.kind==BuildingKind::DwarfHall)guard=UnitKind::DwarfWarrior;
          else if(b.kind==BuildingKind::Crypt)guard=UnitKind::Skeleton;
          LevelActor* owner=findActor(b.actorId);
          // Non-human factions spend their own finite/accumulated resource pool rather than cheating.
          if(!owner||owner->resources.food>=20){
            if(owner)owner->resources.food-=20;
            addUnit(guard,Faction::Enemy,b.x+18,b.y+b.height*TileSize*.5+28,&b,b.actorId);
          }
        }
      }
    }
  }
}

void Engine::updateEconomy(double dt){
  for(auto&u:units_)if(u.faction==Faction::Player&&u.kind==UnitKind::Villager&&u.order!=UnitOrder::Build){
    if(u.fleeing())continue;  // Sheltering villagers wait until the raid has passed.
    if((u.role==WorkerRole::Build||u.role==WorkerRole::Auto)&&u.order==UnitOrder::Idle){Building*job=nullptr;double best=1e9;for(auto&b:buildings_)if(b.faction==Faction::Player&&b.buildProgress<1){double d=dist(u.x,u.y,b.x,b.y);if(d<best){best=d;job=&b;}}
      // Dedicated builders mend battle damage once nothing is left to construct.
      if(!job&&u.role==WorkerRole::Build)for(auto&b:buildings_)if(b.faction==Faction::Player&&b.buildProgress>=1&&b.hp<b.maxHp-.5){double d=dist(u.x,u.y,b.x,b.y);if(d<best){best=d;job=&b;}}
      if(job){u.order=UnitOrder::Build;u.attackMove=false;u.targetId=job->id;u.targetX=job->x;u.targetY=job->y;continue;}if(u.role==WorkerRole::Build)u.role=WorkerRole::Auto;}
    if(u.carry>0){
      Building*depot=nullptr;double nearest=1e9;
      for(auto&b:buildings_)if(b.faction==Faction::Player&&b.buildProgress>=1){const bool valid=b.kind==BuildingKind::Keep||(u.carryKind==NodeKind::Tree&&b.kind==BuildingKind::LumberCamp)||((u.carryKind==NodeKind::Stone||u.carryKind==NodeKind::Gold)&&b.kind==BuildingKind::Quarry)||(u.carryKind==NodeKind::Berry&&b.kind==BuildingKind::Windmill);const double d=dist(u.x,u.y,b.x,b.y);if(valid&&d<nearest){nearest=d;depot=&b;}}
      if(depot&&withinReach(*this,u,depot->x,depot->y,std::max(depot->width,depot->height)*TileSize*.6+22)){const int add=static_cast<int>(u.carry);switch(u.carryKind){case NodeKind::Tree:resources_.wood+=add;break;case NodeKind::Stone:resources_.stone+=add;break;case NodeKind::Berry:resources_.food+=add;break;case NodeKind::Gold:resources_.gold+=add;break;}u.carry=0;u.targetId=-1;const bool nodeAvailable=u.gatherTargetSet&&std::any_of(nodes_.begin(),nodes_.end(),[&](const Node&n){return n.amount>0&&n.kind==u.carryKind&&dist(n.x,n.y,u.gatherX,u.gatherY)<32;});if(nodeAvailable){u.targetX=u.gatherX;u.targetY=u.gatherY;u.order=UnitOrder::Gather;}else{u.order=UnitOrder::Idle;u.gatherTargetSet=false;}}
      else if(depot&&(u.order!=UnitOrder::Move||dist(u.targetX,u.targetY,depot->x,depot->y)>8)){u.targetX=depot->x;u.targetY=depot->y;u.order=UnitOrder::Move;}
      continue;
    }
    if(u.order==UnitOrder::Gather&&std::none_of(nodes_.begin(),nodes_.end(),[&](const Node&n){return n.amount>0&&n.kind==u.carryKind&&dist(n.x,n.y,u.gatherX,u.gatherY)<32;})){u.order=UnitOrder::Idle;u.targetId=-1;u.gatherTargetSet=false;u.gatherTimer=0;}
    if(u.order==UnitOrder::Gather&&withinReach(*this,u,u.targetX,u.targetY,30)){u.gatherTimer+=dt*(researched(Technology::ForesterAxes)?1.35:1.0);if(u.gatherTimer>=1.65){u.gatherTimer=0;auto it=std::find_if(nodes_.begin(),nodes_.end(),[&](const Node&n){return n.amount>0&&n.kind==u.carryKind&&dist(n.x,n.y,u.gatherX,u.gatherY)<32;});if(it!=nodes_.end()){const bool hasLumber=std::any_of(buildings_.begin(),buildings_.end(),[](const Building&b){return b.faction==Faction::Player&&b.kind==BuildingKind::LumberCamp&&b.buildProgress>=1;});const bool hasQuarry=std::any_of(buildings_.begin(),buildings_.end(),[](const Building&b){return b.faction==Faction::Player&&b.kind==BuildingKind::Quarry&&b.buildProgress>=1;});int yield=9;if((it->kind==NodeKind::Tree&&hasLumber)||((it->kind==NodeKind::Stone||it->kind==NodeKind::Gold)&&hasQuarry))yield=12;if(hasRelic(Relic::GoldenHarvest))yield=static_cast<int>(std::round(yield*1.25));u.carryKind=it->kind;u.carry=std::min(it->amount,yield);it->amount-=static_cast<int>(u.carry);u.order=UnitOrder::Move;}else u.order=UnitOrder::Idle;}continue;}
    if(u.order==UnitOrder::Idle){WorkerRole role=u.role;if(role==WorkerRole::Auto){const int vals[]={resources_.wood,resources_.food,resources_.stone,resources_.gold};int order[]={0,1,2,3};std::stable_sort(order,order+4,[&](int a,int b){return vals[a]<vals[b];});const WorkerRole autoRoles[]={WorkerRole::Wood,WorkerRole::Food,WorkerRole::Stone,WorkerRole::Gold};role=WorkerRole::Auto;for(int i:order){const NodeKind candidate=autoRoles[i]==WorkerRole::Wood?NodeKind::Tree:autoRoles[i]==WorkerRole::Food?NodeKind::Berry:autoRoles[i]==WorkerRole::Stone?NodeKind::Stone:NodeKind::Gold;if(std::any_of(nodes_.begin(),nodes_.end(),[&](const Node&n){return n.amount>0&&n.kind==candidate;})){role=autoRoles[i];break;}}if(role==WorkerRole::Auto)continue;}
      NodeKind want=role==WorkerRole::Wood?NodeKind::Tree:role==WorkerRole::Stone?NodeKind::Stone:role==WorkerRole::Gold?NodeKind::Gold:role==WorkerRole::Food?NodeKind::Berry:NodeKind::Tree;
      // Idle repeat: an idle villager claimed the nearest deposit on the last scan
      // and it is still there, so aim for that one instead of walking the whole
      // node list again (and stop dancing between two equidistant deposits).
      Node*node=nullptr;double nearest=1e9;
      if(u.gatherTargetSet)for(auto&n:nodes_)if(n.amount>0&&n.kind==want&&dist(n.x,n.y,u.gatherX,u.gatherY)<8){node=&n;break;}
      if(!node)for(auto&n:nodes_)if(n.amount>0&&n.kind==want){double d=dist(u.x,u.y,n.x,n.y);if(d<nearest){nearest=d;node=&n;}}
      if(node){u.carryKind=node->kind;u.gatherX=node->x;u.gatherY=node->y;u.gatherTargetSet=true;u.targetX=node->x;u.targetY=node->y;u.targetId=-1;u.order=UnitOrder::Gather;}
    }
  }
}

void Engine::spawnBurst(double x,double y,const std::string&shade,int count){
  const std::uint32_t burst=effectSequence_++;
  for(int i=0;i<count;++i){
    const double angle=(6.283185307179586*i)/std::max(1,count)+static_cast<double>(burst%19)*.173;
    const double speed=25+static_cast<double>((i*17+static_cast<int>(burst*11))%55);
    const double life=.35+((i*7+static_cast<int>(burst))%25)/100.0;
    const double height=4+static_cast<double>((i*3+static_cast<int>(burst))%10);
    const double upwardSpeed=45+static_cast<double>((i*13+static_cast<int>(burst*3))%55);
    const double size=3.0*(1+(i%2));
    particles_.push_back({x,y,height,std::cos(angle)*speed,std::sin(angle)*speed*.6,upwardSpeed,life,.6,190,size,shade});
  }
}
void Engine::addFloatingText(double x,double y,std::string value,const std::string&shade){floatingTexts_.push_back({x,y,1.0,1.0,std::move(value),shade});}
void Engine::addGroundEffect(GroundEffectKind kind,double x,double y,double radius,const std::string&shade,double life){groundEffects_.push_back({kind,x,y,radius,life,life,shade});}
void Engine::updateEffects(double dt){
  for(auto&e:groundEffects_)e.life-=dt;
  groundEffects_.erase(std::remove_if(groundEffects_.begin(),groundEffects_.end(),[](const GroundEffect&e){return e.life<=0;}),groundEffects_.end());
  for(auto&p:particles_){p.life-=dt;p.x+=p.vx*dt;p.y+=p.vy*dt;p.vz-=p.gravity*dt;p.z=std::max(0.0,p.z+p.vz*dt);}
  particles_.erase(std::remove_if(particles_.begin(),particles_.end(),[](const Particle&p){return p.life<=0;}),particles_.end());
  for(auto&t:floatingTexts_){t.life-=dt;t.y-=22*dt;}
  floatingTexts_.erase(std::remove_if(floatingTexts_.begin(),floatingTexts_.end(),[](const FloatingText&t){return t.life<=0;}),floatingTexts_.end());
}

void Engine::updateProjectiles(double dt){

  for(auto it=projectiles_.begin();it!=projectiles_.end();){
    Unit*targetUnit=nullptr;Building*targetBuilding=nullptr;
    for(auto&u:units_)if(u.id==it->targetId&&u.hp>0)targetUnit=&u;
    for(auto&b:buildings_)if(b.id==it->targetId&&b.hp>0)targetBuilding=&b;
    if(targetUnit){it->targetX=targetUnit->x;it->targetY=targetUnit->y;}else if(targetBuilding){it->targetX=targetBuilding->x;it->targetY=targetBuilding->y;}
    const double d=dist(it->x,it->y,it->targetX,it->targetY),step=it->speed*dt;
    if(d>step&&d>1){it->x+=(it->targetX-it->x)/d*step;it->y+=(it->targetY-it->y)/d*step;++it;continue;}
    it->x=it->targetX;it->y=it->targetY;
    if(it->splash>0){for(auto&u:units_)if(isHostileFaction(u.faction,it->faction)&&dist(u.x,u.y,it->x,it->y)<=it->splash)u.hp-=std::max(2.0,it->damage-u.armor);if(it->heal>0)for(auto&u:units_)if(u.faction==it->faction&&dist(u.x,u.y,it->x,it->y)<=it->splash&&u.hp<u.maxHp)u.hp=std::min(u.maxHp,u.hp+it->heal);}
    else if(targetUnit)targetUnit->hp-=std::max(2.0,it->damage-targetUnit->armor);
    if(targetBuilding)targetBuilding->hp-=it->damage;
    spawnBurst(it->x,it->y,it->kind==UnitKind::ElderDragon?"#f09a56":it->kind==UnitKind::Sunweaver?"#d6a7ff":it->faction==Faction::Enemy?"#d9827c":"#f5df9a",it->splash>0?10:4);
    it=projectiles_.erase(it);
  }
}

void Engine::updateUnits(double dt){
  for(auto&u:units_){if(u.hp<=0)continue;u.attackTimer=std::max(0.0,u.attackTimer-dt);u.abilityTimer=std::max(0.0,u.abilityTimer-dt);if(u.faction==Faction::Player&&hasRelic(Relic::LionheartCrest)&&u.kind!=UnitKind::Villager&&!u.ranged)u.hp=std::min(u.maxHp,u.hp+3*dt);
    // Peaceful NPCs (Wandering Merchant & timid Fox) never initiate combat.
    if(u.faction==Faction::Merchant||u.kind==UnitKind::Fox)continue;
    if(u.kind==UnitKind::Villager&&u.faction==Faction::Player)updateVillagerSafety(u,dt);
    Unit*targetUnit=nullptr;Building*targetBuilding=nullptr;if(u.targetId>=0){for(auto&v:units_)if(v.id==u.targetId&&v.hp>0&&isHostileFaction(u.faction,v.faction))targetUnit=&v;for(auto&b:buildings_)if(b.id==u.targetId&&b.hp>0&&isHostileFaction(u.faction,b.faction))targetBuilding=&b;if(!targetUnit&&!targetBuilding&&u.order!=UnitOrder::Build){u.targetId=-1;u.order=UnitOrder::Idle;}}
    if(!targetUnit&&!targetBuilding&&isMilitary(u.kind)&&(u.order!=UnitOrder::Move||u.attackMove)){
      const bool wildLike=(u.faction==Faction::Wildlife||u.faction==Faction::Boss);
      double radius=wildLike?WildAggroRadius:(u.faction==Faction::Enemy||u.faction==Faction::Rival)?270:u.stance==ArmyStance::Aggressive?360:u.stance==ArmyStance::Hold?u.range+40:260;
      const bool leashed=wildLike||(u.faction==Faction::Player&&u.stance==ArmyStance::Defend);
      const double leashRange=wildLike?WildLeash:DefendLeash;
      for(auto&v:units_)if(isHostileFaction(u.faction,v.faction)&&v.kind!=UnitKind::Fox&&(u.faction!=Faction::Player||tile(static_cast<int>(v.x/TileSize),static_cast<int>(v.y/TileSize)).visible)&&(!leashed||dist(u.postX,u.postY,v.x,v.y)<=leashRange)){const double d=dist(u.x,u.y,v.x,v.y);if(d<radius){radius=d;targetUnit=&v;}}
      if(targetUnit)u.order=UnitOrder::Attack;
      else if(!wildLike)for(auto&b:buildings_)if(isHostileFaction(u.faction,b.faction)&&(u.faction!=Faction::Player||footprintVisible(*this,b))&&(!leashed||dist(u.postX,u.postY,b.x,b.y)<=leashRange)){const double d=dist(u.x,u.y,b.x,b.y)-std::max(b.width,b.height)*TileSize*.5;if(d<radius){radius=d;targetBuilding=&b;}}
      if(targetBuilding)u.order=UnitOrder::Attack;
      if(!targetUnit&&!targetBuilding&&u.order==UnitOrder::Attack&&u.targetId<0)u.order=UnitOrder::Idle;  // The quarry left; stand down instead of freezing mid-swing.
    }
    if((u.faction==Faction::Enemy||u.faction==Faction::Rival)&&u.order!=UnitOrder::Attack){double nearest=270;for(auto&v:units_)if(isHostileFaction(u.faction,v.faction)&&v.kind!=UnitKind::Fox&&v.faction!=Faction::Wildlife){double d=dist(u.x,u.y,v.x,v.y);if(d<nearest){nearest=d;targetUnit=&v;}}if(!targetUnit)for(auto&b:buildings_)if(isHostileFaction(u.faction,b.faction)&&b.faction!=Faction::Wildlife){double d=dist(u.x,u.y,b.x,b.y);if(d<nearest){nearest=d;targetBuilding=&b;}}if(targetUnit||targetBuilding){u.targetId=targetUnit?targetUnit->id:targetBuilding->id;u.order=UnitOrder::Attack;}}
    if(!targetUnit&&!targetBuilding&&u.attackMove){if(dist(u.x,u.y,u.targetX,u.targetY)>16)u.order=UnitOrder::Move;else{u.order=UnitOrder::Idle;u.attackMove=false;}}
    if(u.kind==UnitKind::Villager&&u.faction==Faction::Player&&u.order==UnitOrder::Build){auto b=std::find_if(buildings_.begin(),buildings_.end(),[&](const Building&v){return v.id==u.targetId;});if(b==buildings_.end()){u.order=UnitOrder::Idle;u.targetId=-1;}else{u.targetX=b->x;u.targetY=b->y;}}
    if(targetUnit||targetBuilding){
      const double tx = targetUnit ? targetUnit->x : targetBuilding->x;
      const double ty = targetUnit ? targetUnit->y : targetBuilding->y;
      const double d = dist(u.x, u.y, tx, ty);
      const bool crossLevel = !u.ranged && tileAt(u.x, u.y).elevation != tileAt(tx, ty).elevation;
      const double reach = u.range + (targetBuilding ? std::max(targetBuilding->width, targetBuilding->height) * TileSize * .45 : 0)
                            + (u.ranged && tileAt(u.x, u.y).elevated() && !tileAt(u.x, u.y).slope() ? 48 : 0);
      // Closing in lands a unit at exactly its reach; without a little slack a
      // rounding error can leave it standing there forever instead of attacking.
      if (d > reach + .5 || crossLevel) {
        if (u.stance != ArmyStance::Hold || u.targetId >= 0) {
          const double stop = crossLevel ? 0 : reach / d;
          move(u, tx + (u.x - tx) * stop, ty + (u.y - ty) * stop, dt);
        }
      }
      else if(u.attackTimer<=0){double damage=u.faction==Faction::Player?spec(u.kind).damage:u.damage;if(bloodMoonActive_&&(u.faction==Faction::Enemy||u.faction==Faction::Boss))damage=std::round(damage*1.25);if(hasRelic(Relic::VanguardBanner)&&(u.kind==UnitKind::Spearman||u.kind==UnitKind::Swordsman)&&u.faction==Faction::Player)damage+=5;if(u.faction==Faction::Player&&researched(Technology::TemperedBlades))damage=std::round(damage*1.25);if(hasRelic(Relic::RadiantPrism)&&u.faction==Faction::Player)damage=std::round(damage*1.15);if(u.ranged){sound_.playBow();projectiles_.push_back({targetUnit?targetUnit->id:targetBuilding->id,u.id,u.faction,u.kind,u.x,u.y,tx,ty,dist(u.x,u.y,tx,ty)/.3,damage,u.kind==UnitKind::ElderDragon?56.0:u.kind==UnitKind::Sunweaver?48.0:0.0,u.kind==UnitKind::Sunweaver&&u.faction==Faction::Player?14.0:0.0});}else if(targetUnit){sound_.playHit();targetUnit->hp-=std::max(2.0,damage-targetUnit->armor);if(u.kind==UnitKind::PrismPaladin)for(auto&extra:units_)if(extra.id!=targetUnit->id&&isHostileFaction(u.faction,extra.faction)&&dist(extra.x,extra.y,targetUnit->x,targetUnit->y)<46)extra.hp-=std::max(2.0,std::round(damage*.5)-extra.armor);spawnBurst(targetUnit->x,targetUnit->y-10,targetUnit->faction==Faction::Enemy?"#d86b6a":"#f0d476",3);}else{sound_.playHit();targetBuilding->hp-=damage;spawnBurst(targetBuilding->x,targetBuilding->y-12,"#b7b7ad",4);}u.attackTimer=attackCooldown(u.kind)*(hasRelic(Relic::SunfeatherQuiver)&&u.faction==Faction::Player&&u.ranged?.8:1.0);}
      continue;
    }
    if(u.faction==Faction::Player&&isMilitary(u.kind)&&u.stance==ArmyStance::Defend&&u.order==UnitOrder::Idle&&dist(u.x,u.y,u.postX,u.postY)>24){
      // Nothing left to fight: walk back to the post rather than drifting wherever the last chase ended.
      const auto [px,py]=nearestOpenPoint(u.postX,u.postY);
      if(dist(u.x,u.y,px,py)>24)move(u,px,py,dt);
      continue;
    }
    if(u.faction==Faction::Player&&isMilitary(u.kind)&&u.stance==ArmyStance::Aggressive&&u.order==UnitOrder::Idle){const Building*enemy=nullptr;double nearest=1e30;for(const auto&b:buildings_)if(b.faction==Faction::Enemy&&footprintSeen(*this,b)){const double d=dist(u.x,u.y,b.x,b.y)-std::max(b.width,b.height)*TileSize*.5;if(d<nearest){nearest=d;enemy=&b;}}if(enemy){move(u,enemy->x,enemy->y,dt);continue;}}
    if (u.kind == UnitKind::Villager && u.order == UnitOrder::Build) {
      const auto job = std::find_if(buildings_.begin(), buildings_.end(), [&](const Building& b) { return b.id == u.targetId; });
      const double reach = job == buildings_.end() ? 22 : std::max(job->width, job->height) * TileSize * .62 + 22;
      if (!withinReach(*this, u, u.targetX, u.targetY, reach)) move(u, u.targetX, u.targetY, dt);
      continue;
    }
    if (u.order == UnitOrder::Gather) {
      if (!withinReach(*this, u, u.targetX, u.targetY, 30)) move(u, u.targetX, u.targetY, dt);
    } else if (u.order == UnitOrder::Move) {
      const double arrival = u.kind == UnitKind::Villager ? 10.0 : 12.0;
      if (!withinReach(*this, u, u.targetX, u.targetY, arrival)) move(u, u.targetX, u.targetY, dt);
      else { u.order = UnitOrder::Idle; u.attackMove = false; u.postX = u.x; u.postY = u.y; }
    }
  }
  // Resolve casualties, town-defense bounties, boss drops and tutorial progress.
  for(auto it=units_.begin();it!=units_.end();){if(it->hp>0){++it;continue;}spawnBurst(it->x,it->y-8,it->faction==Faction::Player?"#f0d476":"#d86b6a",12);if(it->faction==Faction::Merchant)merchantPresent_=false;if(isHostileFaction(Faction::Player,it->faction)){++kills_;const int bounty=it->kind==UnitKind::ElderDragon?250:it->kind==UnitKind::DreadWarlord?90:it->kind==UnitKind::Bear?35:it->kind==UnitKind::DwarfWarrior?20:it->kind==UnitKind::OrcBrute?14:it->kind==UnitKind::Wolf?12:7;resources_.gold+=bounty;addFloatingText(it->x,it->y-20,"+"+std::to_string(bounty)+"g","#f0d476");if(it->kind==UnitKind::ElderDragon&&!relicChoicePending_){offerRelics();showBanner("Elder Dragon slain! +250 Gold and a relic!",9);}else if(it->kind==UnitKind::DreadWarlord&&!relicChoicePending_){offerRelics();showBanner("Dread Warlord defeated! +90 Gold and a relic.",8);}}it=units_.erase(it);}
  for(auto it=buildings_.begin();it!=buildings_.end();){if(it->hp>0){++it;continue;}spawnBurst(it->x,it->y-12,it->faction==Faction::Player?"#b7b7ad":"#d86b6a",24);if(isHostileFaction(Faction::Player,it->faction)){const int bounty=it->kind==BuildingKind::Stronghold?150:it->kind==BuildingKind::DwarfHall?110:it->kind==BuildingKind::Crypt?75:it->kind==BuildingKind::EnemyHut?50:it->kind==BuildingKind::WildDen?30:25;resources_.gold+=bounty;sound_.playAscend();addFloatingText(it->x,it->y-34,"+"+std::to_string(bounty)+"g","#f0d476");if(it->kind==BuildingKind::EnemyHut||it->kind==BuildingKind::Stronghold||it->kind==BuildingKind::DwarfHall||it->kind==BuildingKind::Crypt){++campsRazed_;if(enemyBuildingsRemaining()>1&&!relicChoicePending_){offerRelics();showBanner(name(it->kind)+" razed! +"+std::to_string(bounty)+" Gold and a relic.");}}}else if(it->id==keepId_)defeated_=true;it=buildings_.erase(it);}
}

void Engine::updateVillagerSafety(Unit& u, double dt) {
  u.fleeTimer = std::max(0.0, u.fleeTimer - dt);
  const Unit* threat = nullptr;
  double nearest = FleeRadius;
  for (const auto& v : units_) if (isHostileFaction(Faction::Player, v.faction) && isMilitary(v.kind) && v.hp > 0) {
    const double d = dist(u.x, u.y, v.x, v.y);
    if (d < nearest) { nearest = d; threat = &v; }
  }
  if (!threat) return;
  if (u.fleeing()) { u.fleeTimer = FleeDuration; return; }  // Keep sheltering while the raider lingers.
  // Shelter beside the nearest Keep or Watchtower, whose arrows cover the
  // approach. One that is itself under threat only serves as a last resort.
  const Building* refuge = nullptr;
  double best = 1e30;
  for (const auto& b : buildings_) if (b.faction == Faction::Player && b.buildProgress >= 1 && (b.kind == BuildingKind::Keep || b.kind == BuildingKind::Watchtower)) {
    const double d = dist(u.x, u.y, b.x, b.y) + (dist(threat->x, threat->y, b.x, b.y) < FleeRadius ? 1e6 : 0);
    if (d < best) { best = d; refuge = &b; }
  }
  if (!refuge) return;
  // An interrupted builder returns to the site afterwards instead of leaving it half-raised.
  if (u.order == UnitOrder::Build) u.role = WorkerRole::Build;
  const double spread = ((u.id % 7) - 3) * 14.0;
  const auto [sx, sy] = nearestOpenPoint(refuge->x + spread, refuge->y + refuge->height * TileSize * .5 + 26);
  u.fleeTimer = FleeDuration;
  u.order = UnitOrder::Move; u.attackMove = false; u.targetId = -1;
  u.targetX = sx; u.targetY = sy;
  u.path.clear(); u.pathIndex = 0; u.pathRetry = 0; u.gatherTimer = 0;
  addFloatingText(u.x, u.y - 22, "!", "#ed6b69");
}

bool Engine::findPath(Unit&u,double x,double y){
  // Use a waypoint at every tile center. Off-grid samples can miss a one-cell
  // opening entirely, or join two walkable samples across a sheer edge.
  const int cols = width_, rows = height_;
  const size_t count = tiles_.size();
  navBlocked_.assign(count, 0);
  for(const auto&b:buildings_){
    const double hx = b.width * TileSize * .5 + 7, hy = b.height * TileSize * .5 + 7;
    const int x0 = std::max(0, int(std::ceil((b.x - hx) / TileSize - .5)));
    const int x1 = std::min(cols - 1, int(std::floor((b.x + hx) / TileSize - .5)));
    const int y0 = std::max(0, int(std::ceil((b.y - hy) / TileSize - .5)));
    const int y1 = std::min(rows - 1, int(std::floor((b.y + hy) / TileSize - .5)));
    for(int cy=y0;cy<=y1;++cy)for(int cx=x0;cx<=x1;++cx)
      navBlocked_[static_cast<size_t>(cy*cols+cx)]=1;
  }

  const auto blocked=[&](int cx,int cy){
    return !tile(cx, cy).passable(winter_) || navBlocked_[static_cast<size_t>(cy*cols+cx)] != 0;
  };
  const auto nearest=[&](int cx,int cy,int maxRadius){
    if(!blocked(cx,cy))return cy*cols+cx;
    for(int radius=1;radius<=maxRadius;++radius){
      int best=-1,bestDistance=std::numeric_limits<int>::max();
      for(int oy=-radius;oy<=radius;++oy)for(int ox=-radius;ox<=radius;++ox){
        if(std::max(std::abs(ox),std::abs(oy))!=radius||blocked(cx+ox,cy+oy))continue;
        if (tile(cx + ox, cy + oy).elevation != tile(cx, cy).elevation) continue;
        const int distance=ox*ox+oy*oy;
        if(distance<bestDistance){bestDistance=distance;best=(cy+oy)*cols+cx+ox;}
      }
      if(best>=0)return best;
    }
    return -1;
  };

  const int start=nearest(static_cast<int>(u.x/TileSize),static_cast<int>(u.y/TileSize),4);
  const int goal=nearest(static_cast<int>(x/TileSize),static_cast<int>(y/TileSize),10);
  u.path.clear();
  u.pathIndex = 0;
  u.pathGoalX = x;
  u.pathGoalY = y;
  if (start < 0 || goal < 0 || start == goal) return false;

  pathCost_.resize(count);std::fill(pathCost_.begin(),pathCost_.end(),1e30);
  pathParent_.resize(count);std::fill(pathParent_.begin(),pathParent_.end(),-1);
  pathClosed_.resize(count);std::fill(pathClosed_.begin(),pathClosed_.end(),0);
  pathOpen_.clear();
  if(pathOpen_.capacity()<count)pathOpen_.reserve(count);
  using Entry=std::pair<double,int>;
  constexpr int dxs[]={1,-1,0,0,1,1,-1,-1};
  constexpr int dys[]={0,0,1,-1,1,-1,1,-1};
  const auto heuristic=[&](int cx,int cy){
    const double ax=std::abs(goal%cols-cx),ay=std::abs(goal/cols-cy);
    return std::max(ax,ay)+(1.414-1)*std::min(ax,ay);
  };
  pathCost_[static_cast<size_t>(start)]=0;
  pathOpen_.push_back({heuristic(start%cols,start/cols),start});
  std::push_heap(pathOpen_.begin(),pathOpen_.end(),std::greater<Entry>{});
  while(!pathOpen_.empty()){
    std::pop_heap(pathOpen_.begin(),pathOpen_.end(),std::greater<Entry>{});
    const int current=pathOpen_.back().second;
    pathOpen_.pop_back();
    if(pathClosed_[static_cast<size_t>(current)])continue;
    if(current==goal)break;
    pathClosed_[static_cast<size_t>(current)]=1;
    const int cx=current%cols,cy=current/cols;
    for(int direction=0;direction<8;++direction){
      const int nx=cx+dxs[direction],ny=cy+dys[direction];
      if(blocked(nx,ny) || !canStep(cx,cy,nx,ny))continue;
      if(direction>=4&&(blocked(cx+dxs[direction],cy)||blocked(cx,cy+dys[direction])))continue;
      const int nextIndex=ny*cols+nx;
      const double nextCost=pathCost_[static_cast<size_t>(current)]+(direction<4?1.0:1.414);
      if(nextCost>=pathCost_[static_cast<size_t>(nextIndex)])continue;
      pathCost_[static_cast<size_t>(nextIndex)]=nextCost;
      pathParent_[static_cast<size_t>(nextIndex)]=current;
      pathOpen_.push_back({nextCost+heuristic(nx,ny),nextIndex});
      std::push_heap(pathOpen_.begin(),pathOpen_.end(),std::greater<Entry>{});
    }
  }

  if(pathParent_[static_cast<size_t>(goal)]<0)return false;
  pathReverse_.clear();
  for(int at=goal;at>=0;at=pathParent_[static_cast<size_t>(at)])pathReverse_.push_back(at);
  u.path.reserve(pathReverse_.size());
  for (auto it = pathReverse_.rbegin(); it != pathReverse_.rend(); ++it)
    u.path.emplace_back((*it % cols + .5) * TileSize, (*it / cols + .5) * TileSize);
  return true;
}

void Engine::move(Unit& u, double x, double y, double dt) {
  const auto advance = [&](double tx, double ty) {
    const double d = dist(u.x, u.y, tx, ty);
    if (d < .01) return true;
    const double step = std::min(u.speed * dt / d, 1.0);
    const double nx = u.x + (tx - u.x) * step, ny = u.y + (ty - u.y) * step;
    if (!unitSpace(nx, ny) || !canStep(int(u.x / TileSize), int(u.y / TileSize),
                                      int(nx / TileSize), int(ny / TileSize))) return false;
    u.x = nx;
    u.y = ny;
    return true;
  };
  if (dist(u.pathGoalX, u.pathGoalY, x, y) > TileSize ||
      tileAt(x, y).elevation != tileAt(u.pathGoalX, u.pathGoalY).elevation) {
    u.path.clear();
    u.pathRetry = 0;
  }
  // Follow the whole detour. A single clear step toward the goal is not a
  // shortcut: it can send the unit straight back to the same cliff every tick.
  if (u.pathIndex >= u.path.size()) {
    if (advance(x, y) || elapsed_ < u.pathRetry) return;
    if (!findPath(u, x, y)) {
      u.pathRetry = elapsed_ + .5;  // A sealed summit need not be searched every frame.
      return;
    }
  }
  const auto [tx, ty] = u.path[u.pathIndex];
  if (!advance(tx, ty)) u.path.clear();  // A new building blocked this route.
  else if (dist(u.x, u.y, tx, ty) < .01) ++u.pathIndex;
}

void Engine::spawnRaid(){
  ++wave_;raidTimer_=105;
  std::vector<const Building*> spawners;for(const auto&b:buildings_)if(b.faction==Faction::Enemy&&(b.kind==BuildingKind::Stronghold||b.kind==BuildingKind::EnemyHut))spawners.push_back(&b);
  if(spawners.empty())return;
  const Building&origin=*spawners[static_cast<size_t>(wave_)%spawners.size()];const auto keep=std::find_if(buildings_.begin(),buildings_.end(),[&](const Building&b){return b.faction==Faction::Player&&b.kind==BuildingKind::Keep;});const double destX=keep==buildings_.end()?width_*TileSize*.5:keep->x,destY=keep==buildings_.end()?height_*TileSize*.5:keep->y;
  const int raiders=2+wave_,brutes=wave_/2,archers=wave_>=2?(wave_+1)/2:0;const bool bossWave=wave_%5==0;const double below=origin.y+origin.height*TileSize*.5;
  std::mt19937 rng(seed_+wave_*97);std::uniform_real_distribution<double>random(0.0,1.0);
  auto addWaveUnits=[&](UnitKind kind,int count,double spread,double depth,double hpMultiplier=1.0){for(int i=0;i<count;++i){const double x=origin.x+(random(rng)-.5)*spread,y=below+depth+random(rng)*24;if(!addUnit(kind,Faction::Enemy,x,y,&origin))continue;auto&u=units_.back();u.hp*=hpMultiplier;u.maxHp*=hpMultiplier;u.order=UnitOrder::Move;u.attackMove=true;u.targetX=destX+(random(rng)-.5)*120;u.targetY=destY+90+(random(rng)-.5)*60;}};
  addWaveUnits(UnitKind::Raider,raiders,80,24);addWaveUnits(UnitKind::OrcBrute,brutes,70,36);addWaveUnits(UnitKind::ShadowArcher,archers,70,44);if(bossWave)addWaveUnits(UnitKind::DreadWarlord,1,10,54,1.6);
  sound_.playWaveHorn();showBanner(bossWave?"Judgement Boss Wave "+std::to_string(wave_)+": Malakor marches!":"Raider Wave "+std::to_string(wave_)+" approaches!",5.5);
}

void Engine::updateEvents(double dt) {
  if (merchantDepartTimer_ > 0) {
    merchantDepartTimer_ -= dt;
    if (merchantDepartTimer_ <= 0) {
      merchantDepartTimer_ = 0;
      if (merchantPresent_ && !defaultWorld_) {
        merchantPresent_ = false;
        units_.erase(std::remove_if(units_.begin(), units_.end(), [](const Unit& u) {
          return u.kind == UnitKind::WanderingMerchant;
        }), units_.end());
        showBanner("The Wandering Merchant has packed up and moved on.", 4.0);
      }
    }
  }
  bool climateUpdate = false;
  for (auto& st : eventStates_) {
    if (st.active) {
      st.remainingDuration -= dt;
      if (st.remainingDuration <= 0) {
        st.active = false;
        st.remainingDuration = 0;
        if (st.kind == EventKind::BloodMoon) {
          bloodMoonActive_ = false;
          showBanner("The Blood Moon fades behind the hills.", 4.0);
        } else if (st.kind == EventKind::Blizzard) {
          blizzardActive_ = false;
          climateUpdate = true;
          showBanner("The Blizzard subsides and visibility returns.", 4.0);
        }
      }
    } else if (st.nextTrigger > 0) {
      st.nextTrigger -= dt;
      if (st.nextTrigger <= 0) {
        triggerEvent(st.kind);
        const LevelActor* def = findActor(st.actorId);
        st.nextTrigger = (def && def->interval > 0) ? def->interval : 0.0;
      }
    }
  }
  if (climateUpdate) updateFog();
}

void Engine::updateActorsAI(double dt) {
  passiveTimer_ += dt;
  if (passiveTimer_ < 6.0) return;
  passiveTimer_ = 0.0;
  for (auto& actor : actors_) {
    if (actor.kind == ActorKind::NonHumanFaction) {
      int camps = 0;
      for (const auto& b : buildings_) if (b.actorId == actor.id && b.hp > 0) ++camps;
      actor.resources.food += camps * 4;
      actor.resources.stone += camps * 2;
      actor.resources.iron += camps;
    } else if (actor.kind == ActorKind::Player && actor.aiControlled) {
      actor.resources.wood += 8;
      actor.resources.food += 10;
      actor.resources.stone += 4;
      actor.resources.gold += 6;
      if (actor.resources.food >= 45 && actor.resources.wood >= 25) {
        const auto host = std::find_if(buildings_.begin(), buildings_.end(), [&](const Building& b) {
          return b.actorId == actor.id && b.faction == Faction::Rival && b.buildProgress >= 1;
        });
        if (host != buildings_.end()) {
          actor.resources.food -= 45;
          actor.resources.wood -= 25;
          addUnit(UnitKind::Spearman, Faction::Rival, host->x, host->y + host->height * TileSize * .5 + 26, &*host, actor.id);
        }
      }
    }
  }
}

double Engine::nextWeatherRandom(){std::uint32_t value=weatherSeed_;value^=value<<13;value^=value>>17;value^=value<<5;weatherSeed_=value;return static_cast<double>(weatherSeed_)/4294967296.0;}
void Engine::update(double dt){if(paused_||defeated_||won_)return;const double rawDt=std::max(0.0,dt);dt=std::min(rawDt,.05)*speed_;elapsed_+=dt;if(bannerTimer_>0){bannerTimer_-=rawDt;if(bannerTimer_<=0)banner_.clear();}bool climateChanged=false;seasonTimer_-=dt;if(seasonTimer_<=0){winter_=!winter_;seasonTimer_+=180;if(winter_&&weather_==Weather::Rain)weather_=Weather::Snow;if(!winter_&&weather_==Weather::Snow)weather_=Weather::Rain;for(auto&u:units_){u.path.clear();u.pathIndex=0;u.pathRetry=0;}climateChanged=true;showBanner(winter_?"Winter has arrived. Lakes and rivers freeze into walkable ice.":"Summer returns. The ice thaws and open water is impassable again.",6.0);if(!winter_){for(auto&u:units_)if(tile(static_cast<int>(u.x/TileSize),static_cast<int>(u.y/TileSize)).terrain==Terrain::Water){double best=1e30,bx=u.x,by=u.y;const int ux=static_cast<int>(u.x/TileSize),uy=static_cast<int>(u.y/TileSize);for(int radius=1;radius<=12&&best==1e30;++radius)for(int dy=-radius;dy<=radius;++dy)for(int dx=-radius;dx<=radius;++dx)if(std::max(std::abs(dx),std::abs(dy))==radius){const int tx=ux+dx,ty=uy+dy;if(tx<=0||ty<=0||tx>=width_-1||ty>=height_-1)continue;const double x=(tx+.5)*TileSize,y=(ty+.5)*TileSize;if(walkable(x,y)&&std::none_of(buildings_.begin(),buildings_.end(),[&](const Building&b){return std::abs(x-b.x)<b.width*TileSize*.46&&std::abs(y-b.y)<b.height*TileSize*.46;})){const double d=dist(u.x,u.y,x,y);if(d<best){best=d;bx=x;by=y;}}}if(best<1e30){u.x=bx;u.y=by;}u.path.clear();u.pathIndex=0;}}}weatherTimer_-=dt;if(weatherTimer_<=0){const Weather previous=weather_;const bool precipitation=nextWeatherRandom()<.34;weather_=precipitation?(winter_?Weather::Snow:Weather::Rain):Weather::Clear;weatherTimer_=precipitation?28+nextWeatherRandom()*32:75+nextWeatherRandom()*80;if(previous!=weather_){climateChanged=true;showBanner(weather_==Weather::Rain?"Rain moves across the realm. Unit and building vision is reduced.":weather_==Weather::Snow?"Snow begins to fall, muffling sight across the frontier.":"The sky clears and full vision is restored.",5.0);}}if(climateChanged){updateFog();fogTimer_=0;}
  updateEvents(dt);updateActorsAI(dt);
  if(wavesEnabled_){raidTimer_-=dt;if(raidTimer_<=0)spawnRaid();}const bool heroAlive=std::any_of(units_.begin(),units_.end(),[](const Unit&u){return u.faction==Faction::Player&&u.kind==UnitKind::Warden;});if(!heroAlive){if(heroReviveTimer_<=0)heroReviveTimer_=20;else{heroReviveTimer_-=dt;if(heroReviveTimer_<=0){heroReviveTimer_=0;auto keep=std::find_if(buildings_.begin(),buildings_.end(),[&](const Building&b){return b.id==keepId_;});if(keep!=buildings_.end()&&addUnit(UnitKind::Warden,Faction::Player,keep->x,keep->y+keep->height*TileSize*.5+30,&*keep)){showBanner("Radiant Warden has revived at the Keep!");}}}}updateBuildings(dt);updateUnits(dt);updateProjectiles(dt);updateEffects(dt);updateEconomy(dt);
  playerExtendedResources_.wood=resources_.wood;playerExtendedResources_.stone=resources_.stone;playerExtendedResources_.food=resources_.food;playerExtendedResources_.gold=resources_.gold;
  if(auto*p=findActor(1))p->resources=playerExtendedResources_;
  if(enemyBuildingsRemaining()==0&&!won_){defeated_=false;won_=true;sound_.playVictory();showBanner("The frontier is secure.",10);}if(std::none_of(buildings_.begin(),buildings_.end(),[&](const Building&b){return b.id==keepId_;})&&!won_)defeated_=true;fogTimer_+=rawDt;if(fogTimer_>=.12){fogTimer_=0;updateFog();}}

} // namespace radiant
