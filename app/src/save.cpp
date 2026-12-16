#include "radiant/engine.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>

namespace radiant {
namespace {
// The save layout is append-only: every field added after version 8 sits at
// the end, so a reader that stops early still loads an older campaign.
constexpr int kSaveVersion = 16;
constexpr int kOldestReadableSave = 8;
}  // namespace

bool Engine::save(const std::string& path) const {
  if (authored()) return false;  // Custom maps and playtests never replace a campaign.
  std::ofstream out(path, std::ios::trunc);
  if (!out) return false;
  out << "RADIANT_SAVE " << kSaveVersion << '\n' << width_ << ' ' << height_ << ' ' << 1 << ' ' << 1 << ' ' << seed_ << ' ' << weatherSeed_ << '\n';
  out << std::setprecision(12) << elapsed_ << ' ' << seasonTimer_ << ' ' << weatherTimer_ << ' ' << raidTimer_ << ' ' << passiveTimer_ << ' ' << heroReviveTimer_ << '\n';
  out << resources_.wood << ' ' << resources_.stone << ' ' << resources_.food << ' ' << resources_.gold << '\n';
  out << keepTier_ << ' ' << wave_ << ' ' << kills_ << ' ' << nextId_ << ' ' << speed_ << ' ' << static_cast<int>(winter_) << ' ' << static_cast<int>(weather_) << ' ' << static_cast<int>(stance_) << ' ' << static_cast<int>(paused_) << ' ' << static_cast<int>(defeated_) << ' ' << static_cast<int>(won_) << ' ' << campsRazed_ << ' ' << trainedSoldiers_ << ' ' << static_cast<int>(builtLumberCamp_) << '\n';
  out << tiles_.size(); for (const auto& t : tiles_) out << ' ' << static_cast<int>(t.seen); out << '\n';
  out << nodes_.size() << '\n'; for (const auto& n : nodes_) out << n.id << ' ' << static_cast<int>(n.kind) << ' ' << n.x << ' ' << n.y << ' ' << n.amount << ' ' << static_cast<int>(n.oak) << '\n';
  out << techs_.size(); for (auto t : techs_) out << ' ' << static_cast<int>(t); out << '\n';
  out << relics_.size(); for (auto r : relics_) out << ' ' << static_cast<int>(r); out << '\n';
  out << relicChoices_.size(); for (auto r : relicChoices_) out << ' ' << static_cast<int>(r); out << ' ' << static_cast<int>(relicChoicePending_) << '\n';
  out << buildings_.size() << '\n';
  for (const auto& b : buildings_) {
    out << b.id << ' ' << static_cast<int>(b.kind) << ' ' << static_cast<int>(b.faction) << ' ' << b.x << ' ' << b.y << ' ' << b.hp << ' ' << b.maxHp << ' ' << b.buildProgress << ' ' << b.timer << ' ' << b.attackTimer << ' ' << b.width << ' ' << b.height << ' ' << b.tier << ' ' << b.rallyX << ' ' << b.rallyY << ' ' << static_cast<int>(b.rallySet) << ' ' << b.queue.size();
    for (const auto& q : b.queue) out << ' ' << static_cast<int>(q.kind) << ' ' << q.remaining;
    out << '\n';
  }
  out << units_.size() << '\n';
  for (const auto& u : units_) out << u.id << ' ' << static_cast<int>(u.kind) << ' ' << static_cast<int>(u.faction) << ' ' << u.x << ' ' << u.y << ' ' << u.hp << ' ' << u.maxHp << ' ' << u.damage << ' ' << u.armor << ' ' << u.speed << ' ' << u.range << ' ' << u.targetX << ' ' << u.targetY << ' ' << u.targetId << ' ' << u.attackTimer << ' ' << u.gatherTimer << ' ' << u.abilityTimer << ' ' << u.carry << ' ' << static_cast<int>(u.carryKind) << ' ' << static_cast<int>(u.role) << ' ' << static_cast<int>(u.stance) << ' ' << static_cast<int>(u.order) << ' ' << static_cast<int>(u.ranged) << ' ' << static_cast<int>(u.attackMove) << ' ' << u.gatherX << ' ' << u.gatherY << ' ' << static_cast<int>(u.gatherTargetSet) << '\n';
  out << projectiles_.size() << '\n';
  for(const auto&p:projectiles_)out<<p.targetId<<' '<<p.sourceId<<' '<<static_cast<int>(p.faction)<<' '<<static_cast<int>(p.kind)<<' '<<p.x<<' '<<p.y<<' '<<p.targetX<<' '<<p.targetY<<' '<<p.speed<<' '<<p.damage<<' '<<p.splash<<' '<<p.heal<<'\n';
  // Version 15 appends guard posts and shelter timers.
  out << units_.size() << '\n';
  for (const auto& u : units_) out << u.id << ' ' << u.postX << ' ' << u.postY << ' ' << u.fleeTimer << '\n';
  // Version 16 appends game mode, clan, extended resources, active events, actors, and per-entity actor ids.
  out << static_cast<int>(gameMode_) << ' ' << static_cast<int>(pvpFormat_) << ' '
      << static_cast<int>(playerClan_) << ' '
      << playerExtendedResources_.iron << ' ' << playerExtendedResources_.copper << ' '
      << static_cast<int>(bloodMoonActive_) << ' ' << static_cast<int>(blizzardActive_) << ' '
      << static_cast<int>(merchantPresent_) << ' ' << merchantDepartTimer_ << '\n';
  out << actors_.size() << '\n';
  for (const auto& a : actors_) {
    std::string safeName = a.name.empty() ? "Actor" : a.name;
    std::replace(safeName.begin(), safeName.end(), ' ', '_');
    std::replace(safeName.begin(), safeName.end(), '\n', '_');
    out << a.id << ' ' << static_cast<int>(a.kind) << ' ' << static_cast<int>(a.human) << ' '
        << static_cast<int>(a.aiControlled) << ' ' << a.team << ' ' << static_cast<int>(a.clan) << ' '
        << static_cast<int>(a.race) << ' ' << a.primaryBuildingType << ' ' << a.primaryUnitType << ' '
        << static_cast<int>(a.eventKind) << ' ' << a.triggerTime << ' ' << a.duration << ' '
        << a.interval << ' ' << static_cast<int>(a.npcRole) << ' '
        << a.resources.wood << ' ' << a.resources.stone << ' ' << a.resources.food << ' '
        << a.resources.iron << ' ' << a.resources.copper << ' ' << a.resources.gold << ' '
        << a.spawnX << ' ' << a.spawnY << ' ' << safeName << '\n';
  }
  out << eventStates_.size() << '\n';
  for (const auto& st : eventStates_) {
    out << st.actorId << ' ' << static_cast<int>(st.kind) << ' ' << static_cast<int>(st.active) << ' '
        << st.triggeredCount << ' ' << st.nextTrigger << ' ' << st.remainingDuration << '\n';
  }
  out << buildings_.size() << '\n';
  for (const auto& b : buildings_) out << b.id << ' ' << b.actorId << '\n';
  out << units_.size() << '\n';
  for (const auto& u : units_) out << u.id << ' ' << u.actorId << '\n';
  return static_cast<bool>(out);
}

bool Engine::load(const std::string& path) {
  std::ifstream in(path);
  std::string magic; int version, w, h, realm, unlocked, winter, weather, stance, speed, paused, defeated, won, campsRazed, trainedSoldiers, builtLumberCamp;
  std::uint32_t seed, weatherSeed{};
  if (!(in >> magic >> version) || magic != "RADIANT_SAVE") return false;
  if (version < kOldestReadableSave || version > kSaveVersion) return false;
  if (!(in >> w >> h >> realm >> unlocked >> seed)) return false;
  if (version >= 9 && !(in >> weatherSeed)) return false;
  if (realm < 1 || realm > 3 || unlocked < realm || unlocked > 3) return false;
  if (w != width_ || h != height_) return false;  // A save belongs to one world size.
  seed_ = seed;
  restart();
  if (!(in >> elapsed_ >> seasonTimer_ >> weatherTimer_ >> raidTimer_ >> passiveTimer_ >> heroReviveTimer_)) return false;
  if (!(in >> resources_.wood >> resources_.stone >> resources_.food >> resources_.gold >> keepTier_ >> wave_ >> kills_ >> nextId_ >> speed >> winter >> weather >> stance >> paused >> defeated >> won >> campsRazed >> trainedSoldiers >> builtLumberCamp)) return false;
  speed_ = speed == 2 ? 2 : 1; winter_ = winter != 0; weather_ = static_cast<Weather>(std::clamp(weather, 0, 2)); stance_ = static_cast<ArmyStance>(std::clamp(stance, 0, 2)); paused_=paused!=0;defeated_=defeated!=0;won_=won!=0;campsRazed_=std::max(0,campsRazed);trainedSoldiers_=std::max(0,trainedSoldiers);builtLumberCamp_=builtLumberCamp!=0;weatherSeed_=version>=9?weatherSeed:(seed_^0xa53c9e17u);if(weatherSeed_==0)weatherSeed_=1;
  size_t count; if (!(in >> count) || count != tiles_.size()) return false;
  for (auto& t : tiles_) { int seen; if (!(in >> seen)) return false; t.seen = seen != 0; t.visible = false; }
  if (!(in >> count) || count > 20000) return false;
  nodes_.clear();
  for (size_t i=0;i<count;++i){int id=0,kind=0,amount=0,oak=0;double x=0,y=0;if(version>=14){if(!(in>>id>>kind>>x>>y>>amount)||(version>=13&&!(in>>oak)))return false;}else if(!(in>>kind>>x>>y>>amount)||(version>=13&&!(in>>oak)))return false;if(id<=0)id=nextId_++;else if(id>=nextId_)nextId_=id+1;nodes_.push_back({id,static_cast<NodeKind>(std::clamp(kind,0,3)),x,y,amount,oak!=0});}
  if (!(in >> count) || count > 16) return false;
  techs_.clear();
  for(size_t i=0;i<count;++i){int t;if(!(in>>t))return false;techs_.push_back(static_cast<Technology>(std::clamp(t,0,8)));}
  if (!(in >> count) || count > 16) return false;
  relics_.clear();
  for(size_t i=0;i<count;++i){int r;if(!(in>>r))return false;relics_.push_back(static_cast<Relic>(std::clamp(r,0,6)));}
  if (!(in >> count) || count > 3) return false;
  relicChoices_.clear();
  for(size_t i=0;i<count;++i){int r;if(!(in>>r))return false;relicChoices_.push_back(static_cast<Relic>(std::clamp(r,0,6)));}int pending;if(!(in>>pending))return false;relicChoicePending_=pending!=0;paused_=paused_||relicChoicePending_;
  if (!(in >> count) || count > 2000) return false;
  buildings_.clear();
  for(size_t i=0;i<count;++i){Building b;int kind,faction,rallySet=0;size_t q;if(!(in>>b.id>>kind>>faction>>b.x>>b.y>>b.hp>>b.maxHp>>b.buildProgress>>b.timer>>b.attackTimer>>b.width>>b.height>>b.tier))return false;if(version>=11){if(!(in>>b.rallyX>>b.rallyY>>rallySet))return false;b.rallySet=rallySet!=0;}else{b.rallyX=b.x;b.rallyY=b.y+b.height*TileSize*.5+34;}if(!(in>>q)||q>5)return false;b.kind=static_cast<BuildingKind>(std::clamp(kind,0,16));b.faction=static_cast<Faction>(std::clamp(faction,0,5));if(version<11&&b.kind==BuildingKind::Barracks&&std::abs(b.x-(homeX_+3.98*TileSize))<2&&std::abs(b.y-(homeY_+2.38*TileSize))<2){b.rallyX=homeX_+2.05*TileSize;b.rallyY=homeY_+2.1*TileSize;}for(size_t j=0;j<q;++j){int uk;double remaining;if(!(in>>uk>>remaining))return false;b.queue.push_back({static_cast<UnitKind>(std::clamp(uk,0,17)),remaining});}buildings_.push_back(b);if(b.kind==BuildingKind::Keep&&b.faction==Faction::Player){keepId_=b.id;homeX_=b.x;homeY_=b.y;}}
  if (!(in >> count) || count > 10000) return false;
  units_.clear();workerRoles_.fill(0);
  for(size_t i=0;i<count;++i){Unit u;int kind,faction,carryKind,role,st,order,ranged,attackMove;if(!(in>>u.id>>kind>>faction>>u.x>>u.y>>u.hp>>u.maxHp>>u.damage>>u.armor>>u.speed>>u.range>>u.targetX>>u.targetY>>u.targetId>>u.attackTimer>>u.gatherTimer>>u.abilityTimer>>u.carry>>carryKind>>role>>st>>order>>ranged>>attackMove))return false;if(version>=12){int set;if(!(in>>u.gatherX>>u.gatherY>>set))return false;u.gatherTargetSet=set!=0;}u.kind=static_cast<UnitKind>(std::clamp(kind,0,17));u.faction=static_cast<Faction>(std::clamp(faction,0,5));u.carryKind=static_cast<NodeKind>(std::clamp(carryKind,0,3));u.role=static_cast<WorkerRole>(std::clamp(role,0,5));u.stance=static_cast<ArmyStance>(std::clamp(st,0,2));u.order=static_cast<UnitOrder>(std::clamp(order,0,4));u.ranged=ranged!=0;u.attackMove=attackMove!=0;if(u.order==UnitOrder::Gather&&u.carry<=0){if(!u.gatherTargetSet){u.gatherX=u.targetX;u.gatherY=u.targetY;u.gatherTargetSet=true;}const Node*target=nullptr;double nearest=1e30;for(const auto&n:nodes_)if(n.amount>0){const double d=std::hypot(n.x-u.gatherX,n.y-u.gatherY);if(d<nearest){nearest=d;target=&n;}}if(target)u.carryKind=target->kind;}if(u.kind==UnitKind::Villager&&u.faction==Faction::Player)++workerRoles_[static_cast<size_t>(u.role)];units_.push_back(u);}
  if(!(in>>count)||count>20000)return false;
  projectiles_.clear();
  for(size_t i=0;i<count;++i){Projectile p;int faction,kind;if(!(in>>p.targetId>>p.sourceId>>faction>>kind>>p.x>>p.y>>p.targetX>>p.targetY>>p.speed>>p.damage>>p.splash)||(version>=10&&!(in>>p.heal)))return false;p.faction=static_cast<Faction>(std::clamp(faction,0,5));p.kind=static_cast<UnitKind>(std::clamp(kind,0,17));projectiles_.push_back(p);}
  // Older saves predate posts: every unit guards the spot it was standing on.
  for (auto& u : units_) { u.postX = u.x; u.postY = u.y; u.fleeTimer = 0; }
  if (version >= 15) {
    if (!(in >> count) || count != units_.size()) return false;
    for (auto& u : units_) { int id; if (!(in >> id >> u.postX >> u.postY >> u.fleeTimer) || id != u.id) return false; u.fleeTimer = std::max(0.0, u.fleeTimer); }
  }
  if (version >= 16) {
    int mode = 0, format = 0, clan = 0, blood = 0, blizz = 0, merch = 0;
    if (!(in >> mode >> format >> clan >> playerExtendedResources_.iron >> playerExtendedResources_.copper
             >> blood >> blizz >> merch >> merchantDepartTimer_)) return false;
    gameMode_ = static_cast<GameMode>(std::clamp(mode, 0, 1));
    pvpFormat_ = static_cast<PvPFormat>(std::clamp(format, 0, 3));
    playerClan_ = static_cast<Clan>(std::clamp(clan, 0, 3));
    bloodMoonActive_ = blood != 0;
    blizzardActive_ = blizz != 0;
    merchantPresent_ = merch != 0;
    if (!(in >> count) || count > 64) return false;
    actors_.clear();
    for (size_t i = 0; i < count; ++i) {
      LevelActor a;
      int kind = 0, human = 1, ai = 0, aClan = 0, race = 0, ev = 0, role = 0;
      std::string safeName;
      if (!(in >> a.id >> kind >> human >> ai >> a.team >> aClan >> race
               >> a.primaryBuildingType >> a.primaryUnitType >> ev
               >> a.triggerTime >> a.duration >> a.interval >> role
               >> a.resources.wood >> a.resources.stone >> a.resources.food
               >> a.resources.iron >> a.resources.copper >> a.resources.gold
               >> a.spawnX >> a.spawnY >> safeName)) return false;
      a.kind = static_cast<ActorKind>(std::clamp(kind, 0, 3));
      a.human = human != 0;
      a.aiControlled = ai != 0;
      a.clan = static_cast<Clan>(std::clamp(aClan, 0, 3));
      a.race = static_cast<NonHumanRace>(std::clamp(race, 0, 3));
      a.eventKind = static_cast<EventKind>(std::clamp(ev, 0, 4));
      a.npcRole = static_cast<NpcRole>(std::clamp(role, 0, 3));
      std::replace(safeName.begin(), safeName.end(), '_', ' ');
      a.name = std::move(safeName);
      actors_.push_back(std::move(a));
    }
    if (!(in >> count) || count > 64) return false;
    eventStates_.clear();
    for (size_t i = 0; i < count; ++i) {
      ActorEventState st;
      int ev = 0, act = 0;
      if (!(in >> st.actorId >> ev >> act >> st.triggeredCount >> st.nextTrigger >> st.remainingDuration)) return false;
      st.kind = static_cast<EventKind>(std::clamp(ev, 0, 4));
      st.active = act != 0;
      eventStates_.push_back(st);
    }
    if (!(in >> count) || count != buildings_.size()) return false;
    for (auto& b : buildings_) { int id = 0; if (!(in >> id >> b.actorId) || id != b.id) return false; }
    if (!(in >> count) || count != units_.size()) return false;
    for (auto& u : units_) { int id = 0; if (!(in >> id >> u.actorId) || id != u.id) return false; }
  }
  playerExtendedResources_.wood = resources_.wood;
  playerExtendedResources_.stone = resources_.stone;
  playerExtendedResources_.food = resources_.food;
  playerExtendedResources_.gold = resources_.gold;
  for(auto&u:units_){auto blocked=[&](double x,double y){if(!walkable(x,y))return true;for(const auto&b:buildings_)if(std::abs(x-b.x)<b.width*TileSize*.5+7&&std::abs(y-b.y)<b.height*TileSize*.5+7)return true;return false;};if(!blocked(u.x,u.y))continue;const int ux=static_cast<int>(u.x/TileSize),uy=static_cast<int>(u.y/TileSize);double best=1e30,bx=u.x,by=u.y;for(int radius=1;radius<=18&&best==1e30;++radius)for(int dy=-radius;dy<=radius;++dy)for(int dx=-radius;dx<=radius;++dx)if(std::max(std::abs(dx),std::abs(dy))==radius){const int tx=ux+dx,ty=uy+dy;if(tx<=0||ty<=0||tx>=width_-1||ty>=height_-1)continue;const double x=(tx+.5)*TileSize,y=(ty+.5)*TileSize;if(!blocked(x,y)){const double d=std::hypot(u.x-x,u.y-y);if(d<best){best=d;bx=x;by=y;}}}if(best<1e30){u.x=bx;u.y=by;u.path.clear();u.pathIndex=0;}}
  selectedBuildingId_=keepId_;
  updateFog();return true;
}
} // namespace radiant
