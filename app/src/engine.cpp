#include "radiant/engine.hpp"
#include "frontier_layout.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <numeric>
#include <queue>
#include <random>
#include <sstream>
#include <tuple>

namespace radiant {
namespace {
constexpr double Pi = 3.14159265358979323846;
struct UnitSpec { double hp, damage, armor, speed, range; bool ranged; Faction faction; BuildingKind host; double time; Resources cost; };
struct BuildingSpec { int width, height; double hp, time; Resources cost; int pop; };
struct RealmSpec { const char* name; Resources stock; int seed; double wave; int waveCount; int radius; };
const RealmSpec Realms[] = {
  {"Sunlit Meadowlands", {240,150,220,110}, 1042,105,4,36},
  {"Amber Crags", {260,180,230,130}, 2089,60,5,44},
  {"Obsidian Rift", {300,230,260,160}, 3317,54,6,52}
};
double dist(double ax,double ay,double bx,double by){return std::hypot(ax-bx,ay-by);}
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
bool isMilitary(UnitKind k){return k!=UnitKind::Villager;}
double attackCooldown(UnitKind k){switch(k){case UnitKind::Villager:return 1.1;case UnitKind::Warden:return .95;case UnitKind::Spearman:return 1.0;case UnitKind::Swordsman:return 1.05;case UnitKind::Archer:return 1.15;case UnitKind::Sunweaver:return 1.35;case UnitKind::PrismPaladin:return .9;case UnitKind::Raider:return 1.05;case UnitKind::OrcBrute:return 1.2;case UnitKind::ShadowArcher:return 1.3;case UnitKind::DreadWarlord:return 1.1;}return 1.0;}
}

Engine::Engine(int width,int height,std::uint32_t seed):width_(width),height_(height),realmSizedMaps_(width==0&&height==0),seed_(seed){if((width_==0)!=(height_==0)||width_<0||height_<0||(width_>0&&(width_<8||height_<8)))throw std::invalid_argument("dimensions must both be zero or at least 8x8");startRealm(1);}

void Engine::startRealm(int id){
  if(id<1||id>3||id>unlockedRealm_)return;
  realmId_=id;if(realmSizedMaps_)width_=height_=2*Realms[id-1].radius;
  realmName_=Realms[id-1].name;seed_=static_cast<std::uint32_t>(Realms[id-1].seed);weatherSeed_=seed_^0xa53c9e17u;if(weatherSeed_==0)weatherSeed_=1;
  resources_=Realms[id-1].stock;nextId_=1;keepId_=-1;selectedBuildingId_=-1;selectedNodeIndex_=-1;keepTier_=1;elapsed_=0;seasonTimer_=180;weatherTimer_=48+nextWeatherRandom()*30;raidTimer_=Realms[id-1].wave;fogTimer_=0;
  passiveTimer_=0;wave_=0;kills_=0;campsRazed_=0;trainedSoldiers_=0;builtLumberCamp_=false;heroReviveTimer_=0;stance_=ArmyStance::Defend;weather_=Weather::Clear;speed_=1;winter_=paused_=defeated_=won_=false;
  techs_.clear();relics_.clear();relicChoices_.clear();relicChoicePending_=false;workerRoles_.fill(0);banner_.clear();bannerTimer_=0;
  if(id>=2){techs_.push_back(Technology::Archery);techs_.push_back(Technology::WatchtowerBlueprint);}
  if(id>=3)techs_.push_back(Technology::BlacksmithBlueprint);
  buildings_.clear();units_.clear();nodes_.clear();projectiles_.clear();particles_.clear();floatingTexts_.clear();groundEffects_.clear();effectSequence_=0;navTerrain_.clear();navTerrainDirty_=true;
  if(realmSizedMaps_){const double r=Realms[id-1].radius;const double rawX=r*(1-.42/std::sqrt(2.0)),rawY=r*(1+.42/std::sqrt(2.0));homeX_=(std::round(rawX-1.5)+1.5)*TileSize;homeY_=(std::round(rawY-1.5)+1.5)*TileSize;}
  else{homeX_=width_*TileSize/2.0;homeY_=height_*TileSize/2.0;}
  generateWorld();
  const double cx=homeX_,cy=homeY_;
  addBuilding(BuildingKind::Keep,Faction::Player,cx,cy);keepId_=buildings_.back().id;selectedBuildingId_=keepId_;
  if(id==1){
    addBuilding(BuildingKind::Cottage,Faction::Player,cx-4.25*TileSize,cy-.85*TileSize);
    addBuilding(BuildingKind::Cottage,Faction::Player,cx-4.85*TileSize,cy+2.13*TileSize);
    addBuilding(BuildingKind::Windmill,Faction::Player,cx+4.65*TileSize,cy-.70*TileSize);
    addBuilding(BuildingKind::Barracks,Faction::Player,cx+3.98*TileSize,cy+2.38*TileSize);buildings_.back().rallyX=cx+2.05*TileSize;buildings_.back().rallyY=cy+2.1*TileSize;
  }else addBuilding(BuildingKind::Cottage,Faction::Player,cx-3.5*TileSize,cy+.5*TileSize);
  if(realmSizedMaps_){
    const double radius=Realms[id-1].radius;
    auto polar=[&](double fraction,double degrees){const double a=degrees*Pi/180.0;return std::pair<double,double>{radius+fraction*radius*std::cos(a),radius+fraction*radius*std::sin(a)};};
    const auto strongRaw=polar(.66,-45.0);const int sx=static_cast<int>(std::round(strongRaw.first-1.5)),sy=static_cast<int>(std::round(strongRaw.second-1.5));
    const double strongX=(sx+1.5)*TileSize,strongY=(sy+1.5)*TileSize;
    addBuilding(BuildingKind::Stronghold,Faction::Enemy,strongX,strongY);
    addBuilding(BuildingKind::EnemyHut,Faction::Enemy,(sx-5)*TileSize,(sy+5)*TileSize);
    addBuilding(BuildingKind::EnemyTower,Faction::Enemy,(sx-2)*TileSize,(sy+5)*TileSize);
    if(id>=2)addBuilding(BuildingKind::EnemyTower,Faction::Enemy,(sx+2)*TileSize,(sy+6)*TileSize);
    const std::vector<std::pair<double,double>> camps=id==1?std::vector<std::pair<double,double>>{{.38,-100}}:id==2?std::vector<std::pair<double,double>>{{.42,-105},{.50,20},{.72,75}}:std::vector<std::pair<double,double>>{{.38,-110},{.50,15},{.56,70},{.74,105},{.30,-15}};
    for(const auto&camp:camps){const auto p=polar(camp.first,camp.second);addBuilding(BuildingKind::EnemyHut,Faction::Enemy,p.first*TileSize,p.second*TileSize);if(id>=2)addBuilding(BuildingKind::EnemyTower,Faction::Enemy,(p.first+2.6)*TileSize,(p.second+.8)*TileSize);}
  }else{
    const double enemyFrontier=std::min(width_,height_)*TileSize*.74,north=enemyFrontier*.60,east=enemyFrontier*.80;
    addBuilding(BuildingKind::Stronghold,Faction::Enemy,cx+east,cy-north);
    addBuilding(id==2?BuildingKind::EnemyHut:BuildingKind::EnemyTower,Faction::Enemy,cx-east*.83,cy-north*.58);
    if(id>=2)addBuilding(BuildingKind::EnemyHut,Faction::Enemy,cx+east*.18,cy-north*1.1);
    if(id==3)addBuilding(BuildingKind::EnemyTower,Faction::Enemy,cx-east*.38,cy-north*.88);
  }
  const WorkerRole roles[]={WorkerRole::Wood,WorkerRole::Wood,WorkerRole::Food,WorkerRole::Stone};
  const double posts[][2]={{-6.18,-.40},{-7.30,1.30},{6.52,.56},{-1.52,-3.13}};
  for(int i=0;i<4;++i){const double px=id==1?posts[i][0]:-.92+i*.64,py=id==1?posts[i][1]:1.84;addUnit(UnitKind::Villager,Faction::Player,cx+px*TileSize,cy+py*TileSize);units_.back().role=roles[i];workerRoles_[index(roles[i])]++;}
  addUnit(UnitKind::Warden,Faction::Player,cx+10,cy+108);
  addUnit(UnitKind::Spearman,Faction::Player,cx-70,cy+100);
  addUnit(UnitKind::Spearman,Faction::Player,cx+108,cy+67);
  for(const auto& b:buildings_)if(b.faction==Faction::Enemy){
    const double below=b.y+b.height*TileSize*.5;
    if(b.kind==BuildingKind::Stronghold){addUnit(UnitKind::OrcBrute,Faction::Enemy,b.x-45,below+22);addUnit(UnitKind::OrcBrute,Faction::Enemy,b.x+45,below+22);addUnit(UnitKind::ShadowArcher,Faction::Enemy,b.x,below+36);}
    else if(b.kind==BuildingKind::EnemyHut){addUnit(UnitKind::Raider,Faction::Enemy,b.x-25,below+20);addUnit(UnitKind::Raider,Faction::Enemy,b.x+25,below+20);}
  }
  updateFog();
}
void Engine::restart(){startRealm(realmId_);}

namespace {
// The ground a realm is mostly made of. Realm 1 is a green meadow, realm 2 the
// amber crags, realm 3 the corrupted rift.
Terrain realmBaseGround(int realmId){return realmId==2?Terrain::Sand:realmId==3?Terrain::Corrupted:Terrain::Meadow;}
}  // namespace

void Engine::generateWorld(){
  tiles_.assign(static_cast<size_t>(width_*height_),{});std::mt19937 rng(seed_);std::uniform_real_distribution<double> r(0,1);
  const double cx=width_/2.0,cy=height_/2.0,radius=std::min(width_,height_)*.5;
  for(int y=0;y<height_;++y)for(int x=0;x<width_;++x){
    Tile& t=tiles_[static_cast<size_t>(y*width_+x)];const double dx=x+.5-cx,dy=y+.5-cy,d=std::hypot(dx,dy);
    const double nearest=std::hypot(std::max(std::abs(dx)-.5,0.0),std::max(std::abs(dy)-.5,0.0));
    const double river=std::abs(x-(width_*.57+std::sin(y*.30)*2.2));
    if(nearest>=radius)t.terrain=Terrain::Void;
    else if(d>radius-1.5)t.terrain=Terrain::Cliff;
    else if(river<.62&&std::abs(y-cy)>3)t.terrain=Terrain::Water;
    else t.terrain=realmBaseGround(realmId_);
  }
  // Biome regions. The realm's own ground is the base fill (see realmBase), and
  // a handful of blobby regions then claim large areas for the realm's
  // secondary family: meadow cut by grass, amber dunes with meadow oases, and
  // corrupted soil broken up by surviving green. Region-sized patches read as
  // landscape; per-tile rolls only ever read as noise.
  {
    const int regionCount=static_cast<int>(std::round(radius*1.15));
    for(int i=0;i<regionCount;++i){
      const double fraction=.10+r(rng)*.82,angle=r(rng)*2*Pi;
      const double px=cx+fraction*radius*std::cos(angle),py=cy+fraction*radius*std::sin(angle);
      const double blobRadius=(1.4+r(rng)*3.2)*(radius/26.0)+1.0;
      // The keep clearing keeps its own ground so the opening build reads cleanly.
      if(dist(px*TileSize,py*TileSize,homeX_,homeY_)<5*TileSize)continue;
      // Secondary family per realm: meadow cut by darker grass, sand dunes with
      // green oases, corrupted soil with surviving meadow.
      const Terrain biome=realmId_==3?Terrain::Meadow:realmId_==2?Terrain::Meadow:Terrain::Grass;
      const double biomeShare=realmId_==1?.55:realmId_==2?.72:.45;
      const int minX=std::max(0,static_cast<int>(px-blobRadius)),maxX=std::min(width_-1,static_cast<int>(px+blobRadius));
      const int minY=std::max(0,static_cast<int>(py-blobRadius)),maxY=std::min(height_-1,static_cast<int>(py+blobRadius));
      for(int ty=minY;ty<=maxY;++ty)for(int tx=minX;tx<=maxX;++tx){
        const double nx=tx+.5-px,ny=ty+.5-py,wobble=std::sin((tx*1.7+ty*2.3)+i)*.9;
        if(std::hypot(nx,ny)>blobRadius+wobble)continue;
        Terrain&t=tiles_[static_cast<size_t>(ty*width_+tx)].terrain;
        if(t!=realmBaseGround(realmId_))continue;
        if(rng()<biomeShare)t=biome;
      }
    }
  }
  // Small, climbable raised mesas: a plateau with a single ramp opening on the north side.
  for(int cyi=5;cyi<height_-5;cyi+=11)for(int cxi=7;cxi<width_-7;cxi+=13){
    const double mesaDistance=std::hypot(cxi-cx,cyi-cy);if(mesaDistance<10||mesaDistance>std::min(width_,height_)*.43)continue;
    const double homeTx=homeX_/TileSize,homeTy=homeY_/TileSize;
    if(realmId_==1&&std::abs(cxi-homeTx)<=17&&cyi-homeTy>=-12&&cyi-homeTy<=12)continue;
    const int hx=2+(seed_+cxi)%2,hy=2+(seed_+cyi)%2;
    for(int oy=-hy;oy<=hy;++oy)for(int ox=-hx;ox<=hx;++ox){int tx=cxi+ox,ty=cyi+oy;if(tx<1||ty<1||tx>=width_-1||ty>=height_-1)continue;
      const bool rim=std::abs(ox)==hx||std::abs(oy)==hy;
      tiles_[static_cast<size_t>(ty*width_+tx)].terrain=rim?Terrain::Cliff:Terrain::Hill;
    }
    tiles_[static_cast<size_t>((cyi-hy)*width_+cxi)].terrain=Terrain::Ramp;
  }
  // Long diagonal river with authored cobble fords, plus biome ponds (matching campaign traversal lanes).
  for(int y=0;y<height_;++y)for(int x=0;x<width_;++x){auto&t=tiles_[static_cast<size_t>(y*width_+x)].terrain;if(t==Terrain::Cliff||t==Terrain::Void)continue;const double dx=x+.5-cx,dy=y+.5-cy,along=(dx+dy)/std::sqrt(2.0),cross=(dy-dx)/std::sqrt(2.0),wobble=std::sin(along*.14+seed_*.01)*radius*.07,d=std::abs(cross+wobble);const bool ford=(along>=-.12*radius&&along<=.12*radius)||(along>=-.58*radius&&along<=-.42*radius)||(along>=.42*radius&&along<=.58*radius);if(ford&&d<2.4)t=Terrain::Cobble;else if(d<1.35)t=Terrain::Water;else if(d<2.5&&(t==Terrain::Grass||t==Terrain::Meadow))t=Terrain::Sand;}
  const int pondCount=static_cast<int>(std::round(radius/7.0));
  for(int i=0;i<pondCount;++i){const double fraction=.22+r(rng)*.62,angle=r(rng)*2*Pi,px=cx+fraction*radius*std::cos(angle),py=cy+fraction*radius*std::sin(angle),pondRadius=2+r(rng)*2;if(dist(px*TileSize,py*TileSize,homeX_,homeY_)<15*TileSize)continue;const double sx=radius+radius*.66*std::cos(-Pi/4),sy=radius+radius*.66*std::sin(-Pi/4);if(dist(px,py,sx,sy)<15)continue;for(int ty=std::max(0,static_cast<int>(py-pondRadius-1));ty<=std::min(height_-1,static_cast<int>(py+pondRadius+1));++ty)for(int tx=std::max(0,static_cast<int>(px-pondRadius-1));tx<=std::min(width_-1,static_cast<int>(px+pondRadius+1));++tx){auto&t=tiles_[static_cast<size_t>(ty*width_+tx)].terrain;if(t==Terrain::Cliff||t==Terrain::Void)continue;const double d=std::hypot(tx+.5-px,ty+.5-py);if(d<pondRadius)t=Terrain::Water;else if(d<pondRadius+1.3&&(t==Terrain::Grass||t==Terrain::Meadow))t=Terrain::Sand;}}
  // Keep clearing, the Azure Ford river strokes, roads/plaza, and raised opening mesas.
  for(int y=0;y<height_;++y)for(int x=0;x<width_;++x){
    const double wx=(x+.5)*TileSize,wy=(y+.5)*TileSize,dd=dist(wx,wy,homeX_,homeY_);
    auto& t=tiles_[static_cast<size_t>(y*width_+x)];
    if(dd<170&&t.terrain!=Terrain::Cliff&&t.terrain!=Terrain::Void)t.terrain=(x+y)%5==0?Terrain::Meadow:Terrain::Grass;
    if(realmId_!=1)continue;
    const double rx=x+.5-homeX_/TileSize,ry=y+.5-homeY_/TileSize;
    if(std::abs(rx)>17.9||ry< -9.9||ry>10.9||t.terrain==Terrain::Cliff||t.terrain==Terrain::Void)continue;
    const double river=frontier::riverDistance(rx,ry);
    if(frontier::bridge(rx,ry))t.terrain=Terrain::Cobble;
    else if(river<.04)t.terrain=Terrain::Water;
    else if(river<.37)t.terrain=Terrain::Sand;
    else if(frontier::plazaDistance(rx,ry)<.06)t.terrain=Terrain::Cobble;
    else if(frontier::roadDistance(rx,ry)<.3)t.terrain=Terrain::Dirt;
    else t.terrain=std::sin(rx*.62+ry*.23)+std::cos(ry*.71)>.57?Terrain::Meadow:Terrain::Grass;
  }
  if(realmId_==1){
    const int terraceColumns[3][9][2]={{{-8,-8},{-7,-9},{-6,-8},{0,0},{0,0},{0,0},{0,0},{0,0},{0,0}},{{-4,-8},{-3,-9},{-2,-10},{-1,-10},{0,-10},{1,-9},{2,-8},{0,0},{0,0}},{{5,-8},{6,-9},{7,-10},{8,-10},{9,-10},{10,-9},{11,-9},{12,-8},{13,-8}}};
    const int columnCounts[3]={3,7,9};const int originX=static_cast<int>(std::round(homeX_/TileSize-.5)),originY=static_cast<int>(std::round(homeY_/TileSize-.5));
    auto openGround=[&](int rx,int ry){const int tx=originX+rx,ty=originY+ry;if(tx<0||ty<0||tx>=width_||ty>=height_)return false;const auto t=tiles_[static_cast<size_t>(ty*width_+tx)].terrain;return t==Terrain::Grass||t==Terrain::Meadow||t==Terrain::Dirt;};
    for(int site=0;site<3;++site){for(int c=0;c<columnCounts[site];++c){const int rx=terraceColumns[site][c][0],top=terraceColumns[site][c][1];for(int ry=top;ry<=-7;++ry)if(openGround(rx,ry))tiles_[static_cast<size_t>((originY+ry)*width_+originX+rx)].terrain=Terrain::Hill;for(int ry:{-6,-5})if(openGround(rx,ry))tiles_[static_cast<size_t>((originY+ry)*width_+originX+rx)].terrain=Terrain::Cliff;}}
    const int ramps[][2]={{-6,-8},{-6,-7},{-4,-8},{-4,-7},{5,-8},{5,-7}};for(const auto&ramp:ramps){const int rx=ramp[0],ry=ramp[1],tx=originX+rx,ty=originY+ry;if(tx>=0&&ty>=0&&tx<width_&&ty<height_){auto&t=tiles_[static_cast<size_t>(ty*width_+tx)].terrain;if(t==Terrain::Hill||t==Terrain::Grass||t==Terrain::Meadow||t==Terrain::Dirt)t=Terrain::Ramp;}}
  }
  std::vector<std::tuple<double,double,double>> enemySites;
  if(realmSizedMaps_){const double worldR=std::min(width_,height_)*.5;auto polar=[&](double fraction,double degrees){const double a=degrees*Pi/180.0;return std::pair<double,double>{worldR+fraction*worldR*std::cos(a),worldR+fraction*worldR*std::sin(a)};};const auto strong=polar(.66,-45);enemySites.emplace_back(strong.first,strong.second,6.5);const std::vector<std::pair<double,double>> camps=realmId_==1?std::vector<std::pair<double,double>>{{.38,-100}}:realmId_==2?std::vector<std::pair<double,double>>{{.42,-105},{.50,20},{.72,75}}:std::vector<std::pair<double,double>>{{.38,-110},{.50,15},{.56,70},{.74,105},{.30,-15}};for(const auto&c:camps){const auto p=polar(c.first,c.second);enemySites.emplace_back(p.first,p.second,3.8);}}
  for(const auto&site:enemySites){const double sx=std::get<0>(site),sy=std::get<1>(site),radius=std::get<2>(site);for(int ty=std::max(0,static_cast<int>(sy-radius));ty<=std::min(height_-1,static_cast<int>(sy+radius));++ty)for(int tx=std::max(0,static_cast<int>(sx-radius));tx<=std::min(width_-1,static_cast<int>(sx+radius));++tx){if(std::hypot(tx+.5-sx,ty+.5-sy)>radius)continue;auto&t=tiles_[static_cast<size_t>(ty*width_+tx)].terrain;if(t!=Terrain::Cliff&&t!=Terrain::Void)t=Terrain::Corrupted;}}
  for(int y=0;y<height_;++y)for(int x=0;x<width_;++x){
    const double wx=(x+.5)*TileSize,wy=(y+.5)*TileSize,dd=dist(wx,wy,width_*TileSize/2.0,height_*TileSize/2.0);
    auto& tile=tiles_[static_cast<size_t>(y*width_+x)];
    if(realmSizedMaps_||dd<205||dist(wx,wy,homeX_,homeY_)<9*TileSize||dd>std::min(width_,height_)*TileSize*.46||tile.terrain==Terrain::Water||tile.terrain==Terrain::Hill||tile.terrain==Terrain::Cliff||tile.terrain==Terrain::Void||std::any_of(enemySites.begin(),enemySites.end(),[&](const auto&s){return std::hypot(x+.5-std::get<0>(s),y+.5-std::get<1>(s))<std::get<2>(s)+1.0;}))continue;
    const double roll=r(rng);const double goldBonus=realmId_==2?.08:realmId_==3?.02:0;
    if(roll<.22)nodes_.push_back({nextId_++,NodeKind::Tree,wx,wy,5+static_cast<int>(r(rng)*7),r(rng)<.35});
    else if(roll<.265)nodes_.push_back({nextId_++,NodeKind::Stone,wx,wy,5+static_cast<int>(r(rng)*8)});
    else if(roll<.30)nodes_.push_back({nextId_++,NodeKind::Berry,wx,wy,7+static_cast<int>(r(rng)*7)});
    else if(roll<.315+goldBonus)nodes_.push_back({nextId_++,NodeKind::Gold,wx,wy,4+static_cast<int>(r(rng)*6)});
  }
  if(realmId_==1){const int ox=static_cast<int>(std::round(homeX_/TileSize-.5)),oy=static_cast<int>(std::round(homeY_/TileSize-.5));const int deposits[][3]={{-7,-8,3},{-1,-8,2},{0,-9,3},{8,-8,3},{10,-8,2},{6,-8,3}};for(const auto&d:deposits){const int tx=ox+d[0],ty=oy+d[1];if(tx>=0&&ty>=0&&tx<width_&&ty<height_&&tiles_[static_cast<size_t>(ty*width_+tx)].terrain==Terrain::Hill)nodes_.push_back({nextId_++,d[2]==3?NodeKind::Gold:NodeKind::Stone,(tx+.5)*TileSize,(ty+.5)*TileSize,d[2]==3?270:250});}}
  if(realmSizedMaps_){
    std::vector<unsigned char> occupied(static_cast<size_t>(width_*height_),0);
    for(const auto&n:nodes_){const int tx=static_cast<int>(n.x/TileSize),ty=static_cast<int>(n.y/TileSize);if(tx>=0&&ty>=0&&tx<width_&&ty<height_)occupied[static_cast<size_t>(ty*width_+tx)]=1;}
    auto addResource=[&](NodeKind kind,int tx,int ty,int amount,bool oak=false){if(tx<0||ty<0||tx>=width_||ty>=height_)return;const size_t at=static_cast<size_t>(ty*width_+tx);if(occupied[at])return;const auto terrain=tiles_[at].terrain;if(terrain==Terrain::Water||terrain==Terrain::Cliff||terrain==Terrain::Void||terrain==Terrain::Dirt||terrain==Terrain::Cobble||terrain==Terrain::Corrupted||terrain==Terrain::Ramp)return;occupied[at]=1;nodes_.push_back({nextId_++,kind,(tx+.5)*TileSize+(r(rng)-.5)*8,(ty+.5)*TileSize+(r(rng)-.5)*8,amount,oak});};
    auto localNode=[&](NodeKind kind,double dx,double dy,int amount,bool oak=false){addResource(kind,static_cast<int>(std::floor(homeX_/TileSize+dx)),static_cast<int>(std::floor(homeY_/TileSize+dy)),amount,oak);};
    const int keepTileX=static_cast<int>(std::round(homeX_/TileSize-1.5)),keepTileY=static_cast<int>(std::round(homeY_/TileSize-1.5));
    if(realmId_==1){
      for(const auto& p:std::vector<std::pair<double,double>>{{-6,-1},{-7,1},{-1.5,3.25},{7.6,2.4},{8.9,1.44},{10.2,-.27}})localNode(NodeKind::Berry,p.first,p.second,150);
      for(const auto& p:std::vector<std::pair<double,double>>{{-1,-3.55},{-2,-3.78},{-.2,-3.82},{10.3,-3.6},{11.6,-4.04},{-12.3,-4.45}})localNode(NodeKind::Stone,p.first,p.second,215);
      for(const auto& p:std::vector<std::pair<double,double>>{{8.4,-3.9},{7.2,-3.72},{9.7,-4.05}})localNode(NodeKind::Gold,p.first,p.second,235);
      for(const auto& p:std::vector<std::pair<double,double>>{{-6.5,-1.9},{5.28,-3.06},{2.24,-3.38},{-6.98,2.15},{9.24,.4}})localNode(NodeKind::Tree,p.first,p.second,165,true);
    }else{
      for(const auto& p:std::vector<std::pair<int,int>>{{-5,-2},{-6,-1},{-5,0},{-6,1},{-4,-4},{-5,-5},{-3,-5},{7,3},{8,3},{8,2}})addResource(NodeKind::Tree,keepTileX+p.first,keepTileY+p.second,180,r(rng)<.5);
      for(const auto& p:std::vector<std::pair<int,int>>{{-3,5},{-2,5},{-1,6},{4,5},{5,5}})addResource(NodeKind::Berry,keepTileX+p.first,keepTileY+p.second,160);
      for(const auto& p:std::vector<std::pair<int,int>>{{-4,-7},{-3,-7},{-2,-8},{7,-2},{8,-2}})addResource(NodeKind::Stone,keepTileX+p.first,keepTileY+p.second,220);
      for(const auto& p:std::vector<std::pair<int,int>>{{7,-5},{8,-5},{9,-4}})addResource(NodeKind::Gold,keepTileX+p.first,keepTileY+p.second,240);
    }
    auto addCluster=[&](double cxTile,double cyTile,NodeKind kind,int count,double spread=1.0){for(int i=0;i<count;++i){const int ox=static_cast<int>(std::round((r(rng)+r(rng)-1)*3.4*spread)),oy=static_cast<int>(std::round((r(rng)+r(rng)-1)*2.8*spread));const bool oak=kind==NodeKind::Tree&&r(rng)<.35;const int amount=kind==NodeKind::Tree?190:kind==NodeKind::Stone?250:kind==NodeKind::Gold?270:175;addResource(kind,static_cast<int>(std::round(cxTile))+ox,static_cast<int>(std::round(cyTile))+oy,amount,oak);}};
    const double worldR=std::min(width_,height_)*.5;
    const int clusterCount=static_cast<int>(std::round(worldR*1.15));
    for(int i=0;i<clusterCount;++i){const double fraction=.1+r(rng)*.82,angle=r(rng)*2*Pi,cxTile=worldR+fraction*worldR*std::cos(angle),cyTile=worldR+fraction*worldR*std::sin(angle);if(dist(cxTile,cyTile,homeX_/TileSize,homeY_/TileSize)<7||std::any_of(enemySites.begin(),enemySites.end(),[&](const auto&s){return std::hypot(cxTile-std::get<0>(s),cyTile-std::get<1>(s))<8;}))continue;if(realmId_==1&&std::abs(cxTile-homeX_/TileSize)<17&&std::abs(cyTile-homeY_/TileSize)<9.5)continue;const double roll=r(rng);if(roll<.46)addCluster(cxTile,cyTile,NodeKind::Tree,7+static_cast<int>(r(rng)*7));else if(roll<.64)addCluster(cxTile,cyTile,NodeKind::Stone,4+static_cast<int>(r(rng)*3));else if(roll<.80)addCluster(cxTile,cyTile,NodeKind::Gold,3+static_cast<int>(r(rng)*3));else addCluster(cxTile,cyTile,NodeKind::Berry,3+static_cast<int>(r(rng)*3));}
    for(size_t i=1;i<enemySites.size();++i){const double cxTile=std::get<0>(enemySites[i]),cyTile=std::get<1>(enemySites[i]);addCluster(cxTile+7.5,cyTile+1,NodeKind::Gold,4);addCluster(cxTile-7.5,cyTile-1,NodeKind::Stone,4);}
    if(realmId_==1){const std::array<std::array<double,4>,13> groves{{{{-14.9,-4.6,4.4,5.3}},{{-14.1,2.3,2.9,4.0}},{{-7.05,-3.55,2.15,2.6}},{{-4.45,-7.02,4.9,2.3}},{{1.1,-7.65,3.3,2.25}},{{7.25,-7.21,3.15,2.3}},{{12.66,-5.7,4.7,3.4}},{{13.05,-.77,2.4,1.66}},{{10.52,-2.16,2.22,1.8}},{{-8.5,7.64,5.8,2.3}},{{-1.35,8.5,4.5,1.9}},{{10.3,7,3.65,2.65}},{{15.2,5.91,3.55,2.5}}}};for(const auto&g:groves)for(int y=static_cast<int>(std::ceil(g[1]-g[3]));y<=g[1]+g[3];++y)for(int x=static_cast<int>(std::ceil(g[0]-g[2]));x<=g[0]+g[2];++x){const double edge=std::hypot((x-g[0])/g[2],(y-g[1])/g[3]);if(edge<=1.08&&r(rng)>=edge*.51+.05)addResource(NodeKind::Tree,keepTileX+static_cast<int>(std::floor(homeX_/TileSize-keepTileX))+x,keepTileY+static_cast<int>(std::floor(homeY_/TileSize-keepTileY))+y,175,r(rng)>=.42);}}
    for(int y=1;y<height_-1;++y)for(int x=1;x<width_-1;++x)if(tiles_[static_cast<size_t>(y*width_+x)].terrain==Terrain::Hill&&tiles_[static_cast<size_t>(y*width_+x-1)].terrain==Terrain::Hill&&tiles_[static_cast<size_t>(y*width_+x+1)].terrain==Terrain::Hill&&tiles_[static_cast<size_t>((y-1)*width_+x)].terrain==Terrain::Hill&&tiles_[static_cast<size_t>((y+1)*width_+x)].terrain==Terrain::Hill&&(x*31+y*17+static_cast<int>(seed_))%5==0)addResource((x+y)%2?NodeKind::Gold:NodeKind::Stone,x,y,(x+y)%2?270:250);
  }
}

const Tile& Engine::tile(int x,int y)const{static const Tile out{Terrain::Void,false,false};if(x<0||y<0||x>=width_||y>=height_)return out;return tiles_[static_cast<size_t>(y*width_+x)];}
void Engine::addBuilding(BuildingKind k,Faction f,double x,double y,double progress){const auto s=spec(k);Building b;b.id=nextId_++;b.kind=k;b.faction=f;b.x=x;b.y=y;b.width=s.width;b.height=s.height;b.maxHp=s.hp;b.buildProgress=progress>=1?1:.05;b.hp=progress>=1?s.hp:s.hp*.25;b.tier=k==BuildingKind::Keep?keepTier_:1;b.rallyX=x;b.rallyY=y+b.height*TileSize*.5+34;buildings_.push_back(b);}
void Engine::addUnit(UnitKind k,Faction f,double x,double y){auto blocked=[&](double px,double py){if(!walkable(px,py))return true;for(const auto&b:buildings_)if(std::abs(px-b.x)<b.width*TileSize*.5+7&&std::abs(py-b.y)<b.height*TileSize*.5+7)return true;return false;};if(blocked(x,y)){const int tx=static_cast<int>(x/TileSize),ty=static_cast<int>(y/TileSize);bool found=false;for(int radius=1;radius<=12&&!found;++radius){double best=1e30,bx=x,by=y;for(int dy=-radius;dy<=radius;++dy)for(int dx=-radius;dx<=radius;++dx)if(std::max(std::abs(dx),std::abs(dy))==radius){const int nx=tx+dx,ny=ty+dy;if(nx<=0||ny<=0||nx>=width_-1||ny>=height_-1)continue;const double px=(nx+.5)*TileSize,py=(ny+.5)*TileSize,d=dist(x,y,px,py);if(d<best&&!blocked(px,py)){best=d;bx=px;by=py;}}if(best<1e30){x=bx;y=by;found=true;}}}const auto s=spec(k);Unit u;u.id=nextId_++;u.kind=k;u.faction=f;u.x=x;u.y=y;u.hp=u.maxHp=s.hp;u.damage=s.damage;u.armor=s.armor;u.speed=s.speed;u.range=s.range;u.ranged=s.ranged;u.stance=stance_;if(f==Faction::Enemy)u.stance=ArmyStance::Aggressive;
  if(f==Faction::Player&&isMilitary(k)){if(researched(Technology::TemperedBlades))u.damage=std::round(u.damage*1.25);if(researched(Technology::PlateArmor)){u.maxHp+=std::round(u.maxHp*.25);u.hp=u.maxHp;u.armor+=3;}}if(f==Faction::Player&&k==UnitKind::Villager&&researched(Technology::ForesterAxes))u.speed*=1.15;
  units_.push_back(u);}

bool Engine::walkable(double x,double y)const{const int tx=static_cast<int>(std::floor(x/TileSize)),ty=static_cast<int>(std::floor(y/TileSize));const Terrain terrain=tile(tx,ty).terrain;if((terrain==Terrain::Water&&!winter_)||terrain==Terrain::Cliff||terrain==Terrain::Void)return false;auto level=[&](int ix,int iy){const Terrain t=tile(ix,iy).terrain;if(t==Terrain::Hill)return 1;if(t==Terrain::Ramp||t==Terrain::Water||t==Terrain::Cliff||t==Terrain::Void)return -1;return 0;};const int own=level(tx,ty);if(own<0)return true;const int fx=static_cast<int>(x-tx*TileSize),fy=static_cast<int>(y-ty*TileSize);const int north=level(tx,ty-1),east=level(tx+1,ty),south=level(tx,ty+1),west=level(tx-1,ty);return !((north>=0&&north!=own&&fy<11)||(east>=0&&east!=own&&fx>TileSize-11)||(south>=0&&south!=own&&fy>TileSize-11)||(west>=0&&west!=own&&fx<11));}

bool Engine::researched(Technology t)const{return std::find(techs_.begin(),techs_.end(),t)!=techs_.end();}
bool Engine::isBuildingUnlocked(BuildingKind k)const{if(k==BuildingKind::ArcheryRange)return researched(Technology::Archery);if(k==BuildingKind::Watchtower||k==BuildingKind::StoneWall)return researched(Technology::WatchtowerBlueprint);if(k==BuildingKind::Blacksmith)return researched(Technology::BlacksmithBlueprint);if(k==BuildingKind::SunSanctum)return researched(Technology::SanctumBlueprint);return k!=BuildingKind::Keep&&k!=BuildingKind::Stronghold&&k!=BuildingKind::EnemyHut&&k!=BuildingKind::EnemyTower;}
bool Engine::canPlace(BuildingKind k,double x,double y)const{
  if(!isBuildingUnlocked(k)||defeated_||won_||(k==BuildingKind::SunSanctum&&keepTier_<2))return false;
  const auto s=spec(k);const double halfW=s.width*TileSize*.5,halfH=s.height*TileSize*.5,left=x-halfW,right=x+halfW,top=y-halfH,bottom=y+halfH;
  const double cx=width_*TileSize*.5,cy=height_*TileSize*.5,worldRadius=std::min(width_,height_)*TileSize*.5;
  for(const auto&corner:std::vector<std::pair<double,double>>{{left,top},{right,top},{left,bottom},{right,bottom}})if(dist(corner.first,corner.second,cx,cy)>worldRadius-TileSize*1.6)return false;
  bool onHillSet=false,onHill=false;
  const int tx0=static_cast<int>(std::floor(left/TileSize)),tx1=static_cast<int>(std::floor((right-.01)/TileSize));
  const int ty0=static_cast<int>(std::floor(top/TileSize)),ty1=static_cast<int>(std::floor((bottom-.01)/TileSize));
  for(int ty=ty0;ty<=ty1;++ty)for(int tx=tx0;tx<=tx1;++tx){const Tile&t=tile(tx,ty);if(!t.seen||t.terrain==Terrain::Water||t.terrain==Terrain::Cliff||t.terrain==Terrain::Ramp||t.terrain==Terrain::Corrupted||t.terrain==Terrain::Void)return false;if(!onHillSet){onHill=t.terrain==Terrain::Hill;onHillSet=true;}else if(onHill!=(t.terrain==Terrain::Hill))return false;}
  for(const auto&b:buildings_)if(left<b.x+b.width*TileSize*.5&&right>b.x-b.width*TileSize*.5&&top<b.y+b.height*TileSize*.5&&bottom>b.y-b.height*TileSize*.5)return false;
  for(const auto&n:nodes_)if(n.amount>0){const double dx=std::max({left-n.x,0.0,n.x-right}),dy=std::max({top-n.y,0.0,n.y-bottom});if(std::hypot(dx,dy)<17)return false;}
  return true;
}
bool Engine::canAfford(BuildingKind k)const{const auto s=spec(k);return resources_.wood>=s.cost.wood&&resources_.stone>=s.cost.stone&&resources_.food>=s.cost.food&&resources_.gold>=s.cost.gold;}
bool Engine::place(BuildingKind k,double x,double y){if(!isBuildingUnlocked(k)){showBanner("Unlock this blueprint in the Royal Codex first.",3.0);return false;}if(!canAfford(k)){showBanner("Not enough resources to construct that building!",3.0);return false;}if(!canPlace(k,x,y)){showBanner("Cannot build here: blocked, out of bounds, or unexplored.",3.0);return false;}const auto s=spec(k);resources_.wood-=s.cost.wood;resources_.stone-=s.cost.stone;resources_.food-=s.cost.food;resources_.gold-=s.cost.gold;addBuilding(k,Faction::Player,x,y,0);selectedBuildingId_=buildings_.back().id;selectedNodeIndex_=-1;
  // Send the nearest available villager to start the new structure.
  Unit* worker=nullptr;double best=1e9;for(auto& u:units_)if(u.kind==UnitKind::Villager&&u.faction==Faction::Player&&u.order!=UnitOrder::Build){double d=dist(x,y,u.x,u.y);if(d<best){best=d;worker=&u;}}
  if(worker){worker->gatherTargetSet=false;worker->attackMove=false;worker->order=UnitOrder::Build;worker->targetId=buildings_.back().id;worker->targetX=x;worker->targetY=y;}
  const Building&placed=buildings_.back();for(auto&u:units_){const double dx=u.x-placed.x,dy=u.y-placed.y,ox=placed.width*TileSize*.5+11-std::abs(dx),oy=placed.height*TileSize*.5+11-std::abs(dy);if(ox>0&&oy>0){if(ox<oy)u.x+=(dx>=0?1:-1)*ox;else u.y+=(dy>=0?1:-1)*oy;u.path.clear();u.pathIndex=0;}}sound_.playBuildPlace();showBanner("Construction started: "+name(k));return true;}

int Engine::population()const{return static_cast<int>(std::count_if(units_.begin(),units_.end(),[](const Unit&u){return u.faction==Faction::Player;}));}
int Engine::populationCap()const{int cap=keepTier_>=2?16:10;for(const auto&b:buildings_)if(b.faction==Faction::Player&&b.buildProgress>=1&&b.kind!=BuildingKind::Keep)cap+=spec(b.kind).pop;for(auto r:relics_)if(r==Relic::Hearthstone)cap+=8;return cap;}
int Engine::enemyBuildingsRemaining()const{return static_cast<int>(std::count_if(buildings_.begin(),buildings_.end(),[](const Building&b){return b.faction==Faction::Enemy;}));}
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
void Engine::setArmyStance(ArmyStance stance){sound_.playCommand();stance_=stance;for(auto&u:units_)if(u.faction==Faction::Player&&isMilitary(u.kind))u.stance=stance;showBanner(stance==ArmyStance::Hold?"Army stance: Hold position":stance==ArmyStance::Aggressive?"Army stance: Aggressive":"Army stance: Defend settlement");}

bool Engine::solarFlare(double x,double y){Unit* hero=nullptr;for(auto&u:units_)if(u.kind==UnitKind::Warden&&u.faction==Faction::Player){hero=&u;break;}if(!hero||hero->abilityTimer>0)return false;hero->abilityTimer=hasRelic(Relic::ArclandsConduit)?14.0*.65:14.0;addGroundEffect(GroundEffectKind::SolarFlare,x,y,118,"#f5da78",.85);spawnBurst(x,y,"#ffe17a",24);
  for(auto&u:units_)if(dist(x,y,u.x,u.y)<=118){if(u.faction==Faction::Enemy)u.hp-=std::max(2.0,85.0-u.armor);else u.hp=std::min(u.maxHp,u.hp+55);}
  for(auto&b:buildings_)if(b.faction==Faction::Enemy&&dist(x,y,b.x,b.y)<=135)b.hp-=65;
  sound_.playSolarFlare();showBanner("Solar Flare!");return true;}
void Engine::callWaveEarly(){if(defeated_||won_)return;sound_.playWaveHorn();resources_.gold+=60;spawnRaid();}

bool Engine::hasRelic(Relic r)const{return std::find(relics_.begin(),relics_.end(),r)!=relics_.end();}
void Engine::offerRelics(){if(relicChoicePending_)return;std::vector<Relic> pool={Relic::VanguardBanner,Relic::SunfeatherQuiver,Relic::GoldenHarvest,Relic::Hearthstone,Relic::LionheartCrest,Relic::ArclandsConduit,Relic::RadiantPrism};pool.erase(std::remove_if(pool.begin(),pool.end(),[&](Relic r){return hasRelic(r);}),pool.end());if(pool.empty()){resources_.gold+=80;return;}std::mt19937 rng(seed_+wave_*97+kills_);std::shuffle(pool.begin(),pool.end(),rng);relicChoices_.assign(pool.begin(),pool.begin()+std::min<size_t>(3,pool.size()));relicChoicePending_=true;paused_=true;sound_.playAscend();}
void Engine::chooseRelic(Relic r){if(!relicChoicePending_||std::find(relicChoices_.begin(),relicChoices_.end(),r)==relicChoices_.end())return;relics_.push_back(r);relicChoices_.clear();relicChoicePending_=false;paused_=false;showBanner("Relic claimed: "+relicName(r));}

void Engine::selectAt(double x,double y,bool add,bool selectSameKind){if(!add){for(auto&u:units_)u.selected=false;selectedBuildingId_=-1;selectedNodeIndex_=-1;}Unit*choice=nullptr;double best=24;for(auto&u:units_)if(u.faction==Faction::Player){const double d=dist(x,y,u.x,u.y);if(d<best){best=d;choice=&u;}}if(choice){if(selectSameKind){for(auto&u:units_)if(u.faction==Faction::Player&&u.kind==choice->kind)u.selected=true;}else choice->selected=!choice->selected;selectedBuildingId_=-1;selectedNodeIndex_=-1;return;}for(auto&u:units_)u.selected=false;selectedBuildingId_=-1;selectedNodeIndex_=-1;for(const auto&b:buildings_)if((b.faction==Faction::Player||footprintVisible(*this,b))&&std::abs(x-b.x)<b.width*TileSize*.5&&std::abs(y-b.y)<b.height*TileSize*.5){selectedBuildingId_=b.id;return;}for(size_t i=0;i<nodes_.size();++i){const auto&n=nodes_[i];if(n.amount>0&&tile(static_cast<int>(n.x/TileSize),static_cast<int>(n.y/TileSize)).seen&&dist(x,y,n.x,n.y)<24){selectedNodeIndex_=static_cast<int>(i);return;}}}
void Engine::selectRectangle(double x1,double y1,double x2,double y2,bool add){if(!add){for(auto&u:units_)u.selected=false;selectedBuildingId_=-1;selectedNodeIndex_=-1;}const double left=std::min(x1,x2),right=std::max(x1,x2),top=std::min(y1,y2),bottom=std::max(y1,y2);for(auto&u:units_)if(u.faction==Faction::Player&&u.x>=left&&u.x<=right&&u.y-12>=top&&u.y-12<=bottom)u.selected=true;}
bool Engine::canSetRallyPoint(int buildingId)const{const auto it=std::find_if(buildings_.begin(),buildings_.end(),[&](const Building&b){return b.id==buildingId&&b.faction==Faction::Player&&b.buildProgress>=1;});if(it==buildings_.end())return false;for(int k=0;k<=static_cast<int>(UnitKind::PrismPaladin);++k){const auto s=spec(static_cast<UnitKind>(k));if(s.faction==Faction::Player&&s.host==it->kind)return true;}return false;}
bool Engine::setRallyPoint(int buildingId,double x,double y){auto it=std::find_if(buildings_.begin(),buildings_.end(),[&](const Building&b){return b.id==buildingId&&b.faction==Faction::Player&&b.buildProgress>=1;});if(it==buildings_.end()||!canSetRallyPoint(buildingId))return false;if(x<0||y<0||x>=width_*TileSize||y>=height_*TileSize||!walkable(x,y)||!tile(static_cast<int>(x/TileSize),static_cast<int>(y/TileSize)).seen||std::any_of(buildings_.begin(),buildings_.end(),[&](const Building&b){return std::abs(x-b.x)<b.width*TileSize*.5+8&&std::abs(y-b.y)<b.height*TileSize*.5+8;})){showBanner("Set your rally point on explored, walkable ground.",3.0);return false;}it->rallyX=x;it->rallyY=y;it->rallySet=true;showBanner("Rally point set.",2.4);return true;}
void Engine::command(double x,double y,bool attack,bool forceMove){
  int id=-1;double nearestUnit=28;
  for(const auto&u:units_)if(!forceMove&&u.faction==Faction::Enemy&&tile(static_cast<int>(u.x/TileSize),static_cast<int>(u.y/TileSize)).visible){const double d=dist(x,y,u.x,u.y);if(d<nearestUnit){nearestUnit=d;id=u.id;}}
  auto buildingVisible=[&](const Building&b){return footprintVisible(*this,b);};
  if(id<0&&!forceMove)for(const auto&b:buildings_)if(b.faction==Faction::Enemy&&buildingVisible(b)&&x>=b.x-b.width*TileSize*.5&&x<=b.x+b.width*TileSize*.5&&y>=b.y-b.height*TileSize*.5-36&&y<=b.y+b.height*TileSize*.5){id=b.id;break;}
  const Building*unfinished=nullptr;
  if(id<0&&!forceMove)for(const auto&b:buildings_)if(b.faction==Faction::Player&&b.buildProgress<1&&x>=b.x-b.width*TileSize*.5-12&&x<=b.x+b.width*TileSize*.5+12&&y>=b.y-b.height*TileSize*.5-12&&y<=b.y+b.height*TileSize*.5+12){unfinished=&b;break;}
  const Node*node=nullptr;
  if(id<0&&!unfinished&&!forceMove){double nearNode=28;for(const auto&n:nodes_)if(n.amount>0&&tile(static_cast<int>(n.x/TileSize),static_cast<int>(n.y/TileSize)).seen){const double d=dist(x,y,n.x,n.y);if(d<nearNode){nearNode=d;node=&n;}}}
  auto blocked=[&](double px,double py){if(!walkable(px,py))return true;for(const auto&b:buildings_)if(std::abs(px-b.x)<b.width*TileSize*.5+7&&std::abs(py-b.y)<b.height*TileSize*.5+7)return true;return false;};
  auto resolveDestination=[&](double px,double py){const double cx=width_*TileSize*.5,cy=height_*TileSize*.5,limit=std::min(width_,height_)*TileSize*.5-2*TileSize,dx=px-cx,dy=py-cy,d=std::hypot(dx,dy);if(d>limit&&d>0){px=cx+dx*limit/d;py=cy+dy*limit/d;}if(!blocked(px,py))return std::pair<double,double>{px,py};const int tx=static_cast<int>(px/TileSize),ty=static_cast<int>(py/TileSize);for(int radius=1;radius<8;++radius)for(int oy=-radius;oy<=radius;++oy)for(int ox=-radius;ox<=radius;++ox)if(std::max(std::abs(ox),std::abs(oy))==radius){const double nx=(tx+ox+.5)*TileSize,ny=(ty+oy+.5)*TileSize;if(!blocked(nx,ny))return std::pair<double,double>{nx,ny};}return std::pair<double,double>{px,py};};
  int moverCount=0;for(const auto&u:units_)if(u.selected&&!(id<0&&((node||unfinished)&&u.kind==UnitKind::Villager)))++moverCount;const int cols=std::max(1,static_cast<int>(std::ceil(std::sqrt(static_cast<double>(moverCount)))));const int rows=std::max(1,(moverCount+cols-1)/cols);int moverIndex=0;
  for(auto&u:units_)if(u.selected){u.gatherTargetSet=false;u.path.clear();u.pathIndex=0;if(id>=0){u.targetX=x;u.targetY=y;u.targetId=id;u.order=UnitOrder::Attack;u.attackMove=false;continue;}if(u.kind==UnitKind::Villager&&unfinished){u.targetX=unfinished->x;u.targetY=unfinished->y;u.targetId=unfinished->id;u.order=UnitOrder::Build;u.attackMove=false;continue;}if(u.kind==UnitKind::Villager&&node){u.role=node->kind==NodeKind::Tree?WorkerRole::Wood:node->kind==NodeKind::Stone?WorkerRole::Stone:node->kind==NodeKind::Gold?WorkerRole::Gold:WorkerRole::Food;u.carryKind=node->kind;u.gatherX=node->x;u.gatherY=node->y;u.gatherTargetSet=true;u.targetX=node->x;u.targetY=node->y;u.targetId=-1;u.order=UnitOrder::Gather;u.attackMove=false;continue;}const int col=moverIndex%cols,row=moverIndex/cols;++moverIndex;const double offsetX=(col-(cols-1)*.5)*28,offsetY=(row-(rows-1)*.5)*26;const auto destination=resolveDestination(x+offsetX,y+offsetY);u.targetX=destination.first;u.targetY=destination.second;u.targetId=-1;u.order=UnitOrder::Move;u.attackMove=attack;}
  if(selectedCount()>0){const bool attackRing=id>=0||attack;const double fx=node?node->x:unfinished?unfinished->x:x,fy=node?node->y:unfinished?unfinished->y:y;addGroundEffect(attackRing?GroundEffectKind::AttackRing:GroundEffectKind::MoveRing,fx,fy,attackRing?24:20,attackRing?"#ed6b69":"#8dd778",attackRing?.45:.4);}
}
void Engine::selectArmy(){sound_.playClick();selectedBuildingId_=-1;selectedNodeIndex_=-1;for(auto&u:units_)u.selected=u.faction==Faction::Player&&isMilitary(u.kind);}
void Engine::clearSelection(){for(auto&u:units_)u.selected=false;selectedBuildingId_=-1;selectedNodeIndex_=-1;}
void Engine::togglePause(){paused_=!paused_;}
void Engine::showBanner(std::string text,double seconds){banner_=std::move(text);bannerTimer_=seconds;}
void Engine::toggleSpeed(){speed_=speed_==1?2:1;}

void Engine::reveal(double x,double y,int radius){const int tx=static_cast<int>(x/TileSize),ty=static_cast<int>(y/TileSize),r2=radius*radius;for(int dy=-radius;dy<=radius;++dy)for(int dx=-radius;dx<=radius;++dx)if(dx*dx+dy*dy<=r2){int px=tx+dx,py=ty+dy;if(px>=0&&py>=0&&px<width_&&py<height_){auto&t=tiles_[static_cast<size_t>(py*width_+px)];t.seen=t.visible=true;}}}
void Engine::updateFog(){
  for(auto&t:tiles_)t.visible=false;
  const double vision=weather_==Weather::Rain?.72:weather_==Weather::Snow?.82:1.0;
  for(const auto&u:units_)if(u.faction==Faction::Player){
    int base=5;switch(u.kind){case UnitKind::Warden:base=8;break;case UnitKind::Spearman:case UnitKind::Swordsman:base=6;break;case UnitKind::Archer:case UnitKind::Sunweaver:case UnitKind::PrismPaladin:base=7;break;case UnitKind::ShadowArcher:case UnitKind::DreadWarlord:base=7;break;case UnitKind::Raider:case UnitKind::OrcBrute:base=6;break;case UnitKind::Villager:break;}
    const int high=tile(static_cast<int>(u.x/TileSize),static_cast<int>(u.y/TileSize)).terrain==Terrain::Hill?2:0;
    reveal(u.x,u.y,std::max(2,static_cast<int>(std::lround((base+high)*vision))));
  }
  for(const auto&b:buildings_)if(b.faction==Faction::Player){
    int base=4;switch(b.kind){case BuildingKind::Keep:base=9+(realmId_==1?9:3)+(keepTier_>=2?2:0);break;case BuildingKind::Windmill:case BuildingKind::Barracks:case BuildingKind::ArcheryRange:base=5;break;case BuildingKind::Watchtower:base=10;break;case BuildingKind::SunSanctum:base=6;break;case BuildingKind::StoneWall:base=2;break;default:base=4;break;}
    if(b.buildProgress<1)base=std::min(base,3);else if(tile(static_cast<int>(b.x/TileSize),static_cast<int>(b.y/TileSize)).terrain==Terrain::Hill)base+=2;
    reveal(b.x,b.y,std::max(2,static_cast<int>(std::lround(base*vision))));
  }
}

void Engine::updateBuildings(double dt){
  for(auto&b:buildings_){
    if(b.buildProgress<1){int builders=0;for(const auto&u:units_)if(u.kind==UnitKind::Villager&&u.faction==Faction::Player&&u.order==UnitOrder::Build&&u.targetId==b.id&&dist(u.x,u.y,b.x,b.y)<std::max(b.width,b.height)*TileSize*.62+22)++builders;if(builders){const double rate=dt*builders*(researched(Technology::ForesterAxes)?1.35:1.0)/spec(b.kind).time;b.buildProgress=std::min(1.0,b.buildProgress+rate);b.hp=std::min(b.maxHp,b.hp+b.maxHp*rate*.8);}if(b.buildProgress>=1){b.hp=b.maxHp;if(b.kind==BuildingKind::LumberCamp)builtLumberCamp_=true;showBanner(name(b.kind)+" complete");for(auto&u:units_)if(u.targetId==b.id&&u.order==UnitOrder::Build){u.targetId=-1;u.order=UnitOrder::Idle;}}continue;}
    b.attackTimer=std::max(0.0,b.attackTimer-dt);
    if(b.kind==BuildingKind::Keep||b.kind==BuildingKind::Watchtower||b.kind==BuildingKind::EnemyTower||b.kind==BuildingKind::Stronghold){
      const bool high=tile(static_cast<int>(b.x/TileSize),static_cast<int>(b.y/TileSize)).terrain==Terrain::Hill;
      const double baseRange=b.kind==BuildingKind::Keep?250:b.kind==BuildingKind::Stronghold?255:b.kind==BuildingKind::Watchtower?275:250;
      const double reach=baseRange+(high?48:0);Unit*target=nullptr;double d0=reach;
      for(auto&u:units_)if(u.faction!=b.faction){const double d=dist(b.x,b.y,u.x,u.y);if(d<d0){d0=d;target=&u;}}
      if(target&&b.attackTimer<=0){double dmg=b.kind==BuildingKind::Keep?16:b.kind==BuildingKind::Watchtower?22:b.kind==BuildingKind::Stronghold?20:18;if(b.faction==Faction::Player){const double multiplier=(researched(Technology::TemperedBlades)?1.25:1.0)*(hasRelic(Relic::RadiantPrism)?1.15:1.0);dmg=std::round(dmg*multiplier);}projectiles_.push_back({target->id,b.id,b.faction,UnitKind::Archer,b.x,b.y,target->x,target->y,dist(b.x,b.y,target->x,target->y)/.28,dmg,0});const double cooldown=b.kind==BuildingKind::Keep?1.3:b.kind==BuildingKind::Watchtower?1.15:b.kind==BuildingKind::Stronghold?1.4:1.35;b.attackTimer=cooldown*(hasRelic(Relic::SunfeatherQuiver)&&b.faction==Faction::Player?.8:1.0);}
    }
    if(b.kind==BuildingKind::LumberCamp||b.kind==BuildingKind::Quarry||b.kind==BuildingKind::Windmill||b.kind==BuildingKind::Cottage||b.kind==BuildingKind::Blacksmith){b.timer+=dt;const double interval=b.kind==BuildingKind::Windmill?5.0:(b.kind==BuildingKind::Cottage||b.kind==BuildingKind::Blacksmith)?8.0:6.0;if(b.timer>=interval){b.timer=0;if(b.kind==BuildingKind::LumberCamp)resources_.wood+=4;else if(b.kind==BuildingKind::Quarry)resources_.stone+=3;else if(b.kind==BuildingKind::Windmill)resources_.food+=7;else if(b.kind==BuildingKind::Cottage||b.kind==BuildingKind::Blacksmith)resources_.gold+=2;}}
    if(b.kind==BuildingKind::SunSanctum&&b.faction==Faction::Player){b.timer+=dt;if(b.timer>=2.2){b.timer=0;for(auto&u:units_)if(u.faction==Faction::Player&&u.hp<u.maxHp&&dist(u.x,u.y,b.x,b.y)<=230)u.hp=std::min(u.maxHp,u.hp+10);}}
    if(!b.queue.empty()){b.queue.front().remaining-=dt;if(b.queue.front().remaining<=0&&population()<populationCap()){UnitKind k=b.queue.front().kind;b.queue.erase(b.queue.begin());const double exitX=b.x,exitY=b.y+b.height*TileSize*.5+18;addUnit(k,Faction::Player,exitX,exitY);if(k!=UnitKind::Villager)++trainedSoldiers_;const double rallyX=b.rallyX,rallyY=b.rallyY;if(dist(units_.back().x,units_.back().y,rallyX,rallyY)>30){units_.back().targetX=rallyX;units_.back().targetY=rallyY;units_.back().order=UnitOrder::Move;} }}
    if(b.faction==Faction::Enemy&&(b.kind==BuildingKind::EnemyHut||b.kind==BuildingKind::Stronghold)){b.timer+=dt;if(b.timer>=38){b.timer=0;int idleGuards=0;for(const auto&u:units_)if(u.faction==Faction::Enemy&&u.order==UnitOrder::Idle&&dist(u.x,u.y,b.x,b.y)<280)++idleGuards;const int cap=b.kind==BuildingKind::Stronghold?4:2;if(idleGuards<cap){UnitKind guard=b.kind==BuildingKind::Stronghold?((static_cast<int>(elapsed_)+b.id)%5<2?UnitKind::ShadowArcher:UnitKind::OrcBrute):UnitKind::Raider;addUnit(guard,Faction::Enemy,b.x+18,b.y+b.height*TileSize*.5+28);}}}
  }
}

void Engine::updateEconomy(double dt){
  for(auto&u:units_)if(u.faction==Faction::Player&&u.kind==UnitKind::Villager&&u.order!=UnitOrder::Build){
    if((u.role==WorkerRole::Build||u.role==WorkerRole::Auto)&&u.order==UnitOrder::Idle){Building*job=nullptr;double best=1e9;for(auto&b:buildings_)if(b.faction==Faction::Player&&b.buildProgress<1){double d=dist(u.x,u.y,b.x,b.y);if(d<best){best=d;job=&b;}}if(job){u.order=UnitOrder::Build;u.attackMove=false;u.targetId=job->id;u.targetX=job->x;u.targetY=job->y;continue;}if(u.role==WorkerRole::Build)u.role=WorkerRole::Auto;}
    if(u.carry>0){
      Building*depot=nullptr;double nearest=1e9;
      for(auto&b:buildings_)if(b.faction==Faction::Player&&b.buildProgress>=1){const bool valid=b.kind==BuildingKind::Keep||(u.carryKind==NodeKind::Tree&&b.kind==BuildingKind::LumberCamp)||((u.carryKind==NodeKind::Stone||u.carryKind==NodeKind::Gold)&&b.kind==BuildingKind::Quarry)||(u.carryKind==NodeKind::Berry&&b.kind==BuildingKind::Windmill);const double d=dist(u.x,u.y,b.x,b.y);if(valid&&d<nearest){nearest=d;depot=&b;}}
      if(depot&&dist(u.x,u.y,depot->x,depot->y)<std::max(depot->width,depot->height)*TileSize*.6+22){const int add=static_cast<int>(u.carry);switch(u.carryKind){case NodeKind::Tree:resources_.wood+=add;break;case NodeKind::Stone:resources_.stone+=add;break;case NodeKind::Berry:resources_.food+=add;break;case NodeKind::Gold:resources_.gold+=add;break;}u.carry=0;u.targetId=-1;const bool nodeAvailable=u.gatherTargetSet&&std::any_of(nodes_.begin(),nodes_.end(),[&](const Node&n){return n.amount>0&&n.kind==u.carryKind&&dist(n.x,n.y,u.gatherX,u.gatherY)<32;});if(nodeAvailable){u.targetX=u.gatherX;u.targetY=u.gatherY;u.order=UnitOrder::Gather;}else{u.order=UnitOrder::Idle;u.gatherTargetSet=false;}}
      else if(depot&&(u.order!=UnitOrder::Move||dist(u.targetX,u.targetY,depot->x,depot->y)>8)){u.targetX=depot->x;u.targetY=depot->y;u.order=UnitOrder::Move;}
      continue;
    }
    if(u.order==UnitOrder::Gather&&std::none_of(nodes_.begin(),nodes_.end(),[&](const Node&n){return n.amount>0&&n.kind==u.carryKind&&dist(n.x,n.y,u.gatherX,u.gatherY)<32;})){u.order=UnitOrder::Idle;u.targetId=-1;u.gatherTargetSet=false;u.gatherTimer=0;}
    if(u.order==UnitOrder::Gather&&dist(u.x,u.y,u.targetX,u.targetY)<30){u.gatherTimer+=dt*(researched(Technology::ForesterAxes)?1.35:1.0);if(u.gatherTimer>=1.65){u.gatherTimer=0;auto it=std::find_if(nodes_.begin(),nodes_.end(),[&](const Node&n){return n.amount>0&&n.kind==u.carryKind&&dist(n.x,n.y,u.gatherX,u.gatherY)<32;});if(it!=nodes_.end()){const bool hasLumber=std::any_of(buildings_.begin(),buildings_.end(),[](const Building&b){return b.faction==Faction::Player&&b.kind==BuildingKind::LumberCamp&&b.buildProgress>=1;});const bool hasQuarry=std::any_of(buildings_.begin(),buildings_.end(),[](const Building&b){return b.faction==Faction::Player&&b.kind==BuildingKind::Quarry&&b.buildProgress>=1;});int yield=9;if((it->kind==NodeKind::Tree&&hasLumber)||((it->kind==NodeKind::Stone||it->kind==NodeKind::Gold)&&hasQuarry))yield=12;if(hasRelic(Relic::GoldenHarvest))yield=static_cast<int>(std::round(yield*1.25));u.carryKind=it->kind;u.carry=std::min(it->amount,yield);it->amount-=static_cast<int>(u.carry);u.order=UnitOrder::Move;}else u.order=UnitOrder::Idle;}continue;}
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
    if(it->splash>0){for(auto&u:units_)if(u.faction!=it->faction&&dist(u.x,u.y,it->x,it->y)<=it->splash)u.hp-=std::max(2.0,it->damage-u.armor);if(it->heal>0)for(auto&u:units_)if(u.faction==it->faction&&dist(u.x,u.y,it->x,it->y)<=it->splash&&u.hp<u.maxHp)u.hp=std::min(u.maxHp,u.hp+it->heal);}
    else if(targetUnit)targetUnit->hp-=std::max(2.0,it->damage-targetUnit->armor);
    if(targetBuilding)targetBuilding->hp-=it->damage;
    spawnBurst(it->x,it->y,it->kind==UnitKind::Sunweaver?"#d6a7ff":it->faction==Faction::Enemy?"#d9827c":"#f5df9a",it->splash>0?10:4);
    it=projectiles_.erase(it);
  }
}

void Engine::updateUnits(double dt){
  for(auto&u:units_){if(u.hp<=0)continue;u.attackTimer=std::max(0.0,u.attackTimer-dt);u.abilityTimer=std::max(0.0,u.abilityTimer-dt);if(u.faction==Faction::Player&&hasRelic(Relic::LionheartCrest)&&u.kind!=UnitKind::Villager&&!u.ranged)u.hp=std::min(u.maxHp,u.hp+3*dt);
    Unit*targetUnit=nullptr;Building*targetBuilding=nullptr;if(u.targetId>=0){for(auto&v:units_)if(v.id==u.targetId&&v.hp>0&&v.faction!=u.faction)targetUnit=&v;for(auto&b:buildings_)if(b.id==u.targetId&&b.hp>0&&b.faction!=u.faction)targetBuilding=&b;if(!targetUnit&&!targetBuilding&&u.order!=UnitOrder::Build){u.targetId=-1;u.order=UnitOrder::Idle;}}
    if(!targetUnit&&!targetBuilding&&isMilitary(u.kind)&&(u.order!=UnitOrder::Move||u.attackMove)){
      double radius=u.faction==Faction::Enemy?270:u.stance==ArmyStance::Aggressive?360:u.stance==ArmyStance::Hold?u.range+40:260;
      for(auto&v:units_)if(v.faction!=u.faction&&(u.faction!=Faction::Player||tile(static_cast<int>(v.x/TileSize),static_cast<int>(v.y/TileSize)).visible)){const double d=dist(u.x,u.y,v.x,v.y);if(d<radius){radius=d;targetUnit=&v;}}
      if(targetUnit)u.order=UnitOrder::Attack;
      else for(auto&b:buildings_)if(b.faction!=u.faction&&(u.faction!=Faction::Player||footprintVisible(*this,b))){const double d=dist(u.x,u.y,b.x,b.y)-std::max(b.width,b.height)*TileSize*.5;if(d<radius){radius=d;targetBuilding=&b;}}
      if(targetBuilding)u.order=UnitOrder::Attack;
    }
    if(u.faction==Faction::Enemy&&u.order!=UnitOrder::Attack){double nearest=270;for(auto&v:units_)if(v.faction==Faction::Player){double d=dist(u.x,u.y,v.x,v.y);if(d<nearest){nearest=d;targetUnit=&v;}}if(!targetUnit)for(auto&b:buildings_)if(b.faction==Faction::Player){double d=dist(u.x,u.y,b.x,b.y);if(d<nearest){nearest=d;targetBuilding=&b;}}if(targetUnit||targetBuilding){u.targetId=targetUnit?targetUnit->id:targetBuilding->id;u.order=UnitOrder::Attack;}}
    if(!targetUnit&&!targetBuilding&&u.attackMove){if(dist(u.x,u.y,u.targetX,u.targetY)>16)u.order=UnitOrder::Move;else{u.order=UnitOrder::Idle;u.attackMove=false;}}
    if(u.kind==UnitKind::Villager&&u.faction==Faction::Player&&u.order==UnitOrder::Build){auto b=std::find_if(buildings_.begin(),buildings_.end(),[&](const Building&v){return v.id==u.targetId;});if(b==buildings_.end()){u.order=UnitOrder::Idle;u.targetId=-1;}else{u.targetX=b->x;u.targetY=b->y;}}
    if(targetUnit||targetBuilding){const double tx=targetUnit?targetUnit->x:targetBuilding->x,ty=targetUnit?targetUnit->y:targetBuilding->y;const double d=dist(u.x,u.y,tx,ty),reach=u.range+(targetBuilding?std::max(targetBuilding->width,targetBuilding->height)*TileSize*.45:0)+(u.ranged&&tile(static_cast<int>(u.x/TileSize),static_cast<int>(u.y/TileSize)).terrain==Terrain::Hill?48:0);if(d>reach){if(u.stance!=ArmyStance::Hold||u.targetId>=0){const double approachX=tx+(u.x-tx)/d*reach,approachY=ty+(u.y-ty)/d*reach;move(u,approachX,approachY,dt);}}
      else if(u.attackTimer<=0){double damage=u.faction==Faction::Player?spec(u.kind).damage:u.damage;if(hasRelic(Relic::VanguardBanner)&&(u.kind==UnitKind::Spearman||u.kind==UnitKind::Swordsman)&&u.faction==Faction::Player)damage+=5;if(u.faction==Faction::Player&&researched(Technology::TemperedBlades))damage=std::round(damage*1.25);if(hasRelic(Relic::RadiantPrism)&&u.faction==Faction::Player)damage=std::round(damage*1.15);if(u.ranged){sound_.playBow();projectiles_.push_back({targetUnit?targetUnit->id:targetBuilding->id,u.id,u.faction,u.kind,u.x,u.y,tx,ty,dist(u.x,u.y,tx,ty)/.3,damage,u.kind==UnitKind::Sunweaver?48.0:0.0,u.kind==UnitKind::Sunweaver&&u.faction==Faction::Player?14.0:0.0});}else if(targetUnit){sound_.playHit();targetUnit->hp-=std::max(2.0,damage-targetUnit->armor);if(u.kind==UnitKind::PrismPaladin)for(auto&extra:units_)if(extra.id!=targetUnit->id&&extra.faction!=u.faction&&dist(extra.x,extra.y,targetUnit->x,targetUnit->y)<46)extra.hp-=std::max(2.0,std::round(damage*.5)-extra.armor);spawnBurst(targetUnit->x,targetUnit->y-10,targetUnit->faction==Faction::Enemy?"#d86b6a":"#f0d476",3);}else{sound_.playHit();targetBuilding->hp-=damage;spawnBurst(targetBuilding->x,targetBuilding->y-12,"#b7b7ad",4);}u.attackTimer=attackCooldown(u.kind)*(hasRelic(Relic::SunfeatherQuiver)&&u.faction==Faction::Player&&u.ranged?.8:1.0);}
      continue;
    }
    if(u.faction==Faction::Player&&isMilitary(u.kind)&&u.stance==ArmyStance::Aggressive&&u.order==UnitOrder::Idle){const Building*enemy=nullptr;double nearest=1e30;for(const auto&b:buildings_)if(b.faction==Faction::Enemy&&footprintSeen(*this,b)){const double d=dist(u.x,u.y,b.x,b.y)-std::max(b.width,b.height)*TileSize*.5;if(d<nearest){nearest=d;enemy=&b;}}if(enemy){move(u,enemy->x,enemy->y,dt);continue;}}
    if(u.kind==UnitKind::Villager&&u.order==UnitOrder::Build){auto job=std::find_if(buildings_.begin(),buildings_.end(),[&](const Building&b){return b.id==u.targetId;});const double reach=job==buildings_.end()?22:std::max(job->width,job->height)*TileSize*.62+22;if(dist(u.x,u.y,u.targetX,u.targetY)>reach)move(u,u.targetX,u.targetY,dt);continue;}
    if(u.order==UnitOrder::Gather){if(dist(u.x,u.y,u.targetX,u.targetY)>30)move(u,u.targetX,u.targetY,dt);}else if(u.order==UnitOrder::Move){const double arrival=u.kind==UnitKind::Villager?10.0:12.0;if(dist(u.x,u.y,u.targetX,u.targetY)>arrival)move(u,u.targetX,u.targetY,dt);else{u.order=UnitOrder::Idle;u.attackMove=false;}}
  }
  // Resolve casualties, campaign bounties and tutorial progress.
  for(auto it=units_.begin();it!=units_.end();){if(it->hp>0){++it;continue;}spawnBurst(it->x,it->y-8,it->faction==Faction::Enemy?"#d86b6a":"#f0d476",12);if(it->faction==Faction::Enemy){++kills_;const int bounty=it->kind==UnitKind::DreadWarlord?90:it->kind==UnitKind::OrcBrute?14:7;resources_.gold+=bounty;addFloatingText(it->x,it->y-20,"+"+std::to_string(bounty)+"g","#f0d476");if(it->kind==UnitKind::DreadWarlord&&!relicChoicePending_){offerRelics();showBanner("Dread Warlord defeated! +90 Gold and a relic.",8);}}it=units_.erase(it);}
  for(auto it=buildings_.begin();it!=buildings_.end();){if(it->hp>0){++it;continue;}spawnBurst(it->x,it->y-12,it->faction==Faction::Enemy?"#d86b6a":"#b7b7ad",24);if(it->faction==Faction::Enemy){const int bounty=it->kind==BuildingKind::Stronghold?150:it->kind==BuildingKind::EnemyHut?50:25;resources_.gold+=bounty;sound_.playAscend();addFloatingText(it->x,it->y-34,"+"+std::to_string(bounty)+"g","#f0d476");if(it->kind==BuildingKind::EnemyHut||it->kind==BuildingKind::Stronghold){++campsRazed_;if(enemyBuildingsRemaining()>1&&!relicChoicePending_){offerRelics();showBanner((it->kind==BuildingKind::EnemyHut?"Raider War-Hut razed! +50 Gold":"Dread Stronghold razed! +150 Gold")+std::string(" and a relic."));}}}else if(it->id==keepId_)defeated_=true;it=buildings_.erase(it);}
}

bool Engine::findPath(Unit&u,double x,double y){
  constexpr int Cell=24,Corner=9;const int cols=(width_*TileSize+Cell-1)/Cell,rows=(height_*TileSize+Cell-1)/Cell,total=cols*rows;if(navTerrainDirty_||navTerrain_.size()!=static_cast<size_t>(total)){navTerrain_.assign(static_cast<size_t>(total),0);for(int cy=0;cy<rows;++cy)for(int cx=0;cx<cols;++cx){const double px=(cx+.5)*Cell,py=(cy+.5)*Cell;if(!walkable(px,py)||!walkable(px-Corner,py-Corner)||!walkable(px+Corner,py-Corner)||!walkable(px-Corner,py+Corner)||!walkable(px+Corner,py+Corner))navTerrain_[static_cast<size_t>(cy*cols+cx)]=1;}navTerrainDirty_=false;}std::vector<unsigned char>blockedCells=navTerrain_;
  for(const auto&b:buildings_){const int x0=std::max(0,static_cast<int>(std::floor((b.x-b.width*TileSize*.5-4)/Cell))),x1=std::min(cols-1,static_cast<int>(std::floor((b.x+b.width*TileSize*.5+4)/Cell))),y0=std::max(0,static_cast<int>(std::floor((b.y-b.height*TileSize*.5-4)/Cell))),y1=std::min(rows-1,static_cast<int>(std::floor((b.y+b.height*TileSize*.5+4)/Cell)));for(int cy=y0;cy<=y1;++cy)for(int cx=x0;cx<=x1;++cx)blockedCells[static_cast<size_t>(cy*cols+cx)]=1;}
  auto blocked=[&](int cx,int cy){return cx<0||cy<0||cx>=cols||cy>=rows||blockedCells[static_cast<size_t>(cy*cols+cx)]!=0;};
  auto nearest=[&](int cx,int cy,int maxRadius){if(!blocked(cx,cy))return cy*cols+cx;for(int radius=1;radius<=maxRadius;++radius){int best=-1;double bestDist=1e30;for(int oy=-radius;oy<=radius;++oy)for(int ox=-radius;ox<=radius;++ox)if(std::max(std::abs(ox),std::abs(oy))==radius&&!blocked(cx+ox,cy+oy)){const double d=ox*ox+oy*oy;if(d<bestDist){bestDist=d;best=(cy+oy)*cols+cx+ox;}}if(best>=0)return best;}return -1;};
  const int start=nearest(static_cast<int>(u.x/Cell),static_cast<int>(u.y/Cell),4),goal=nearest(static_cast<int>(x/Cell),static_cast<int>(y/Cell),10);if(start<0||goal<0){u.path.clear();return false;}if(start==goal){u.path={{x,y}};u.pathGoalX=x;u.pathGoalY=y;u.pathIndex=0;return true;}
  std::vector<double>cost(static_cast<size_t>(total),1e30);std::vector<int>parent(static_cast<size_t>(total),-1);std::vector<unsigned char>closed(static_cast<size_t>(total),0);using Entry=std::pair<double,int>;std::priority_queue<Entry,std::vector<Entry>,std::greater<Entry>>open;cost[start]=0;open.push({0,start});const int dxs[]={1,-1,0,0,1,1,-1,-1},dys[]={0,0,1,-1,1,-1,1,-1};
  while(!open.empty()){const int cur=open.top().second;open.pop();if(closed[static_cast<size_t>(cur)])continue;if(cur==goal)break;closed[static_cast<size_t>(cur)]=1;const int cx=cur%cols,cy=cur/cols;for(int i=0;i<8;++i){const int nx=cx+dxs[i],ny=cy+dys[i];if(blocked(nx,ny))continue;if(i>=4&&(blocked(cx+dxs[i],cy)||blocked(cx,cy+dys[i])))continue;const int ni=ny*cols+nx;const double next=cost[cur]+(i<4?1:1.414);if(next<cost[ni]){cost[ni]=next;parent[ni]=cur;const double ax=std::abs(goal%cols-nx),ay=std::abs(goal/cols-ny),h=std::max(ax,ay)+(1.414-1)*std::min(ax,ay);open.push({next+h,ni});}}}
  if(parent[goal]<0){u.path.clear();return false;}std::vector<int>reverse;for(int at=goal;at!=start&&at>=0;at=parent[at])reverse.push_back(at);std::reverse(reverse.begin(),reverse.end());u.path.clear();for(int cell:reverse)u.path.push_back({(cell%cols+.5)*Cell,(cell/cols+.5)*Cell});u.pathGoalX=x;u.pathGoalY=y;u.pathIndex=0;return true;
}
void Engine::move(Unit&u,double x,double y,double dt){
  auto blocked=[&](double px,double py){if(!walkable(px,py))return true;for(const auto&b:buildings_){const double hx=b.width*TileSize*.5+7,hy=b.height*TileSize*.5+7;if(std::abs(px-b.x)<hx&&std::abs(py-b.y)<hy)return true;}return false;};
  double d=dist(u.x,u.y,x,y);if(d<1)return;const double step=std::min(u.speed*dt,d);double nx=u.x+(x-u.x)/d*step,ny=u.y+(y-u.y)/d*step;
  bool clear=true;for(double t=0;t<=1;t+=.15)if(blocked(u.x+(nx-u.x)*t,u.y+(ny-u.y)*t)){clear=false;break;}
  if(clear){u.path.clear();u.pathIndex=0;u.x=nx;u.y=ny;return;}
  if(u.path.empty()||dist(u.pathGoalX,u.pathGoalY,x,y)>TileSize*1.5||u.pathIndex>=u.path.size()){if(!findPath(u,x,y)){if(!blocked(nx,u.y))u.x=nx;else if(!blocked(u.x,ny))u.y=ny;return;}}
  while(u.pathIndex<u.path.size()&&dist(u.x,u.y,u.path[u.pathIndex].first,u.path[u.pathIndex].second)<8)++u.pathIndex;
  const double tx=u.pathIndex<u.path.size()?u.path[u.pathIndex].first:x,ty=u.pathIndex<u.path.size()?u.path[u.pathIndex].second:y;const double dx=tx-u.x,dy=ty-u.y,pd=std::hypot(dx,dy);if(pd>0){const double ps=std::min(u.speed*dt,pd),sx=dx/pd*ps,sy=dy/pd*ps;auto attempt=[&](double ox,double oy){if(blocked(u.x+ox,u.y+oy))return false;u.x+=ox;u.y+=oy;return true;};if(!attempt(sx,sy)&&!attempt(sx,0)&&!attempt(0,sy)){const double px=-dy/pd*ps,py=dx/pd*ps;if(!attempt(px,py)&&!attempt(-px,-py)){u.path.clear();u.pathIndex=0;}}}
}

void Engine::spawnRaid(){
  ++wave_;raidTimer_=Realms[realmId_-1].wave;
  std::vector<const Building*> spawners;for(const auto&b:buildings_)if(b.faction==Faction::Enemy&&(b.kind==BuildingKind::Stronghold||b.kind==BuildingKind::EnemyHut))spawners.push_back(&b);
  if(spawners.empty())return;
  const Building&origin=*spawners[static_cast<size_t>(wave_)%spawners.size()];const auto keep=std::find_if(buildings_.begin(),buildings_.end(),[&](const Building&b){return b.faction==Faction::Player&&b.kind==BuildingKind::Keep;});const double destX=keep==buildings_.end()?width_*TileSize*.5:keep->x,destY=keep==buildings_.end()?height_*TileSize*.5:keep->y;
  const int raiders=2+wave_+realmId_-1,brutes=wave_/2,archers=wave_>=2?(wave_+1)/2:0;const bool bossWave=wave_==Realms[realmId_-1].waveCount;const double below=origin.y+origin.height*TileSize*.5;
  std::mt19937 rng(seed_+wave_*97);std::uniform_real_distribution<double>random(0.0,1.0);
  auto addWaveUnits=[&](UnitKind kind,int count,double spread,double depth,double hpMultiplier=1.0){for(int i=0;i<count;++i){const double x=origin.x+(random(rng)-.5)*spread,y=below+depth+random(rng)*24;addUnit(kind,Faction::Enemy,x,y);auto&u=units_.back();u.hp*=hpMultiplier;u.maxHp*=hpMultiplier;u.order=UnitOrder::Move;u.attackMove=true;u.targetX=destX+(random(rng)-.5)*120;u.targetY=destY+90+(random(rng)-.5)*60;}};
  addWaveUnits(UnitKind::Raider,raiders,80,24);addWaveUnits(UnitKind::OrcBrute,brutes,70,36);addWaveUnits(UnitKind::ShadowArcher,archers,70,44);if(bossWave)addWaveUnits(UnitKind::DreadWarlord,1,10,54,1.6);
  sound_.playWaveHorn();showBanner(bossWave?"Judgement Boss Wave "+std::to_string(wave_)+": Malakor marches!":"Raider Wave "+std::to_string(wave_)+" approaches!",5.5);
}

double Engine::nextWeatherRandom(){std::uint32_t value=weatherSeed_;value^=value<<13;value^=value>>17;value^=value<<5;weatherSeed_=value;return static_cast<double>(weatherSeed_)/4294967296.0;}
void Engine::update(double dt){if(paused_||defeated_||won_)return;const double rawDt=std::max(0.0,dt);dt=std::min(rawDt,.05)*speed_;elapsed_+=dt;if(bannerTimer_>0){bannerTimer_-=rawDt;if(bannerTimer_<=0)banner_.clear();}bool climateChanged=false;seasonTimer_-=dt;if(seasonTimer_<=0){winter_=!winter_;navTerrainDirty_=true;seasonTimer_+=180;if(winter_&&weather_==Weather::Rain)weather_=Weather::Snow;if(!winter_&&weather_==Weather::Snow)weather_=Weather::Rain;for(auto&u:units_){u.path.clear();u.pathIndex=0;}climateChanged=true;showBanner(winter_?"Winter has arrived. Lakes and rivers freeze into walkable ice.":"Summer returns. The ice thaws and open water is impassable again.",6.0);if(!winter_){for(auto&u:units_)if(tile(static_cast<int>(u.x/TileSize),static_cast<int>(u.y/TileSize)).terrain==Terrain::Water){double best=1e30,bx=u.x,by=u.y;const int ux=static_cast<int>(u.x/TileSize),uy=static_cast<int>(u.y/TileSize);for(int radius=1;radius<=12&&best==1e30;++radius)for(int dy=-radius;dy<=radius;++dy)for(int dx=-radius;dx<=radius;++dx)if(std::max(std::abs(dx),std::abs(dy))==radius){const int tx=ux+dx,ty=uy+dy;if(tx<=0||ty<=0||tx>=width_-1||ty>=height_-1)continue;const double x=(tx+.5)*TileSize,y=(ty+.5)*TileSize;if(walkable(x,y)&&std::none_of(buildings_.begin(),buildings_.end(),[&](const Building&b){return std::abs(x-b.x)<b.width*TileSize*.46&&std::abs(y-b.y)<b.height*TileSize*.46;})){const double d=dist(u.x,u.y,x,y);if(d<best){best=d;bx=x;by=y;}}}if(best<1e30){u.x=bx;u.y=by;}u.path.clear();u.pathIndex=0;}}}weatherTimer_-=dt;if(weatherTimer_<=0){const Weather previous=weather_;const bool precipitation=nextWeatherRandom()<.34;weather_=precipitation?(winter_?Weather::Snow:Weather::Rain):Weather::Clear;weatherTimer_=precipitation?28+nextWeatherRandom()*32:75+nextWeatherRandom()*80;if(previous!=weather_){climateChanged=true;showBanner(weather_==Weather::Rain?"Rain moves across the realm. Unit and building vision is reduced.":weather_==Weather::Snow?"Snow begins to fall, muffling sight across the frontier.":"The sky clears and full vision is restored.",5.0);}}if(climateChanged){updateFog();fogTimer_=0;}
  raidTimer_-=dt;if(raidTimer_<=0)spawnRaid();const bool heroAlive=std::any_of(units_.begin(),units_.end(),[](const Unit&u){return u.faction==Faction::Player&&u.kind==UnitKind::Warden;});if(!heroAlive){if(heroReviveTimer_<=0)heroReviveTimer_=20;else{heroReviveTimer_-=dt;if(heroReviveTimer_<=0){heroReviveTimer_=0;auto keep=std::find_if(buildings_.begin(),buildings_.end(),[&](const Building&b){return b.id==keepId_;});if(keep!=buildings_.end()){addUnit(UnitKind::Warden,Faction::Player,keep->x,keep->y+keep->height*TileSize*.5+30);showBanner("Radiant Warden has revived at the Keep!");}}}}updateBuildings(dt);updateUnits(dt);updateProjectiles(dt);updateEffects(dt);updateEconomy(dt);if(enemyBuildingsRemaining()==0&&!won_){defeated_=false;won_=true;unlockedRealm_=std::max(unlockedRealm_,std::min(3,realmId_+1));sound_.playVictory();showBanner("Realm secured: "+realmName_,10);}if(std::none_of(buildings_.begin(),buildings_.end(),[&](const Building&b){return b.id==keepId_;})&&!won_)defeated_=true;fogTimer_+=rawDt;if(fogTimer_>=.12){fogTimer_=0;updateFog();}}

int campaignMapDiameter(int realmId){return realmId>=1&&realmId<=3?2*Realms[realmId-1].radius:0;}
std::string name(BuildingKind k){switch(k){case BuildingKind::Keep:return "Radiant Keep";case BuildingKind::Cottage:return "Timber Cottage";case BuildingKind::LumberCamp:return "Lumber Camp";case BuildingKind::Quarry:return "Stone Mason";case BuildingKind::Windmill:return "Windmill Farm";case BuildingKind::Barracks:return "Royal Barracks";case BuildingKind::ArcheryRange:return "Archery Range";case BuildingKind::Watchtower:return "Watchtower";case BuildingKind::Blacksmith:return "Royal Blacksmith";case BuildingKind::SunSanctum:return "Sun Sanctum";case BuildingKind::StoneWall:return "Stone Wall";case BuildingKind::Stronghold:return "Dread Stronghold";case BuildingKind::EnemyHut:return "Raider War-Hut";case BuildingKind::EnemyTower:return "Dread Watchspire";}return "Unknown";}
std::string name(UnitKind k){switch(k){case UnitKind::Villager:return "Villager";case UnitKind::Warden:return "Radiant Warden";case UnitKind::Spearman:return "Royal Spearman";case UnitKind::Swordsman:return "Vanguard Knight";case UnitKind::Archer:return "Sunbow Archer";case UnitKind::Sunweaver:return "Sunweaver Mage";case UnitKind::PrismPaladin:return "Prism Paladin";case UnitKind::Raider:return "Goblin Raider";case UnitKind::OrcBrute:return "Orc War-Brute";case UnitKind::ShadowArcher:return "Shadow Cultist";case UnitKind::DreadWarlord:return "Dread Warlord";}return "Unknown";}
std::string relicName(Relic r){switch(r){case Relic::VanguardBanner:return "Vanguard Banner";case Relic::SunfeatherQuiver:return "Sunfeather Quiver";case Relic::GoldenHarvest:return "Golden Harvest";case Relic::Hearthstone:return "Hearthstone";case Relic::LionheartCrest:return "Lionheart Crest";case Relic::ArclandsConduit:return "Arclands Conduit";case Relic::RadiantPrism:return "Radiant Prism";}return "Unknown Relic";}
} // namespace radiant
