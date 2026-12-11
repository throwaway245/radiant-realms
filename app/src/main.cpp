#include "radiant/engine.hpp"
#include "radiant/user_paths.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <initializer_list>
#include <string>
#include <thread>
#include <unordered_map>
#ifdef RR_HAS_SDL
#include "radiant/sdl_compat.hpp"
#include <SDL3_image/SDL_image.h>
#include <memory>
#endif

using namespace radiant;
#if !defined(RR_HAS_SDL)
int main() {
  Engine game;
  std::cout << "Radiant Realms - C++ campaign engine (headless build)\n"
            << "Build with SDL3 to run the native game window.\n"
            << "Realm: " << game.realmName() << " | " << game.width() << "x" << game.height()
            << " tiles | " << game.units().size() << " units | " << game.nodes().size() << " finite deposits\n";
  return 0;
}
#else
namespace {
int ViewW=1280,ViewH=720;
constexpr int HeaderH=72,FooterH=116,DesignW=1280,DesignH=720;
const Technology TechList[]={Technology::Archery,Technology::WatchtowerBlueprint,Technology::BlacksmithBlueprint,Technology::KnightTraining,Technology::SanctumBlueprint,Technology::TemperedBlades,Technology::PlateArmor,Technology::ForesterAxes,Technology::PrismaticRites};
const BuildingKind BuildKeys[]={BuildingKind::Cottage,BuildingKind::LumberCamp,BuildingKind::Quarry,BuildingKind::Windmill,BuildingKind::Barracks,BuildingKind::ArcheryRange,BuildingKind::Watchtower,BuildingKind::Blacksmith,BuildingKind::SunSanctum,BuildingKind::StoneWall};
const UnitKind TrainKeys[]={UnitKind::Villager,UnitKind::Spearman,UnitKind::Swordsman,UnitKind::Archer,UnitKind::Sunweaver,UnitKind::PrismPaladin};
const char* TechNames[]={"Fletching Guild","Masonry Fortifications","Royal Ironworks","Chivalric Order","Arcane Sanctification","Tempered Sun-Steel","Radiant Plate Mail","Gilded Steel Tools","Prismatic Rites"};
const char* RealmNames[]={"Sunlit Meadowlands","Amber Crags","Obsidian Rift"};
int clampi(int x,int lo,int hi){return std::max(lo,std::min(hi,x));}
static SoundEngine& uiAudio(){static SoundEngine audio;return audio;}
static bool& audioMutedRef(){static bool muted=false;return muted;}
static bool audioMuted(){return audioMutedRef();}
static void setAudioMuted(bool muted){audioMutedRef()=muted;uiAudio().setMuted(muted);}

struct Frontend {
#ifdef RR_HAS_SDL
  struct ArtImage{RRPixmap pixmap{};int width{},height{};std::unordered_map<std::string,RRPicture> scaled;};
  std::unordered_map<std::string,ArtImage> artImages;RRPicture windowPicture{},artGhostMask{};RRRenderFormat* argbFormat{};SDL_Texture* minimapTerrain{};std::chrono::steady_clock::time_point minimapUpdated{};
#endif
  RRDisplay* display{}; RRWindow window{}; RRGC gc{}; int screen{}; Engine game;
  double camX{},camY{},zoom{1},mouseWX{},mouseWY{};double camVX{},camVY{},panDirX{},panDirY{};
  bool panUp{},panDown{},panLeft{},panRight{},dragging{},selectDragging{},attackMode{},moveMode{},placing{},flareMode{},rallyMode{};
  bool techMenu{},campaignMenu{},helpMenu{};
  BuildingKind placement{BuildingKind::LumberCamp}; WorkerRole selectedRole{WorkerRole::Wood};
  int lastX{},lastY{},selectStartX{},selectStartY{};double selectStartWX{},selectStartWY{};std::string savePath;std::unordered_map<std::string,unsigned long> colors;std::chrono::steady_clock::time_point lastUnitClick{};UnitKind lastUnitKind{UnitKind::Villager};bool hasLastUnitClick{};bool minimapDragging{},finishing{};int mouseX{},mouseY{};bool victoryShown{},defeatShown{};
  explicit Frontend(RRDisplay*d,int s,RRWindow w,RRGC g):display(d),window(w),gc(g),screen(s),game(0,0,245){
    const auto path=saveFilePath();ensureParentDirectory(path);savePath=path.string();
#ifdef RR_HAS_SDL
    const auto*visualFormat=rrRenderFindVisualFormat(display,rrDefaultVisual(display,screen));if(visualFormat)windowPicture=rrRenderCreatePicture(display,window,const_cast<RRRenderFormat*>(visualFormat),0,nullptr);argbFormat=rrRenderFindStandardFormat(display,PictStandardARGB32);RRRenderColor ghostAlpha{65535,65535,65535,51000};artGhostMask=rrRenderCreateSolidFill(display,&ghostAlpha);loadArt("arclands/Tiles/basic_nature.png","ground_detail",false,64,48,16,16,false,true);for(int column=0;column<3;++column){loadArt("arclands/Tiles/basic_nature.png",("cliff_top_"+std::to_string(column)).c_str(),false,column*16,80,16,16);loadArt("arclands/Tiles/basic_nature.png",("cliff_wall_"+std::to_string(column)).c_str(),false,column*16,96,16,16);loadArt("arclands/Tiles/basic_nature.png",("cliff_lower_"+std::to_string(column)).c_str(),false,column*16,112,16,16);}loadArt("fir_tree.png","fir_tree",false);loadArt("fir_tree.png","fir_tree_dim",true);loadArt("oak_tree.png","oak_tree",false);loadArt("oak_tree.png","oak_tree_dim",true);loadArt("stone_big.png","stone_big",false);loadArt("stone_big.png","stone_big_dim",true);loadArt("stone_small.png","stone_small",false);loadArt("stone_small.png","stone_small_dim",true);loadArt("hovel.png","cottage",false,0,0,0,0,true);loadArt("wagon.png","wagon",false);loadArt("crate.png","crate",false);loadArt("jar.png","jar",false);loadArt("mushroom.png","mushroom",false);loadArt("arclands/Characters/warden_portrait.png","warden_portrait",false);for(int frame=0;frame<11;++frame){loadArt("citizen_idle.png",("worker_idle_"+std::to_string(frame)).c_str(),false,frame*19,0,19,27);loadArt("citizen_idle_2.png",("worker_alt_idle_"+std::to_string(frame)).c_str(),false,frame*19,0,19,27);}for(int frame=0;frame<8;++frame){loadArt("citizen_walk.png",("worker_walk_"+std::to_string(frame)).c_str(),false,frame*32,0,32,30);loadArt("citizen_walk_2.png",("worker_alt_walk_"+std::to_string(frame)).c_str(),false,frame*32,0,32,30);loadArt("arclands/Characters/citizen_mine.png",("worker_work_"+std::to_string(frame)).c_str(),false,frame*51,0,51,28);loadArt("arclands/Characters/citizen_mine_2.png",("worker_alt_work_"+std::to_string(frame)).c_str(),false,frame*51,0,51,28);loadArt("spearknight_walk.png",("knight_walk_"+std::to_string(frame)).c_str(),false,frame*48,0,48,33);}for(int frame=0;frame<12;++frame)loadArt("spearknight_idle.png",("knight_idle_"+std::to_string(frame)).c_str(),false,frame*46,0,46,32);
    // Arc Lands teaser-pack sprites that were bundled but not yet drawn: the
    // Dread Horde's slime creatures and three dedicated building atlases.
    for(int frame=0;frame<9;++frame)loadArt("arclands/Characters/slime_idle.png",("slime_idle_"+std::to_string(frame)).c_str(),false,frame*27,0,27,17);
    for(int frame=0;frame<11;++frame)loadArt("arclands/Characters/slime_attack.png",("slime_attack_"+std::to_string(frame)).c_str(),false,frame*18,0,18,16);
    for(int frame=0;frame<9;++frame)loadArt("arclands/Characters/slime_hurt.png",("slime_hurt_"+std::to_string(frame)).c_str(),false,frame*15,0,15,18);
    loadArt("arclands/Buildings/tent.png","barracks",false);
    loadArt("arclands/Buildings/sanctuary.png","sunsanctum",false);
    loadArt("arclands/Buildings/wooden_wall.png","wooden_wall",false);
    // Complete Arc Lands teaser-pack integration: the sapling (one of the six
    // resource sprites) and the 9-glyph resource icon strip were bundled but
    // never drawn. Wire both in so the whole pack is exercised by the game.
    loadArt("arclands/Resources/sapling.png","sapling",false);
    for(int r=0;r<9;++r)loadArt("arclands/Icons/resources.png",("res_"+std::to_string(r)).c_str(),false,r*16,0,16,16);
    minimapTerrain=SDL_CreateTexture(display->renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STATIC,200,108);if(minimapTerrain)SDL_SetTextureBlendMode(minimapTerrain,SDL_BLENDMODE_NONE);
#endif
    if(!game.load(savePath))game.startRealm(1);centerOnKeep();
  }
  ~Frontend(){
#ifdef RR_HAS_SDL
    for(auto&entry:artImages){for(const auto&scaled:entry.second.scaled)rrRenderFreePicture(display,scaled.second);if(entry.second.pixmap)rrFreePixmap(display,entry.second.pixmap);}if(windowPicture)rrRenderFreePicture(display,windowPicture);if(artGhostMask)rrRenderFreePicture(display,artGhostMask);if(minimapTerrain)SDL_DestroyTexture(minimapTerrain);
#endif
  }
#ifdef RR_HAS_SDL
  bool loadArt(const char*file,const char*key,bool dim,int cropX=0,int cropY=0,int cropW=0,int cropH=0,bool hearth=false,bool keyedGrass=false){
    const std::string path=std::string(RR_ART_DIR)+"/"+file;SDL_Surface*source=IMG_Load(path.c_str());if(!source)return false;
    // SDL3 dropped SDL_ConvertSurfaceFormat and SDL_MUSTLOCK: surfaces can be
    // converted in place by format and are always lockable.
    SDL_Surface*rgba=(source->format==SDL_PIXELFORMAT_RGBA32)?source:SDL_ConvertSurface(source,SDL_PIXELFORMAT_RGBA32);if(rgba!=source)SDL_DestroySurface(source);if(!rgba)return false;
    if(cropW<=0)cropW=rgba->w;if(cropH<=0)cropH=rgba->h;
    if(cropX<0||cropY<0||cropW<=0||cropH<=0||cropX+cropW>rgba->w||cropY+cropH>rgba->h){SDL_DestroySurface(rgba);return false;}
    RRPixmap pixmap=rrCreatePixmap(display,window,cropW,cropH,32);if(!pixmap){SDL_DestroySurface(rgba);return false;}
    RRImage image{};image.width=cropW;image.height=cropH;image.data=static_cast<char*>(std::calloc(static_cast<size_t>(cropW)*cropH,4));
    if(!image.data){rrFreePixmap(display,pixmap);SDL_DestroySurface(rgba);return false;}
    SDL_LockSurface(rgba);
    for(int y=0;y<cropH;++y)for(int x=0;x<cropW;++x){Uint32 pixel=*reinterpret_cast<Uint32*>(static_cast<Uint8*>(rgba->pixels)+(y+cropY)*rgba->pitch+(x+cropX)*4);Uint8 r,g,b,a;SDL_GetRGBA(pixel,SDL_GetPixelFormatDetails(rgba->format),nullptr,&r,&g,&b,&a);if(keyedGrass&&std::abs(static_cast<int>(r)-110)<3&&std::abs(static_cast<int>(g)-173)<3&&std::abs(static_cast<int>(b)-87)<3)a=0;if(dim){r=static_cast<Uint8>(r*.48+34);g=static_cast<Uint8>(g*.48+34);b=static_cast<Uint8>(b*.48+38);}else if(hearth&&b>r+37&&g>r+13&&r<112){const Uint8 oldR=r,oldB=b;r=std::min(255,static_cast<int>(oldR*.54+oldB*.54+49));g=std::min(255,static_cast<int>(g*.65+11));b=std::min(255,static_cast<int>(oldB*.32+16));}rrPutPixel(&image,x,y,(static_cast<unsigned>(a)<<24)|(static_cast<unsigned>(r)<<16)|(static_cast<unsigned>(g)<<8)|b);}
    SDL_UnlockSurface(rgba);SDL_DestroySurface(rgba);rrUploadImage(display,pixmap,gc,&image,0,0,0,0,cropW,cropH);std::free(image.data);artImages[key]={pixmap,cropW,cropH,{}};return true;
  }
  bool drawArt(const std::string&key,int x,int y,int w,int h,bool flip=false,double opacity=1.0){ auto it=artImages.find(key);if(it==artImages.end()||!windowPicture||w<=0||h<=0)return false;auto&a=it->second;const std::string variant=std::to_string(w)+"x"+std::to_string(h)+(flip?"f":"n");auto cached=a.scaled.find(variant);RRPicture picture;if(cached!=a.scaled.end())picture=cached->second;else{const double sx=static_cast<double>(a.width)/w,sy=static_cast<double>(a.height)/h;RRTransform transform={{{rrDoubleToFixed(flip?-sx:sx),0,rrDoubleToFixed(flip?a.width:0)},{0,rrDoubleToFixed(sy),0},{0,0,rrDoubleToFixed(1)}}};picture=rrRenderCreatePicture(display,a.pixmap,argbFormat,0,nullptr);rrRenderSetPictureTransform(display,picture,&transform);rrRenderSetPictureFilter(display,picture,FilterNearest,nullptr,0);a.scaled.emplace(variant,picture);}rrRenderComposite(display,PictOpOver,picture,opacity<.999?artGhostMask:None,windowPicture,0,0,0,0,x,y,w,h);return true;}
#endif
  unsigned long color(const char*hex){if(!hex)hex="#000000";return color(std::string(hex));}
  unsigned long color(const std::string&hex){auto it=colors.find(hex);if(it!=colors.end())return it->second;RRColor c{};auto cmap=rrDefaultPalette(display,screen);if(!rrParseColor(display,cmap,hex.c_str(),&c)||!rrAllocateColor(display,cmap,&c))return rrBlack(display,screen);colors[hex]=c.pixel;return c.pixel;}
  void rect(int x,int y,int w,int h,const char*fill,const char*outline=nullptr){rrSetColor(display,gc,color(fill));rrFillRect(display,window,gc,x,y,std::max(1,w),std::max(1,h));if(outline){rrSetColor(display,gc,color(outline));rrDrawRect(display,window,gc,x,y,std::max(1,w),std::max(1,h));}}
  void text(int x,int y,const std::string&s,const char*shade="#f2e5c5"){rrSetColor(display,gc,color(shade));rrDrawText(display,window,gc,x,y,s.c_str(),static_cast<int>(s.size()));}
  void line(int x1,int y1,int x2,int y2,const char*shade){rrSetColor(display,gc,color(shade));rrDrawLine(display,window,gc,x1,y1,x2,y2);}
  void polygon(RRPoint*points,int count,const char*fill,const char*outline){rrSetColor(display,gc,color(fill));rrFillPolygon(display,window,gc,points,count,Convex,CoordModeOrigin);if(outline){rrSetColor(display,gc,color(outline));rrDrawLines(display,window,gc,points,count,CoordModeOrigin);rrDrawLine(display,window,gc,points[count-1].x,points[count-1].y,points[0].x,points[0].y);}}
  void circle(int x,int y,int r,const char*fill,const char*outline=nullptr){rrSetColor(display,gc,color(fill));rrFillEllipse(display,window,gc,x-r,y-r,r*2,r*2,0,360*64);if(outline){rrSetColor(display,gc,color(outline));rrDrawEllipse(display,window,gc,x-r,y-r,r*2,r*2,0,360*64);}}
  double viewZoom()const{return zoom*std::max({1.0,static_cast<double>(ViewW)/DesignW,static_cast<double>(ViewH)/DesignH});}
  const char*fogTerrainShade(Terrain terrain)const{switch(terrain){case Terrain::Grass:return "#42414a";case Terrain::Meadow:return "#4d4c56";case Terrain::Dirt:return "#45444d";case Terrain::Cobble:return "#403f48";case Terrain::Water:return "#302f39";case Terrain::Hill:return "#4b4a54";case Terrain::Cliff:return "#383740";case Terrain::Ramp:return "#53525c";case Terrain::Sand:return "#57565f";case Terrain::Corrupted:return "#2a2932";case Terrain::Void:return "#080a10";}return "#34323c";}
  bool visible(double x,double y)const{return game.tile(static_cast<int>(x/TileSize),static_cast<int>(y/TileSize)).visible;}
  bool visible(const Building&b)const{const double hx=b.width*TileSize*.5-3,hy=b.height*TileSize*.5-3;return visible(b.x,b.y)||visible(b.x-hx,b.y-hy)||visible(b.x+hx,b.y-hy)||visible(b.x-hx,b.y+hy)||visible(b.x+hx,b.y+hy);}
  void clampCamera(){const double z=viewZoom(),vw=ViewW/z,vh=ViewH/z,cx=camX+vw*.5,cy=camY+vh*.5,dx=cx-game.width()*TileSize*.5,dy=cy-game.height()*TileSize*.5,d=std::hypot(dx,dy),limit=std::min(game.width(),game.height())*TileSize*.5-80;if(d>limit&&d>0){const double scale=limit/d;camX=game.width()*TileSize*.5+dx*scale-vw*.5;camY=game.height()*TileSize*.5+dy*scale-vh*.5;}}
  void resizeView(int width,int height){const double oldZoom=viewZoom(),centerX=camX+ViewW/(2*oldZoom),centerY=camY+ViewH/(2*oldZoom);ViewW=std::max(DesignW,width);ViewH=std::max(DesignH,height);const double z=viewZoom();camX=centerX-ViewW/(2*z);camY=centerY-ViewH/(2*z);clampCamera();}
  void centerOnKeep(){for(const auto&b:game.buildings())if(b.id==game.keepId()){const double z=viewZoom();camX=b.x-ViewW*.5/z;camY=b.y-ViewH*.52/z;clampCamera();return;}}
  void worldAt(int x,int y){const double z=viewZoom();mouseWX=camX+x/z;mouseWY=camY+y/z;}
  bool mouseInsideWorld()const{const double z=viewZoom();const double x=(mouseWX-camX)*z,y=(mouseWY-camY)*z;return x>=0&&x<ViewW&&y>=HeaderH+24&&y<ViewH-FooterH;}
  std::uint32_t terrainHash(std::uint32_t x,std::uint32_t y)const{std::uint32_t h=(x+373u)*0x1f123bb5u^((y+419u)*0x5f356495u);h=(h^(h>>15))*0x85ebca6bu;return h^(h>>13);}
  void drawTerrainDetails(Terrain terrain,int tx,int ty,int sx,int sy,int sz,double z,bool inSight){
    if(terrain==Terrain::Water||terrain==Terrain::Void)return;
    const char*light="#779452";const char*dark="#577345";
    switch(terrain){case Terrain::Grass:light=inSight?"#789451":"#494852";dark=inSight?"#587648":"#393a43";break;case Terrain::Meadow:light=inSight?"#a1b466":"#55545e";dark=inSight?"#6e8d4e":"#44444d";break;case Terrain::Dirt:light=inSight?"#ad8859":"#4b484e";dark=inSight?"#806744":"#3c3b43";break;case Terrain::Cobble:light=inSight?"#969181":"#46454d";dark=inSight?"#625f57":"#393840";break;case Terrain::Hill:light=inSight?"#a0ad5c":"#55545d";dark=inSight?"#627447":"#414149";break;case Terrain::Cliff:light=inSight?"#887562":"#3e3c42";dark=inSight?"#534d47":"#34333a";break;case Terrain::Ramp:light=inSight?"#c4ae6e":"#53515a";dark=inSight?"#8d8056":"#424149";break;case Terrain::Sand:light=inSight?"#c4aa72":"#58565e";dark=inSight?"#a5895a":"#49484f";break;case Terrain::Corrupted:light=inSight?"#67566a":"#34313b";dark=inSight?"#433848":"#2b2932";break;default:break;}
    const int pixel=std::max(1,static_cast<int>(std::round(z))),span=std::max(1,sz-6*pixel);
    for(std::uint32_t i=0;i<2;++i){const auto h=terrainHash(static_cast<std::uint32_t>(tx*7)+i,static_cast<std::uint32_t>(ty*11)+i*3);const int px=sx+2*pixel+static_cast<int>(h%static_cast<std::uint32_t>(span)),py=sy+2*pixel+static_cast<int>((h>>9)%static_cast<std::uint32_t>(span));rect(px,py,static_cast<int>((1+h%2)*pixel),pixel,(h&4)?light:dark);}
    if(terrain==Terrain::Cobble){const int seam=sy+static_cast<int>((terrainHash(tx,ty)>>5)%static_cast<std::uint32_t>(std::max(1,sz/2)));line(sx+2*pixel,seam,sx+sz-2*pixel,seam,inSight?"#625f57":"#393840");}
  }
  int hillFaceRow(int tx,int ty)const{if(game.tile(tx,ty).terrain!=Terrain::Cliff)return -1;for(int k=1;k<=2;++k){const Terrain above=game.tile(tx,ty-k).terrain;if(above==Terrain::Hill||above==Terrain::Ramp)return k-1;if(above!=Terrain::Cliff)return -1;}return -1;}
  void drawHillFace(int tx,int ty,int sx,int sy,int sz,double z,bool inSight,int row){const int p=std::max(1,static_cast<int>(std::round(z))),lip=std::max(2,(row==0?4:2)*p);const char*rock=inSight?"#77727a":"#403f48";const char*seam=inSight?"#514d59":"#34333c";const char*light=inSight?"#aaa18d":"#514e56";const char*grass=inSight?"#687e4d":"#3e4047";rect(sx,sy,sz,sz,rock);rect(sx,sy,sz,lip,grass);line(sx,sy+lip-1,sx+sz-1,sy+lip-1,inSight?"#9ba565":"#55545b");const bool endW=hillFaceRow(tx-1,ty)<0,endE=hillFaceRow(tx+1,ty)<0;if(endW)line(sx,sy+lip,sx,sy+sz-1,"#292833");if(endE)line(sx+sz-1,sy+lip,sx+sz-1,sy+sz-1,"#292833");for(int course=1;course<=3;++course){const int yy=sy+lip+course*std::max(4,6*p);if(yy<sy+sz-2){line(sx+(endW?2*p:p),yy,sx+sz-(endE?2*p:p),yy,seam);const auto h=terrainHash(static_cast<std::uint32_t>(tx+course*13),static_cast<std::uint32_t>(ty*7+course));const int joint=sx+static_cast<int>(h%static_cast<std::uint32_t>(std::max(1,sz-4*p)))+2*p;if(joint<sx+sz-2*p)line(joint,yy-std::max(2,3*p),joint,yy,seam);}}line(sx,sy+sz-1,sx+sz-1,sy+sz-1,"#292833");rect(sx+std::max(1,2*p),sy+lip+std::max(2,2*p),std::max(2,3*p),std::max(1,p),light);}
  // Screen-space edge haze that darkens the outer frontier, echoing the
  // browser prototype's world vignette.
  void drawVignette(){
    const int band=std::min(90,ViewH/9);
    for(int i=0;i<band;++i){
      const int alpha=i*90/band;
      fadeRect(0,HeaderH+i,ViewW,1,alpha);
      fadeRect(0,ViewH-1-i,ViewW,1,alpha);
    }
    const int side=std::min(70,ViewW/16);
    for(int i=0;i<side;++i){
      const int alpha=i*60/side;
      fadeRect(i,HeaderH,1,ViewH-HeaderH,alpha/2);
      fadeRect(ViewW-1-i,HeaderH,1,ViewH-HeaderH,alpha/2);
    }
  }
  void fadeRect(int x,int y,int w,int h,int alpha){
    if(alpha<=0||w<=0||h<=0)return;
    SDL_SetRenderDrawBlendMode(display->renderer,SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(display->renderer,16,22,30,static_cast<Uint8>(std::max(0,std::min(255,alpha*255/100))));
    SDL_FRect r{static_cast<float>(x),static_cast<float>(y),static_cast<float>(w),static_cast<float>(h)};SDL_RenderFillRect(display->renderer,&r);
    SDL_SetRenderDrawBlendMode(display->renderer,SDL_BLENDMODE_NONE);
  }
  // Gentle blue haze hugging the circular world rim so the horizon reads deep.
  void drawDistanceHaze(){
    const double z=viewZoom();
    const double worldCx=game.width()*TileSize*.5,worldCy=game.height()*TileSize*.5,worldRadius=std::min(game.width(),game.height())*TileSize*.5;
    const int cx=static_cast<int>(std::round((worldCx-camX)*z)),cy=static_cast<int>(std::round((worldCy-camY)*z)),radius=static_cast<int>(std::round(worldRadius*z));
    const int inner=std::max(4,radius-4),outer=radius+std::max(3,static_cast<int>(3*z));
    SDL_SetRenderDrawBlendMode(display->renderer,SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(display->renderer,23,35,46,46);
    for(int ring=inner;ring<=outer;++ring)for(int a=0;a<360;a+=2){const double rad=a*3.14159265358979/180;SDL_RenderPoint(display->renderer,static_cast<float>(cx+static_cast<int>(ring*std::cos(rad))),static_cast<float>(cy+static_cast<int>(ring*std::sin(rad))));}
    SDL_SetRenderDrawBlendMode(display->renderer,SDL_BLENDMODE_NONE);
  }
  // Frontier I's Azure Ford bridge: cobbled stone curbs with worn timber planks.
  void drawAzureFordBridge(double z){
    const auto keep=std::find_if(game.buildings().begin(),game.buildings().end(),[&](const Building&b){return b.id==game.keepId();});
    if(keep==game.buildings().end())return;
    const std::pair<double,double> planks[]={{3.35,.98},{4.45,1.02},{5.55,1.06},{3.9,1.62},{5.0,1.66}};
    for(const auto&p:planks){
      const double wx=keep->x+p.first*TileSize,wy=keep->y+p.second*TileSize;
      const int tx=static_cast<int>(wx/TileSize),ty=static_cast<int>(wy/TileSize);
      if(tx<0||ty<0||tx>=game.width()||ty>=game.height()||!game.tile(tx,ty).seen)continue;
      const int x=static_cast<int>((wx-camX)*z),y=static_cast<int>((wy-camY)*z),w=static_cast<int>(44*z),h=static_cast<int>(15*z);
      rect(x-w/2,y-h/2,w,h,"#6b4c3c","#3a2f2c");
      for(int i=1;i<4;++i)line(x-w/2+2,y-h/2+i*h/4,x+w/2-2,y-h/2+i*h/4,"#8a654c");
      rect(x-w/2,y-h/2,2,std::max(2,h),"#a8927a");rect(x+w/2-2,y-h/2,2,std::max(2,h),"#a8927a");
    }
  }
  bool onMinimap(int x,int y)const{const int mapW=196,mapH=104,px=ViewW-mapW-24,py=HeaderH+118;return x>=px-2&&x<px+mapW+2&&y>=py-2&&y<py+mapH+2;}
  void panFromMinimap(int x,int y){const int mapW=196,mapH=104,px=ViewW-mapW-24,py=HeaderH+118;const double wx=(x-px)*game.width()*TileSize/mapW,wy=(y-py)*game.height()*TileSize/mapH;const double z=viewZoom();camX=wx-ViewW/(2*z);camY=wy-ViewH/(2*z);clampCamera();}
  const Building* selectedBuilding()const{for(const auto&b:game.buildings())if(b.id==game.selectedBuildingId())return &b;return nullptr;}
  void drawBuildingRange(){const auto*b=selectedBuilding();if(!b||!visible(*b))return;double range=b->kind==BuildingKind::Watchtower?275:b->kind==BuildingKind::Stronghold?255:b->kind==BuildingKind::EnemyTower?250:0;if(range<=0)return;if(game.tile(static_cast<int>(b->x/TileSize),static_cast<int>(b->y/TileSize)).terrain==Terrain::Hill)range+=48;const double z=viewZoom();const int x=static_cast<int>((b->x-camX)*z),y=static_cast<int>((b->y-camY)*z),r=static_cast<int>(range*z);rrSetLineStyle(display,gc,std::max(1u,static_cast<unsigned>(2*z)),LineOnOffDash,CapButt,JoinMiter);rrSetDashes(display,gc,0,"\x06\x06",2);rrSetColor(display,gc,color("#d9c86b"));rrDrawEllipse(display,window,gc,x-r,y-r,static_cast<unsigned>(r*2),static_cast<unsigned>(r*2),0,360*64);rrSetLineStyle(display,gc,0,LineSolid,CapButt,JoinMiter);}
  void drawBuildingSelection(){const auto*b=selectedBuilding();if(!b||!visible(*b))return;const double z=viewZoom();const int cx=static_cast<int>((b->x-camX)*z),cy=static_cast<int>((b->y-camY)*z),hx=static_cast<int>(b->width*TileSize*z/2),hy=static_cast<int>(b->height*TileSize*z/2);const char*shade=b->faction==Faction::Player?"#f8e5a9":"#d86b6a";for(int dx:{-1,1})for(int dy:{-1,1}){const int x=cx+dx*hx,y=cy+dy*hy;line(x+(dx>0?-15:0),y,x+(dx>0?1:16),y,shade);line(x,y+(dy>0?-11:0),x,y+(dy>0?1:12),shade);}}
  void drawGroundEffects(){const double z=viewZoom();for(const auto&e:game.groundEffects())if(visible(e.x,e.y)){const double progress=1.0-e.life/std::max(.001,e.maxLife),scale=e.kind==GroundEffectKind::SolarFlare?.72+.28*progress:.4+.7*progress;const int x=static_cast<int>((e.x-camX)*z),y=static_cast<int>((e.y-camY)*z),rx=std::max(2,static_cast<int>(std::round(e.radius*scale*z))),ry=e.kind==GroundEffectKind::SolarFlare?rx:std::max(2,static_cast<int>(std::round(e.radius*.65*scale*z)));rrSetLineStyle(display,gc,std::max(1u,static_cast<unsigned>(std::round((e.kind==GroundEffectKind::SolarFlare?4:3)*z))),LineSolid,CapButt,JoinMiter);rrSetColor(display,gc,color(e.color));rrDrawEllipse(display,window,gc,x-rx,y-ry,static_cast<unsigned>(rx*2),static_cast<unsigned>(ry*2),0,360*64);if(e.kind==GroundEffectKind::SolarFlare){rrSetColor(display,gc,color("#fff4c4"));line(x-7*static_cast<int>(z),y,x+7*static_cast<int>(z),y,"#fff4c4");line(x,y-7*static_cast<int>(z),x,y+7*static_cast<int>(z),"#fff4c4");}rrSetLineStyle(display,gc,0,LineSolid,CapButt,JoinMiter);}}
  void drawProjectiles(){const double z=viewZoom();for(const auto&p:game.projectiles())if(visible(p.x,p.y)){const int x=static_cast<int>((p.x-camX)*z),y=static_cast<int>((p.y-camY)*z);const char*shade=p.kind==UnitKind::Sunweaver?"#d6a7ff":p.faction==Faction::Enemy?"#d9827c":"#f5df9a";if(p.kind==UnitKind::Sunweaver){circle(x,y,std::max(4,static_cast<int>(5*z)),"#553b75","#342b3d");circle(x,y,std::max(2,static_cast<int>(3*z)),"#f3d8ff","#a989cf");}else{const double dx=p.targetX-p.x,dy=p.targetY-p.y,len=std::max(1.0,std::hypot(dx,dy)),ux=dx/len,uy=dy/len,px=-uy,py=ux;const int tailX=x-static_cast<int>(ux*7*z),tailY=y-static_cast<int>(uy*7*z),tipX=x+static_cast<int>(ux*3*z),tipY=y+static_cast<int>(uy*3*z);line(tailX+static_cast<int>(px*2*z),tailY+static_cast<int>(py*2*z),tipX+static_cast<int>(px*2*z),tipY+static_cast<int>(py*2*z),"#393239");line(tailX,tailY,tipX,tipY,shade);line(tipX,tipY,tipX-static_cast<int>((ux+px*.8)*4*z),tipY-static_cast<int>((uy+py*.8)*4*z),"#f0e2c1");line(tipX,tipY,tipX-static_cast<int>((ux-px*.8)*4*z),tipY-static_cast<int>((uy-py*.8)*4*z),shade);}}}
  void drawEffects(){const double z=viewZoom();for(const auto&p:game.particles())if(visible(p.x,p.y)){const int x=static_cast<int>((p.x-camX)*z),y=static_cast<int>((p.y-camY-p.z)*z),size=std::max(1,static_cast<int>(std::round(p.size*z)));rect(x-1,y-1,size+2,size+2,"#28262d");rect(x,y,size,size,p.color.c_str());}for(const auto&t:game.floatingTexts())if(visible(t.x,t.y+20)){const int x=static_cast<int>((t.x-camX)*z),y=static_cast<int>((t.y-camY)*z);text(x+1,y+1,t.text,"#28262d");text(x,y,t.text,t.color.c_str());}}
  void drawWorld(){

    const double z=viewZoom();rect(0,0,ViewW,ViewH,"#10151b");
    const int left=clampi(static_cast<int>(camX/TileSize)-1,0,game.width()-1),top=clampi(static_cast<int>(camY/TileSize)-1,0,game.height()-1);
    const int right=clampi(static_cast<int>((camX+ViewW/z)/TileSize)+2,0,game.width()),bottom=clampi(static_cast<int>((camY+ViewH/z)/TileSize)+2,0,game.height());
    for(int ty=top;ty<bottom;++ty)for(int tx=left;tx<right;++tx){const auto&t=game.tile(tx,ty);const int sx=static_cast<int>((tx*TileSize-camX)*z),sy=static_cast<int>((ty*TileSize-camY)*z),sz=std::max(1,static_cast<int>(TileSize*z+1));
      if(!t.seen||t.terrain==Terrain::Void){rect(sx,sy,sz,sz,"#080a10");continue;}
      // Lay down an atlas-derived opaque ground first; transparent flecks from
      // the atlas are optional overlays, never mismatched opaque atlas cells.
      const char*base="#6EAD57";switch(t.terrain){case Terrain::Meadow:case Terrain::Sand:base="#B1C34F";break;case Terrain::Water:base=game.winter()?"#B1C34F":"#4C6389";break;case Terrain::Cliff:base="#67657E";break;case Terrain::Corrupted:base="#528F86";break;case Terrain::Dirt:base="#6EAD57";break;default:break;}
      if(t.terrain==Terrain::Hill||t.terrain==Terrain::Ramp)base="#B1C34F";
      if(!t.visible)base=fogTerrainShade(t.terrain);rect(sx,sy,sz,sz,base);
#ifdef RR_HAS_SDL
      if(t.visible&&t.terrain!=Terrain::Cliff&&t.terrain!=Terrain::Water&&t.terrain!=Terrain::Void&&terrainHash(static_cast<std::uint32_t>(tx),static_cast<std::uint32_t>(ty))%4u==0)drawArt("ground_detail",sx,sy,sz,sz);
      if(t.terrain==Terrain::Cliff){const bool aboveHill=game.tile(tx,ty-1).terrain==Terrain::Hill||game.tile(tx,ty-1).terrain==Terrain::Ramp;const bool aboveCliff=game.tile(tx,ty-1).terrain==Terrain::Cliff;const bool west=game.tile(tx-1,ty).terrain==Terrain::Cliff;const bool east=game.tile(tx+1,ty).terrain==Terrain::Cliff;const int column=!west?0:!east?2:1;const int row=aboveHill?0:aboveCliff?1:2;drawArt((row==0?"cliff_top_":row==1?"cliff_wall_":"cliff_lower_")+std::to_string(column),sx,sy,sz,sz);}
#endif
      if(!t.visible)rect(sx,sy,sz,sz,fogTerrainShade(t.terrain));
    }
    if(game.realmId()==1)drawAzureFordBridge(z);
    drawDistanceHaze();
    drawBuildingRange();drawGroundEffects();const double sortStart=camY-180,sortEnd=camY+ViewH/z+120,sortStep=12.0/z;for(double layerY=sortStart;layerY<sortEnd;layerY+=sortStep){drawFrontierProps(layerY,layerY+12);drawNodes(layerY,layerY+12);drawBuildings(layerY,layerY+12);drawUnits(layerY,layerY+12);}drawBuildingSelection();drawProjectiles();drawEffects();
    if(placing&&mouseInsideWorld()){const auto footprint=specFootprint(placement);const int w=std::max(10,static_cast<int>(footprint.first*TileSize*z)),h=std::max(10,static_cast<int>(footprint.second*TileSize*z)),x=static_cast<int>((mouseWX-camX)*z),y=static_cast<int>((mouseWY-camY)*z);const bool valid=game.canPlace(placement,mouseWX,mouseWY)&&game.canAfford(placement);rect(x-w/2,y-h/2,w,h,valid?"#607d48":"#8f4d4d",valid?"#d0df8e":"#e7a09a");
#ifdef RR_HAS_SDL
      if(placement==BuildingKind::Cottage){const auto art=artImages.find("cottage");if(art!=artImages.end()){const int cw=static_cast<int>(art->second.width*z),ch=static_cast<int>(art->second.height*z);drawArt("cottage",x-cw/2,y+h/2-ch,cw,ch,false,.78);}}
#endif
    }
    if(flareMode&&mouseInsideWorld()){const int x=static_cast<int>((mouseWX-camX)*z),y=static_cast<int>((mouseWY-camY)*z);rrSetColor(display,gc,color("#ffe17a"));rrDrawEllipse(display,window,gc,x-static_cast<int>(118*z),y-static_cast<int>(118*z),static_cast<unsigned>(236*z),static_cast<unsigned>(236*z),0,360*64);}
    if(selectDragging){const int x=std::min(selectStartX,static_cast<int>((mouseWX-camX)*z)),y=std::min(selectStartY,static_cast<int>((mouseWY-camY)*z));const int w=std::abs(selectStartX-static_cast<int>((mouseWX-camX)*z)),h=std::abs(selectStartY-static_cast<int>((mouseWY-camY)*z));rrSetColor(display,gc,color("#f0d17b"));rrDrawRect(display,window,gc,x,y,w,h);}
    const double worldCx=game.width()*TileSize*.5,worldCy=game.height()*TileSize*.5,worldRadius=std::min(game.width(),game.height())*TileSize*.5;
    const int radius=static_cast<int>(std::round(worldRadius*z)),cx=static_cast<int>(std::round((worldCx-camX)*z)),cy=static_cast<int>(std::round((worldCy-camY)*z));
    rrSetLineStyle(display,gc,std::max(1u,static_cast<unsigned>(std::round(6*z))),LineSolid,CapButt,JoinMiter);
    rrSetColor(display,gc,color("#34312f"));rrDrawEllipse(display,window,gc,cx-radius,cy-radius,static_cast<unsigned>(radius*2),static_cast<unsigned>(radius*2),0,360*64);
    rrSetLineStyle(display,gc,0,LineSolid,CapButt,JoinMiter);
    drawWeather();
    drawVignette();
  }
  double trainingTime(UnitKind k)const{switch(k){case UnitKind::Villager:return 5;case UnitKind::Warden:return 12;case UnitKind::Spearman:return 6;case UnitKind::Swordsman:return 8;case UnitKind::Archer:return 6.5;case UnitKind::Sunweaver:return 9;case UnitKind::PrismPaladin:return 12;default:return 1;}}
  std::pair<int,int> specFootprint(BuildingKind b)const{switch(b){case BuildingKind::Keep:case BuildingKind::Stronghold:return {3,3};case BuildingKind::Barracks:case BuildingKind::ArcheryRange:case BuildingKind::SunSanctum:return {3,2};case BuildingKind::StoneWall:return {1,1};default:return {2,2};}}
  void drawWeather(){
    if(game.weather()==Weather::Clear)return;
    const bool snow=game.weather()==Weather::Snow;
    const int count=std::min(snow?90:130,static_cast<int>(std::ceil(static_cast<double>(ViewW)*ViewH/(snow?16000:10000))));
    auto pixelHash=[](std::uint32_t x,std::uint32_t y){std::uint32_t h=(x+373u)*0x1f123bb5u^((y+419u)*0x5f356495u);h=(h^(h>>15))*0x85ebca6bu;return h^(h>>13);};
    const double time=game.elapsed(),cx=(game.width()*TileSize*.5-camX)*viewZoom(),cy=(game.height()*TileSize*.5-camY)*viewZoom(),radius=std::min(game.width(),game.height())*TileSize*.5*viewZoom();
    for(int i=0;i<count;++i){const std::uint32_t seed=pixelHash(static_cast<std::uint32_t>(i),static_cast<std::uint32_t>(game.realmId()));double fx,fy;
      if(snow){const double speed=34+seed%28;fx=std::fmod((seed%static_cast<unsigned>(std::max(1,ViewW+70)))+std::sin(time*.8+i)*21+ViewW+35,ViewW+70)-35;fy=std::fmod(((seed>>9)%static_cast<unsigned>(std::max(1,ViewH+50)))+time*speed,ViewH+50)-25;}
      else{fx=std::fmod((seed%static_cast<unsigned>(std::max(1,ViewW+90)))+time*92,ViewW+90)-45;fy=std::fmod(((seed>>9)%static_cast<unsigned>(std::max(1,ViewH+80)))+time*390,ViewH+80)-40;}
      const int x=static_cast<int>(std::round(fx)),y=static_cast<int>(std::round(fy));if(y<=HeaderH||y>=ViewH-FooterH||std::hypot(x-cx,y-cy)>radius)continue;
      if(snow){const int size=i%4==0?3:2;rect(x,y,size,size,"#e4e8de");}else line(x,y,x-3,y+12,"#8faeb7");
    }
  }
  void drawTree(int x,int y,int s,bool inSight,bool oak){
    rect(x-2*s,y-9*s,5*s,10*s,inSight?"#73533b":"#3f342e","#342f2d");
    if(oak){
      RRPoint outer[]={{static_cast<short>(x),static_cast<short>(y-31*s)},{static_cast<short>(x+7*s),static_cast<short>(y-28*s)},{static_cast<short>(x+13*s),static_cast<short>(y-23*s)},{static_cast<short>(x+16*s),static_cast<short>(y-17*s)},{static_cast<short>(x+17*s),static_cast<short>(y-10*s)},{static_cast<short>(x+14*s),static_cast<short>(y-5*s)},{static_cast<short>(x-14*s),static_cast<short>(y-5*s)},{static_cast<short>(x-17*s),static_cast<short>(y-10*s)},{static_cast<short>(x-16*s),static_cast<short>(y-17*s)},{static_cast<short>(x-13*s),static_cast<short>(y-23*s)},{static_cast<short>(x-7*s),static_cast<short>(y-28*s)}};
      polygon(outer,11,inSight?"#344d3e":"#29352e","#202d2b");
      RRPoint inner[]={{static_cast<short>(x),static_cast<short>(y-28*s)},{static_cast<short>(x+11*s),static_cast<short>(y-23*s)},{static_cast<short>(x+14*s),static_cast<short>(y-16*s)},{static_cast<short>(x+13*s),static_cast<short>(y-9*s)},{static_cast<short>(x-13*s),static_cast<short>(y-9*s)},{static_cast<short>(x-14*s),static_cast<short>(y-16*s)},{static_cast<short>(x-11*s),static_cast<short>(y-23*s)}};
      polygon(inner,7,inSight?"#608251":"#3b4c3d",nullptr);
      rect(x-8*s,y-24*s,5*s,4*s,inSight?"#86a65a":"#4a5745");rect(x+2*s,y-20*s,7*s,4*s,inSight?"#779a53":"#465440");
    }else{
      RRPoint outer[]={{static_cast<short>(x),static_cast<short>(y-39*s)},{static_cast<short>(x+5*s),static_cast<short>(y-30*s)},{static_cast<short>(x+8*s),static_cast<short>(y-24*s)},{static_cast<short>(x+10*s),static_cast<short>(y-17*s)},{static_cast<short>(x+12*s),static_cast<short>(y-8*s)},{static_cast<short>(x+10*s),static_cast<short>(y-5*s)},{static_cast<short>(x-10*s),static_cast<short>(y-5*s)},{static_cast<short>(x-12*s),static_cast<short>(y-8*s)},{static_cast<short>(x-10*s),static_cast<short>(y-17*s)},{static_cast<short>(x-8*s),static_cast<short>(y-24*s)},{static_cast<short>(x-5*s),static_cast<short>(y-30*s)}};
      polygon(outer,11,inSight?"#31503c":"#26352c","#202d2b");
      RRPoint inner[]={{static_cast<short>(x),static_cast<short>(y-36*s)},{static_cast<short>(x+4*s),static_cast<short>(y-28*s)},{static_cast<short>(x+7*s),static_cast<short>(y-21*s)},{static_cast<short>(x+9*s),static_cast<short>(y-9*s)},{static_cast<short>(x-9*s),static_cast<short>(y-9*s)},{static_cast<short>(x-7*s),static_cast<short>(y-21*s)},{static_cast<short>(x-4*s),static_cast<short>(y-28*s)}};
      polygon(inner,7,inSight?"#56804b":"#344536",nullptr);
      RRPoint light[]={{static_cast<short>(x-2*s),static_cast<short>(y-31*s)},{static_cast<short>(x+2*s),static_cast<short>(y-31*s)},{static_cast<short>(x+6*s),static_cast<short>(y-17*s)},{static_cast<short>(x-6*s),static_cast<short>(y-17*s)}};
      polygon(light,4,inSight?"#7a9b55":"#46533c",nullptr);
    }
  }
  void drawTreeSprite(int x,int y,int s,bool inSight,bool oak,int tileX,int tileY){
#ifdef RR_HAS_SDL
    const char*key=oak?(inSight?"oak_tree":"oak_tree_dim"):(inSight?"fir_tree":"fir_tree_dim");auto it=artImages.find(key);if(it!=artImages.end()){static const double scales[]={.50,.55,.46,.61,.53,.43};std::uint32_t hash=static_cast<std::uint32_t>(tileX)*1664525u+static_cast<std::uint32_t>(tileY)*1013904223u;hash^=hash>>16;const unsigned variant=hash%6;const double z=viewZoom(),scale=scales[variant];const int w=std::max(1,static_cast<int>(std::round(it->second.width*scale*3*z))),h=std::max(1,static_cast<int>(std::round(it->second.height*scale*3*z)));rrSetColor(display,gc,color("#34343a"));rrFillEllipse(display,window,gc,x-static_cast<int>(w*.31),y+static_cast<int>(3*z),static_cast<unsigned>(std::max(2,static_cast<int>(w*.62))),static_cast<unsigned>(std::max(2,static_cast<int>(9*z))),0,360*64);if(drawArt(key,x-w/2,y+static_cast<int>(16*z)-h,w,h,variant%2==0))return;}
#endif
    drawTree(x,y,s,inSight,oak);
  }
  bool drawRockSprite(int x,int y,bool inSight){
#ifdef RR_HAS_SDL
    const char*key=inSight?"stone_big":"stone_big_dim";auto it=artImages.find(key);if(it!=artImages.end()){const double z=viewZoom();const int w=static_cast<int>(std::round(it->second.width*.8*3*z)),h=static_cast<int>(std::round(it->second.height*.8*3*z));rrSetColor(display,gc,color("#34343a"));rrFillEllipse(display,window,gc,x-static_cast<int>(w*.34),y+static_cast<int>(3*z),static_cast<unsigned>(std::max(2,static_cast<int>(w*.68))),static_cast<unsigned>(std::max(2,static_cast<int>(10*z))),0,360*64);if(!drawArt(key,x-w/2,y+static_cast<int>(16*z)-h,w,h))return false;auto small=artImages.find(inSight?"stone_small":"stone_small_dim");if(small!=artImages.end()){const int sw=static_cast<int>(std::round(small->second.width*.64*3*z)),sh=static_cast<int>(std::round(small->second.height*.64*3*z));drawArt(inSight?"stone_small":"stone_small_dim",x-static_cast<int>(20*z),y+static_cast<int>(16*z)-sh,sw,sh);}return true;}
#endif
    return false;
  }
  void drawNodes(double layerMin=-1e30,double layerMax=1e30){const double z=viewZoom();const int s=std::max(1,static_cast<int>(std::round(3*z)));for(const auto&n:game.nodes())if(n.amount>0&&game.tile(static_cast<int>(n.x/TileSize),static_cast<int>(n.y/TileSize)).seen){const double sortY=n.y+12;if(sortY<layerMin||sortY>=layerMax)continue;const int x=static_cast<int>((n.x-camX)*z),y=static_cast<int>((n.y-camY)*z);const bool inSight=visible(n.x,n.y);if(n.kind==NodeKind::Tree){
#ifdef RR_HAS_SDL
        std::uint32_t treeHash=static_cast<std::uint32_t>(n.x/TileSize)*1664525u+static_cast<std::uint32_t>(n.y/TileSize)*1013904223u;
        const bool young=(treeHash%6u)==0;const auto sap=artImages.find("sapling");
        if(young&&sap!=artImages.end()){const double z=viewZoom();const int sw=static_cast<int>(22*z),sh=static_cast<int>(17*z);rrSetColor(display,gc,color("#34343a"));rrFillEllipse(display,window,gc,x-static_cast<int>(11*z),y+static_cast<int>(3*z),static_cast<unsigned>(std::max(2,static_cast<int>(20*z))),static_cast<unsigned>(std::max(2,static_cast<int>(8*z))),0,360*64);drawArt("sapling",x-sw/2,y-sh,sw,sh);}
        else
#endif
        drawTreeSprite(x,y,s,inSight,n.oak,static_cast<int>(n.x/TileSize),static_cast<int>(n.y/TileSize));
      }else if(n.kind==NodeKind::Stone||n.kind==NodeKind::Gold){if(!drawRockSprite(x,y,inSight)){const char*rock=inSight?"#85898a":"#4b5050";const char*light=inSight?"#b7b7ad":"#62645e";rect(x-10*s,y-8*s,20*s,8*s,rock,"#3b4142");rect(x-8*s,y-14*s,16*s,8*s,light,"#3b4142");rect(x-3*s,y-19*s,9*s,7*s,rock,"#3b4142");}if(n.kind==NodeKind::Gold){rect(x-6*s,y-11*s,3*s,2*s,inSight?"#efc56d":"#77603b");rect(x+3*s,y-15*s,3*s,2*s,inSight?"#c18a48":"#665137");rect(x+5*s,y-7*s,3*s,2*s,inSight?"#efc56d":"#77603b");if(inSight&&static_cast<int>(game.elapsed()*4+n.x/TileSize)%5==0){const int glitter=std::max(2,static_cast<int>(2*z));rect(x-static_cast<int>(3*z),y-static_cast<int>(18*z),glitter,glitter,"#fff1be");}}}else{circle(x-5*s,y-6*s,7*s,inSight?"#476951":"#303d35","#28352c");circle(x+5*s,y-7*s,7*s,inSight?"#7e9d56":"#46533c","#28352c");circle(x,y-9*s,7*s,inSight?"#60814e":"#3c4b39","#28352c");const char*berry=inSight?"#bc635c":"#6c4849";circle(x-5*s,y-6*s,2*s,berry,"#533947");circle(x+5*s,y-7*s,2*s,berry,"#533947");circle(x+2*s,y-10*s,2*s,berry,"#533947");}if(game.selectedNode()==&n){rrSetLineStyle(display,gc,std::max(1u,static_cast<unsigned>(std::round(3*z))),LineSolid,CapButt,JoinMiter);rrSetColor(display,gc,color("#f5da78"));rrDrawEllipse(display,window,gc,x-static_cast<int>(22*z),y-static_cast<int>(13*z),static_cast<unsigned>(44*z),static_cast<unsigned>(26*z),0,360*64);rrSetLineStyle(display,gc,1,LineSolid,CapButt,JoinMiter);}}}
  void drawFrontierProps(double layerMin=-1e30,double layerMax=1e30){
    if(game.realmId()!=1)return;const auto keep=std::find_if(game.buildings().begin(),game.buildings().end(),[&](const Building&b){return b.id==game.keepId();});if(keep==game.buildings().end())return;
    const double z=viewZoom();const int s=std::max(1,static_cast<int>(std::round(2*z)));
    auto point=[&](double dx,double dy){return std::pair<int,int>{static_cast<int>((keep->x+dx*TileSize-camX)*z),static_cast<int>((keep->y+dy*TileSize-camY)*z)};};auto inLayer=[&](double dy){const double worldY=keep->y+dy*TileSize;return worldY>=layerMin&&worldY<layerMax;};
    auto barrel=[&](int x,int y){rect(x-5*s,y-8*s,10*s,14*s,"#80533f","#362d32");rect(x-4*s,y-7*s,8*s,3*s,"#bd8d59");rect(x-4*s,y+3*s,8*s,2*s,"#4a3b38");rect(x-3*s,y-5*s,2*s,8*s,"#a8754b");};
    auto fence=[&](double dx,double dy){if(!inLayer(dy))return;auto [x,y]=point(dx,dy);rect(x-9*s,y-7*s,3*s,13*s,"#77523e","#382f32");rect(x+6*s,y-7*s,3*s,13*s,"#77523e","#382f32");rect(x-7*s,y-5*s,14*s,3*s,"#b18252","#443337");rect(x-7*s,y+1*s,14*s,3*s,"#946747","#443337");};
    if(inLayer(2.75)){auto [wx,wy]=point(-2.65,2.75);
#ifdef RR_HAS_SDL
      const auto wagon=artImages.find("wagon");if(wagon!=artImages.end()){const int ww=static_cast<int>(wagon->second.width*.87*z),wh=static_cast<int>(wagon->second.height*.87*z);drawArt("wagon",wx-ww/2,wy-wh,ww,wh);}else
#endif
      {rrSetColor(display,gc,color("#36343a"));rrFillEllipse(display,window,gc,wx-15*s,wy-6*s,30*s,12*s,0,360*64);circle(wx,wy-4*s,9*s,"#777773","#38343a");circle(wx,wy-4*s,5*s,"#397e8f","#36343a");rect(wx-10*s,wy-20*s,3*s,16*s,"#8a6548","#3c3033");rect(wx+7*s,wy-20*s,3*s,16*s,"#8a6548","#3c3033");RRPoint roof[]={{static_cast<short>(wx-14*s),static_cast<short>(wy-18*s)},{static_cast<short>(wx),static_cast<short>(wy-29*s)},{static_cast<short>(wx+14*s),static_cast<short>(wy-18*s)}};polygon(roof,3,"#a54d48","#372e34");}}
    if(inLayer(3.04)){auto [cx,cy]=point(1.95,3.04);rect(cx-14*s,cy-14*s,26*s,12*s,"#9c7047","#40343a");rect(cx-13*s,cy-14*s,24*s,3*s,"#c3975c");line(cx+10*s,cy-9*s,cx+19*s,cy-3*s,"#8b6245");circle(cx-8*s,cy,4*s,"#49373a","#2e2c32");circle(cx+8*s,cy,4*s,"#49373a","#2e2c32");circle(cx-8*s,cy,2*s,"#bd9259","#3b3033");circle(cx+8*s,cy,2*s,"#bd9259","#3b3033");}
    for(const auto&at:std::initializer_list<std::pair<double,double>>{{2.62,3.30},{-5.08,.04},{5.55,.55},{-3.74,3.74}}){if(!inLayer(at.second))continue;auto [x,y]=point(at.first,at.second);barrel(x,y);if(at.first==2.62)barrel(x+8*s,y-3*s);}
    for(const auto&at:std::initializer_list<std::pair<double,double>>{{-6.13,3.45},{-7.02,3.45},{5.96,-3.75},{6.91,-3.75},{7.86,-3.75},{8.81,-3.75},{-3.04,-2.27},{-2.16,-2.27},{.89,-2.27},{1.77,-2.27}})fence(at.first,at.second);
    for(const auto&at:std::initializer_list<std::pair<double,double>>{{-.94,1.51},{.97,1.51},{5.42,3.43},{6.64,3.43}}){if(!inLayer(at.second))continue;auto [x,y]=point(at.first,at.second);rect(x-2*s,y-13*s,4*s,13*s,"#80563f","#342c32");rect(x-4*s,y-16*s,8*s,4*s,"#d66b47","#49343a");rect(x-2*s,y-20*s,4*s,5*s,"#ffe182");}
    for(const auto&at:std::initializer_list<std::pair<double,double>>{{6.52,-1.46},{8.11,-1.46},{7.39,-2.78}}){if(!inLayer(at.second))continue;auto [x,y]=point(at.first,at.second);rect(x-14*s,y-10*s,28*s,19*s,"#754d43","#3e3337");for(int row=0;row<3;++row){const int ry=y-7*s+row*6*s;line(x-11*s,ry,x+11*s,ry,"#d0ae60");for(int col=-2;col<=2;++col)rect(x+col*4*s,ry-3*s,2*s,3*s,"#eed58a");}}
    for(const auto&at:std::initializer_list<std::pair<double,double>>{{-9.5,2.07},{-7.07,3.78},{-6.12,5.94},{2.56,4.2},{7.86,5.75},{9.14,2.72},{13.7,4.0},{-11.96,-3.91}}){if(!inLayer(at.second))continue;auto [x,y]=point(at.first,at.second);for(int i=0;i<6;++i){const int rx=x+(i-3)*3*s,top=y-(4+(i*7)%7)*s;line(rx,y,rx-((i%3)-1)*2*s,top,i%2?"#58815f":"#80a058");if(i%2==0)rect(rx-2*s,top,4*s,3*s,"#a28657");}
#ifdef RR_HAS_SDL
      if(at.first==-7.07||at.first==7.86){const auto mushroom=artImages.find("mushroom");if(mushroom!=artImages.end()){const int mw=static_cast<int>(mushroom->second.width*1.1*z),mh=static_cast<int>(mushroom->second.height*1.1*z);drawArt("mushroom",x+3*s,y-mh,mw,mh);}}
#endif
    }
    for(const auto&at:std::initializer_list<std::pair<double,double>>{{-8.2,-4.12},{-8.95,-3.98},{.55,-4.08},{1.75,-3.92},{10.24,-4.0},{10.86,-4.39},{-8.92,6.36},{11.42,4.66}}){if(!inLayer(at.second))continue;auto [x,y]=point(at.first,at.second);circle(x,y-3*s,8*s,"#64666a","#37343b");circle(x-3*s,y-7*s,4*s,"#888783","#37343b");rect(x-7*s,y,14*s,3*s,"#494b50");}
    for(const auto&at:std::initializer_list<std::pair<double,double>>{{-9.34,3.64},{-10.98,-.5},{-4.48,5.41},{1.46,5.91},{10.7,3.63}}){if(!inLayer(at.second))continue;auto [x,y]=point(at.first,at.second);circle(x,y,5*s,"#405c4d","#2d3b38");circle(x+2*s,y-1*s,2*s,"#e6d58b","#7e8c5b");}
    for(const auto&at:std::initializer_list<std::pair<double,double>>{{-7.31,-.54},{-8.31,2.17},{-12.26,-2.2},{8.08,1.3},{12.12,-1.11}}){if(!inLayer(at.second))continue;auto [x,y]=point(at.first,at.second);RRPoint rock[]={{static_cast<short>(x-6*s),static_cast<short>(y)},{static_cast<short>(x-4*s),static_cast<short>(y-5*s)},{static_cast<short>(x+2*s),static_cast<short>(y-7*s)},{static_cast<short>(x+7*s),static_cast<short>(y-3*s)},{static_cast<short>(x+6*s),static_cast<short>(y+2*s)},{static_cast<short>(x-5*s),static_cast<short>(y+2*s)}};polygon(rock,6,"#85898a","#3b4142");rect(x-3*s,y-4*s,3*s,2*s,"#b7b7ad");}
    for(const auto&at:std::initializer_list<std::pair<double,double>>{{-6.96,-1.61},{-8.25,-2.14},{-1.15,-8.35},{2.46,-3.31},{10.68,-2.92},{13.54,.25}}){if(!inLayer(at.second))continue;auto [x,y]=point(at.first,at.second);rect(x-2*s,y-6*s,4*s,6*s,"#e2c9a2");RRPoint cap[]={{static_cast<short>(x-6*s),static_cast<short>(y-5*s)},{static_cast<short>(x-4*s),static_cast<short>(y-10*s)},{static_cast<short>(x+4*s),static_cast<short>(y-10*s)},{static_cast<short>(x+6*s),static_cast<short>(y-5*s)}};polygon(cap,4,"#b65e58","#49353a");rect(x-2*s,y-9*s,2*s,2*s,"#ead4bd");}
    for(const auto&at:std::initializer_list<std::pair<double,double>>{{-5.38,3.22},{4.53,3.45},{6.42,-.74},{1.82,-.48}}){if(!inLayer(at.second))continue;auto [x,y]=point(at.first,at.second);const bool useJar=at.first==-5.38||at.first==6.42;bool usedSprite=false;
#ifdef RR_HAS_SDL
      const std::string key=useJar?"jar":"crate";const auto supply=artImages.find(key);if(supply!=artImages.end()){const double scale=useJar?1.12:1.3;const int sw=static_cast<int>(supply->second.width*scale*z),sh=static_cast<int>(supply->second.height*scale*z);usedSprite=drawArt(key,x-sw/2,y-sh,sw,sh);}
#endif
      if(!usedSprite){rect(x-7*s,y-8*s,14*s,12*s,"#986747","#3c3033");rect(x-6*s,y-7*s,12*s,3*s,"#c0945e");line(x-5*s,y-1*s,x+5*s,y-1*s,"#d5b170");rect(x-2*s,y-4*s,4*s,4*s,"#6a5040");}}
    // Young Arc Lands saplings (teaser-pack sprite) dotted through the meadow.
#ifdef RR_HAS_SDL
    for(const auto&at:std::initializer_list<std::pair<double,double>>{{-4.2,1.2},{-1.0,-3.6},{3.7,-2.1},{8.4,2.9},{-9.1,-1.4},{11.0,3.4},{-12.4,0.4}}){if(!inLayer(at.second))continue;auto [x,y]=point(at.first,at.second);const auto sap=artImages.find("sapling");if(sap!=artImages.end()){const int sw=static_cast<int>(sap->second.width*0.9*z),sh=static_cast<int>(sap->second.height*0.9*z);drawArt("sapling",x-sw/2,y-sh,sw,sh);}}
#endif
  }
  void drawPixelUnit(const Unit&u,int x,int ground,int cell){

    static const char*serf[]={"....gg.....","...ghhg....","...#hhh#...","....ttt....","...ttttt...","..#ttttt#..","...#ddd#...","....d.d....","...#d.d#...","...#####..."};
    static const char*warden[]={"....gg.....","...g#g......","...#hhh#...","...#hhh#...","..##ttt##..","..#ttttt#...","...#tgt#....","...#ccc#....","....d.d.....","...##w##...."};
    static const char*guard[]={".....w.....",".....w.....","...#hhh#...","...#aaa#...","..##ttt##..","..#ttttt#w..","...#aaa#w...","....d.d.....","...#d.d#....","...#####...."};
    static const char*archer[]={"...........","....ttt....","...#hhh#...","..##hhh##..","...#ttt#w..","..#ttttt#w..","...#ttt#w...","....d.d.....","...#d.d#....","...#####...."};
    static const char*mage[]={"....gg.....","...#t#......","...#hhh#...","..##hhh##..","...#ttt#w..","..#ttttt#w..","...#ttt#w...","....d.d.....","...#d.d#....","...#####...."};
    static const char*paladin[]={"...gggg....","...#hhh#...","..##aaa##..","..#ttttt#...",".##ttgtt##..","..#ttttt#w..","...#aaa#w...","...#ccc#....","....d.d.....","...##w##...."};
    static const char*raider[]={"...........","....ttt....","...#hhh#...","..##hhh##..","...#ttt.....","..#ttttt#...","...#ttt#w...","....d.d.....","...#d.d#....","...#####...."};
    const char*const*rows=serf;
    if(u.kind==UnitKind::Warden)rows=warden;
    else if(u.kind==UnitKind::Spearman||u.kind==UnitKind::Swordsman||u.kind==UnitKind::OrcBrute||u.kind==UnitKind::DreadWarlord)rows=guard;
    else if(u.kind==UnitKind::Archer||u.kind==UnitKind::ShadowArcher)rows=archer;
    else if(u.kind==UnitKind::Sunweaver)rows=mage;
    else if(u.kind==UnitKind::PrismPaladin)rows=paladin;
    else if(u.kind==UnitKind::Raider)rows=raider;
    const char*base=u.faction==Faction::Enemy?"#8a5059":u.kind==UnitKind::Warden||u.kind==UnitKind::PrismPaladin?"#d9ad45":u.kind==UnitKind::Spearman?"#507f9d":u.kind==UnitKind::Swordsman?"#929da6":u.kind==UnitKind::Archer?"#5c8954":u.kind==UnitKind::Sunweaver?"#9671b5":"#b18b58";
    const bool walking=u.pathIndex<u.path.size();const int gait=walking&&((static_cast<int>(game.elapsed()*8)+u.id)&1)?1:-1;
    for(int row=0;row<10;++row)for(int col=0;col<12;++col){const char p=rows[row][col];if(p=='.'||p=='\0')continue;const char*shade=p=='#'?"#28262d":p=='h'?(u.faction==Faction::Enemy?"#95685d":"#d4aa82"):p=='g'?"#e4bd5c":p=='a'?"#b2b9b8":p=='w'?"#e9ddb8":p=='d'?"#4c3c39":p=='c'?(u.faction==Faction::Enemy?"#5c414c":"#bb5556"):base;const int step=walking&&p=='d'&&row>=7?(col<6?gait:-gait)*cell:0;rect(x+(col-6)*cell+step,ground-10*cell+row*cell,cell,cell,shade);}
  }
  bool drawUnitSprite(const Unit&u,int x,int ground,double z){
#ifdef RR_HAS_SDL
    const bool moving=u.pathIndex<u.path.size();int frames=0;std::string prefix;bool flip=false;if(u.kind==UnitKind::Villager){const bool working=!moving&&u.order==UnitOrder::Gather&&std::hypot(u.x-u.targetX,u.y-u.targetY)<30;frames=working?8:moving?8:11;if(u.id%2==0)prefix=working?"worker_alt_work_":moving?"worker_alt_walk_":"worker_alt_idle_";else prefix=working?"worker_work_":moving?"worker_walk_":"worker_idle_";if(working)flip=u.gatherX<u.x;else if(moving)flip=u.path[u.pathIndex].first<u.x;}else if(u.kind==UnitKind::Spearman){frames=moving?8:12;prefix=moving?"knight_walk_":"knight_idle_";flip=moving&&u.path[u.pathIndex].first<u.x;}
    else if(u.kind==UnitKind::Raider||u.kind==UnitKind::OrcBrute||u.kind==UnitKind::ShadowArcher||u.kind==UnitKind::DreadWarlord){const bool attacking=u.order==UnitOrder::Attack||u.attackTimer>0;frames=attacking?11:9;prefix=attacking?"slime_attack_":"slime_idle_";if(attacking&&u.id%6==0){prefix="slime_hurt_";frames=9;}flip=moving&&u.path[u.pathIndex].first<u.x;}else return false;const double rate=prefix.find("slime_attack")!=std::string::npos?9.0:prefix.find("slime_hurt")!=std::string::npos?6.0:prefix.find("_work_")!=std::string::npos?6.0:moving?1.3:.75;const int frame=(static_cast<int>(game.elapsed()*rate)+u.id)%frames;const std::string key=prefix+std::to_string(frame);auto it=artImages.find(key);if(it==artImages.end())return false;const int w=std::max(1,static_cast<int>(std::round(it->second.width*z))),h=std::max(1,static_cast<int>(std::round(it->second.height*z)));return drawArt(key,x-w/2,ground+static_cast<int>(6*z)-h,w,h,flip);
#else
    (void)u;(void)x;(void)ground;(void)z;return false;
#endif
  }
  // Draw a dedicated Arc Lands atlas sprite for a building, fitted to the
  // footprint width and anchored to the footline, so structures read as the
  // pixel-art buildings from the teaser pack instead of vector blocks.
  bool drawBuildingSprite(const std::string&key,int boxX,int footY,int w,int h,double z){
    auto it=artImages.find(key);if(it==artImages.end())return false;
    const double scale=static_cast<double>(w)/it->second.width;
    const int sw=std::max(1,static_cast<int>(std::round(it->second.width*scale)));
    const int sh=std::max(1,static_cast<int>(std::round(it->second.height*scale)));
    return drawArt(key,boxX+(w-sw)/2,footY-sh,sw,sh,false,1.0);
  }
  void drawBuildings(double layerMin=-1e30,double layerMax=1e30){const double z=viewZoom();for(const auto&b:game.buildings()){const double sortY=b.y+b.height*TileSize*.5-4;if(sortY<layerMin||sortY>=layerMax)continue;if(b.faction==Faction::Enemy&&!visible(b))continue;const bool keepLike=b.kind==BuildingKind::Keep||b.kind==BuildingKind::Stronghold,towerLike=b.kind==BuildingKind::Watchtower||b.kind==BuildingKind::EnemyTower;const double widthScale=keepLike?1.28:.95,heightScale=keepLike?1.25:towerLike?1.45:1.0;const int w=std::max(10,static_cast<int>(b.width*TileSize*z*widthScale)),h=std::max(10,static_cast<int>(b.height*TileSize*z*heightScale)),x=static_cast<int>((b.x-camX)*z-w/2),footY=static_cast<int>((b.y+b.height*TileSize*.5-camY)*z),y=footY-h;const char*base=b.faction==Faction::Enemy?"#49364a":"#8a6846";const bool hostile=b.faction==Faction::Enemy;
      switch(b.kind){case BuildingKind::Keep:base="#bd934e";break;case BuildingKind::Cottage:base="#a87848";break;case BuildingKind::LumberCamp:base="#786348";break;case BuildingKind::Quarry:base="#858077";break;case BuildingKind::Windmill:base="#b79850";break;case BuildingKind::Barracks:base="#95744b";break;case BuildingKind::ArcheryRange:base="#7b7054";break;case BuildingKind::Watchtower:case BuildingKind::EnemyTower:base="#6a6674";break;case BuildingKind::Blacksmith:base="#75645f";break;case BuildingKind::SunSanctum:base="#b1955c";break;case BuildingKind::StoneWall:base="#797c7a";break;case BuildingKind::Stronghold:base="#633d50";break;case BuildingKind::EnemyHut:base="#79505a";break;}
      const bool tower=b.kind==BuildingKind::Watchtower||b.kind==BuildingKind::EnemyTower;const bool wall=b.kind==BuildingKind::StoneWall;const int roofH=wall?0:std::max(5,h/3);
      rect(x+2,y+h-4,w-4,4,"#323039");
      rect(x+3,y+roofH,w-6,h-roofH-3,b.buildProgress<1?"#625f56":base,"#28272b");
      if(!wall&&!tower){const char*roof=hostile?"#8c5261":(b.kind==BuildingKind::Keep||b.kind==BuildingKind::Windmill||b.kind==BuildingKind::SunSanctum?"#d2af62":"#c19359");
        RRPoint points[5]={{static_cast<short>(x),static_cast<short>(y+roofH+2)},{static_cast<short>(x+w/2),static_cast<short>(y)},{static_cast<short>(x+w),static_cast<short>(y+roofH+2)},{static_cast<short>(x+w-4),static_cast<short>(y+roofH+8)},{static_cast<short>(x+4),static_cast<short>(y+roofH+8)}};rrSetColor(display,gc,color(roof));rrFillPolygon(display,window,gc,points,5,Convex,CoordModeOrigin);rrSetColor(display,gc,color("#28272b"));rrDrawLines(display,window,gc,points,5,CoordModeOrigin);rrDrawLine(display,window,gc,points[4].x,points[4].y,points[0].x,points[0].y);for(int row=std::max(4,static_cast<int>(4*z));row<roofH;row+=std::max(4,static_cast<int>(5*z))){const int half=std::max(1,(w/2-7)*row/std::max(1,roofH));line(x+w/2-half,y+row,x+w/2+half,y+row,hostile?"#a65a61":"#a8784e");for(int chip=-half+4;chip<half-2;chip+=std::max(8,static_cast<int>(12*z)))rect(x+w/2+chip,y+row-2,std::max(2,static_cast<int>(3*z)),std::max(1,static_cast<int>(2*z)),hostile?"#bd7276":(b.kind==BuildingKind::Keep||b.kind==BuildingKind::Windmill||b.kind==BuildingKind::SunSanctum?"#e2c577":"#d0a16a"));}
      }
      if(b.buildProgress<1){const char*scaffold=hostile?"#9b7358":"#c3965f";for(int px:{x+5,x+w/2-1,x+w-7})rect(px,y+roofH,2,std::max(3,h-roofH-4),scaffold,"#49373a");for(int row=1;row<=2;++row){const int beamY=y+roofH+row*std::max(1,(h-roofH-4)/3);line(x+4,beamY,x+w-4,beamY,scaffold);}line(x+5,y+h-5,x+w/2,y+roofH+3,scaffold);line(x+w-6,y+h-5,x+w/2,y+roofH+3,scaffold);}
      if(tower){const int tx=x+w/3,tw=w/3,ty=y-3;rect(tx,ty,tw,h/2+5,hostile?"#8c5261":"#b8b3a4","#28272b");rect(tx-3,y-5,tw+6,4,hostile?"#503a49":"#d5c99f","#28272b");for(int slot=1;slot<=3;++slot)rect(tx+slot*tw/4,ty+std::max(4,h/6),std::max(2,static_cast<int>(3*z)),std::max(5,static_cast<int>(7*z)),"#383239");rect(x+w/2-3,y+h-9,6,9,"#493b38","#28272b");if(b.kind==BuildingKind::Watchtower){line(x+w/2,y-6,x+w/2,y-18,"#463d38");rect(x+w/2,y-17,w/4,std::max(3,static_cast<int>(5*z)),"#d0c58b","#40383a");}}
      else if(b.kind==BuildingKind::Windmill&&b.buildProgress>=1){const int cx=x+w/2,cy=y+roofH/2,bladeRadius=std::max(8,w/3);const double phase=game.elapsed()*2.617993878;for(int blade=0;blade<4;++blade){const double angle=phase+blade*1.57079632679,dx=std::cos(angle),dy=std::sin(angle);const int tx=cx+static_cast<int>(dx*bladeRadius),ty=cy+static_cast<int>(dy*bladeRadius);line(cx,cy,tx,ty,"#493b3c");line(cx,cy,tx,ty,"#ede1bd");const int sx=cx+static_cast<int>(dx*bladeRadius*.52),sy=cy+static_cast<int>(dy*bladeRadius*.52),px=static_cast<int>(-dy*bladeRadius*.24),py=static_cast<int>(dx*bladeRadius*.24);line(sx,sy,sx+px,sy+py,"#8c714b");line(sx+2,sy+2,sx+px+2,sy+py+2,"#f0ddad");}circle(cx,cy,std::max(2,static_cast<int>(2*z)),"#6b5545","#332d32");}
      else if(b.kind==BuildingKind::Keep||b.kind==BuildingKind::Stronghold){const char*flag=hostile?"#d86b6a":"#f0d476";const char*stone=hostile?"#594352":"#9c8870";for(int side=0;side<2;++side){const int tw=std::max(8,w/5),th=static_cast<int>(h*(side==0?.53:.67)),tx=x+(side==0?w/12:w-w/12-tw),ty=y+h-th;rect(tx,ty,tw,th,stone,"#29282d");for(int cell=1;cell<4;++cell)rect(tx+cell*tw/4,ty+3*static_cast<int>(z),std::max(2,static_cast<int>(3*z)),std::max(2,static_cast<int>(3*z)),flag,"#332c2d");RRPoint cap[]={{static_cast<short>(tx-2),static_cast<short>(ty+4)},{static_cast<short>(tx+tw/2),static_cast<short>(ty-static_cast<int>(h*.16))},{static_cast<short>(tx+tw+2),static_cast<short>(ty+4)}};polygon(cap,3,hostile?"#8c5261":"#d2af62","#28272b");rect(tx+tw/2-2,ty+th/3,4,std::max(6,th/5),"#3b3338","#2c292e");}line(x+w/2,y-2,x+w/2,y-h/4,hostile?"#342938":"#453c35");rect(x+w/2,y-h/4,w/5,std::max(3,h/10),flag,"#332c2d");if(b.tier>=2&&!hostile){line(x+w/2,y-h/4,x+w/2,y-h/3,"#f1d17d");circle(x+w/2,y-h/3,3,"#f2d17a","#49373a");}}
      else if(b.kind==BuildingKind::Cottage){bool customCottage=false;
#ifdef RR_HAS_SDL
        if(b.buildProgress>=1){const auto art=artImages.find("cottage");if(art!=artImages.end()){const int cw=static_cast<int>(std::round(art->second.width*z)),ch=static_cast<int>(std::round(art->second.height*z));customCottage=drawArt("cottage",x+w/2-cw/2,y+h-ch,cw,ch);}}
#endif
        if(!customCottage)rect(x+w/2-3,y+h/2,6,std::max(4,h/4),"#493b38","#28272b");const int chimneyX=x+3*w/4,chimneyY=y+roofH/2;if(b.buildProgress>=1){rect(chimneyX-3,chimneyY-7,6,10,"#795247","#382f34");for(int puff=0;puff<3;++puff){const double age=std::fmod(game.elapsed()*.37+puff/3.0+std::fmod(b.x,100.0)*.02,1.0);const int px=chimneyX+static_cast<int>(age*21*z),py=chimneyY-static_cast<int>((8+age*28)*z),size=std::max(2,static_cast<int>((3+age*2)*z));rect(px,py,size*2,size,"#aaa9a3");rect(px+size,py-size,size,size,"#c0bdb2");}}}
      else if(b.kind==BuildingKind::Blacksmith){rect(x+w/2-3,y+h/2,6,std::max(4,h/4),"#493b38","#28272b");const int forgeX=x+w/4,forgeY=y+h/2;rect(forgeX-5,forgeY-9,10,12,"#49383b","#28272b");rect(forgeX-3,forgeY-5,6,5,(static_cast<int>(game.elapsed()*6)&1)?"#f09a56":"#d66b47");}
      else if(b.kind==BuildingKind::LumberCamp){rect(x+w/2-3,y+h/2,6,std::max(4,h/4),"#493b38","#28272b");for(int row=0;row<3;++row){const int lx=x+w/2+2,ly=y+h/2+row*4;rect(lx,ly,w/3,3,"#76533b","#342d32");line(lx+2,ly+1,lx+w/3-2,ly+1,"#b18557");}}
      else if(b.kind==BuildingKind::Barracks){bool drew=false;
#ifdef RR_HAS_SDL
      if(b.buildProgress>=1)drew=drawBuildingSprite("barracks",x,footY,w,h,z);
#endif
      if(!drew){rect(x+w/2-4,y+h/2,8,std::max(5,h/3),"#493b38","#28272b");const int bx=x+w*2/3,by=y+roofH/2;line(bx,by,bx,by-std::max(10,static_cast<int>(h/3)),"#493b38");rect(bx,by-std::max(10,static_cast<int>(h/3)),std::max(6,w/5),std::max(5,h/8),"#688b68","#28272b");}}
      else if(b.kind==BuildingKind::ArcheryRange){rect(x+w/2-4,y+h/2,8,std::max(5,h/3),"#493b38","#28272b");const int bx=x+w*2/3,by=y+roofH/2;line(bx,by,bx,by-std::max(10,static_cast<int>(h/3)),"#493b38");rect(bx,by-std::max(10,static_cast<int>(h/3)),std::max(6,w/5),std::max(5,h/8),"#4a8890","#28272b");const int tx=x+w-7,ty=y+h/2;circle(tx,ty,std::max(5,static_cast<int>(7*z)),"#a24f4e","#322c32");circle(tx,ty,std::max(2,static_cast<int>(4*z)),"#e4c58a","#322c32");circle(tx,ty,std::max(1,static_cast<int>(2*z)),"#a24f4e","#322c32");}
      else if(b.kind==BuildingKind::SunSanctum){bool drew=false;
#ifdef RR_HAS_SDL
      if(b.buildProgress>=1)drew=drawBuildingSprite("sunsanctum",x,footY,w,h,z);
#endif
      if(!drew){rect(x+w/2-4,y+h/2,8,std::max(5,h/3),"#554b4b","#28272b");const int cx=x+w/2,cy=y+roofH/2;RRPoint gem[]={{static_cast<short>(cx),static_cast<short>(cy-std::max(7,static_cast<int>(9*z)))},{static_cast<short>(cx+std::max(6,static_cast<int>(8*z))),static_cast<short>(cy)},{static_cast<short>(cx),static_cast<short>(cy+std::max(7,static_cast<int>(9*z)))},{static_cast<short>(cx-std::max(6,static_cast<int>(8*z))),static_cast<short>(cy)}};polygon(gem,4,"#4b8d87","#273d43");line(cx,cy-std::max(5,static_cast<int>(6*z)),cx,cy+std::max(5,static_cast<int>(6*z)),"#d9d39a");line(cx-std::max(5,static_cast<int>(6*z)),cy,cx+std::max(5,static_cast<int>(6*z)),cy,"#d9d39a");}}
      else if(b.kind!=BuildingKind::StoneWall){rect(x+w/2-3,y+h/2,6,std::max(4,h/4),"#493b38","#28272b");}
      if(wall){bool drew=false;
#ifdef RR_HAS_SDL
      drew=drawBuildingSprite("wooden_wall",x,footY,w,h,z);
#endif
      if(!drew)for(int crenel=0;crenel<3;++crenel)rect(x+5+crenel*(w-14)/2,y-4,std::max(4,w/5),5,"#92938d","#28272b");}
      if(b.buildProgress<1){const int bw=static_cast<int>(60*z),bh=std::max(3,static_cast<int>(7*z)),bx=x+w/2-bw/2,by=y-12*static_cast<int>(z);rect(bx,by,bw,bh,"#362d31");rect(bx,by,static_cast<int>(bw*b.buildProgress),bh,"#e2c66d");}
      else if(b.hp<b.maxHp||hostile){const int bw=static_cast<int>(std::clamp(w,34*static_cast<int>(z),64*static_cast<int>(z))),bh=std::max(3,static_cast<int>(7*z)),bx=x+w/2-bw/2,by=y-10*static_cast<int>(z);rect(bx,by,bw,bh,"#362d31");rect(bx,by,static_cast<int>(bw*b.hp/b.maxHp),bh,hostile?"#cc6b68":"#8fbd6a");}
      if(!b.queue.empty()){const int bw=static_cast<int>(52*z),bh=std::max(3,static_cast<int>(5*z)),bx=x+w/2-bw/2,by=y+h-4*static_cast<int>(z);rect(bx,by,bw,bh,"#332d32");const double progress=std::clamp(1.0-b.queue.front().remaining/trainingTime(b.queue.front().kind),0.0,1.0);rect(bx,by,static_cast<int>(bw*progress),bh,"#e1ba68");}
    }}
  void drawUnits(double layerMin=-1e30,double layerMax=1e30){const double z=viewZoom();for(const auto&u:game.units())if(u.faction!=Faction::Enemy||visible(u.x,u.y)){if(u.y<layerMin||u.y>=layerMax)continue;const double scale=u.kind==UnitKind::DreadWarlord?1.25:1.0;const int x=static_cast<int>((u.x-camX)*z),y=static_cast<int>((u.y-camY)*z),cell=std::max(2,static_cast<int>(std::round(3*z*scale)));const int shadowW=static_cast<int>(24*z*scale),shadowH=static_cast<int>(12*z*scale);rrSetColor(display,gc,color("#34343a"));rrFillEllipse(display,window,gc,x-shadowW/2,y+3-shadowH/2,shadowW,shadowH,0,360*64);if(u.selected){const int rx=static_cast<int>(16*z*scale),ry=static_cast<int>(9*z*scale);rrSetColor(display,gc,color("#b8cc73"));rrDrawEllipse(display,window,gc,x-rx,y+static_cast<int>(2*z)-ry,rx*2,ry*2,0,360*64);}if(!drawUnitSprite(u,x,y,z))drawPixelUnit(u,x,y,cell);if(u.kind==UnitKind::Villager&&u.carry>0){const char*bundle=u.carryKind==NodeKind::Tree?"#9b6943":u.carryKind==NodeKind::Gold?"#e6bf65":u.carryKind==NodeKind::Berry?"#bc635c":"#a7aaa5";const int bw=static_cast<int>(12*z),bh=static_cast<int>(9*z),bx=x-bw/2,by=y-10*cell+static_cast<int>(2*z);rect(bx,by,bw,bh,"#29272d");rect(bx+static_cast<int>(2*z),by+static_cast<int>(2*z),bw-static_cast<int>(4*z),bh-static_cast<int>(4*z),bundle);}if(u.hp<u.maxHp||u.selected||u.kind==UnitKind::DreadWarlord){const int bw=static_cast<int>((u.kind==UnitKind::DreadWarlord?44:28)*z),bh=std::max(3,static_cast<int>(5*z)),bx=x-bw/2,by=y-10*cell-bh-3;rect(bx,by,bw,bh,"#30282d");rect(bx,by,static_cast<int>(bw*u.hp/u.maxHp),bh,u.faction==Faction::Enemy?"#c45f57":"#92bd75");}}}
  // ---------------------------------------------------------------------
  // Floating HUD panels, mirroring the browser prototype: stockpile bar,
  // objectives, raid watch, minimap, inspector and a tabbed command dock.
  // ---------------------------------------------------------------------
  // Zoom presets and placement helpers retained from the compact footer HUD.
  void zoomStep(int step){const double cx=camX+ViewW/(2*viewZoom()),cy=camY+ViewH/(2*viewZoom());zoom=std::clamp(std::round(zoom)+step,1.0,4.0);camX=cx-ViewW/(2*viewZoom());camY=cy-ViewH/(2*viewZoom());clampCamera();}
  void zoomAt(int x,int y,double factor){const double oldZoom=viewZoom(),wx=camX+x/oldZoom,wy=camY+y/oldZoom;const int step=factor>1?1:-1;zoom=std::clamp(std::round(zoom)+step,1.0,4.0);const double newZoom=viewZoom();camX=wx-x/newZoom;camY=wy-y/newZoom;clampCamera();}
  void togglePlacement(BuildingKind kind){if(!game.isBuildingUnlocked(kind)){techMenu=true;placing=flareMode=attackMode=moveMode=rallyMode=false;uiAudio().playClick();return;}placement=kind;placing=true;flareMode=attackMode=moveMode=rallyMode=false;uiAudio().playClick();}
  void useTech(int n){if(n<0||n>=9)return;if(game.research(TechList[n])){techMenu=false;uiAudio().playBuildComplete();}}
  void panel(int x,int y,int w,int h,const char*fill="#242732"){rect(x,y,w,h,fill,"#5c5557");line(x+1,y+1,x+w-2,y+1,"#5c5557");rect(x+2,y+h-2,w-4,1,"#181c25");}
  void bevel(int x,int y,int w,int h,const char*fill,const char*outline="#4c4c55"){rect(x,y,w,h,fill,outline);}
  void frameRect(int x,int y,int w,int h,const char*outline,int thickness=2){rrSetColor(display,gc,color(outline));for(int i=0;i<thickness;++i)rrDrawRect(display,window,gc,x+i,y+i,static_cast<unsigned>(std::max(0,w-2*i)),static_cast<unsigned>(std::max(0,h-2*i)));}
  void pixelText(int x,int y,const std::string&s,const char*shade,bool shadow=true){if(shadow)text(x+1,y+1,s,"#151923");text(x,y,s,shade);}
  int textWidth(const std::string&s)const{return static_cast<int>(s.size())*6;}
  void centeredText(int cx,int y,const std::string&s,const char*shade){text(cx-textWidth(s)/2,y,s,shade);}
  void costBadge(int x,int y,const Resources&cost,const Resources&have){
    struct Entry{int amount;const char*label;const char*shade;int current;};
    const Entry entries[4]={{cost.wood,"W","#d7c194",have.wood},{cost.stone,"S","#c1c7c3",have.stone},{cost.food,"F","#b9d17b",have.food},{cost.gold,"G","#efc35a",have.gold}};
    int cx=x;for(const auto&e:entries){if(!e.amount)continue;const bool ok=e.current>=e.amount;const std::string label=std::to_string(e.amount)+e.label;text(cx,y,label,ok?e.shade:"#a8595b");cx+=textWidth(label)+7;}
  }
  void iconSun(int x,int y,int s){circle(x,y,3*s,"#f2d17a","#6b5a34");for(int a=0;a<8;++a){const double r=a*3.14159265/4;line(x+static_cast<int>(std::cos(r)*5*s),y+static_cast<int>(std::sin(r)*5*s),x+static_cast<int>(std::cos(r)*7*s),y+static_cast<int>(std::sin(r)*7*s),"#f2d17a");}}
  void iconRain(int x,int y,int s){rect(x-6*s,y-5*s,12*s,4*s,"#7d97a3");line(x-4*s,y+1*s,x-6*s,y+6*s,"#8fb0ba");line(x,y+1*s,x-2*s,y+6*s,"#8fb0ba");line(x+4*s,y+1*s,x+2*s,y+6*s,"#8fb0ba");}
  void iconSnow(int x,int y,int s){line(x-5*s,y,x+5*s,y,"#e4e8de");line(x-4*s,y-4*s,x+4*s,y+4*s,"#e4e8de");line(x-4*s,y+4*s,x+4*s,y-4*s,"#e4e8de");}
  void iconSwords(int x,int y,int s){line(x-5*s,y+5*s,x+4*s,y-4*s,"#d9d4c8");line(x+2*s,y-5*s,x+5*s,y-2*s,"#d9d4c8");line(x-5*s,y-5*s,x+4*s,y+4*s,"#a8a49a");rect(x-5*s,y+4*s,3*s,2*s,"#6b5340");}
  void iconPeople(int x,int y,int s){circle(x-3*s,y-3*s,2*s,"#d7c194","#2f2c33");circle(x+3*s,y-3*s,2*s,"#c1c7c3","#2f2c33");rect(x-6*s,y-1*s,6*s,6*s,"#6f8f6a","#2f2c33");rect(x+1*s,y-1*s,6*s,6*s,"#8a8f6a","#2f2c33");}
  void iconCoin(int x,int y,int s){circle(x,y,4*s,"#efc35a","#4a3a2a");circle(x,y,2*s,"#f7dd8f",nullptr);}
  void iconWood(int x,int y,int s){rect(x-2*s,y-3*s,10*s,4*s,"#a8784e","#4a3a2a");rect(x-2*s,y-6*s,7*s,3*s,"#8a6548","#4a3a2a");circle(x+8*s,y-1*s,2*s,"#e2c18a",nullptr);}
  void iconStone(int x,int y,int s){circle(x,y,4*s,"#a8ada8","#3b4142");rect(x-3*s,y-4*s,6*s,3*s,"#d5d6cf");}
  void iconFood(int x,int y,int s){circle(x,y+1*s,3*s,"#c4475a",nullptr);rect(x,y-5*s,2*s,4*s,"#8fbf5a");}
  void iconLock(int x,int y,int s){rect(x-3*s,y-2*s,6*s,6*s,"#a8a49a","#33313a");line(x-2*s,y-2*s,x-2*s,y-5*s,"#a8a49a");line(x-2*s,y-5*s,x+2*s,y-5*s,"#a8a49a");line(x+2*s,y-5*s,x+2*s,y-2*s,"#a8a49a");}
  void iconWheat(int x,int y,int s){for(int i=0;i<3;++i){const int rx=x+(i-1)*4*s,top=y-(7+(i*3)%4)*s;line(rx,y,rx+(i-1)*s,top,i%2?"#58815f":"#80a058");rect(rx-1*s,top,2*s,3*s,"#a28657");}}
  void iconShield(int x,int y,int s){RRPoint pts[]={{static_cast<short>(x-5*s),static_cast<short>(y-5*s)},{static_cast<short>(x+5*s),static_cast<short>(y-5*s)},{static_cast<short>(x+5*s),static_cast<short>(y+1*s)},{static_cast<short>(x),static_cast<short>(y+6*s)},{static_cast<short>(x-5*s),static_cast<short>(y+1*s)}};polygon(pts,5,"#7d8fa8","#2c313c");line(x,y-4*s,x,y+3*s,"#d9d4c8");}

  std::string clockString(double seconds)const{const int total=std::max(0,static_cast<int>(std::ceil(seconds)));return (total/60<10?"0":"")+std::to_string(total/60)+":"+(total%60<10?"0":"")+std::to_string(total%60);}

  // Resource/technology costs for badges (mirrors the prototype definitions).
  Resources buildingCost(BuildingKind k)const{
    switch(k){case BuildingKind::Cottage:return {65,0,0,0};case BuildingKind::LumberCamp:return {55,0,0,0};case BuildingKind::Quarry:return {75,25,0,0};case BuildingKind::Windmill:return {85,20,0,0};
      case BuildingKind::Barracks:return {110,55,0,0};case BuildingKind::ArcheryRange:return {115,45,0,0};case BuildingKind::Watchtower:return {70,85,0,0};case BuildingKind::Blacksmith:return {95,80,0,0};
      case BuildingKind::SunSanctum:return {120,110,0,60};case BuildingKind::StoneWall:return {0,12,0,0};default:return {0,0,0,0};}
  }
  Resources techCost(Technology t)const{
    switch(t){case Technology::Archery:return {80,0,40,0};case Technology::WatchtowerBlueprint:return {70,60,0,0};case Technology::BlacksmithBlueprint:return {85,70,0,0};
      case Technology::KnightTraining:return {0,0,80,45};case Technology::SanctumBlueprint:return {0,90,0,65};case Technology::TemperedBlades:return {60,0,0,60};
      case Technology::PlateArmor:return {0,75,0,60};case Technology::ForesterAxes:return {65,45,0,0};case Technology::PrismaticRites:return {0,110,0,110};}return {0,0,0,0};
  }
  std::string unitCostText(UnitKind k)const{switch(k){case UnitKind::Villager:return "40F";case UnitKind::Spearman:return "25W 45F";case UnitKind::Swordsman:return "65F 30G";case UnitKind::Archer:return "35W 45F";case UnitKind::Sunweaver:return "55F 45G";case UnitKind::PrismPaladin:return "60F 120G";default:return "";}}
  std::string workerRoleName(WorkerRole role)const{switch(role){case WorkerRole::Wood:return "wood";case WorkerRole::Stone:return "stone";case WorkerRole::Gold:return "gold";case WorkerRole::Food:return "food";case WorkerRole::Build:return "builder";case WorkerRole::Auto:return "auto";}return "auto";}

  void drawTopBar(){
    // Banded rustic timber bar with gilded resource wells, echoing the
    // prototype's top resource strip.
    rect(0,0,ViewW,HeaderH,"#232732");rect(0,0,ViewW,30,"#1d212b");rect(0,HeaderH-6,ViewW,4,"#171a22");rect(0,HeaderH-2,ViewW,1,"#8d7755");
    for(int x=0;x<ViewW;x+=64)line(x,HeaderH-8,x+32,HeaderH-8,"#2b303b");
    iconSun(34,36,3);pixelText(56,26,"RADIANT REALMS","#f4e8cb");text(57,44,"FRONTIER CAMPAIGN  /  CHAPTER "+std::to_string(game.realmId()),"#a89d84");
    const auto&r=game.resources();
    struct Entry{int value;const char*label;const char*shade;int icon;};
    const Entry entries[4]={{r.wood,"WOOD","#d7c194",0},{r.stone,"STONE","#c1c7c3",1},{r.food,"FOOD","#b9d17b",2},{r.gold,"GOLD","#efc35a",3}};
    int rx=330;for(const auto&e:entries){rect(rx-8,10,92,52,"#1a1e27","#3c3a44");
      {const char*resKey=e.icon==0?"res_0":e.icon==1?"res_1":e.icon==2?"res_2":"res_3";const int rs=22,offX=e.icon==3?6:2;const auto rit=artImages.find(resKey);if(rit!=artImages.end())drawArt(resKey,rx+offX,24,rs,rs);else if(e.icon==0)iconWood(rx+2,28,2);else if(e.icon==1)iconStone(rx+2,28,2);else if(e.icon==2)iconFood(rx+2,28,2);else iconCoin(rx+2,28,2);}
      text(rx+18,24,e.label,"#8f8a92");pixelText(rx+18,40,std::to_string(e.value),e.shade);rx+=100;}
    rect(rx-8,10,110,52,"#1a1e27","#3c3a44");iconPeople(rx+8,28,1);text(rx+24,24,"POPULATION","#8f8a92");
    pixelText(rx+24,40,std::to_string(game.population())+" / "+std::to_string(game.populationCap()),"#f4e8cb");
    const int sec=static_cast<int>(game.elapsed());const bool rain=game.weather()==Weather::Rain,snow=game.weather()==Weather::Snow;
    const int cx=ViewW-330;
    if(rain)iconRain(cx+8,40,1);else if(snow)iconSnow(cx+8,40,1);else iconSun(cx+8,38,2);
    text(cx+24,24,std::string(game.winter()?"WINTER":"SUMMER")+(rain?" / RAIN":snow?" / SNOW":" / CLEAR"),"#d5d0bd");
    text(cx+24,42,"DAY "+std::to_string(1+sec/120)+"   "+std::to_string(sec/60)+":"+(sec%60<10?"0":"")+std::to_string(sec%60),"#a8a69c");
    const int bw[5]={44,30,34,34,26};const int bx=ViewW-12-196;int bxv=bx;
    bevel(bxv,10,bw[0],22,"#2f3542");text(bxv+7,25,game.paused()?"PLAY":"HOLD","#d7d1c3");
    bevel(bxv+48,10,bw[1],22,"#2f3542");text(bxv+56,25,"x"+std::to_string(game.speed()),"#d7d1c3");
    bevel(bxv+82,10,bw[2],22,"#2f3542");text(bxv+88,25,"HORN","#d7d1c3");
    bevel(bxv+120,10,bw[3],22,audioMuted()?"#4a3238":"#2f3542");text(bxv+126,25,audioMuted()?"SFX0":"SFX1",audioMuted()?"#8d6a6d":"#d7d1c3");
    bevel(bxv+158,10,bw[4],22,"#2f3542");text(bxv+167,25,"?","#d7d1c3");
  }

  void drawObjectives(){
    const int x=24,y=HeaderH+16,w=244;
    panel(x,y,w,136);
    text(x+14,y+18,"CHAPTER "+std::string(game.realmId()==1?"I":game.realmId()==2?"II":"III"),"#e8bf79");
    pixelText(x+14,y+34,game.realmName(),"#f4e8cb");
    line(x+14,y+44,x+w-14,y+44,"#3d3c46");
    const bool goals[3]={game.builtLumberCamp(),game.trainedSoldiers()>=2,game.enemyBuildingsRemaining()==0};
    const char*labels[3]={"Build a Lumber Camp","Train two soldiers","Defeat the Dread Horde"};
    int completed=0;for(bool g:goals)completed+=g?1:0;
    text(x+14,y+58,"OBJECTIVES","#8f9499");text(x+w-34,y+58,std::to_string(completed)+"/3","#c8a978");
    for(int i=0;i<3;++i){const int gy=y+80+i*18;rect(x+14,gy-9,11,11,goals[i]?"#2f4030":"#1c2130",goals[i]?"#849175":"#666671");
      if(goals[i]){line(x+16,gy-4,x+18,gy-2,"#cfe2a9");line(x+18,gy-2,x+22,gy-8,"#cfe2a9");}else rect(x+18,gy-5,3,3,"#e8bf79");
      text(x+32,gy,labels[i],goals[i]?"#a8bc8b":"#e1d3b8");
      if(i==1)text(x+w-32,gy,std::to_string(std::min(2,game.trainedSoldiers()))+"/2","#a6aaac");}
  }

  void drawRaidWatch(){
    const int w=200,x=ViewW-w-24,y=HeaderH+16;
    panel(x,y,w,62);
    rect(x+10,y+14,34,34,"#40323b","#76564f");iconSwords(x+27,y+31,1);
    text(x+52,y+18,"NEXT RAID","#b8a59a");
    pixelText(x+52,y+31,clockString(game.waveTimer()),game.waveTimer()<16?"#e36f63":"#e3a087");
    text(x+w-14-6*static_cast<int>(("WAVE "+std::to_string(game.wave()+1)).size()),y+18,"WAVE "+std::to_string(game.wave()+1),"#ad9b98");
    const double interval=game.realmId()==1?105.0:game.realmId()==2?60.0:54.0;
    rect(x+10,y+52,w-20,3,"#352e39");rect(x+10,y+52,static_cast<int>((w-20)*std::clamp(game.waveTimer()/interval,0.0,1.0)),3,"#a5695d");
    text(x+10,y+50,"","#ad9b98");
  }



  void drawSelectionHighlights(){
    const Building*b=selectedBuilding();if(!b)return;const double z=viewZoom();const int x=static_cast<int>((b->x-camX)*z),y=static_cast<int>((b->y-b->height*TileSize*.5-camY)*z)-26;
    const std::string label=name(b->kind);rect(x-textWidth(label)/2-4,y-11,textWidth(label)+8,13,"#1b202c","#8d7755");text(x-textWidth(label)/2,y,label,"#f0d48a");
  }

  void drawInspector(){
    const int w=288,x=24,y=ViewH-278;
    const Building*b=selectedBuilding();const Unit*unit=nullptr;if(game.selectedCount()>0)for(const auto&u:game.units())if(u.selected){unit=&u;break;}
    const Node*node=game.selectedNode();
    int panelH=116;if(unit&&unit->kind==UnitKind::Villager)panelH=126;if(b&&b->buildProgress<1)panelH=126;
    panel(x,y,w,panelH);
    rect(x+10,y+10,48,48,"#1b202c","#53505b");
    if(b){if(b->kind==BuildingKind::Keep||b->kind==BuildingKind::Stronghold)iconShield(x+34,y+38,2);else if(b->kind==BuildingKind::Windmill)iconWheat(x+34,y+38,2);else if(b->kind==BuildingKind::Barracks||b->kind==BuildingKind::ArcheryRange)iconSwords(x+34,y+34,2);else iconSun(x+34,y+34,2);}
    else if(unit){
#ifdef RR_HAS_SDL
      if(unit->kind==UnitKind::Warden&&drawArt("warden_portrait",x+12,y+10,44,47)){}else iconPeople(x+34,y+34,2);
#else
      iconPeople(x+34,y+34,2);
#endif
    }
    else if(node){if(node->kind==NodeKind::Tree)iconWheat(x+34,y+36,2);else if(node->kind==NodeKind::Gold)iconCoin(x+34,y+38,2);else iconStone(x+34,y+38,2);}
    else iconSun(x+34,y+34,2);
    const std::string title=(b?name(b->kind):unit?name(unit->kind):node?(node->kind==NodeKind::Tree?(node->oak?"Oak Tree":"Fir Tree"):node->kind==NodeKind::Stone?"Stone Outcrop":node->kind==NodeKind::Gold?"Gold Vein":"Berry Bush"):"Settlement");
    const std::string detail=b?(b->faction==Faction::Enemy?"Dread Horde":b->kind==BuildingKind::Keep?"Town center / Tier "+std::string(b->tier==1?"I":"II"):b->buildProgress<1?"Under construction":"Economy"):unit?(unit->kind==UnitKind::Villager?std::string("Worker / ")+workerRoleName(unit->role):unit->kind==UnitKind::Warden?"Radiant champion":"Royal army"):node?"Resource deposit":"No unit selected";
    text(x+68,y+22,detail,"#c8a978");pixelText(x+68,y+38,title,"#f4e8cb",false);
    if(b||unit||node){
      const double hp=b?b->hp:unit?unit->hp:node?node->amount:0, maxHp=b?b->maxHp:unit?unit->maxHp:node?std::max(1,node->amount):1;
      rect(x+68,y+52,150,6,"#161a22","#3a3c46");const double ratio=std::clamp((b&&b->buildProgress<1)?b->buildProgress:hp/std::max(1.0,maxHp),0.0,1.0);
      rect(x+69,y+53,static_cast<int>(148*ratio),4,(b&&b->faction==Faction::Enemy)||(unit&&unit->faction==Faction::Enemy)?"#c45f57":"#92bd75");
      text(x+68,y+72,(b&&b->buildProgress<1)?(std::to_string(static_cast<int>(b->buildProgress*100))+"%"):(std::to_string(static_cast<int>(std::ceil(hp)))+" / "+std::to_string(static_cast<int>(maxHp))),"#9ba0a8");
      if(b&&!b->queue.empty()){const double progress=std::clamp(1.0-b->queue.front().remaining/trainingTime(b->queue.front().kind),0.0,1.0);rect(x+10,y+76,w-20,4,"#161a22","#3a3c46");rect(x+11,y+77,static_cast<int>((w-22)*progress),2,"#7dd0d8");text(x+10,y+90,name(b->queue.front().kind)+" in training"+(b->queue.size()>1?" +"+std::to_string(b->queue.size()-1):""),"#9ba0a8");}
      const std::string hint=b?(b->faction==Faction::Enemy?"Order your army to attack.":b->buildProgress<1?"A villager will build this.":(b->kind==BuildingKind::Keep&&b->tier<2?"U - raise to Citadel II":"V R K E M P - queue units")):unit?(unit->kind==UnitKind::Villager?"F1-F5 - worker role":"Right-click - order"):"Order a villager here.";
      if(textWidth(hint)>w-20){const std::string first=hint.substr(0,hint.size()/2),second=hint.substr(hint.size()/2);text(x+10,y+panelH-24,first,"#8f9499");text(x+10,y+panelH-12,second,"#8f9499");}
      else text(x+10,y+panelH-12,hint,"#8f9499");
    } else {
      text(x+68,y+64,"Click a unit or press H for","#8f9499");text(x+68,y+76,"your Keep. F selects the army.","#8f9499");
    }
  }

  int dockTab=0;
  // Advisor strip under the objectives: short contextual hints that keep the
  // early campaign legible without modal text.
  void drawAdvisor(){
    const int x=24,y=HeaderH+186,w=232;
    panel(x,y,w,58,"#20242e");
    circle(x+18,y+20,9,"#3b4152","#8d7755");iconSun(x+18,y+20,1);
    std::string tip;
    if(game.relicChoicePending())tip="Choose your relic to continue.";
    else if(!game.builtLumberCamp()&&game.resources().wood>=55)tip="Open BUILD and place a Lumber Camp on open ground.";
    else if(!game.builtLumberCamp())tip="Gather 55 wood, then build a Lumber Camp.";
    else if(game.trainedSoldiers()<2)tip="Queue two soldiers from ARMY to man the walls.";
    else if(game.enemyBuildingsRemaining()>0)tip="Scout outward - raider camps hide in the fog.";
    else tip="The frontier is quiet... for now.";
    if(textWidth(tip)>w-44){const auto mid=tip.rfind(' ',tip.size()/2);const std::string first=tip.substr(0,mid==std::string::npos?tip.size()/2:mid),second=tip.substr(mid==std::string::npos?tip.size()/2:mid+1);
      text(x+34,y+18,first,"#bfb7a5");text(x+34,y+32,second,"#bfb7a5");}
    else text(x+34,y+24,tip,"#bfb7a5");
  }
  void drawCommandDock(){
    const int w=std::min(ViewW-2*24,980),x=(ViewW-w)/2,h=118,y=ViewH-h-12;
    panel(x,y,w,h);
    const char*tabs[3]={"BUILD","ARMY","RESEARCH"};
    for(int i=0;i<3;++i){const int bx=x+10+i*84;bevel(bx,y+6,78,20,dockTab==i?"#3f4b38":"#292d38",dockTab==i?"#d0df8e":"#4c4c55");text(bx+10,y+20,tabs[i],dockTab==i?"#f4e8cb":"#b9b5aa");}
    const std::string hint=dockTab==1?std::to_string(game.selectedCount())+" IN COMPANY":"POP "+std::to_string(game.population())+" / "+std::to_string(game.populationCap())+"   KILLS "+std::to_string(game.kills());
    text(x+w-92-textWidth(hint),y+20,hint,"#8f9499");
    if(dockTab==0){
      static const char*labels[8]={"Cottage","Lumber Camp","Quarry","Windmill","Barracks","Archery","Tower","Smith"};
      static const char*notes[8]={"Housing","Wood","Stone","Food","Spears","Archers","Vision","Steel"};
      const int slotW=(w-24-70)/8;
      for(int i=0;i<8;++i){const int bx=x+12+i*slotW,by=y+32;const BuildingKind kind=BuildKeys[i];const bool available=game.isBuildingUnlocked(kind);const bool active=placing&&placement==kind;
        rect(bx,by,slotW-4,44,active?"#3f4b38":available?"#292d38":"#24272f",active?"#d0df8e":available?"#786749":"#46434a");
        text(bx+4,by+12,std::string(1,static_cast<char>('1'+i))+"  "+labels[i],available?"#e0d4bb":"#77767a");
        costBadge(bx+4,by+30,buildingCost(kind),game.resources());
        text(bx+slotW-46,by+30,notes[i],available?"#7f7d86":"#4f4e55");
        if(!available)iconLock(bx+slotW-18,by+8,1);}
      const int lcX=x+w-78,lcY=y+6;const bool lcReady=game.isBuildingUnlocked(BuildingKind::LumberCamp);const bool lcActive=placing&&placement==BuildingKind::LumberCamp;
      rect(lcX,lcY,66,100,lcActive?"#3f4b38":"#262b35",lcActive?"#d0df8e":!game.builtLumberCamp()?"#c8a978":"#786749");
      iconWood(lcX+22,lcY+22,1);text(lcX+8,lcY+44,"LUMBER",lcReady?"#e0d4bb":"#77767a");costBadge(lcX+8,lcY+58,buildingCost(BuildingKind::LumberCamp),game.resources());
      text(lcX+8,lcY+80,game.builtLumberCamp()?"BUILT":"OBJECTIVE",game.builtLumberCamp()?"#84b57b":"#e8bf79");
      text(x+12,y+h-8,"Place buildings on explored, flat ground; a nearby villager walks over to construct them. Wall spans Stone Wall tiles.","#8f9499");
    } else if(dockTab==1){
      static const char*labels[6]={"Villager","Spearman","Knight","Archer","Mage","Paladin"};
      static const char*hotkeys[6]={"V","R","K","E","M","P"};
      static const char*notes[6]={"Gathers","Front line","Heavy","Ranged","Arcane","Elite"};
      const int slotW=(w-24)/6;
      for(int i=0;i<6;++i){const int bx=x+12+i*slotW,by=y+32;const UnitKind kind=TrainKeys[i];
        rect(bx,by,slotW-6,44,"#292d38","#786749");
        text(bx+6,by+12,std::string("[")+hotkeys[i]+"]  "+labels[i],"#e0d4bb");
        text(bx+6,by+30,unitCostText(kind),"#b9b5aa");
        text(bx+slotW-54,by+30,notes[i],"#7f7d86");}
      text(x+12,y+h-8,"Right-click to move, gather or attack. F army, X attack-move, Q Solar Flare, G/B/N stance, Ctrl+M mute.","#8f9499");
    } else {
      const int slotW=(w-24)/9;
      for(int i=0;i<9;++i){const int bx=x+12+i*slotW,by=y+32;const bool done=game.researched(TechList[i]);
        rect(bx,by,slotW-4,44,done?"#2f4030":"#292d38",done?"#849175":"#786749");
        text(bx+4,by+11,std::string(1,static_cast<char>('1'+i))+" "+std::string(TechNames[i]).substr(0,12),done?"#a8bc8b":"#e0d4bb");
        if(!done)costBadge(bx+4,by+30,techCost(TechList[i]),game.resources());else text(bx+4,by+30,"RESEARCHED","#84b57b");}
      text(x+12,y+h-8,"Research unlocks troop recipes and advanced structures. Click a card or press its number. T opens the codex.","#8f9499");
    }
  }
  void drawModeHint(){
    std::string mode;if(finishing)mode="";else if(placing)mode="PLACE "+name(placement)+"  -  left-click a free site";else if(flareMode)mode="SOLAR FLARE  -  left-click to cast";else if(rallyMode)mode="RALLY POINT  -  right-click explored ground";else if(attackMode)mode="ATTACK ORDER  -  choose a destination";else if(moveMode)mode="MOVE ORDER  -  choose a destination";
    int y=HeaderH+8;
    if(!mode.empty()){const int w=textWidth(mode)+30;rect(ViewW/2-w/2,y,w,22,"#24262f","#79664c");text(ViewW/2-w/2+12,y+15,mode,"#ecd18f");y+=28;}
    if(!game.banner().empty()){const std::string&b=game.banner();const int w=textWidth(b)+26;rect(ViewW/2-w/2,y,w,22,"#24262f","#79664c");text(ViewW/2-w/2+12,y+15,b,"#ecd18f");}
  }

  void drawPauseWinOverlays(){
    if(game.paused()&&!game.relicChoicePending()){rect(ViewW/2-78,ViewH/2-24,156,48,"#252a32","#f0d48a");centeredText(ViewW/2,ViewH/2+6,"PAUSED","#f0d48a");}
    if(game.won()||game.defeated()){rect(ViewW/2-240,ViewH/2-70,480,140,"#252a32","#d1aa63");centeredText(ViewW/2,ViewH/2-30,game.won()?"REALM SECURED":"THE KEEP HAS FALLEN","#f0d48a");
      centeredText(ViewW/2,ViewH/2,game.won()?"Press C for the next unlocked chapter":"Press Enter to retry this chapter","#e4dcc8");
      centeredText(ViewW/2,ViewH/2+26,std::to_string(game.kills())+" enemies defeated  /  "+clockString(game.elapsed())+" elapsed","#bcb5a7");}
  }

  void drawSectionLabel(int x,int y,const std::string&label){
    text(x,y,label,"#8f9499");const int w=textWidth(label);line(x+w+10,y-3,x+212,y-3,"#3d3c46");
  }
  void drawObjectivesModern(){
    const int x=24,y=HeaderH+16,w=232;
    panel(x,y,w,158);
    text(x+14,y+18,"CHAPTER "+std::string(game.realmId()==1?"I":game.realmId()==2?"II":"III"),"#e8bf79");
    pixelText(x+14,y+34,game.realmName(),"#f4e8cb");
    line(x+14,y+46,x+w-14,y+46,"#3d3c46");
    const bool goals[3]={game.builtLumberCamp(),game.trainedSoldiers()>=2,game.enemyBuildingsRemaining()==0};
    const char*labels[3]={"Build a Lumber Camp","Train two soldiers","Defeat the Dread Horde"};
    int completed=0;for(bool g:goals)completed+=g?1:0;
    text(x+14,y+62,"OBJECTIVES","#8f9499");text(x+w-34,y+62,std::to_string(completed)+"/3","#c8a978");
    for(int i=0;i<3;++i){
      const int gy=y+84+i*20;const bool done=goals[i];
      rect(x+14,gy-9,11,11,done?"#2f4030":"#1c2130",done?"#849175":"#666671");
      if(done){line(x+16,gy-4,x+18,gy-2,"#cfe2a9");line(x+18,gy-2,x+22,gy-8,"#cfe2a9");}else rect(x+18,gy-5,3,3,"#e8bf79");
      text(x+32,gy,labels[i],done?"#a8bc8b":"#e1d3b8");
      if(i==1)text(x+w-30,gy,std::to_string(std::min(2,game.trainedSoldiers()))+"/2","#a6aaac");}
    line(x+14,y+126,x+w-14,y+126,"#3d3c46");
    text(x+14,y+144,"REALM "+std::to_string(game.realmId())+" OF 3    WAVE "+std::to_string(game.wave()+1),"#6f7079");
  }

  void drawMinimapPanel(){
    const int mapW=196,mapH=104,px=ViewW-mapW-24,py=HeaderH+118;
    panel(px-8,py-26,mapW+16,mapH+74);
    text(px,py-12,"REALM MAP","#c8a978");
    int explored=0,total=0;for(int ty=0;ty<game.height();++ty)for(int tx=0;tx<game.width();++tx){const auto&t=game.tile(tx,ty);if(t.terrain==Terrain::Void)continue;++total;if(t.seen)++explored;}
    text(px+mapW-34,py-12,std::to_string(total?explored*100/total:0)+"%","#8f9499");
    rect(px-4,py-4,mapW+8,mapH+8,"#141821","#8d7755");
#ifdef RR_HAS_SDL
    const auto now=std::chrono::steady_clock::now();
    if(minimapTerrain&&(minimapUpdated.time_since_epoch().count()==0||now-minimapUpdated>std::chrono::milliseconds(250))){
      std::array<std::uint32_t,200*108> pixels{};
      for(int my=0;my<mapH;++my)for(int mx=0;mx<mapW;++mx){
        const int tx=std::min(game.width()-1,mx*game.width()/mapW),ty=std::min(game.height()-1,my*game.height()/mapH);const auto&t=game.tile(tx,ty);
        const char*shade="#141821";
        if(t.seen){switch(t.terrain){case Terrain::Grass:shade="#66844c";break;case Terrain::Meadow:shade="#829b55";break;case Terrain::Dirt:shade="#98764d";break;case Terrain::Cobble:shade="#77736c";break;case Terrain::Water:shade=game.winter()?"#a5c0c5":"#365d71";break;case Terrain::Hill:shade="#85914e";break;case Terrain::Cliff:shade="#71614e";break;case Terrain::Ramp:shade="#a99a61";break;case Terrain::Sand:shade="#b69b66";break;case Terrain::Corrupted:shade="#4e455d";break;case Terrain::Void:break;}if(!t.visible)shade=fogTerrainShade(t.terrain);}
        pixels[static_cast<size_t>(my*200+mx)]=0xff000000u|static_cast<std::uint32_t>(color(shade));
      }
      SDL_UpdateTexture(minimapTerrain,nullptr,pixels.data(),200*sizeof(std::uint32_t));minimapUpdated=now;
    }
    if(minimapTerrain){const SDL_FRect dst{static_cast<float>(px),static_cast<float>(py),static_cast<float>(mapW),static_cast<float>(mapH)};SDL_RenderTexture(display->renderer,minimapTerrain,nullptr,&dst);}
#endif
    for(const auto&n:game.nodes())if(n.amount>0&&(n.kind==NodeKind::Stone||n.kind==NodeKind::Gold)&&game.tile(static_cast<int>(n.x/TileSize),static_cast<int>(n.y/TileSize)).seen){const int x=px+static_cast<int>(n.x/(game.width()*TileSize)*mapW),y=py+static_cast<int>(n.y/(game.height()*TileSize)*mapH);rect(x,y,2,2,n.kind==NodeKind::Gold?"#f1c953":"#c1c8c4");}
    for(const auto&b:game.buildings()){if(b.faction==Faction::Enemy&&!visible(b))continue;const int x=px+static_cast<int>(b.x/(game.width()*TileSize)*mapW),y=py+static_cast<int>(b.y/(game.height()*TileSize)*mapH),bw=std::max(3,b.width*mapW/game.width()),bh=std::max(3,b.height*mapH/game.height());rect(x-bw/2,y-bh/2,bw,bh,b.faction==Faction::Player?"#edd192":"#d67b70");}
    for(const auto&u:game.units()){if(u.faction==Faction::Enemy&&!game.tile(static_cast<int>(u.x/TileSize),static_cast<int>(u.y/TileSize)).visible)continue;const int x=px+static_cast<int>(u.x/(game.width()*TileSize)*mapW),y=py+static_cast<int>(u.y/(game.height()*TileSize)*mapH);rect(x,y,2,2,u.faction==Faction::Player?"#f2d16f":"#ff4655");}
    const double z=viewZoom();const int rawX=static_cast<int>(camX/(game.width()*TileSize)*mapW),rawY=static_cast<int>(camY/(game.height()*TileSize)*mapH),rawW=std::max(10,static_cast<int>(ViewW/z/(game.width()*TileSize)*mapW)),rawH=std::max(10,static_cast<int>(ViewH/z/(game.height()*TileSize)*mapH)),vx=std::max(0,rawX),vy=std::max(0,rawY),vr=std::min(mapW,rawX+rawW),vb=std::min(mapH,rawY+rawH);
    if(vr>vx&&vb>vy){rrSetColor(display,gc,color("#e0cf9a"));rrDrawRect(display,window,gc,px+vx,py+vy,vr-vx,vb-vy);}
    const int buttonY=py+mapH+8;bevel(px,buttonY,60,18,"#292d38");text(px+8,buttonY+12,"HOME","#d7d1c3");bevel(px+66,buttonY,26,18,"#292d38");text(px+75,buttonY+12,"-","#d7d1c3");bevel(px+96,buttonY,26,18,"#292d38");text(px+103,buttonY+12,"+","#d7d1c3");
  }
  void reactToOutcome(){
    if(game.won()&&!victoryShown){victoryShown=true;uiAudio().playVictory();finishing=true;}
    if(game.defeated()&&!defeatShown){defeatShown=true;uiAudio().playAscend();finishing=true;}
    if(!game.won()&&!game.defeated())finishing=false;
  }
  void edgePan(){
    if(dragging)return;
    const int margin=6;const double dir=1.0;
    if(mouseY>=HeaderH&&mouseY<ViewH-124){if(mouseX<margin)panDirX-=dir;else if(mouseX>ViewW-margin)panDirX+=dir;}
    if(mouseX>=0&&mouseX<ViewW&&mouseY>=HeaderH&&mouseY<ViewH){if(mouseY<HeaderH+margin)panDirY-=dir;else if(mouseY>ViewH-margin)panDirY+=dir;}
    if(mouseY>HeaderH-32&&mouseY<HeaderH+margin+2&&mouseX<24)panDirY-=0.6;
  }
  void drawHud(){
    drawTopBar();drawObjectivesModern();drawAdvisor();drawRaidWatch();drawMinimapPanel();drawInspector();drawCommandDock();drawModeHint();drawPauseWinOverlays();
    if(techMenu)drawTechMenu();if(campaignMenu)drawCampaignMenu();if(helpMenu)drawHelp();if(game.relicChoicePending())drawRelicMenu();
  }
  void render(){rect(0,0,ViewW,ViewH,"#0d1119");reactToOutcome();drawWorld();drawHud();rrPresent(display);}
  void overlayCard(const char*title,const char*subtitle){rect(ViewW/2-255,ViewH/2-250,510,500,"#282933","#b99a67");rect(ViewW/2-255,ViewH/2-250,510,58,"#37323b","#b99a67");text(ViewW/2-224,ViewH/2-214,title,"#f1d28c");text(ViewW/2-224,ViewH/2-195,subtitle,"#c2b9a8");}
  void drawTechMenu(){overlayCard("ROYAL CODEX","Click a technology or press 1-9 | Escape closes");int y=ViewH/2-157;for(int i=0;i<9;++i){Technology t=TechList[i];const bool done=game.researched(t);const char*shade=done?"#84b57b":"#e8dcc4";text(ViewW/2-220,y,"["+std::to_string(i+1)+"]  "+std::string(TechNames[i])+(done?"  (DONE)":""),shade);y+=36;}text(ViewW/2-220,ViewH/2+186,"Sanctum and Prismatic Rites require Keep Tier II; troop recipes need their blueprint.","#aaa79d");}
  void drawCampaignMenu(){overlayCard("FRONTIER CAMPAIGN","Click a realm or press 1-3 | locked chapters require victory");for(int i=0;i<3;++i){const bool open=i+1<=game.unlockedRealm();const int y=ViewH/2-155+i*72;text(ViewW/2-220,y,"["+std::to_string(i+1)+"]  "+std::string(RealmNames[i])+(open?"":"  (LOCKED)"),open?"#f0d48a":"#77777a");text(ViewW/2-185,y+23,i==0?"Meadow frontier | establish a first settlement":i==1?"Amber canyon | stronger enemy camps":"Obsidian border | final campaign realm","#b5b1a6");}text(ViewW/2-220,ViewH/2+105,"Your active realm will be replaced when you travel.","#aaa79d");}
  void drawHelp(){overlayCard("FRONTIER FIELD GUIDE","Controls and strategy");const char*rows[]={"WASD / arrows     Pan camera; wheel zooms around the pointer.","Left-click           Select units, place buildings, or cast the Flare.","Right-click          Move selected troops; click enemies to engage.","1-0                   Select building placement; Escape cancels.","V / R / K / E       Train villagers, spearmen, knights, archers.","M / P                 Train Sunweavers and Prism Paladins.","F / Z / X / Q         Army select / move / attack / Solar Flare.","T / U / C / J       Research / upgrade / campaign / guide.","Space                  Pause. F1-F5 assign worker resource roles.","Explore outward: fog hides enemy camps until your scouts approach.","Villagers gather finite nearby deposits and return to settlement.","Winter freezes lakes; rain and snow reduce vision."};int y=ViewH/2-155;for(auto row:rows){text(ViewW/2-222,y,row,"#ded6c5");y+=27;}text(ViewW/2-220,ViewH/2+188,"Press Escape or J to close.","#e7c978");}
  void drawRelicMenu(){overlayCard("CHOOSE A RELIC","Choose one permanent boon for this realm");const auto&choices=game.relicChoices();for(size_t i=0;i<choices.size();++i){const int y=ViewH/2-153+static_cast<int>(i)*84;text(ViewW/2-220,y,"["+std::to_string(i+1)+"]  "+relicName(choices[i]),"#f0d48a");text(ViewW/2-185,y+24,relicDescription(choices[i]),"#d5d0c5");}text(ViewW/2-220,ViewH/2+181,"Choice pauses the realm until selected.","#aaa79d");}
  std::string relicDescription(Relic r)const{switch(r){case Relic::VanguardBanner:return "Spearmen and Knights deal +5 damage.";case Relic::SunfeatherQuiver:return "Archers, Mages and towers attack faster.";case Relic::GoldenHarvest:return "Villagers carry more from each resource node.";case Relic::Hearthstone:return "+8 population capacity.";case Relic::LionheartCrest:return "Melee troops regenerate health over time.";case Relic::ArclandsConduit:return "Solar Flare recharges faster.";case Relic::RadiantPrism:return "Your troops and towers deal bonus damage.";}return "";}
  void keyDown(RRKeyEvent&e){const RRKeySym k=rrKeySymbol(&e,0);const bool shift=(e.state&ShiftMask)!=0;
    if(k==RRKey_Tab){dockTab=(dockTab+1)%3;return;}
    if((e.state&ControlMask)&&(k=='m'||k=='M')){setAudioMuted(!audioMuted());if(!audioMuted())uiAudio().playClick();return;}
    if(k==RRKey_w||k==RRKey_Up)panUp=true;if(k==RRKey_s||k==RRKey_Down)panDown=true;if(k==RRKey_a||k==RRKey_Left)panLeft=true;if(k==RRKey_d||k==RRKey_Right)panRight=true;if(e.keycode&&e.type==KeyPress&&e.state&ControlMask)return;
    if(game.relicChoicePending()){if(k>=RRKey_1&&k<=RRKey_3){int i=static_cast<int>(k-RRKey_1);if(i<static_cast<int>(game.relicChoices().size()))game.chooseRelic(game.relicChoices()[i]);}return;}
    if(techMenu){if(k>=RRKey_1&&k<=RRKey_9)useTech(static_cast<int>(k-RRKey_1));else if(k==RRKey_Escape||k==RRKey_t)techMenu=false;return;}
    if(campaignMenu){if(k>=RRKey_1&&k<=RRKey_3){const int id=static_cast<int>(k-RRKey_0);if(id<=game.unlockedRealm()){game.startRealm(id);campaignMenu=false;centerOnKeep();}}else if(k==RRKey_Escape||k==RRKey_c)campaignMenu=false;return;}
    if(helpMenu){if(k==RRKey_Escape||k==RRKey_j||k==RRKey_question)helpMenu=false;return;}
    if(game.won()||game.defeated()){if(k==RRKey_Return||k==RRKey_KP_Enter){game.restart();centerOnKeep();}else if(k==RRKey_c){campaignMenu=true;}return;}
    if(k==RRKey_Escape){placing=flareMode=attackMode=moveMode=rallyMode=false;game.clearSelection();}
    else if(k==RRKey_space)game.togglePause();else if(k==RRKey_plus||k==RRKey_equal||k==RRKey_minus)game.toggleSpeed();else if(k==RRKey_y||k==RRKey_Y)game.callWaveEarly();else if(k==RRKey_h||k==RRKey_H)centerOnKeep();else if(k==RRKey_t||k==RRKey_T){techMenu=true;rallyMode=moveMode=attackMode=false;}else if(k==RRKey_c||k==RRKey_C){campaignMenu=true;rallyMode=moveMode=attackMode=false;}else if(k==RRKey_j||k==RRKey_J||k==RRKey_question){helpMenu=true;rallyMode=moveMode=attackMode=false;}
    else if(k==RRKey_u||k==RRKey_U)game.upgradeKeep();else if(k==RRKey_f||k==RRKey_F)game.selectArmy();else if(k==RRKey_z||k==RRKey_Z){if(game.selectedCount()==0)game.selectArmy();moveMode=!moveMode;placing=flareMode=attackMode=rallyMode=false;}else if(k==RRKey_x||k==RRKey_X){if(game.selectedCount()==0)game.selectArmy();attackMode=!attackMode;placing=flareMode=moveMode=rallyMode=false;}
    else if(k==RRKey_q||k==RRKey_Q){const bool hasReadyWarden=game.heroCooldown()<=0&&std::any_of(game.units().begin(),game.units().end(),[](const Unit&u){return u.faction==Faction::Player&&u.kind==UnitKind::Warden;});if(hasReadyWarden){flareMode=!flareMode;placing=attackMode=moveMode=rallyMode=false;}}
    else if(k==RRKey_g||k==RRKey_G)game.setArmyStance(ArmyStance::Aggressive);else if(k==RRKey_b||k==RRKey_B)game.setArmyStance(ArmyStance::Hold);else if(k==RRKey_n||k==RRKey_N)game.setArmyStance(ArmyStance::Defend);
    else if((k==RRKey_r||k==RRKey_R)&&shift){if(game.canSetRallyPoint(game.selectedBuildingId())){rallyMode=true;placing=flareMode=attackMode=moveMode=false;}}else if(k==RRKey_v||k==RRKey_V)game.recruit(UnitKind::Villager);else if(k==RRKey_r||k==RRKey_R)game.recruit(UnitKind::Spearman);else if(k==RRKey_k||k==RRKey_K)game.recruit(UnitKind::Swordsman);else if(k==RRKey_e||k==RRKey_E)game.recruit(UnitKind::Archer);else if(k==RRKey_m||k==RRKey_M)game.recruit(UnitKind::Sunweaver);else if(k==RRKey_p||k==RRKey_P)game.recruit(UnitKind::PrismPaladin);
    else if(k>=RRKey_1&&k<=RRKey_9)togglePlacement(BuildKeys[static_cast<int>(k-RRKey_1)]);else if(k==RRKey_0)togglePlacement(BuildKeys[9]);
    else if(k>=RRKey_F1&&k<=RRKey_F5){const int i=static_cast<int>(k-RRKey_F1);const WorkerRole role=static_cast<WorkerRole>(i+1);game.assignWorkerRole(role,shift?-1:1);}
    else if(k==RRKey_bracketleft)game.adjustWorkerRole(selectedRole,-1);else if(k==RRKey_bracketright)game.adjustWorkerRole(selectedRole,1);
  }
  void keyUp(RRKeyEvent&e){const RRKeySym k=rrKeySymbol(&e,0);if(k==RRKey_w||k==RRKey_Up)panUp=false;if(k==RRKey_s||k==RRKey_Down)panDown=false;if(k==RRKey_a||k==RRKey_Left)panLeft=false;if(k==RRKey_d||k==RRKey_Right)panRight=false;}
  void click(int x,int y,unsigned state){const int bx=ViewW-12-196;rallyMode=false;worldAt(x,y);if(game.relicChoicePending()){if(y>=ViewH/2-180&&y<ViewH/2+100){const int i=(y-(ViewH/2-153))/84;if(i>=0&&i<static_cast<int>(game.relicChoices().size()))game.chooseRelic(game.relicChoices()[i]);}return;}if(techMenu){const int first=ViewH/2-157;if(x>=ViewW/2-235&&x<=ViewW/2+235&&y>=first-12&&y<first+9*36){const int row=(y-first+18)/36;if(row>=0&&row<9)useTech(row);}else if(y<ViewH/2-250||y>ViewH/2+250||x<ViewW/2-255||x>ViewW/2+255)techMenu=false;return;}if(campaignMenu){bool choseRealm=false;for(int i=0;i<3;++i){const int rowY=ViewH/2-155+i*72;if(x>=ViewW/2-235&&x<=ViewW/2+235&&y>=rowY-14&&y<=rowY+39){const int id=i+1;if(id<=game.unlockedRealm()){game.startRealm(id);campaignMenu=false;centerOnKeep();}choseRealm=true;break;}}if(!choseRealm&&(y<ViewH/2-250||y>ViewH/2+250||x<ViewW/2-255||x>ViewW/2+255))campaignMenu=false;return;}if(helpMenu){if(y<ViewH/2-250||y>ViewH/2+250||x<ViewW/2-255||x>ViewW/2+255)helpMenu=false;return;}if(y<HeaderH){if(y>=10&&y<34){if(x>=bx&&x<bx+44)game.togglePause();else if(x>=bx+48&&x<bx+78)game.toggleSpeed();else if(x>=bx+82&&x<bx+116&&!game.paused()&&!game.won()&&!game.defeated())game.callWaveEarly();else if(x>=bx+120&&x<bx+154){setAudioMuted(!audioMuted());if(!audioMuted())uiAudio().playClick();}else if(x>=bx+158&&x<bx+184)helpMenu=true;}else if(y>=14&&y<54&&x>=ViewW-320&&x<ViewW-250){campaignMenu=true;}return;}if(onMinimap(x,y)){panFromMinimap(x,y);minimapDragging=true;return;}
    {const int mapW=196,px=ViewW-mapW-24,py=HeaderH+118,buttonY=py+104+8;if(y>=buttonY&&y<buttonY+18&&x>=px&&x<px+126){if(x<px+64)centerOnKeep();else if(x<px+96)zoomAt(ViewW/2,ViewH/2,1/1.15);else zoomAt(ViewW/2,ViewH/2,1.15);return;}}{const int dockW=std::min(ViewW-2*24,980),dockX=(ViewW-dockW)/2,dockY=ViewH-130,dockH=118;if(y>=dockY&&y<dockY+dockH){if(y<dockY+27){const int i=(x-dockX-10)/84;if(i>=0&&i<3&&(x-dockX-10)%84<78){dockTab=i;uiAudio().playClick();}}else if(y>=dockY+32&&y<dockY+78){if(dockTab==0){const int slotW=(dockW-24-70)/8;if(x>=dockX+dockW-78&&x<dockX+dockW-12)togglePlacement(BuildingKind::LumberCamp);else{const int i=(x-dockX-12)/slotW;if(i>=0&&i<8&&(x-dockX-12)%slotW<slotW-4)togglePlacement(BuildKeys[i]);}}else if(dockTab==1){const int slotW=(dockW-24)/6;const int i=(x-dockX-12)/slotW;if(i>=0&&i<6&&(x-dockX-12)%slotW<slotW-6){placing=flareMode=attackMode=moveMode=rallyMode=false;game.recruit(TrainKeys[i]);}}else{const int slotW=(dockW-24)/9;const int i=(x-dockX-12)/slotW;if(i>=0&&i<9&&(x-dockX-12)%slotW<slotW-4)useTech(i);}}return;}}
    if(y>=ViewH-24){return;}if(y<HeaderH+16)return;
    if(x<264&&y>=HeaderH+16&&y<HeaderH+164)return;
    if(x>=ViewW-232&&y>=HeaderH+16&&y<HeaderH+80)return;
    if(x>=24&&x<24+288&&y>=ViewH-278&&y<ViewH-150)return;if(flareMode){game.solarFlare(mouseWX,mouseWY);flareMode=false;return;}if(placing){if(game.place(placement,mouseWX,mouseWY)&&(!(state&ShiftMask)||!game.canAfford(placement)))placing=false;}else{const Unit*hit=nullptr;double nearest=24;for(const auto&u:game.units())if(u.faction==Faction::Player&&visible(u.x,u.y)){const double d=std::hypot(mouseWX-u.x,mouseWY-u.y);if(d<nearest){nearest=d;hit=&u;}}bool sameKind=false;if(hit){const auto now=std::chrono::steady_clock::now();sameKind=hasLastUnitClick&&hit->kind==lastUnitKind&&std::chrono::duration_cast<std::chrono::milliseconds>(now-lastUnitClick).count()<320;lastUnitClick=now;lastUnitKind=hit->kind;hasLastUnitClick=true;}game.selectAt(mouseWX,mouseWY,state&ShiftMask,sameKind);}}
};
}

int main(int argc,char**argv) {
  (void)argc;(void)argv;
  SoundEngine& gameAudio=uiAudio();
  RRDisplay* display=rrOpenDisplay(nullptr);
  if(!display){std::cerr<<"Could not initialize the game display.\n";return 1;}
  const int screen=rrDefaultScreen(display);
  RRWindow window=rrCreateWindow(display,rrRootWindow(display,screen),40,40,ViewW,ViewH,1,rrBlack(display,screen),rrBlack(display,screen));
  if(!window){std::cerr<<"Could not create the game window.\n";rrCloseDisplay(display);return 1;}
  rrSetWindowTitle(display,window,"Radiant Realms - Frontier Campaign");
  rrSelectInput(display,window,ExposureMask|KeyPressMask|KeyReleaseMask|ButtonPressMask|ButtonReleaseMask|PointerMotionMask|StructureNotifyMask);
  RRAtom wmDelete=rrQuitToken(display,"WM_DELETE_WINDOW",False);rrRegisterQuit(display,window,&wmDelete,1);
  RRSizeHints hints{};hints.flags=PMinSize;hints.min_width=DesignW;hints.min_height=DesignH;rrSetMinimumSize(display,window,&hints);
  RRGC gc=rrCreateGC(display,window,0,nullptr);rrShowWindow(display,window);
  Frontend ui(display,screen,window,gc);gameAudio.open();bool running=true;
  auto previous=std::chrono::steady_clock::now(),lastSave=previous;
  while(running){
    const auto frameStart=std::chrono::steady_clock::now();
    while(rrPollEvents(display)){
      RRUiEvent e;rrNextEvent(display,&e);
      if(e.type==ClientMessage&&static_cast<RRAtom>(e.xclient.data.l[0])==wmDelete)running=false;
      else if(e.type==ConfigureNotify){if(e.xconfigure.width!=ViewW||e.xconfigure.height!=ViewH)ui.resizeView(e.xconfigure.width,e.xconfigure.height);}
      else if(e.type==KeyPress)ui.keyDown(e.xkey);
      else if(e.type==KeyRelease){RRUiEvent next{};if(rrPollEvents(display)&&rrPeekEvent(display,&next)&&next.type==KeyPress&&next.xkey.keycode==e.xkey.keycode&&next.xkey.time==e.xkey.time){rrNextEvent(display,&next);continue;}ui.keyUp(e.xkey);}
      else if(e.type==ButtonPress){
        if(e.xbutton.button==Button4)ui.zoomAt(e.xbutton.x,e.xbutton.y,1.15);
        else if(e.xbutton.button==Button5)ui.zoomAt(e.xbutton.x,e.xbutton.y,1/1.15);
        else if(e.xbutton.button==Button3){const bool onMap=ui.onMinimap(e.xbutton.x,e.xbutton.y);const bool inWorld=e.xbutton.y>HeaderH&&e.xbutton.y<ViewH-132;if(inWorld&&!onMap&&!ui.techMenu&&!ui.campaignMenu&&!ui.helpMenu&&!ui.game.relicChoicePending()&&!ui.placing&&!ui.flareMode){ui.worldAt(e.xbutton.x,e.xbutton.y);if(ui.rallyMode){if(ui.game.setRallyPoint(ui.game.selectedBuildingId(),ui.mouseWX,ui.mouseWY))ui.rallyMode=false;}else ui.game.command(ui.mouseWX,ui.mouseWY,ui.attackMode,ui.moveMode);ui.attackMode=ui.moveMode=false;}}
        else if(e.xbutton.button==Button2||(e.xbutton.button==Button1&&(e.xbutton.state&Mod1Mask))){ui.dragging=true;ui.lastX=e.xbutton.x;ui.lastY=e.xbutton.y;}
        else if(e.xbutton.button==Button1){ui.worldAt(e.xbutton.x,e.xbutton.y);ui.selectDragging=true;ui.selectStartX=e.xbutton.x;ui.selectStartY=e.xbutton.y;ui.selectStartWX=ui.mouseWX;ui.selectStartWY=ui.mouseWY;}
      }
      else if(e.type==ButtonRelease){
        if(e.xbutton.button==Button2)ui.dragging=false;
        if(e.xbutton.button==Button1&&ui.minimapDragging)ui.minimapDragging=false;
        if(e.xbutton.button==Button1){
          ui.dragging=false;ui.worldAt(e.xbutton.x,e.xbutton.y);
          if(ui.selectDragging){
            const bool box=std::abs(e.xbutton.x-ui.selectStartX)>7||std::abs(e.xbutton.y-ui.selectStartY)>7;
            const bool inWorld=e.xbutton.y>HeaderH&&e.xbutton.y<ViewH-132&&!ui.onMinimap(e.xbutton.x,e.xbutton.y);const bool startInWorld=ui.selectStartY>HeaderH&&ui.selectStartY<ViewH-132&&!ui.onMinimap(ui.selectStartX,ui.selectStartY);
            if((ui.moveMode||ui.attackMode)&&inWorld&&(!box||startInWorld)&&!ui.placing&&!ui.flareMode&&!ui.techMenu&&!ui.campaignMenu&&!ui.helpMenu&&!ui.game.relicChoicePending()){ui.worldAt(e.xbutton.x,e.xbutton.y);ui.game.command(ui.mouseWX,ui.mouseWY,ui.attackMode,ui.moveMode);ui.attackMode=ui.moveMode=false;}
            else if(box){if(startInWorld&&inWorld&&!ui.placing&&!ui.flareMode&&!ui.techMenu&&!ui.campaignMenu&&!ui.helpMenu&&!ui.game.relicChoicePending())ui.game.selectRectangle(ui.selectStartWX,ui.selectStartWY,ui.mouseWX,ui.mouseWY,(e.xbutton.state&ShiftMask)!=0);}
            else ui.click(e.xbutton.x,e.xbutton.y,e.xbutton.state);
          }
          ui.selectDragging=false;
        }
      }
      else if(e.type==MotionNotify){
        if(ui.mouseX!=e.xmotion.x||ui.mouseY!=e.xmotion.y){ui.mouseX=e.xmotion.x;ui.mouseY=e.xmotion.y;}
        if(ui.dragging){const double z=ui.viewZoom();ui.camX-=(e.xmotion.x-ui.lastX)/z;ui.camY-=(e.xmotion.y-ui.lastY)/z;ui.lastX=e.xmotion.x;ui.lastY=e.xmotion.y;ui.camVX=0;ui.camVY=0;}
        ui.worldAt(e.xmotion.x,e.xmotion.y);
        if(ui.minimapDragging)ui.panFromMinimap(e.xmotion.x,e.xmotion.y);
      }
    }
    const auto now=std::chrono::steady_clock::now();const double dt=std::chrono::duration<double>(now-previous).count();previous=now;
    // Smooth, inertial camera: ease the camera velocity toward the input
    // direction so panning glides into motion and settles instead of snapping.
    // The zoom stays at integer steps (pixel-perfect / crisp); only the motion
    // is eased, which is what makes the view feel smooth.
    ui.panDirX=static_cast<double>(static_cast<int>(ui.panRight)-static_cast<int>(ui.panLeft));
    ui.panDirY=static_cast<double>(static_cast<int>(ui.panDown)-static_cast<int>(ui.panUp));
    ui.edgePan();
    if(ui.panDirX!=0&&ui.panDirY!=0){ui.panDirX*=0.70710678;ui.panDirY*=0.70710678;}
    const double panSpeed=560.0/ui.viewZoom();
    const double targetVX=ui.panDirX*panSpeed,targetVY=ui.panDirY*panSpeed;
    const double k=1.0-std::exp(-std::min(dt,.05)*9.0);
    ui.camVX+=(targetVX-ui.camVX)*k;
    ui.camVY+=(targetVY-ui.camVY)*k;
    ui.camX+=ui.camVX*std::min(dt,.05);
    ui.camY+=ui.camVY*std::min(dt,.05);
    ui.clampCamera();
    ui.game.update(std::min(dt,.05));
    gameAudio.serviceStream();
    if(std::chrono::duration<double>(now-lastSave).count()>8){ui.game.save(ui.savePath);lastSave=now;}
    ui.render();
    const auto frameElapsed=std::chrono::steady_clock::now()-frameStart;const auto targetFrame=std::chrono::milliseconds(16);if(frameElapsed<targetFrame)std::this_thread::sleep_for(targetFrame-frameElapsed);
  }
  ui.game.save(ui.savePath);gameAudio.close();rrFreeGC(display,gc);rrDestroyWindow(display,window);rrCloseDisplay(display);return 0;
}
#endif
