#include "radiant/engine.hpp"
#include "radiant/frontend.hpp"
#include "radiant/arc_lands_palette.hpp"
#include "radiant/hill_tiles.hpp"
#include "radiant/shadow.hpp"
#include "radiant/user_paths.hpp"
#include "frontier_layout.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <functional>
#include <array>
#include <iostream>
#include <initializer_list>
#include <string>
#include <unordered_map>
#ifdef RR_HAS_SDL
#include "radiant/editor_ui.hpp"
#include "radiant/sdl_compat.hpp"
#include "radiant/gpu_canvas.hpp"
#include "radiant/main_menu.hpp"
#include "radiant/studio_splash.hpp"
#include <SDL3_image/SDL_image.h>
#include <memory>
#endif

namespace radiant {
namespace {
int ViewW=1280,ViewH=720;
constexpr int HeaderH=72,FooterH=116,DesignW=1280,DesignH=720;
constexpr int RenderCanvasW=960,RenderCanvasH=540;
const Technology TechList[]={Technology::Archery,Technology::WatchtowerBlueprint,Technology::BlacksmithBlueprint,Technology::KnightTraining,Technology::SanctumBlueprint,Technology::TemperedBlades,Technology::PlateArmor,Technology::ForesterAxes,Technology::PrismaticRites};
const BuildingKind BuildKeys[]={BuildingKind::Cottage,BuildingKind::LumberCamp,BuildingKind::Quarry,BuildingKind::Windmill,BuildingKind::Barracks,BuildingKind::ArcheryRange,BuildingKind::Watchtower,BuildingKind::Blacksmith,BuildingKind::SunSanctum,BuildingKind::StoneWall};
const UnitKind TrainKeys[]={UnitKind::Villager,UnitKind::Spearman,UnitKind::Swordsman,UnitKind::Archer,UnitKind::Sunweaver,UnitKind::PrismPaladin};
const char* TechNames[]={"Fletching Guild","Masonry Fortifications","Royal Ironworks","Chivalric Order","Arcane Sanctification","Tempered Sun-Steel","Radiant Plate Mail","Gilded Steel Tools","Prismatic Rites"};
int clampi(int x,int lo,int hi){return std::max(lo,std::min(hi,x));}
// 5x7 bitmap font shared by the GPU canvas.
const std::array<unsigned char,7>& glyphRows(char c){
  using G=std::array<unsigned char,7>;
  static const std::array<G,96> table=[](){
    std::array<G,96> t{};auto put=[&](char ch,G rows){t[static_cast<size_t>(ch)-32]=rows;};
    put(' ',{0,0,0,0,0,0,0});put('!',{4,4,4,4,4,0,4});put('"',{10,10,10,0,0,0,0});put('#',{10,31,10,10,31,10,0});
    put('$',{4,15,20,14,5,30,4});put('%',{17,2,4,8,16,17,0});put('&',{12,18,20,8,21,18,13});put('\'',{4,4,8,0,0,0,0});
    put('(',{2,4,8,8,8,4,2});put(')',{8,4,2,2,2,4,8});put('*',{0,17,10,31,10,17,0});put('+',{0,4,4,31,4,4,0});
    put(',',{0,0,0,0,4,4,8});put('-',{0,0,0,31,0,0,0});put('.',{0,0,0,0,0,12,12});put('/',{1,2,2,4,8,8,16});
    put('0',{14,17,19,21,25,17,14});put('1',{4,12,4,4,4,4,14});put('2',{14,17,1,2,4,8,31});put('3',{30,1,1,14,1,1,30});
    put('4',{2,6,10,18,31,2,2});put('5',{31,16,16,30,1,1,30});put('6',{14,16,16,30,17,17,14});put('7',{31,1,2,4,8,8,8});
    put('8',{14,17,17,14,17,17,14});put('9',{14,17,17,15,1,1,14});put(':',{0,4,4,0,4,4,0});put(';',{0,4,4,0,4,4,8});
    put('<',{2,4,8,16,8,4,2});put('=',{0,31,0,31,0,0,0});put('>',{8,4,2,1,2,4,8});put('?',{14,17,1,2,4,0,4});
    put('@',{14,17,23,21,23,16,14});put('A',{14,17,17,31,17,17,17});put('B',{30,17,17,30,17,17,30});put('C',{14,17,16,16,16,17,14});
    put('D',{30,17,17,17,17,17,30});put('E',{31,16,16,30,16,16,31});put('F',{31,16,16,30,16,16,16});put('G',{14,17,16,23,17,17,15});
    put('H',{17,17,17,31,17,17,17});put('I',{14,4,4,4,4,4,14});put('J',{7,2,2,2,18,18,12});put('K',{17,18,20,24,20,18,17});
    put('L',{16,16,16,16,16,16,31});put('M',{17,27,21,21,17,17,17});put('N',{17,25,21,19,17,17,17});put('O',{14,17,17,17,17,17,14});
    put('P',{30,17,17,30,16,16,16});put('Q',{14,17,17,17,21,18,13});put('R',{30,17,17,30,20,18,17});put('S',{15,16,16,14,1,1,30});
    put('T',{31,4,4,4,4,4,4});put('U',{17,17,17,17,17,17,14});put('V',{17,17,17,17,17,10,4});put('W',{17,17,17,21,21,21,10});
    put('X',{17,17,10,4,10,17,17});put('Y',{17,17,10,4,4,4,4});put('Z',{31,1,2,4,8,16,31});put('[',{14,8,8,8,8,8,14});
    put('\\',{16,8,8,4,2,2,1});put(']',{14,2,2,2,2,2,14});put('^',{4,10,17,0,0,0,0});put('_',{0,0,0,0,0,0,31});
    put('`',{8,4,2,0,0,0,0});put('a',{0,0,14,1,15,17,15});put('b',{16,16,30,17,17,17,30});put('c',{0,0,14,16,16,17,14});
    put('d',{1,1,15,17,17,17,15});put('e',{0,0,14,17,31,16,14});put('f',{6,9,8,28,8,8,8});put('g',{0,15,17,17,15,1,14});
    put('h',{16,16,30,17,17,17,17});put('i',{4,0,12,4,4,4,14});put('j',{2,0,6,2,2,18,12});put('k',{16,16,18,20,24,20,18});
    put('l',{12,4,4,4,4,4,14});put('m',{0,0,26,21,21,21,21});put('n',{0,0,30,17,17,17,17});put('o',{0,0,14,17,17,17,14});
    put('p',{0,30,17,17,30,16,16});put('q',{0,15,17,17,15,1,1});put('r',{0,0,22,25,16,16,16});put('s',{0,0,15,16,14,1,30});
    put('t',{8,8,28,8,8,9,6});put('u',{0,0,17,17,17,19,13});put('v',{0,0,17,17,17,10,4});put('w',{0,0,17,17,21,21,10});
    put('x',{0,0,17,10,4,10,17});put('y',{0,17,17,17,15,1,14});put('z',{0,0,31,2,4,8,31});put('{',{6,4,4,8,4,4,6});
    put('|',{4,4,4,4,4,4,4});put('}',{12,4,4,2,4,4,12});put('~',{0,0,8,21,2,0,0});
    return t;}();
  const int idx=static_cast<int>(static_cast<unsigned char>(c))-32;
  static const G blank{};
  return (idx>=0&&idx<96)?table[static_cast<size_t>(idx)]:blank;
}

// Optional offline capture used by tools/screenshot.sh and CI smoke checks: when
// RR_SCREENSHOT is set, the game renders one frame, writes it out, and exits.
#ifdef RR_HAS_SDL
static void saveScreenshot(GpuCanvas*canvas,int width,int height){
  const char*path=std::getenv("RR_SCREENSHOT");if(!path||!*path||!canvas)return;
  std::vector<Uint8> pixels;SDL_PixelFormat format=SDL_PIXELFORMAT_UNKNOWN;
  if(!canvas->readPixels(pixels,format)){std::cerr<<"screenshot GPU readback: "<<SDL_GetError()<<"\n";return;}
  SDL_Surface*surface=SDL_CreateSurface(width,height,SDL_PIXELFORMAT_RGBA32);
  if(!surface){std::cerr<<"screenshot: "<<SDL_GetError()<<"\n";return;}
  if(!SDL_ConvertPixels(width,height,format,pixels.data(),width*4,SDL_PIXELFORMAT_RGBA32,surface->pixels,surface->pitch)){
    std::cerr<<"screenshot pixel conversion: "<<SDL_GetError()<<"\n";
    SDL_DestroySurface(surface);return;
  }
  if(!IMG_SavePNG(surface,path))std::cerr<<"screenshot: "<<SDL_GetError()<<"\n";
  else std::cout<<"screenshot written to "<<path<<"\n";
  SDL_DestroySurface(surface);
}
#endif
static SoundEngine& uiAudio(){static SoundEngine audio;return audio;}
static bool& audioMutedRef(){static bool muted=false;return muted;}
static bool audioMuted(){return audioMutedRef();}
static void setAudioMuted(bool muted){audioMutedRef()=muted;uiAudio().setMuted(muted);}

struct Frontend {
#ifdef RR_HAS_SDL
  // Sprites are decoded once and packed into a GPU atlas at startup. The native
  // renderer scales them with nearest sampling in one ordered scene batch.
  struct ArtImage{std::vector<std::uint32_t> pixels;int width{},height{};};
  std::unordered_map<std::string,ArtImage> artImages;
  std::unique_ptr<GpuCanvas> gpuCanvas;
  bool graphicsReady{};
  MainMenu menu;
  std::optional<EditorUI> editor;
  bool exitRequested{};
  bool editing() const { return editor && !editor->testing; }
#endif
  RRDisplay* display{}; RRWindow window{}; int screen{}; Engine game;
  std::vector<Uint8> fogMaskPixels; int canvasW{RenderCanvasW}, canvasH{RenderCanvasH}; double uToCanvas{1.0}, vToCanvas{1.0};
  bool fogClipDrawing{};
  int uiW{0}, uiH{0}; double u{1.0}; int uiOffX{0}, uiOffY{0}; bool uiMode{false};
  double viewZ{1}, viewOX{0}, viewOY{0};
  int worldX(double x)const{return static_cast<int>(std::lround(x*viewZ+viewOX));}
  int worldY(double y)const{return static_cast<int>(std::lround(y*viewZ+viewOY));}
  int surfaceY(double x, double y, double offset = 0) const {
    return worldY(hills::surfaceY(game, x, y) + offset);
  }
  int HEADER{HeaderH}, FOOTER{FooterH};
  double camX{},camY{},zoom{1},mouseWX{},mouseWY{},mousePlaneY{};double camVX{},camVY{},panDirX{},panDirY{};
  bool panUp{},panDown{},panLeft{},panRight{},dragging{},selectDragging{},attackMode{},moveMode{},placing{},flareMode{},rallyMode{};
  bool techMenu{},helpMenu{},merchantMenu{};
  BuildingKind placement{BuildingKind::LumberCamp}; WorkerRole selectedRole{WorkerRole::Wood};
  int lastX{},lastY{},selectStartX{},selectStartY{};double selectStartWX{},selectStartWY{};std::string savePath;std::unordered_map<std::string,unsigned long> colors;std::chrono::steady_clock::time_point lastUnitClick{};UnitKind lastUnitKind{UnitKind::Villager};bool hasLastUnitClick{};bool minimapDragging{},finishing{};int mouseX{},mouseY{};bool victoryShown{},defeatShown{};int shotFrames{};
  explicit Frontend(RRDisplay*d,int s,RRWindow w):display(d),window(w),screen(s),game(0,0,245){
    // Offline captures must not clobber (or inherit) the player's real save.
    // Captures normally run on a throwaway save so a developer's real campaign is
    // never touched; RR_SAVE lets a specific campaign be rendered instead.
    const auto path=std::getenv("RR_SAVE")?std::filesystem::path(std::getenv("RR_SAVE"))
      :std::getenv("RR_SCREENSHOT")?std::filesystem::temp_directory_path()/"radiant-realms-shot.dat":saveFilePath();ensureParentDirectory(path);savePath=path.string();
#ifdef RR_HAS_SDL

    // Rows 0-2 contain 3x3 ground transitions; rows 3-4 contain opaque fills.
    // The first three columns of rows 5-9 form one continuous escarpment.
    struct AtlasCell{const char*key;int col;int row;};
    const AtlasCell groundCells[]={
      {"meadow_solid",1,1},{"grass_solid",6,1},{"corrupt_solid",11,1},
      {"meadow_0",0,3},{"meadow_1",1,3},{"meadow_2",2,3},{"meadow_3",3,3},
      {"grass_0",4,3},{"grass_1",5,3},{"grass_2",6,3},{"grass_3",7,3},
      {"corrupt_0",8,3},{"corrupt_1",9,3},{"corrupt_2",10,3},{"corrupt_3",11,3},
      {"meadow_4",0,4},{"meadow_5",1,4},{"meadow_6",2,4},{"meadow_7",3,4},
      {"grass_4",4,4},{"grass_5",5,4},{"grass_6",6,4},{"grass_7",7,4},
      {"corrupt_4",8,4},{"corrupt_5",9,4},{"corrupt_6",10,4},{"corrupt_7",11,4},
    };
    for(const auto&c:groundCells)loadArt("arclands/Tiles/basic_nature.png",c.key,false,c.col*16,c.row*16,16,16);
    // Each quadrant selects its own border: narrow strips and isolated cells
    // need both left and right (or top and bottom) edges in a single tile.
    for(const auto&family:std::array<std::pair<const char*,int>,2>{{
      {"patchmeadow_",0},{"patchcorrupt_",10}}}){
      const std::string source=std::string(family.first)+"source";
      if(!loadArt("arclands/Tiles/basic_nature.png",source.c_str(),false,family.second*16,0,48,48))continue;
      const ArtImage patch=std::move(artImages.at(source));
      artImages.erase(source);
      for(int mask=1;mask<16;++mask){
        ArtImage cell;cell.width=cell.height=16;cell.pixels.resize(256);
        for(int y=0;y<16;++y)for(int x=0;x<16;++x){
          const int col=x<8?((mask&1)?0:1):((mask&2)?2:1);
          const int row=y<8?((mask&4)?0:1):((mask&8)?2:1);
          cell.pixels[static_cast<size_t>(y*16+x)]=patch.pixels[static_cast<size_t>((row*16+y)*48+col*16+x)];
        }
        artImages[std::string(family.first)+std::to_string(mask)]=std::move(cell);
      }
    }
    loadHillTiles();
    // The sheet has no sand, earth or paving. Recolor only fully opaque
    // ground cells; none of the transparent cliff fragments become road tiles.
    for(int i=0;i<8;++i){
      const ArtImage&source=artImages.at("grass_"+std::to_string(i));
      for(const auto&surface:std::array<std::pair<const char*,std::uint32_t>,3>{{
        {"earth_",0xffa98454u},{"paving_",0xff98938au},{"sand_",0xffc9b073u}}}){
        ArtImage copy=source;
        for(auto&pixel:copy.pixels)pixel=pixel==0xff6ead57u?surface.second:
          (surface.second&0xff000000u)|(((surface.second>>16&255u)+22u)<<16)|
          (((surface.second>>8&255u)+17u)<<8)|((surface.second&255u)+10u);
        artImages[std::string(surface.first)+std::to_string(i)]=std::move(copy);
      }
    }
    loadArt("arclands/Tiles/basic_nature.png","ground_detail",false,64,48,16,16,false,true);
    loadArt("arclands/Resources/fir_tree.png","fir_tree",false);
    loadArt("arclands/Resources/fir_tree.png","fir_tree_dim",true);
    loadArt("arclands/Resources/oak_tree.png","oak_tree",false);
    loadArt("arclands/Resources/oak_tree.png","oak_tree_dim",true);
    loadArt("arclands/Resources/stone_big.png","stone_big",false);
    loadArt("arclands/Resources/stone_big.png","stone_big_dim",true);
    loadArt("arclands/Resources/stone_small.png","stone_small",false);
    loadArt("arclands/Resources/stone_small.png","stone_small_dim",true);
    loadArt("arclands/Buildings/hovel.png","cottage",false,0,0,0,0,true);
    loadArt("arclands/Buildings/wagon.png","wagon",false);
    loadArt("arclands/Misc_Objects/crate.png","crate",false);
    loadArt("arclands/Misc_Objects/jar.png","jar",false);
    loadArt("arclands/Resources/mushroom.png","mushroom",false);
    loadArt("arclands/Characters/warden_portrait.png","warden_portrait",false);
    for(int frame=0;frame<11;++frame){
      loadArt("arclands/Characters/citizen_idle.png",("worker_idle_"+std::to_string(frame)).c_str(),false,frame*19,0,19,27);
      loadArt("arclands/Characters/citizen_idle_2.png",("worker_alt_idle_"+std::to_string(frame)).c_str(),false,frame*19,0,19,27);
    }
    for(int frame=0;frame<8;++frame){
      loadArt("arclands/Characters/citizen_walk.png",("worker_walk_"+std::to_string(frame)).c_str(),false,frame*32,0,32,30);
      loadArt("arclands/Characters/citizen_walk_2.png",("worker_alt_walk_"+std::to_string(frame)).c_str(),false,frame*32,0,32,30);
      loadArt("arclands/Characters/citizen_mine.png",("worker_work_"+std::to_string(frame)).c_str(),false,frame*51,0,51,28);
      loadArt("arclands/Characters/citizen_mine_2.png",("worker_alt_work_"+std::to_string(frame)).c_str(),false,frame*51,0,51,28);
      loadArt("arclands/Characters/spearknight_walk.png",("knight_walk_"+std::to_string(frame)).c_str(),false,frame*48,0,48,33);
    }
    for(int frame=0;frame<12;++frame)
      loadArt("arclands/Characters/spearknight_idle.png",("knight_idle_"+std::to_string(frame)).c_str(),false,frame*46,0,46,32);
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
    loadArt("menu/valley.png", "menu_valley", false);
    loadArt("menu/radiant_realms.png", "menu_title", false);
    loadArt("menu/map_button.png", "menu_map", false);
    loadArt("menu/level_editor.png", "menu_editor", false);
    loadArt("menu/world_map.png", "world_map", false);
    loadArt("menu/map_ui.png", "map_title", false, 0, 0, 328, 68);
    loadArt("menu/map_ui.png", "map_back", false, 0, 68, 106, 40);
    loadArt("menu/map_ui.png", "map_label", false, 106, 68, 168, 36);
    loadArt("menu/map_ui.png", "map_play", false, 0, 108, 48, 48);
    loadArt("menu/map_ui.png", "map_lock", false, 48, 108, 40, 40);
    loadArt("menu/map_ui.png", "map_focus", false, 88, 108, 40, 40);
    loadArt("menu/map_ui.png", "map_caption", false, 128, 108, 180, 48);
    loadShadowTexture();
    graphicsReady=createGpuCanvas();
#endif
    if(!game.load(savePath))game.restart();
    if (std::getenv("RR_SCREENSHOT")) {
      const char* level = std::getenv("RR_SCREENSHOT_LEVEL");
      if (level && *level == '1') menu.choice = MainMenu::Choice::TestLevel;
      if (level && *level == '2') menu.choice = MainMenu::Choice::Editor;
      if (level && *level == '3') menu.choice = MainMenu::Choice::Map;
    }
    // Offline captures can start at a given whole magnification step.
    if(const char*shotZoom=std::getenv("RR_SCREENSHOT_ZOOM");shotZoom&&*shotZoom)zoom=std::clamp(std::atof(shotZoom),1.0,6.0);
    if (!menu.active()) launchChoice();
  }
  ~Frontend(){
#ifdef RR_HAS_SDL
    shutdownGraphics();
#endif
  }
  struct FogClipScope {
    Frontend& frontend;
    bool wasClipping;
    explicit FogClipScope(Frontend& owner,bool enabled=true) : frontend(owner), wasClipping(owner.fogClipDrawing) {
      if(enabled)frontend.fogClipDrawing=true;
    }
    ~FogClipScope() { frontend.fogClipDrawing = wasClipping; }
  };
#ifdef RR_HAS_SDL
  void shutdownGraphics(){gpuCanvas.reset();}
  bool loadArt(const char*file,const char*key,bool dim,int cropX=0,int cropY=0,int cropW=0,int cropH=0,bool hearth=false,bool keyedGrass=false){
    const std::string path=std::string(RR_ART_DIR)+"/"+file;SDL_Surface*source=IMG_Load(path.c_str());if(!source)return false;
    SDL_Surface*rgba=(source->format==SDL_PIXELFORMAT_RGBA32)?source:SDL_ConvertSurface(source,SDL_PIXELFORMAT_RGBA32);if(rgba!=source)SDL_DestroySurface(source);if(!rgba)return false;
    if(cropW<=0)cropW=rgba->w;
    if(cropH<=0)cropH=rgba->h;
    if(cropX<0||cropY<0||cropW<=0||cropH<=0||cropX+cropW>rgba->w||cropY+cropH>rgba->h){SDL_DestroySurface(rgba);return false;}
    ArtImage art;art.width=cropW;art.height=cropH;art.pixels.resize(static_cast<size_t>(cropW)*cropH);
    SDL_LockSurface(rgba);
    const auto*format=SDL_GetPixelFormatDetails(rgba->format);
    for(int y=0;y<cropH;++y)for(int x=0;x<cropW;++x){
      const Uint32 pixel=*reinterpret_cast<Uint32*>(static_cast<Uint8*>(rgba->pixels)+(y+cropY)*rgba->pitch+(x+cropX)*4);
      Uint8 r,g,b,a;SDL_GetRGBA(pixel,format,nullptr,&r,&g,&b,&a);
      if(keyedGrass&&std::abs(static_cast<int>(r)-110)<3&&std::abs(static_cast<int>(g)-173)<3&&std::abs(static_cast<int>(b)-87)<3)a=0;
      if(dim){r=static_cast<Uint8>(r*.48+34);g=static_cast<Uint8>(g*.48+34);b=static_cast<Uint8>(b*.48+38);}
      else if(hearth&&b>r+37&&g>r+13&&r<112){const Uint8 oldR=r,oldB=b;r=std::min(255,static_cast<int>(oldR*.54+oldB*.54+49));g=std::min(255,static_cast<int>(g*.65+11));b=std::min(255,static_cast<int>(oldB*.32+16));}
      // Every loaded graphic is brought onto the Arc Lands palette (CIELAB nearest match).
      {const std::uint32_t snapped=arclands::nearest(r,g,b);r=static_cast<Uint8>(snapped>>16);g=static_cast<Uint8>(snapped>>8);b=static_cast<Uint8>(snapped);}
      art.pixels[static_cast<size_t>(y)*cropW+x]=(static_cast<std::uint32_t>(a)<<24)|(static_cast<std::uint32_t>(r)<<16)|(static_cast<std::uint32_t>(g)<<8)|b;
    }
    SDL_UnlockSurface(rgba);SDL_DestroySurface(rgba);
    artImages[key]=std::move(art);return true;
  }

  void loadHillTiles() {
    using namespace hills;
    if (!loadArt("arclands/Tiles/basic_nature.png", "escarpment", false, 0, 80, 48, 80)) return;
    const ArtImage sheet = std::move(artImages.at("escarpment"));
    artImages.erase("escarpment");
    const auto column = [](int mask, int x) {
      return x < 8 ? ((mask & West) ? 0 : 1) : ((mask & East) ? 2 : 1);
    };
    // Compose quadrants once for the GPU atlas. A concave turn
    // folds the side border around a missing diagonal, not across the cell.
    for (int mask = 1; mask < 256; ++mask) {
      if (((mask & NW) && (mask & (North | West))) || ((mask & NE) && (mask & (North | East))) ||
          ((mask & SW) && (mask & (South | West))) || ((mask & SE) && (mask & (South | East)))) continue;
      ArtImage rim;
      rim.width = rim.height = 16;
      rim.pixels.resize(16 * 16);
      for (int y = 0; y < 16; ++y) for (int x = 0; x < 16; ++x) {
        const int row = y < 8 ? ((mask & North) ? 0 : 1) : ((mask & South) ? 2 : 1);
        const int corner = y < 8 ? (x < 8 ? NW : NE) : (x < 8 ? SW : SE);
        const int d = std::min(x, 15 - x) + std::min(y, 15 - y);
        const auto pixel = mask & corner ? sheet.pixels[16 * 48 + d]
                                         : sheet.pixels[(16 * row + y) * 48 + 16 * column(mask, x) + x];
        // Leave the regular terrain texture visible, including roads and sand.
        rim.pixels[y * 16 + x] = pixel == 0xffb1c34fu || pixel == 0xff6ead57u ? 0 : pixel;
      }
      artImages["hill_rim_" + std::to_string(mask)] = std::move(rim);
    }
    for (int ends = 0; ends < 4; ++ends) for (int band = 0; band < 2; ++band) {
      ArtImage face;
      face.width = face.height = 16;
      face.pixels.resize(16 * 16);
      for (int y = 0; y < 16; ++y) for (int x = 0; x < 16; ++x)
        face.pixels[y * 16 + x] = sheet.pixels[(48 + band * 16 + y) * 48 + 16 * column(ends, x) + x];
      artImages["hill_face_" + std::to_string(ends) + "_" + std::to_string(band)] = std::move(face);
    }
  }
  void loadShadowTexture() {
    ArtImage image;
    image.width = shadow::kTextureWidth;
    image.height = shadow::kTextureHeight;
    image.pixels = shadow::buildTexture(image.width, image.height);
    artImages[shadow::kAtlasKey] = std::move(image);
  }
  // Sprite geometry and sampling are handled by the SDL_GPU atlas pipeline.
  bool blitArt(const std::string&key,int dstX,int dstY,int dstW,int dstH,bool flip,double opacity){
    if(dstW<=0||dstH<=0||!gpuCanvas||!gpuCanvas->ready())return false;
    const int alpha=static_cast<int>(std::clamp(opacity,0.0,1.0)*255);if(alpha<=0)return false;
    if(dstX>=canvasW||dstY>=canvasH||dstX+dstW<=0||dstY+dstH<=0)return true;
    if(fogClipDrawing){
      return gpuCanvas->spriteMasked(key,dstX,dstY,dstW,dstH,flip,static_cast<Uint8>(alpha),
        fogMaskPixels.data(),canvasW,canvasH);
    }
    return gpuCanvas->sprite(key,dstX,dstY,dstW,dstH,flip,static_cast<Uint8>(alpha));
  }
  bool drawArt(const std::string&key,int x,int y,int w,int h,bool flip=false,double opacity=1.0){return blitArt(key,x,y,w,h,flip,opacity);}
#endif
  // ---------------------------------------------------------------------
  // Canvas-space helpers retain the crisp pixel grid while queuing GPU vertices.
  // ---------------------------------------------------------------------
  double blitScale()const{return canvasW>0&&canvasH>0?std::min(static_cast<double>(ViewW)/canvasW,static_cast<double>(ViewH)/canvasH):1.0;}
  double viewportOffsetX()const{return (ViewW-canvasW*blitScale())*.5;}
  double viewportOffsetY()const{return (ViewH-canvasH*blitScale())*.5;}
  int canvasX(double screenX)const{return static_cast<int>(std::lround((screenX-viewportOffsetX())/blitScale()));}
  int canvasY(double screenY)const{return static_cast<int>(std::lround((screenY-viewportOffsetY())/blitScale()));}
  int pickCanvasWidth(int viewW,int viewH)const{
    (void)viewW;(void)viewH;
    return RenderCanvasW;
  }
  bool createGpuCanvas(){
#ifdef RR_HAS_SDL
    canvasW=pickCanvasWidth(ViewW,ViewH);canvasH=RenderCanvasH;
    uToCanvas=static_cast<double>(canvasW)/DesignW;vToCanvas=static_cast<double>(canvasH)/DesignH;
    fogMaskPixels.assign(static_cast<size_t>(canvasW)*canvasH,0);
    if(!display->gpu){SDL_Log("SDL_GPU device is missing; rendering cannot continue.");return false;}
    std::unordered_map<std::string,GpuCanvas::ImageView> views;views.reserve(artImages.size());
    for(const auto&entry:artImages)views.emplace(entry.first,GpuCanvas::ImageView{entry.second.pixels.data(),entry.second.width,entry.second.height});
    gpuCanvas=std::make_unique<GpuCanvas>(display->gpu);
    if(!gpuCanvas->initialize(views,canvasW,canvasH,window,RR_GPU_SHADER_DIR)){
      SDL_Log("Could not initialize the SDL_GPU scene pipeline: %s",SDL_GetError());
      gpuCanvas.reset();
      return false;
    }
    return true;
#else
    return false;
#endif
  }
  static std::uint32_t argb(const char*hex){if(!hex||hex[0]!='#')return 0xff000000u;unsigned r=0,g=0,b=0;std::sscanf(hex,"#%2x%2x%2x",&r,&g,&b);return 0xff000000u|(r<<16)|(g<<8)|b;}
  bool fogged(int x,int y)const{
    if(x<0||y<0||x>=canvasW||y>=canvasH)return false;
    if(fogMaskPixels.size()!=static_cast<size_t>(canvasW)*canvasH)return true;
    return fogMaskPixels[static_cast<size_t>(y)*canvasW+x]!=0;
  }
  template<typename DrawRun>
  void forEachVisibleFogRun(int x0,int y0,int x1,int y1,DrawRun&& drawRun)const{
    for(int y=y0;y<y1;++y){
      int runStart=-1;
      for(int x=x0;x<=x1;++x){
        const bool visible=x<x1&&!fogged(x,y);
        if(visible&&runStart<0)runStart=x;
        else if(!visible&&runStart>=0){drawRun(runStart,y,x-runStart);runStart=-1;}
      }
    }
  }
  void clearFrame(std::uint32_t colour){
#ifdef RR_HAS_SDL
    if(gpuCanvas&&gpuCanvas->ready())gpuCanvas->beginFrame(colour);
#endif
  }
  // Opaque axis-aligned fill in canvas space.
  void cFill(int x,int y,int w,int h,std::uint32_t colour){
    int x0=std::max(0,x),y0=std::max(0,y),x1=std::min(canvasW,x+w),y1=std::min(canvasH,y+h);
    if(x0>=x1||y0>=y1)return;
#ifdef RR_HAS_SDL
    if(!gpuCanvas||!gpuCanvas->ready())return;
    if(fogClipDrawing)forEachVisibleFogRun(x0,y0,x1,y1,[&](int runX,int row,int runW){gpuCanvas->fill(runX,row,runW,1,colour);});
    else gpuCanvas->fill(x0,y0,x1-x0,y1-y0,colour);
#endif
  }
  // Alpha-blended fill; alpha 0-255 scaled by pct/100.
  void cBlend(int x,int y,int w,int h,std::uint32_t colour,int alpha){
    if(alpha<=0)return;
    const int x0=std::max(0,x),y0=std::max(0,y),x1=std::min(canvasW,x+w),y1=std::min(canvasH,y+h);
    if(x0>=x1||y0>=y1)return;
    if(alpha>=255){cFill(x0,y0,x1-x0,y1-y0,colour);return;}
#ifdef RR_HAS_SDL
    if(!gpuCanvas||!gpuCanvas->ready())return;
    if(fogClipDrawing)forEachVisibleFogRun(x0,y0,x1,y1,[&](int runX,int row,int runW){gpuCanvas->fill(runX,row,runW,1,colour,static_cast<Uint8>(std::min(255,alpha)));});
    else gpuCanvas->fill(x0,y0,x1-x0,y1-y0,colour,static_cast<Uint8>(std::min(255,alpha)));
#endif
  }
  void cSet(int x,int y,std::uint32_t colour){if(x<0||y<0||x>=canvasW||y>=canvasH)return;
    if(fogClipDrawing&&fogged(x,y))return;
#ifdef RR_HAS_SDL
    if(gpuCanvas&&gpuCanvas->ready())gpuCanvas->fill(x,y,1,1,colour);
#endif
  }
  // One ring of an ellipse outline / fill. The radius is squeezed vertically to
  // fake the ground plane of the top-down camera and to keep 32px tiles square
  // on screen (orthographic, 45 degree vertical angle from the camera).
  void cEllipse(int cx,int cy,int rx,int ry,std::uint32_t colour,bool solid,int thickness=1){
    if(rx<=0||ry<=0)return;
    if(solid){for(int dy=-ry;dy<=ry;++dy){const double t=static_cast<double>(dy)/ry;const int span=static_cast<int>(std::sqrt(std::max(0.0,1.0-t*t))*rx);cFill(cx-span,cy+dy,span*2+1,1,colour);}return;}
    int thicknessLeft=std::max(1,thickness);
    for(int dy=-ry;dy<=ry;++dy){const double t=static_cast<double>(dy)/ry;const int span=static_cast<int>(std::sqrt(std::max(0.0,1.0-t*t))*rx);if(span==0)continue;
      cFill(cx-span,cy+dy,thicknessLeft,1,colour);cFill(cx+span-thicknessLeft+1,cy+dy,thicknessLeft,1,colour);}
    for(int dx=-rx;dx<=rx;++dx){const double t=static_cast<double>(dx)/rx;const int span=static_cast<int>(std::sqrt(std::max(0.0,1.0-t*t))*ry);if(span==0)continue;
      cFill(cx+dx,cy-span,1,thicknessLeft,colour);cFill(cx+dx,cy+span-thicknessLeft+1,1,thicknessLeft,colour);}
  }
  static void plotLine(int x0,int y0,int x1,int y1,const std::function<void(int,int)>&plot){int dx=std::abs(x1-x0),dy=-std::abs(y1-y0),sx=x0<x1?1:-1,sy=y0<y1?1:-1,err=dx+dy;for(;;){plot(x0,y0);if(x0==x1&&y0==y1)break;const int e2=2*err;if(e2>=dy){err+=dy;x0+=sx;}if(e2<=dx){err+=dx;y0+=sy;}}}
  void cLine(int x0,int y0,int x1,int y1,std::uint32_t colour,int thickness=1){
    const int t=std::max(1,thickness);
    plotLine(x0,y0,x1,y1,[&](int x,int y){if(t<=1)cSet(x,y,colour);else cFill(x-(t-1)/2,y-(t-1)/2,t,t,colour);});
  }
  // Dash pattern matches the previous dashed-X11 look (6 on / 6 off).
  void cDashedEllipse(int cx,int cy,int rx,int ry,std::uint32_t colour,int thickness){
    int phase=0;auto dash=[&](){const bool on=(phase/6)%2==0;++phase;return on;};
    for(int dy=-ry;dy<=ry;++dy){if(dy%2)continue;const double t=static_cast<double>(dy)/ry;const int span=static_cast<int>(std::sqrt(std::max(0.0,1.0-t*t))*rx);if(dash())cFill(cx-span,cy+dy,thickness,1,colour);if(dash())cFill(cx+span-thickness+1,cy+dy,thickness,1,colour);}
    for(int dx=-rx;dx<=rx;++dx){if(dx%2)continue;const double t=static_cast<double>(dx)/rx;const int span=static_cast<int>(std::sqrt(std::max(0.0,1.0-t*t))*ry);if(dash())cFill(cx+dx,cy-span,1,thickness,colour);if(dash())cFill(cx+dx,cy+span-thickness+1,1,thickness,colour);}
  }
  // 5x7 bitmap glyphs, one canvas pixel per dot, so HUD text shares the same
  // pixel grid as the terrain art instead of being drawn at screen resolution.
  int glyphWidth(char c)const{return c==' '?3:6;}
  int measureText(const std::string&s)const{int w=0;for(char c:s)w+=glyphWidth(c);return w;}
  void cText(int x,int y,const std::string&s,std::uint32_t colour,bool shadow,int scale=1){if(shadow)rawText(x+scale,y+scale,s,0xff0d1017,scale);rawText(x,y,s,colour,scale);}
  void rawText(int x,int y,const std::string&s,std::uint32_t colour,int scale=1){
    for(char raw:s){const char c=static_cast<char>(std::toupper(static_cast<unsigned char>(raw)));
      if(c==' '){x+=3;continue;}
      const auto&rows=glyphRows(c);
      for(int row=0;row<7;++row){const unsigned bits=rows[static_cast<size_t>(row)];if(!bits)continue;
        for(int col=0;col<5;++col)if(bits&(1u<<(4-col))){if(scale==1)cSet(x+col,y-7+row,colour);else cFill(x+col*scale,y-7*scale+row*scale,scale,scale,colour);}}
      x+=6*scale;}
  }
  void presentFrame(){
#ifdef RR_HAS_SDL
    if(gpuCanvas&&gpuCanvas->ready()&&!gpuCanvas->present(window))
      SDL_Log("SDL_GPU frame submission failed: %s",SDL_GetError());
#endif
  }

  unsigned long color(const char*hex){if(!hex)hex="#000000";return color(std::string(hex));}
  unsigned long color(const std::string&hex){auto it=colors.find(hex);if(it!=colors.end())return it->second;RRColor c{};auto cmap=rrDefaultPalette(display,screen);if(!rrParseColor(display,cmap,hex.c_str(),&c)||!rrAllocateColor(display,cmap,&c))return rrBlack(display,screen);colors[hex]=c.pixel;return c.pixel;}
  // Every wrapper funnels through these so that HUD drawing is anchored at the
  // canvas centre and scaled by the integer UI factor.
  int tx(int x)const{return uiMode?uiOffX+static_cast<int>(std::lround(x*u)):x;}
  int ty(int y)const{return uiMode?uiOffY+static_cast<int>(std::lround(y*u)):y;}
  int tw(int w)const{return uiMode?static_cast<int>(std::lround(w*u)):w;}
  void rect(int x,int y,int w,int h,const char*fill,const char*outline=nullptr){const int x0=tx(x),y0=ty(y);rectPx(x0,y0,std::max(1,tx(x+w)-x0),std::max(1,ty(y+h)-y0),fill,outline);}
  void rectPx(int x,int y,int w,int h,const char*fill,const char*outline=nullptr){const std::uint32_t f=argb(fill);const int ww=std::max(1,w),hh=std::max(1,h);cFill(x,y,ww,hh,f);if(outline){const std::uint32_t o=argb(outline);cFill(x,y,ww,1,o);cFill(x,y+hh-1,ww,1,o);cFill(x,y,1,hh,o);cFill(x+ww-1,y,1,hh,o);}}
  void text(int x,int y,const std::string&s,const char*shade="#f2e5c5"){textPx(tx(x),ty(y),s,shade);}
  void textPx(int x,int y,const std::string&s,const char*shade){cText(x,y,s,argb(shade),false,tw(1));}
  void textShadowed(int x,int y,const std::string&s,const char*shade="#f2e5c5"){cText(x,y,s,argb(shade),true);}

  // Scanline polygon fill (even-odd) plus an optional 1px outline, used by the
  // tree / rock / gem vector fallbacks.
  void line(int x1,int y1,int x2,int y2,const char*shade,int thickness=1){cLine(tx(x1),ty(y1),tx(x2),ty(y2),argb(shade),tw(thickness));}
  void polygon(RRPoint*points,int count,const char*fill,const char*outline){
    if(count<3)return;
    const std::uint32_t f=argb(fill);
    if(uiMode){std::vector<RRPoint> mapped(static_cast<size_t>(count));for(int i=0;i<count;++i)mapped[static_cast<size_t>(i)]={static_cast<short>(tx(points[i].x)),static_cast<short>(ty(points[i].y))};return polygonPx(mapped.data(),count,f,outline?argb(outline):0);}
    return polygonPx(points,count,f,outline?argb(outline):0);
  }
  void polygonPx(const RRPoint*points,int count,std::uint32_t f,std::uint32_t outline){
    int minY=points[0].y,maxY=points[0].y;for(int i=1;i<count;++i){minY=std::min<int>(minY,points[i].y);maxY=std::max<int>(maxY,points[i].y);}
    for(int y=std::max(0,minY);y<=std::min(canvasH-1,maxY);++y){
      int spans[64];int spanCount=0;
      for(int i=0;i<count&&spanCount<62;++i){const RRPoint&a=points[i];const RRPoint&b=points[(i+1)%count];
        if((a.y<=y&&b.y>y)||(b.y<=y&&a.y>y)){const double t=static_cast<double>(y-a.y)/(b.y-a.y);spans[spanCount++]=static_cast<int>(a.x+(b.x-a.x)*t);}}
      std::sort(spans,spans+spanCount);
      for(int i=0;i+1<spanCount;i+=2)cFill(spans[i],y,spans[i+1]-spans[i]+1,1,f);
    }
    if(outline){for(int i=0;i<count;++i){const RRPoint&a=points[i];const RRPoint&b=points[(i+1)%count];cLine(a.x,a.y,b.x,b.y,outline);}}
  }
  void circle(int x,int y,int r,const char*fill,const char*outline=nullptr){const std::uint32_t f=argb(fill);cEllipse(tx(x),ty(y),tw(r),tw(r),f,true);if(outline){const std::uint32_t o=argb(outline);cEllipse(tx(x),ty(y),tw(r),tw(r),o,false,std::max(1,tw(r)/5+1));}}
  // The world uses the same effective screen zoom at every output size. The
  // fixed 960x540 canvas represents the fitted 16:9 viewport and is scaled up
  // once at presentation, so larger displays do not reveal extra map.
  double viewZoom()const{return zoom/blitScale();}
  const char*fogTerrainShade(Terrain terrain)const{switch(terrain){case Terrain::Grass:return "#42414a";case Terrain::Meadow:return "#4d4c56";case Terrain::Dirt:return "#45444d";case Terrain::Cobble:return "#403f48";case Terrain::Water:return "#302f39";case Terrain::Cliff:return "#383740";case Terrain::Sand:return "#57565f";case Terrain::Corrupted:return "#2a2932";case Terrain::Void:return "#080a10";}return "#34323c";}
  bool visible(double x,double y)const{return game.tile(static_cast<int>(x/TileSize),static_cast<int>(y/TileSize)).visible;}
  bool visible(const Building&b)const{
    const double hx=b.width*TileSize*.5-3,hy=b.height*TileSize*.5-3;
    const int left=static_cast<int>(std::floor((b.x-hx)/TileSize));
    const int right=static_cast<int>(std::floor((b.x+hx)/TileSize));
    const int top=static_cast<int>(std::floor((b.y-hy)/TileSize));
    const int bottom=static_cast<int>(std::floor((b.y+hy)/TileSize));
    for(int ty=top;ty<=bottom;++ty)for(int tx=left;tx<=right;++tx)
      if(game.tile(tx,ty).visible)return true;
    return false;
  }
  struct FogViewBox{double halfWidth,aboveFoot,belowFoot;};
  FogViewBox nodeViewBox(NodeKind kind)const{
    switch(kind){
      case NodeKind::Tree:return {TileSize*2.0,TileSize*4.0,TileSize*1.1};
      case NodeKind::Stone:
      case NodeKind::Gold:return {TileSize*1.5,TileSize*2.5,TileSize*1.1};
      case NodeKind::Berry:return {TileSize*1.5,TileSize*2.0,TileSize*.75};
    }
    return {TileSize,TileSize,TileSize*.75};
  }
  // Test screen-space sprite bounds against the fogged tile spans, including raised tiles.
  bool overlapsKnownFog(double x,double y,FogViewBox box)const{
    const double footY=hills::surfaceY(game,x,y);
    const double left=x-box.halfWidth,right=x+box.halfWidth;
    const double top=footY-box.aboveFoot,bottom=footY+box.belowFoot;
    const int firstX=std::max(0,static_cast<int>(std::floor(left/TileSize)));
    const int lastX=std::min(game.width()-1,static_cast<int>(std::floor(right/TileSize)));
    const int firstY=std::max(0,static_cast<int>(std::floor(top/TileSize))-MaxElevation-1);
    const int lastY=std::min(game.height()-1,static_cast<int>(std::floor(bottom/TileSize))+MaxElevation+1);
    for(int ty=firstY;ty<=lastY;++ty)for(int tx=firstX;tx<=lastX;++tx){
      const auto&tile=game.tile(tx,ty);
      if(!tile.seen||tile.terrain==Terrain::Void)continue;
      const auto span=hills::span(game,tx,ty);
      const auto&south=game.tile(tx,ty+1);
      const int wallHeight=hills::faceHeight(tile,south);
      const bool southFace=(hills::rim(game,tx,ty)&hills::South)&&wallHeight>0;
      const double tileBottom=southFace?(ty+1)*TileSize-hills::edgeLift(south,tile):span.bottom;
      if(left<(tx+1)*TileSize&&right>tx*TileSize&&top<tileBottom&&bottom>span.top)return true;
    }
    return false;
  }
  void clampCamera(){
    const double z=viewZoom(),vw=canvasW/z,vh=canvasH/z,worldW=game.width()*TileSize,worldH=game.height()*TileSize;
    if (game.authored()) {
      // Allow the camera to reach the rim, including tiles underneath the dock.
      const double dx = camX + vw / 2 - worldW / 2, dy = camY + vh / 2 - worldH / 2;
      const double scale = std::min(1.0, worldW * .5 / std::max(1.0, std::hypot(dx, dy)));
      camX = (worldW - vw) / 2 + dx * scale;
      camY = (worldH - vh) / 2 + dy * scale;
      return;
    }
    camX=std::clamp(camX,0.0,std::max(0.0,worldW-vw));camY=std::clamp(camY,0.0,std::max(0.0,worldH-vh));
  }
  // UI space is the canvas scaled up by the presentation factor: HUD logical
  // coordinates (DESIGNED_W/H) map onto it, and the world is mapped onto the
  // canvas itself. That keeps the HUD fixed while the visible map grows with the
  // window, so a wider window can never reveal more ground than 16:9.
  int viewW()const{return canvasW;}
  int viewH()const{return canvasH;}

  void resizeView(int width,int height){
    ViewW=std::max(320,width);ViewH=std::max(180,height);
    clampCamera();
  }
  void centerOnKeep(){for(const auto&b:game.buildings())if(b.id==game.keepId()){const double z=viewZoom();camX=b.x-canvasW*.5/z;camY=hills::surfaceY(game,b.x,b.y)-canvasH*.52/z;clampCamera();return;}}
  // Window-space input -> world position, honouring the canvas scale.
  void worldAt(int x, int y) {
    const double z = viewZoom() * blitScale();
    mouseWX = camX + (x - viewportOffsetX()) / z;
    mousePlaneY = camY + (y - viewportOffsetY()) / z;
    mouseWY = hills::unprojectY(game, mouseWX, mousePlaneY);
  }
  double hudTopPixels()const{return viewportOffsetY()+(uiOffY+static_cast<int>(std::lround(54*u)))*blitScale();}
  double hudBottomPixels()const{return viewportOffsetY()+(uiOffY+static_cast<int>(std::lround((uiH-54)*u)))*blitScale();}
  bool inWorldScreen(double x,double y)const{return x>=viewportOffsetX()&&x<viewportOffsetX()+canvasW*blitScale()&&y>hudTopPixels()&&y<hudBottomPixels();}
  bool mouseInsideWorld()const{const double z=viewZoom(),bs=blitScale();const double x=(mouseWX-camX)*z*bs+viewportOffsetX(),y=(mousePlaneY-camY)*z*bs+viewportOffsetY();return x>=viewportOffsetX()&&x<viewportOffsetX()+canvasW*bs&&y>hudTopPixels()&&y<hudBottomPixels();}
  bool worldClick(int x,int y,unsigned state){
    worldAt(static_cast<int>(std::lround(x*blitScale()+viewportOffsetX())),static_cast<int>(std::lround(y*blitScale()+viewportOffsetY())));
    const double screenY=y*blitScale()+viewportOffsetY();
    if(screenY<=hudTopPixels()||screenY>=hudBottomPixels())return false;
    rallyMode=false;
    if(flareMode){game.solarFlare(mouseWX,mouseWY);flareMode=false;return true;}
    if(placing){if(game.place(placement,mouseWX,mouseWY)&&(!(state&ShiftMask)||!game.canAfford(placement)))placing=false;return true;}
    const Unit*hit=nullptr;double nearest=24;
    for(const auto&u:game.units())if(u.faction==Faction::Player&&visible(u.x,u.y)){const double d=std::hypot(mouseWX-u.x,mouseWY-u.y);if(d<nearest){nearest=d;hit=&u;}}
    bool sameKind=false;if(hit){const auto now=std::chrono::steady_clock::now();sameKind=hasLastUnitClick&&hit->kind==lastUnitKind&&std::chrono::duration_cast<std::chrono::milliseconds>(now-lastUnitClick).count()<320;lastUnitClick=now;lastUnitKind=hit->kind;hasLastUnitClick=true;}
    game.selectAt(mouseWX,mouseWY,state&ShiftMask,sameKind);return true;
  }
  std::uint32_t terrainHash(std::uint32_t x,std::uint32_t y)const{std::uint32_t h=(x+373u)*0x1f123bb5u^((y+419u)*0x5f356495u);h=(h^(h>>15))*0x85ebca6bu;return h^(h>>13);}
  // ---------------------------------------------------------------------
  // Arc Lands ground. `basic_nature.png` is a set of hand-authored 16x16 ground
  // variants; each variant is pre-cropped into its own ArtImage by loadArt and
  // blitted with nearest sampling at 2x, which matches the 32px tile grid.
  // ---------------------------------------------------------------------
  bool atlasTile(const char*key,int dstX,int dstY,int dstW,int dstH){return blitArt(key,dstX,dstY,dstW,dstH,false,1.0);}
  // Terrain neighbour test used both for ground stitching and for cliffs.
  Terrain terrainAt(int tx,int ty)const{return game.tile(tx,ty).terrain;}
  static const char* terrainShade(Terrain terrain){switch(terrain){case Terrain::Grass:return "#6EAD57";case Terrain::Meadow:return "#B1C34F";case Terrain::Sand:return "#c9b073";case Terrain::Water:return "#4C6389";case Terrain::Cliff:return "#67657E";case Terrain::Corrupted:return "#528F86";case Terrain::Dirt:return "#8f7a52";case Terrain::Cobble:return "#98938a";case Terrain::Void:return "#080a10";default:return "#6EAD57";}}
  // Terrain fills. Each family has four flecked cells plus a solid interior
  // cell; the hash picks a flecked variant so the ground never repeats a
  // visible stamp, and large flat areas fall back to the solid cell.
  const char* groundFill(Terrain terrain,int tx,int ty)const{
    const std::uint32_t h=terrainHash(static_cast<std::uint32_t>(tx),static_cast<std::uint32_t>(ty));
    switch(terrain){
      case Terrain::Meadow:{static const char*meadow[]={"meadow_0","meadow_1","meadow_2","meadow_3","meadow_4","meadow_5","meadow_6","meadow_7"};return meadow[h%8u];}
      case Terrain::Grass:{static const char*grass[]={"grass_0","grass_1","grass_2","grass_3","grass_4","grass_5","grass_6","grass_7"};return grass[h%8u];}
      case Terrain::Corrupted:{static const char*corrupt[]={"corrupt_0","corrupt_1","corrupt_2","corrupt_3","corrupt_4","corrupt_5","corrupt_6","corrupt_7"};return corrupt[h%8u];}
      case Terrain::Dirt:{static const char*earth[]={"earth_0","earth_1","earth_2","earth_3","earth_4","earth_5","earth_6","earth_7"};return earth[h%8u];}
      case Terrain::Sand:{static const char*sand[]={"sand_0","sand_1","sand_2","sand_3","sand_4","sand_5","sand_6","sand_7"};return sand[h%8u];}
      case Terrain::Cobble:{static const char*paving[]={"paving_0","paving_1","paving_2","paving_3","paving_4","paving_5","paving_6","paving_7"};return paving[h%8u];}
      default:return "grass_0";
    }
  }
  // Select the authored 3x3 patch cell by actual neighbours, not by an
  // unrelated 3-tile world grid. The outside of each patch is grass.
  bool patchCell(Terrain terrain,int tx,int ty,std::string&key)const{
    if(terrain!=Terrain::Meadow&&terrain!=Terrain::Corrupted)return false;
    const auto west=terrainAt(tx-1,ty),east=terrainAt(tx+1,ty);
    const auto north=terrainAt(tx,ty-1),south=terrainAt(tx,ty+1);
    if(west!=Terrain::Grass&&east!=Terrain::Grass&&north!=Terrain::Grass&&south!=Terrain::Grass)return false;
    const int mask=(west==Terrain::Grass?1:0)|(east==Terrain::Grass?2:0)|
                   (north==Terrain::Grass?4:0)|(south==Terrain::Grass?8:0);
    key=std::string(terrain==Terrain::Meadow?"patchmeadow_":"patchcorrupt_")+std::to_string(mask);
    return artImages.find(key)!=artImages.end();
  }
  // Screen-space edge haze that darkens the outer frontier, echoing the
  // browser prototype's world vignette.
  void drawVignette(){
    // Screen-space edge haze that darkens the outer frontier, echoing the
    // browser prototype's world vignette.
    const int edge=std::min(canvasH/7,canvasW/9);
    for(int i=0;i<edge;i+=2){
      const int alpha=static_cast<int>((1.0-static_cast<double>(i)/edge)*46);
      cBlend(0,i,canvasW,2,argb("#0a0f18"),alpha);
      cBlend(0,canvasH-2-i,canvasW,2,argb("#0a0f18"),alpha);
    }
    for(int i=0;i<edge;i+=2){
      const int alpha=static_cast<int>((1.0-static_cast<double>(i)/edge)*26);
      cBlend(i,0,2,canvasH,argb("#0a0f18"),alpha);
      cBlend(canvasW-2-i,0,2,canvasH,argb("#0a0f18"),alpha);
    }
  }

  void fadeRect(int x,int y,int w,int h,int alpha){if(alpha<=0||w<=0||h<=0)return;cBlend(x,y,w,h,argb("#10161e"),std::clamp(alpha*255/100,0,255));}

  // HUD hit tests run in the same logical 1280x720 space the panels are laid out in.
  int uiMouseX()const{return canvasX(mouseX);}
  int uiMouseY()const{return canvasY(mouseY);}
  bool hudHover(int x,int y,int w,int h)const{const int mx=static_cast<int>((uiMouseX()-uiOffX)/std::max(.001,u)),my=static_cast<int>((uiMouseY()-uiOffY)/std::max(.001,u));return mx>=x&&my>=y&&mx<x+w&&my<y+h;}
  bool onMinimap(int x,int y)const{const int mapW=196,mapH=104,px=uiW-mapW-24,py=HeaderH+118;return x>=px-2&&x<px+mapW+2&&y>=py-2&&y<py+mapH+2;}
  void panFromMinimap(int x,int y){const int mapW=196,mapH=104,px=uiW-mapW-24,py=HeaderH+118;const double wx=(x-px)*game.width()*TileSize/mapW,wy=(y-py)*game.height()*TileSize/mapH;const double z=viewZoom();camX=wx-ViewW/(2*z);camY=wy-ViewH/(2*z);clampCamera();}
  const Building* selectedBuilding()const{for(const auto&b:game.buildings())if(b.id==game.selectedBuildingId())return &b;return nullptr;}
  void drawBuildingRange(){const auto*b=selectedBuilding();if(!b||!visible(*b))return;FogClipScope clip(*this,b->faction==Faction::Enemy);double range=b->kind==BuildingKind::Watchtower?275:b->kind==BuildingKind::Stronghold?255:b->kind==BuildingKind::EnemyTower?250:0;if(range<=0)return;
    if(game.tileAt(b->x, b->y).elevated())range+=48;
    const double z=viewZoom();
    const int r=static_cast<int>(range*z);
    cDashedEllipse(worldX(b->x),surfaceY(b->x,b->y),r,r,argb("#d9c86b"),std::max(1,static_cast<int>(std::round(2*z))));}
  void drawBuildingSelection(){const auto*b=selectedBuilding();if(!b||!visible(*b))return;FogClipScope clip(*this,b->faction==Faction::Enemy);const double z=viewZoom();const int cx=worldX(b->x),cy=surfaceY(b->x,b->y),hx=static_cast<int>(b->width*TileSize*z/2),hy=static_cast<int>(b->height*TileSize*z/2);const char*shade=b->faction==Faction::Player?"#f8e5a9":"#d86b6a";for(int dx:{-1,1})for(int dy:{-1,1}){const int x=cx+dx*hx,y=cy+dy*hy;line(x+(dx>0?-15:0),y,x+(dx>0?1:16),y,shade);line(x,y+(dy>0?-11:0),x,y+(dy>0?1:12),shade);}if(b->rallySet&&game.canSetRallyPoint(b->id)){const int startX=worldX(b->x),startY=surfaceY(b->x,b->y,b->height*TileSize*.5+8),targetX=worldX(b->rallyX),targetY=surfaceY(b->rallyX,b->rallyY);cLine(startX,startY,targetX,targetY,argb("#d9b976"),std::max(1,static_cast<int>(z)));const int radius=std::max(5,static_cast<int>(11*z));cEllipse(targetX,targetY,radius,radius/2+2,argb("#f0d48a"),false,std::max(1,static_cast<int>(z)));cEllipse(targetX,targetY,std::max(2,radius/3),std::max(2,radius/6),argb("#f0d48a"),true);}}
  void drawGroundEffects(){
    const double z=viewZoom();
    for(const auto&e:game.groundEffects())if(visible(e.x,e.y)){
      FogClipScope clip(*this);
      const double progress=1.0-e.life/std::max(.001,e.maxLife),scale=e.kind==GroundEffectKind::SolarFlare?.72+.28*progress:.4+.7*progress;
      const int rx=std::max(2,static_cast<int>(std::round(e.radius*scale*z))),ry=e.kind==GroundEffectKind::SolarFlare?rx:std::max(2,static_cast<int>(std::round(e.radius*.65*scale*z)));
      cEllipse(worldX(e.x),surfaceY(e.x,e.y),rx,ry,argb(e.color.c_str()),false,std::max(1,static_cast<int>(std::round((e.kind==GroundEffectKind::SolarFlare?4:3)*z))));
      if(e.kind==GroundEffectKind::SolarFlare){const int x=worldX(e.x),y=surfaceY(e.x,e.y),arm=static_cast<int>(7*z);line(x-arm,y,x+arm,y,"#fff4c4");line(x,y-arm,x,y+arm,"#fff4c4");}
    }
  }
  void drawProjectiles(){
    const double z=viewZoom();
    for(const auto&p:game.projectiles())if(visible(p.x,p.y)){
      FogClipScope clip(*this);
      const int x=worldX(p.x),y=surfaceY(p.x,p.y);const char*shade=p.kind==UnitKind::Sunweaver?"#d6a7ff":p.faction==Faction::Enemy?"#d9827c":"#f5df9a";
      if(p.kind==UnitKind::Sunweaver){const int r=std::max(4,static_cast<int>(5*z));drawShadow(shadow::ellipseForWidth(x,y+r+static_cast<int>(std::lround(2*z)),r*2.0,1.25,0.40,0.32));circle(x,y,r,"#553b75","#342b3d");circle(x,y,std::max(2,static_cast<int>(3*z)),"#f3d8ff","#a989cf");}
      else{const double dx=p.targetX-p.x,dy=p.targetY-p.y,len=std::max(1.0,std::hypot(dx,dy)),ux=dx/len,uy=dy/len,px=-uy,py=ux;const int tailX=x-static_cast<int>(ux*7*z),tailY=y-static_cast<int>(uy*7*z),tipX=x+static_cast<int>(ux*3*z),tipY=y+static_cast<int>(uy*3*z);drawShadow(shadow::ellipseForWidth((tailX+tipX)/2,(tailY+tipY)/2+static_cast<int>(std::lround(5*z)),10.0*z,1.20,0.35,0.30));line(tailX+static_cast<int>(px*2*z),tailY+static_cast<int>(py*2*z),tipX+static_cast<int>(px*2*z),tipY+static_cast<int>(py*2*z),"#393239");line(tailX,tailY,tipX,tipY,shade);line(tipX,tipY,tipX-static_cast<int>((ux+px*.8)*4*z),tipY-static_cast<int>((uy+py*.8)*4*z),"#f0e2c1");line(tipX,tipY,tipX-static_cast<int>((ux-px*.8)*4*z),tipY-static_cast<int>((uy-py*.8)*4*z),shade);}
    }
  }
  void drawEffects(){
    const double z=viewZoom();
    for(const auto&p:game.particles())if(visible(p.x,p.y)){
      FogClipScope clip(*this);
      const int x=worldX(p.x),y=surfaceY(p.x,p.y,-p.z),size=std::max(1,static_cast<int>(std::round(p.size*z)));rect(x-1,y-1,size+2,size+2,"#28262d");rect(x,y,size,size,p.color.c_str());
    }
    for(const auto&t:game.floatingTexts())if(visible(t.x,t.y+20)){
      FogClipScope clip(*this);
      const int x=worldX(t.x),y=surfaceY(t.x,t.y);text(x+1,y+1,t.text,"#28262d");text(x,y,t.text,t.color.c_str());
    }
  }
  // ---------------------------------------------------------------------
  // Depth-sorted scene. Nodes, buildings and units used to be drawn in ~60
  // horizontal strips, which multiplied every scan over the entity lists by the
  // layer count. They are collected once, sorted by their foot line, and drawn
  // back to front; the frontier props keep their own coarse strip buckets
  // because they are static set dressing.
  // ---------------------------------------------------------------------
  enum class SceneKind : unsigned char {Node, Building, Unit, Decoration};
  struct SceneItem{double sortY;const void* item;SceneKind kind;};
  std::vector<SceneItem> sceneItems;
  void drawSortedScene(double z){
    auto&items=sceneItems;items.clear();const auto required=game.nodes().size()+game.buildings().size()+game.units().size();if(items.capacity()<required)items.reserve(required);
    const double top=camY-200,bottom=camY+canvasH/z+200,left=camX-160,right=camX+canvasW/z+160;
    for (const auto& d : game.decorations()) {
      const double below = d.kind == DecorationKind::Wagon ? TileSize * 1.5 : TileSize * .75;
      if(d.x<left||d.x>right||d.y<top||d.y>bottom||
         !overlapsKnownFog(d.x,d.y,{TileSize*1.5,TileSize*2.0,below}))continue;
      items.push_back({hills::surfaceY(game,d.x,d.y),&d,SceneKind::Decoration});
    }
    for(const auto&n:game.nodes()){
      const auto box=nodeViewBox(n.kind);
      if(n.amount<=0||n.x<left-box.halfWidth||n.x>right+box.halfWidth||n.y<top||n.y>bottom||
         !overlapsKnownFog(n.x,n.y,box))continue;
      items.push_back({hills::surfaceY(game,n.x,n.y)+12,&n,SceneKind::Node});
    }
    for(const auto&b:game.buildings()){
      const double sortY=hills::surfaceY(game,b.x,b.y)+b.height*TileSize*.5-4;
      if(b.x<left||b.x>right||sortY<top||sortY>bottom)continue;
      if(b.faction!=Faction::Player&&!visible(b))continue;
      items.push_back({sortY,&b,SceneKind::Building});
    }
    for(const auto&u:game.units()){
      if(u.x<left||u.x>right||u.y<top||u.y>bottom)continue;
      if(u.faction!=Faction::Player&&!visible(u.x,u.y))continue;
      items.push_back({hills::surfaceY(game,u.x,u.y),&u,SceneKind::Unit});
    }
    std::sort(items.begin(),items.end(),[](const SceneItem&a,const SceneItem&b){return a.sortY<b.sortY;});
    // The test town's fixed props are not part of a custom map.
    const int firstPropLayer=game.authored() ? 512 : propLayerFor(camY-propBucketHeight());
    const int lastLayer=propLayerFor(camY+canvasH/viewZoom()+propBucketHeight());
    // Draw all ground contact shadows before depth-sorted sprites so shadows
    // stay on the terrain instead of darkening neighboring walls or bodies.
    if(!game.authored()){
      int endPropLayer=std::min(512,lastLayer+1);
      if(!items.empty()){
        int scan=firstPropLayer;
        while(scan<512&&propBucketY(scan)<items.back().sortY)++scan;
        endPropLayer=std::max(endPropLayer,scan);
      }
      if(firstPropLayer<endPropLayer)
        drawFrontierProps(propBucketY(firstPropLayer),propBucketY(endPropLayer),true);
    }
    for(const auto&item:items){
      switch(item.kind){
        case SceneKind::Node:drawNodeShadow(*static_cast<const Node*>(item.item));break;
        case SceneKind::Building:{
          const auto&building=*static_cast<const Building*>(item.item);
          FogClipScope clip(*this,building.faction!=Faction::Player);
          drawBuildingShadow(building);
          break;
        }
        case SceneKind::Unit:{
          const auto&unit=*static_cast<const Unit*>(item.item);
          FogClipScope clip(*this,unit.faction!=Faction::Player);
          drawUnitShadow(unit);
          break;
        }
        case SceneKind::Decoration:drawDecorationShadow(*static_cast<const Decoration*>(item.item),z);break;
      }
    }
    int propLayer=firstPropLayer;
    for(const auto&item:items){
      while(propLayer<512&&propBucketY(propLayer)<item.sortY){drawFrontierProps(propBucketY(propLayer),propBucketY(propLayer+1));++propLayer;}
      switch(item.kind){
        case SceneKind::Node:drawNode(*static_cast<const Node*>(item.item));break;
        case SceneKind::Building:{
          const auto&building=*static_cast<const Building*>(item.item);
          if(building.faction!=Faction::Player){FogClipScope clip(*this);drawBuilding(building);}
          else drawBuilding(building);
          break;
        }
        case SceneKind::Unit:{
          const auto&unit=*static_cast<const Unit*>(item.item);
          if(unit.faction!=Faction::Player){FogClipScope clip(*this);drawUnit(unit);}
          else drawUnit(unit);
          break;
        }
        case SceneKind::Decoration:drawDecoration(*static_cast<const Decoration*>(item.item), z);break;
      }
    }
    for(;propLayer<=lastLayer&&propLayer<512;++propLayer)drawFrontierProps(propBucketY(propLayer),propBucketY(propLayer+1));
  }
  static constexpr double PropBucket=96.0;
  double propBucketY(int layer)const{return layer*PropBucket;}
  int propLayerFor(double worldY)const{return static_cast<int>(std::floor(worldY/PropBucket));}
  static constexpr double propBucketHeight(){return PropBucket;}
  void fillFogMask(int x,int y,int w,int h){
    if(fogMaskPixels.size()!=static_cast<size_t>(canvasW)*canvasH)return;
    const int x0=std::max(0,x),y0=std::max(0,y),x1=std::min(canvasW,x+w),y1=std::min(canvasH,y+h);
    if(x0>=x1||y0>=y1)return;
    for(int row=y0;row<y1;++row){
      auto first=fogMaskPixels.begin()+static_cast<size_t>(row)*canvasW+x0;
      std::fill(first,first+(x1-x0),Uint8{1});
    }
  }
  // Build a CPU-only visibility mask for clipping sprites, not a GPU texture.
  void buildFogMask(int left,int top,int right,int bottom){
    std::fill(fogMaskPixels.begin(),fogMaskPixels.end(),Uint8{0});
    if(editing())return;
    for(int ty=top;ty<bottom;++ty)for(int tx=left;tx<right;++tx){
      const auto&t=game.tile(tx,ty);
      if(t.visible&&t.terrain!=Terrain::Void)continue;
      const auto row=hills::span(game,tx,ty);
      const int sx=worldX(tx*TileSize),sy=worldY(row.top);
      const int sw=worldX((tx+1)*TileSize)-sx;
      if(!t.seen||t.terrain==Terrain::Void){
        const int groundY=worldY((ty+1)*TileSize);
        fillFogMask(sx,sy,sw,groundY-sy);
        continue;
      }
      const auto&south=game.tile(tx,ty+1);
      const int wallHeight=hills::faceHeight(t,south);
      const bool southFace=(hills::rim(game,tx,ty)&hills::South)&&wallHeight>0;
      const int baseY=worldY((ty+1)*TileSize-hills::edgeLift(south,t));
      const int sh=worldY(row.bottom)-sy;
      fillFogMask(sx,sy,sw,southFace?baseY-sy:sh);
    }
  }
  // Queue fogged terrain as ordinary tinted tile quads in the scene batch.
  void drawFogTiles(int left,int top,int right,int bottom){
    if(editing())return;
    for(int ty=top;ty<bottom;++ty)for(int tx=left;tx<right;++tx){
      const auto&t=game.tile(tx,ty);
      if(t.visible&&t.terrain!=Terrain::Void)continue;
      const auto row=hills::span(game,tx,ty);
      const int sx=worldX(tx*TileSize),sy=worldY(row.top);
      const int sw=worldX((tx+1)*TileSize)-sx;
      if(!t.seen||t.terrain==Terrain::Void){
        const int groundY=worldY((ty+1)*TileSize);
        cFill(sx,sy,sw,groundY-sy,argb("#080a10"));
        continue;
      }
      const auto&south=game.tile(tx,ty+1);
      const int wallHeight=hills::faceHeight(t,south);
      const bool southFace=(hills::rim(game,tx,ty)&hills::South)&&wallHeight>0;
      const int baseY=worldY((ty+1)*TileSize-hills::edgeLift(south,t));
      const int sh=worldY(row.bottom)-sy;
      cBlend(sx,sy,sw,southFace?baseY-sy:sh,0xff131a2bu,t.terrain==Terrain::Water?110:118);
    }
  }
  void drawWorld(){
    const double z=viewZoom();clearFrame(argb(game.authored() ? "#080a10" : "#10151b"));
    // Cache the scrolling view once per frame: every world-space draw call
    // multiplies by it, so the per-call cost stays one multiply.
    viewZ=z;viewOX=-std::lround(camX*z);viewOY=-std::lround(camY*z);
    const int left=clampi(static_cast<int>(camX/TileSize)-1,0,game.width()-1),top=clampi(static_cast<int>(camY/TileSize)-1,0,game.height()-1);
    const int right=clampi(static_cast<int>((camX+canvasW/z)/TileSize)+2,0,game.width()),bottom=clampi(static_cast<int>((camY+canvasH/z)/TileSize)+MaxElevation+2,0,game.height());
    for(int ty=top;ty<bottom;++ty)for(int tx=left;tx<right;++tx){
      const auto&t=game.tile(tx,ty);
      const auto row = hills::span(game, tx, ty);
      const int sx = worldX(tx * TileSize), sy = worldY(row.top), ey = worldY(row.bottom);
      const int sw = worldX((tx + 1) * TileSize) - sx, sh = ey - sy;
      const int groundY = worldY((ty + 1) * TileSize);
      const auto& south = game.tile(tx, ty + 1);
      const int baseY = worldY((ty + 1) * TileSize - hills::edgeLift(south, t));
      // Skip tiles that fall outside the canvas (the world is a big circle and
      // the camera can sit on its rim).
      if(sx>=canvasW||sy>=canvasH||sx+sw<=0||groundY<=0)continue;
      if(!t.seen||t.terrain==Terrain::Void){rectPx(sx,sy,sw,groundY-sy,"#080a10");continue;}
      const bool water=t.terrain==Terrain::Water;
      if(water){
        // Deep body plus a lighter shallow band on the land side, then a couple
        // of drifting ripple dashes. Winter swaps the palette for pack ice with
        // a pale seam pattern so the frozen lakes stay walkable-looking.
        const std::uint32_t hush=terrainHash(static_cast<std::uint32_t>(tx),static_cast<std::uint32_t>(ty));
        if(game.winter()){
          cFill(sx,sy,sw,sh,argb("#9fbecb"));
          cFill(sx,sy,sw,std::max(1,sh/10),argb("#cbe0e6"));
          for(int i=0;i<2;++i){const int gy=sy+sh/3+i*sh/3,crack=static_cast<int>((hush>>(i*7))%static_cast<unsigned>(std::max(1,sw/2)));
            cFill(sx+sw/4+crack/2,gy,std::max(2,sw/2),1,argb("#7f9daa"));}
        }else{
          cFill(sx,sy,sw,sh,argb("#3f6377"));
          // Shore shallows: lighter water on each side that touches land.
          if(terrainAt(tx,ty-1)!=Terrain::Water)cFill(sx,sy,sw,std::max(1,sh/8),argb("#5c8a9a"));
          if(terrainAt(tx-1,ty)!=Terrain::Water)cFill(sx,sy,std::max(1,sw/10),sh,argb("#4c7689"));
          if(terrainAt(tx+1,ty)!=Terrain::Water)cFill(sx+sw-std::max(1,sw/10),sy,std::max(1,sw/10),sh,argb("#4c7689"));
          // Two static ripple dashes per tile, offset by tile hash so they read
          // as a current rather than a repeating stamp.
          const int dashW=std::max(3,sw/3),dashH=std::max(1,sh/14);
          cFill(sx+static_cast<int>(hush%static_cast<unsigned>(std::max(1,sw-dashW))),sy+sh/3,dashW,dashH,argb("#6f9cac"));
          cFill(sx+static_cast<int>((hush>>8)%static_cast<unsigned>(std::max(1,sw-dashW))),sy+2*sh/3,dashW/2+2,dashH,argb("#4e7a8e"));
        }
      } else if (t.terrain == Terrain::Cliff) {
        rectPx(sx, sy, sw, sh, terrainShade(t.terrain));
      } else {
        // Terrain textures repeat along a slope's projected vertical span.
        std::string patch;
        const char* fill = patchCell(t.terrain, tx, ty, patch) ? patch.c_str() : groundFill(t.terrain, tx, ty);
        bool filled = true;
        if (t.slope()) {
          // A vertical ramp can project to zero height at one-tile elevation;
          // span() gives it a visible tile footprint, repeated without scaling.
          const int tileHeight = std::max(1, worldY(TileSize) - worldY(0));
          for (int y = sy; y < ey; y += tileHeight) {
            const int h = std::min(tileHeight, ey - y);
            if (!atlasTile(fill, sx, y, sw, h)) { filled = false; break; }
          }
        } else filled = atlasTile(fill, sx, sy, sw, sh);
        if (!filled) rectPx(sx, sy, sw, sh, terrainShade(t.terrain));
        if (game.winter()) cBlend(sx, sy, sw, sh, argb("#dfe7ec"), 132);
      }
      const int rim = hills::rim(game, tx, ty);
      const int wallHeight = hills::faceHeight(t, south);
      const bool southFace = (rim & hills::South) && wallHeight > 0;
      if (rim) drawArt("hill_rim_" + std::to_string(rim), sx, sy, sw, sh);
      if (southFace) {
        const int faceStart = worldY((ty + 1) * TileSize - hills::edgeLift(t, south));
        rectPx(sx, faceStart, sw, baseY - faceStart, terrainShade(south.terrain));
        for (int layer = 0; layer < wallHeight / hills::Lift; ++layer) {
          const int faceY = worldY((ty + 1) * TileSize - hills::edgeLift(t, south) + layer * hills::Lift);
          const int nextY = worldY((ty + 1) * TileSize - hills::edgeLift(t, south) + (layer + 1) * hills::Lift);
          const int ends = hills::faceEnds(game, tx, ty, layer);
          const int band = std::min(t.elevation - 1 - layer, 1);
          drawArt("hill_face_" + std::to_string(ends) + "_" + std::to_string(band), sx, faceY, sw, nextY - faceY);
        }
      }
    }

    if (editing() && editor->grid) {
      for (int y = top; y < bottom; ++y) for (int x = left; x < right; ++x) {
        if (terrainAt(x, y) == Terrain::Void) continue;
        const auto row = hills::span(game, x, y);
        const int sx = worldX(x * TileSize), sy = worldY(row.top);
        cBlend(sx, sy, worldX((x + 1) * TileSize) - sx, 1, 0xff102039, 40);
        cBlend(sx, sy, 1, worldY(row.bottom) - sy, 0xff102039, 40);
      }
    }
    buildFogMask(left,top,right,bottom);
    drawBuildingRange();drawGroundEffects();
    drawSortedScene(z);
    drawBuildingSelection();drawProjectiles();drawEffects();
    if(placing&&mouseInsideWorld()){const auto footprint=specFootprint(placement);const int w=std::max(10,static_cast<int>(footprint.first*TileSize*z)),h=std::max(10,static_cast<int>(footprint.second*TileSize*z)),x=worldX(mouseWX),y=surfaceY(mouseWX,mouseWY);const bool valid=game.canPlace(placement,mouseWX,mouseWY)&&game.canAfford(placement);rect(x-w/2,y-h/2,w,h,valid?"#607d48":"#8f4d4d",valid?"#d0df8e":"#e7a09a");
#ifdef RR_HAS_SDL
      if(placement==BuildingKind::Cottage){const auto art=artImages.find("cottage");if(art!=artImages.end()){const int cw=static_cast<int>(art->second.width*z),ch=static_cast<int>(art->second.height*z);drawArt("cottage",x-cw/2,y+h/2-ch,cw,ch,false,.78);}}
#endif
    }
    if(flareMode&&mouseInsideWorld()){const int r=static_cast<int>(118*z);cEllipse(worldX(mouseWX),surfaceY(mouseWX,mouseWY),r,r,argb("#ffe17a"),false,std::max(1,static_cast<int>(z)));}
    if(selectDragging){const int mx=canvasX(mouseX),my=canvasY(mouseY),startX=canvasX(selectStartX),startY=canvasY(selectStartY);
      const int x=std::min(startX,mx),y=std::min(startY,my);
      const int w=std::abs(startX-mx),h=std::abs(startY-my);
      if(w>0&&h>0){const std::uint32_t sel=argb("#f0d17b");cFill(x,y,w,1,sel);cFill(x,y+h-1,w,1,sel);cFill(x,y,1,h,sel);cFill(x+w-1,y,1,h,sel);}}
    drawWeather();
    drawFogTiles(left,top,right,bottom);
  }
  double trainingTime(UnitKind k)const{switch(k){case UnitKind::Villager:return 5;case UnitKind::Warden:return 12;case UnitKind::Spearman:return 6;case UnitKind::Swordsman:return 8;case UnitKind::Archer:return 6.5;case UnitKind::Sunweaver:return 9;case UnitKind::PrismPaladin:return 12;default:return 1;}}
  std::pair<int,int> specFootprint(BuildingKind b)const{return buildingFootprint(b);}
  void drawWeather(){
    if(game.bloodMoonActive()){
      cBlend(0,0,canvasW,canvasH,argb("#9b2432"),48);
    }
    if(game.weather()==Weather::Clear&&!game.blizzardActive())return;
    const bool snow=game.weather()==Weather::Snow||game.blizzardActive();
    const int baseCount=game.blizzardActive()?260:(snow?170:230);
    const int count=std::min(baseCount,static_cast<int>(std::ceil(static_cast<double>(canvasW)*canvasH/(snow?5200:3600))));
    const double time=game.elapsed();
    const std::uint32_t flake=argb("#e4e8de"),drop=argb("#8faeb7");
    for(int i=0;i<count;++i){const std::uint32_t seed=terrainHash(static_cast<std::uint32_t>(i),1042u);double fx,fy;
      if(snow){const double speed=(game.blizzardActive()?68:34)+seed%28;fx=std::fmod((seed%static_cast<unsigned>(std::max(1,canvasW+70)))+std::sin(time*.8+i)*(game.blizzardActive()?42:21)+canvasW+35,canvasW+70)-35;fy=std::fmod(((seed>>9)%static_cast<unsigned>(std::max(1,canvasH+50)))+time*speed,canvasH+50)-25;}
      else{fx=std::fmod((seed%static_cast<unsigned>(std::max(1,canvasW+90)))+time*92,canvasW+90)-45;fy=std::fmod(((seed>>9)%static_cast<unsigned>(std::max(1,canvasH+80)))+time*390,canvasH+80)-40;}
      const int x=static_cast<int>(std::lround(fx)),y=static_cast<int>(std::lround(fy));
      if(snow){const int size=i%4==0?2:1;cFill(x,y,size,size,flake);}else cLine(x,y,x-1,y+4,drop);
    }
  }

  void drawTree(int x,int y,int s,bool oak){
    rect(x-2*s,y-9*s,5*s,10*s,"#73533b","#342f2d");
    if(oak){
      RRPoint outer[]={{static_cast<short>(x),static_cast<short>(y-31*s)},{static_cast<short>(x+7*s),static_cast<short>(y-28*s)},{static_cast<short>(x+13*s),static_cast<short>(y-23*s)},{static_cast<short>(x+16*s),static_cast<short>(y-17*s)},{static_cast<short>(x+17*s),static_cast<short>(y-10*s)},{static_cast<short>(x+14*s),static_cast<short>(y-5*s)},{static_cast<short>(x-14*s),static_cast<short>(y-5*s)},{static_cast<short>(x-17*s),static_cast<short>(y-10*s)},{static_cast<short>(x-16*s),static_cast<short>(y-17*s)},{static_cast<short>(x-13*s),static_cast<short>(y-23*s)},{static_cast<short>(x-7*s),static_cast<short>(y-28*s)}};
      polygon(outer,11,"#344d3e","#202d2b");
      RRPoint inner[]={{static_cast<short>(x),static_cast<short>(y-28*s)},{static_cast<short>(x+11*s),static_cast<short>(y-23*s)},{static_cast<short>(x+14*s),static_cast<short>(y-16*s)},{static_cast<short>(x+13*s),static_cast<short>(y-9*s)},{static_cast<short>(x-13*s),static_cast<short>(y-9*s)},{static_cast<short>(x-14*s),static_cast<short>(y-16*s)},{static_cast<short>(x-11*s),static_cast<short>(y-23*s)}};
      polygon(inner,7,"#608251",nullptr);
      rect(x-8*s,y-24*s,5*s,4*s,"#86a65a");rect(x+2*s,y-20*s,7*s,4*s,"#779a53");
    }else{
      RRPoint outer[]={{static_cast<short>(x),static_cast<short>(y-39*s)},{static_cast<short>(x+5*s),static_cast<short>(y-30*s)},{static_cast<short>(x+8*s),static_cast<short>(y-24*s)},{static_cast<short>(x+10*s),static_cast<short>(y-17*s)},{static_cast<short>(x+12*s),static_cast<short>(y-8*s)},{static_cast<short>(x+10*s),static_cast<short>(y-5*s)},{static_cast<short>(x-10*s),static_cast<short>(y-5*s)},{static_cast<short>(x-12*s),static_cast<short>(y-8*s)},{static_cast<short>(x-10*s),static_cast<short>(y-17*s)},{static_cast<short>(x-8*s),static_cast<short>(y-24*s)},{static_cast<short>(x-5*s),static_cast<short>(y-30*s)}};
      polygon(outer,11,"#31503c","#202d2b");
      RRPoint inner[]={{static_cast<short>(x),static_cast<short>(y-36*s)},{static_cast<short>(x+4*s),static_cast<short>(y-28*s)},{static_cast<short>(x+7*s),static_cast<short>(y-21*s)},{static_cast<short>(x+9*s),static_cast<short>(y-9*s)},{static_cast<short>(x-9*s),static_cast<short>(y-9*s)},{static_cast<short>(x-7*s),static_cast<short>(y-21*s)},{static_cast<short>(x-4*s),static_cast<short>(y-28*s)}};
      polygon(inner,7,"#56804b",nullptr);
      RRPoint light[]={{static_cast<short>(x-2*s),static_cast<short>(y-31*s)},{static_cast<short>(x+2*s),static_cast<short>(y-31*s)},{static_cast<short>(x+6*s),static_cast<short>(y-17*s)},{static_cast<short>(x-6*s),static_cast<short>(y-17*s)}};
      polygon(light,4,"#7a9b55",nullptr);
    }
  }
  // Soft radial-gradient elliptical shadow anchored at an object's foot. Uses a
  // single procedural atlas sprite so shadows stay in the instanced GPU batch
  // and honor fog-of-war clipping.
  void shadowEllipse(int cx, int cy, int width, int height, double opacity = shadow::kDefaultOpacity) {
    if (width <= 0 || height <= 0 || opacity <= 0.0) return;
#ifdef RR_HAS_SDL
    drawArt(shadow::kAtlasKey, cx - width / 2, cy - height / 2, width, height, false, opacity);
#else
    (void)cx; (void)cy;
#endif
  }
  void drawShadow(const shadow::Ellipse& e) {
    shadowEllipse(e.cx, e.cy, e.width, e.height, e.opacity);
  }
  struct TreeSpriteLayout { const char* key{}; int w{}, h{}, footY{}; bool flip{}; };
  bool treeSpriteLayout(int y, bool oak, int tileX, int tileY, TreeSpriteLayout& out) const {
#ifdef RR_HAS_SDL
    const char* key = oak ? "oak_tree" : "fir_tree";
    const auto it = artImages.find(key);
    if (it == artImages.end()) return false;
    static const double scales[] = {.50, .55, .46, .61, .53, .43};
    std::uint32_t hash = static_cast<std::uint32_t>(tileX) * 1664525u +
                         static_cast<std::uint32_t>(tileY) * 1013904223u;
    hash ^= hash >> 16;
    const unsigned variant = hash % 6;
    const double z = viewZoom(), scale = scales[variant];
    out.key = key;
    out.w = std::max(1, static_cast<int>(std::round(it->second.width * scale * 3 * z)));
    out.h = std::max(1, static_cast<int>(std::round(it->second.height * scale * 3 * z)));
    out.footY = y + static_cast<int>(16 * z);
    out.flip = variant % 2 == 0;
    return true;
#else
    (void)y; (void)oak; (void)tileX; (void)tileY; (void)out;
    return false;
#endif
  }
  bool isYoungSaplingNode(const Node& n) const {
#ifdef RR_HAS_SDL
    if (game.authored() || n.kind != NodeKind::Tree) return false;
    const std::uint32_t treeHash = static_cast<std::uint32_t>(n.x / TileSize) * 1664525u +
                                   static_cast<std::uint32_t>(n.y / TileSize) * 1013904223u;
    return (treeHash % 6u) == 0 && artImages.find("sapling") != artImages.end();
#else
    (void)n;
    return false;
#endif
  }
  void drawNodeShadow(const Node& n) {
    const double z = viewZoom();
    const int s = std::max(1, static_cast<int>(std::round(3 * z)));
    const int x = worldX(n.x), y = surfaceY(n.x, n.y);
    if (n.kind == NodeKind::Tree) {
      if (isYoungSaplingNode(n)) {
        const int sw = static_cast<int>(22 * z);
        drawShadow(shadow::ellipseForWidth(x, y - static_cast<int>(std::lround(z)), sw, 1.18, 0.42, 0.50));
        return;
      }
      TreeSpriteLayout layout;
      if (treeSpriteLayout(y, n.oak, static_cast<int>(n.x / TileSize), static_cast<int>(n.y / TileSize), layout)) {
        const int cy = layout.footY - static_cast<int>(std::lround(layout.h * 0.04));
        drawShadow(shadow::ellipseForWidth(x, cy, layout.w, n.oak ? 1.14 : 1.20, 0.38, n.oak ? 0.55 : 0.58));
      } else {
        drawShadow(shadow::ellipseForWidth(x, y, (n.oak ? 34 : 24) * s, 1.14, 0.38, 0.55));
      }
    } else if (n.kind == NodeKind::Stone || n.kind == NodeKind::Gold) {
#ifdef RR_HAS_SDL
      const auto it = artImages.find("stone_big");
      if (it != artImages.end()) {
        const int w = static_cast<int>(std::round(it->second.width * .8 * 3 * z));
        const int h = static_cast<int>(std::round(it->second.height * .8 * 3 * z));
        const int footY = y + static_cast<int>(16 * z);
        drawShadow(shadow::ellipseForWidth(x, footY - static_cast<int>(std::lround(h * 0.06)), w, 1.28, 0.38, 0.55));
        const auto small = artImages.find("stone_small");
        if (small != artImages.end()) {
          const int sw = static_cast<int>(std::round(small->second.width * .64 * 3 * z));
          const int sh = static_cast<int>(std::round(small->second.height * .64 * 3 * z));
          const int sx = x - static_cast<int>(20 * z) + sw / 2;
          drawShadow(shadow::ellipseForWidth(sx, footY - static_cast<int>(std::lround(sh * 0.06)), sw, 1.25, 0.40, 0.34));
        }
        return;
      }
#endif
      drawShadow(shadow::ellipseForWidth(x, y - s / 2, 20 * s, 1.28, 0.38, 0.54));
    } else {
      drawShadow(shadow::ellipseForWidth(x, y - s / 2, 24 * s, 1.26, 0.38, 0.54));
    }
  }
  void drawTreeSprite(int x,int y,int s,bool oak,int tileX,int tileY){
#ifdef RR_HAS_SDL
    TreeSpriteLayout layout;
    if(treeSpriteLayout(y,oak,tileX,tileY,layout)&&drawArt(layout.key,x-layout.w/2,layout.footY-layout.h,layout.w,layout.h,layout.flip))return;
#else
    (void)tileX;(void)tileY;
#endif
    drawTree(x,y,s,oak);
  }
  bool drawRockSprite(int x,int y){
#ifdef RR_HAS_SDL
    const char*key="stone_big";auto it=artImages.find(key);if(it!=artImages.end()){const double z=viewZoom();const int w=static_cast<int>(std::round(it->second.width*.8*3*z)),h=static_cast<int>(std::round(it->second.height*.8*3*z));if(!drawArt(key,x-w/2,y+static_cast<int>(16*z)-h,w,h))return false;auto small=artImages.find("stone_small");if(small!=artImages.end()){const int sw=static_cast<int>(std::round(small->second.width*.64*3*z)),sh=static_cast<int>(std::round(small->second.height*.64*3*z));drawArt("stone_small",x-static_cast<int>(20*z),y+static_cast<int>(16*z)-sh,sw,sh);}return true;}
#endif
    return false;
  }
  void drawNode(const Node&n){
    const double z=viewZoom();
    const int s=std::max(1,static_cast<int>(std::round(3*z)));
    const int x=worldX(n.x),y=surfaceY(n.x,n.y);
    const bool inSight=visible(n.x,n.y);
    if(n.kind==NodeKind::Tree){
#ifdef RR_HAS_SDL
      if(isYoungSaplingNode(n)){
        const int sw=static_cast<int>(22*z),sh=static_cast<int>(17*z);
        drawArt("sapling",x-sw/2,y-sh,sw,sh);
      }else
#endif
      drawTreeSprite(x,y,s,n.oak,static_cast<int>(n.x/TileSize),static_cast<int>(n.y/TileSize));
    }else if(n.kind==NodeKind::Stone||n.kind==NodeKind::Gold){
      if(!drawRockSprite(x,y)){
        rect(x-10*s,y-8*s,20*s,8*s,"#85898a","#3b4142");
        rect(x-8*s,y-14*s,16*s,8*s,"#b7b7ad","#3b4142");
        rect(x-3*s,y-19*s,9*s,7*s,"#85898a","#3b4142");
      }
      if(n.kind==NodeKind::Gold){
        rect(x-6*s,y-11*s,3*s,2*s,"#efc56d");
        rect(x+3*s,y-15*s,3*s,2*s,"#c18a48");
        rect(x+5*s,y-7*s,3*s,2*s,"#efc56d");
        if(inSight&&static_cast<int>(game.elapsed()*4+n.x/TileSize)%5==0){
          FogClipScope clip(*this);
          const int glitter=std::max(2,static_cast<int>(2*z));
          rect(x-static_cast<int>(3*z),y-static_cast<int>(18*z),glitter,glitter,"#fff1be");
        }
      }
    }else{
      circle(x-5*s,y-6*s,7*s,"#476951","#28352c");
      circle(x+5*s,y-7*s,7*s,"#7e9d56","#28352c");
      circle(x,y-9*s,7*s,"#60814e","#28352c");
      circle(x-5*s,y-6*s,2*s,"#bc635c","#533947");
      circle(x+5*s,y-7*s,2*s,"#bc635c","#533947");
      circle(x+2*s,y-10*s,2*s,"#bc635c","#533947");
    }
    if(game.selectedNode()==&n){
      cEllipse(x-static_cast<int>(22*z)+int(static_cast<unsigned>(44*z))/2,
               y-static_cast<int>(13*z)+int(static_cast<unsigned>(26*z))/2,
               int(static_cast<unsigned>(44*z))/2,int(static_cast<unsigned>(26*z))/2,
               argb("#f5da78"),false,std::max(1,int(3*z)));
    }
  }
  static const char* decorationKey(DecorationKind kind) {
    static const char* keys[] = {"sapling", "mushroom", "stone_small", "crate", "jar", "wagon"};
    return keys[static_cast<size_t>(kind)];
  }
  void drawDecorationShadow(const Decoration& d, double z) {
    const auto art = artImages.find(decorationKey(d.kind));
    if (art == artImages.end()) return;
    const int w = static_cast<int>(art->second.width * z);
    const int x = worldX(d.x), foot = surfaceY(d.x, d.y, d.kind == DecorationKind::Wagon ? TileSize : 6);
    const int lift = static_cast<int>(std::lround(z));
    switch (d.kind) {
      case DecorationKind::Sapling:
        drawShadow(shadow::ellipseForWidth(x, foot - lift, w, 1.18, 0.42, 0.50));
        break;
      case DecorationKind::Mushroom:
        drawShadow(shadow::ellipseForWidth(x, foot - lift, w, 1.35, 0.44, 0.52));
        break;
      case DecorationKind::Rock:
        drawShadow(shadow::ellipseForWidth(x, foot - lift, w, 1.40, 0.44, 0.54));
        break;
      case DecorationKind::Crate:
        drawShadow(shadow::ellipseForWidth(x, foot - lift, w, 1.45, 0.44, 0.54));
        break;
      case DecorationKind::Jar:
        // jar.png leaves one transparent row below the base.
        drawShadow(shadow::ellipseForWidth(x, foot - static_cast<int>(std::lround(2.0 * z)), w, 1.40, 0.44, 0.54));
        break;
      case DecorationKind::Wagon: {
        // wagon.png extends its pull shafts to the right, so center under the body and wheel.
        const int cx = x - static_cast<int>(std::lround(w * 0.065));
        const int cy = foot - static_cast<int>(std::lround(3.0 * z));
        drawShadow(shadow::ellipseForWidth(cx, cy, w, 1.18, 0.35, 0.56));
        break;
      }
    }
  }
  void drawDecoration(const Decoration& d, double z) {
    const char* key = decorationKey(d.kind);
    const auto art = artImages.find(key);
    if (art == artImages.end()) return;
    const int w = static_cast<int>(art->second.width * z), h = static_cast<int>(art->second.height * z);
    const int x = worldX(d.x), foot = surfaceY(d.x, d.y, d.kind == DecorationKind::Wagon ? TileSize : 6);
    drawArt(key, x - w / 2, foot - h, w, h);
  }
  void drawFrontierPropShadow(const frontier::FrontierProp& prop, int x, int y, int s) {
    switch (prop.kind) {
      case frontier::PropKind::Fence:
        drawShadow(shadow::ellipseForWidth(x, y + 6 * s - s / 2, 18 * s, 1.26, 0.28, 0.46));
        break;
      case frontier::PropKind::BridgePost:
        drawShadow(shadow::ellipseForWidth(x, y + 2 * s - s / 2, 7 * s, 1.48, 0.44, 0.52));
        break;
      case frontier::PropKind::Brazier:
        drawShadow(shadow::ellipseForWidth(x, y - s / 2, 8 * s, 1.38, 0.44, 0.52));
        break;
      case frontier::PropKind::WarBrazier:
        drawShadow(shadow::ellipseForWidth(x, y - s / 2, 10 * s, 1.38, 0.44, 0.54));
        break;
      case frontier::PropKind::DarkBanner:
        drawShadow(shadow::ellipseForWidth(x, y - s / 2, 8 * s, 1.38, 0.42, 0.50));
        break;
      case frontier::PropKind::WheatBed:
        drawShadow(shadow::ellipseForWidth(x, y + 8 * s, 28 * s, 1.22, 0.28, 0.40));
        break;
      case frontier::PropKind::Handcart:
        drawShadow(shadow::ellipseForWidth(x, y + 3 * s, 26 * s, 1.36, 0.35, 0.54));
        break;
      case frontier::PropKind::Reed:
        drawShadow(shadow::ellipseForWidth(x - static_cast<int>(std::lround(1.5 * s)), y, 16 * s, 1.25, 0.34, 0.42));
        break;
      case frontier::PropKind::LilyPad:
        if (!game.winter()) drawShadow(shadow::ellipseForWidth(x, y + 3 * s, 10 * s, 1.30, 0.45, 0.38));
        break;
      case frontier::PropKind::Wildflower:
        if (!game.winter()) {
          for (int i = 0; i < 4; ++i) {
            const int fx = x + ((i * 5 + prop.variant * 3) % 11 - 5) * s;
            const int fy = y + ((i * 7 + prop.variant) % 7 - 3) * s;
            drawShadow(shadow::ellipseForWidth(fx + s, fy + 2 * s, 2 * s, 1.95, 0.45, 0.38));
          }
        }
        break;
      case frontier::PropKind::StandingStone:
        drawShadow(shadow::ellipseForWidth(x, y + s - s / 2, 10 * s, 1.70, 0.42, 0.56));
        break;
      case frontier::PropKind::StoneWell:
        drawShadow(shadow::ellipseForWidth(x, y + 3 * s, 16 * s, 1.52, 0.42, 0.56));
        break;
    }
  }
  void drawFrontierProps(double layerMin=-1e30,double layerMax=1e30,bool shadowsOnly=false){
    const double z=viewZoom();
    const int s=std::max(1,static_cast<int>(std::round(2*z)));
    const double originX=game.width()*TileSize*0.5,originY=game.height()*TileSize*0.5;
    const double minX=camX-64.0,maxX=camX+canvasW/z+64.0;
    const double minDy=(layerMin-originY)/TileSize,maxDy=(layerMax-originY)/TileSize;
    const auto&props=frontier::frontierProps();
    auto it=std::lower_bound(props.begin(),props.end(),minDy,[](const frontier::FrontierProp&p,double v){return p.dy<v;});
    const int flicker=static_cast<int>(game.elapsed()*7.0);
    for(;it!=props.end()&&it->dy<maxDy;++it){
      const double wx=originX+it->dx*TileSize,wy=originY+it->dy*TileSize;
      if(wx<minX||wx>maxX)continue;
      const auto&t=game.tileAt(wx,wy);
      if(!overlapsKnownFog(wx,wy,{TileSize*1.5,TileSize*1.5,TileSize*.75}))continue;
      const int x=worldX(wx),y=surfaceY(wx,wy);
      if(shadowsOnly){drawFrontierPropShadow(*it,x,y,s);continue;}
      const bool inSight=t.visible;
      switch(it->kind){
        case frontier::PropKind::Fence:
          rect(x-9*s,y-7*s,3*s,13*s,"#77523e","#382f32");
          rect(x+6*s,y-7*s,3*s,13*s,"#77523e","#382f32");
          rect(x-7*s,y-5*s,14*s,3*s,"#b18252","#443337");
          rect(x-7*s,y+1*s,14*s,3*s,"#946747","#443337");
          break;
        case frontier::PropKind::BridgePost:
          rect(x-3*s,y-10*s,6*s,12*s,"#8b6245","#322a2e");
          rect(x-4*s,y-11*s,8*s,3*s,"#c2955e","#322a2e");
          break;
        case frontier::PropKind::Brazier: {
          rect(x-2*s,y-13*s,4*s,13*s,"#80563f","#342c32");
          rect(x-4*s,y-16*s,8*s,4*s,"#c46845","#49343a");
          if(inSight){
            FogClipScope clip(*this);
            const int f=((flicker+static_cast<int>(it->dx*3))&1);
            rect(x-2*s,y-(19+f)*s,4*s,(4+f)*s,"#ffe182");
            rect(x-1*s,y-(21+f)*s,2*s,2*s,"#fff6c8");
          }
          break;
        }
        case frontier::PropKind::WarBrazier: {
          rect(x-3*s,y-12*s,6*s,12*s,"#4b3b49","#241e27");
          rect(x-5*s,y-15*s,10*s,4*s,"#7b4250","#241e27");
          if(inSight){
            FogClipScope clip(*this);
            const int f=((flicker+static_cast<int>(it->dy*5))&1);
            rect(x-3*s,y-(18+f)*s,6*s,(4+f)*s,"#e3634b");
            rect(x-1*s,y-(20+f)*s,2*s,3*s,"#f8c668");
          }
          break;
        }
        case frontier::PropKind::DarkBanner: {
          rect(x-1*s,y-22*s,2*s,22*s,"#4b3d46","#262028");
          rect(x-5*s,y-20*s,10*s,2*s,"#6f5a63","#262028");
          rect(x-4*s,y-18*s,8*s,10*s,"#7d3448","#2c1e29");
          rect(x-2*s,y-15*s,4*s,4*s,"#d9826c");
          break;
        }
        case frontier::PropKind::WheatBed: {
          rect(x-14*s,y-10*s,28*s,19*s,"#754d43","#3e3337");
          for(int row=0;row<3;++row){
            const int ry=y-7*s+row*6*s;
            line(x-11*s,ry,x+11*s,ry,game.winter()?"#a7a189":"#d0ae60");
            for(int col=-2;col<=2;++col)
              rect(x+col*4*s,ry-3*s,2*s,3*s,game.winter()?"#d3d7d6":"#eed58a");
          }
          break;
        }
        case frontier::PropKind::Handcart: {
          rect(x-14*s,y-14*s,26*s,12*s,"#9c7047","#40343a");
          rect(x-13*s,y-14*s,24*s,3*s,"#c3975c");
          line(x+10*s,y-9*s,x+19*s,y-3*s,"#8b6245");
          circle(x-8*s,y,4*s,"#49373a","#2e2c32");
          circle(x+8*s,y,4*s,"#49373a","#2e2c32");
          circle(x-8*s,y,2*s,"#bd9259","#3b3033");
          circle(x+8*s,y,2*s,"#bd9259","#3b3033");
          break;
        }
        case frontier::PropKind::Reed: {
          for(int i=0;i<6;++i){
            const int rx=x+(i-3)*3*s,top=y-(4+((i*7+it->variant*3)%7))*s;
            line(rx,y,rx-((i%3)-1)*2*s,top,i%2?"#58815f":"#80a058");
            if(i%2==0)rect(rx-2*s,top,4*s,3*s,"#a28657");
          }
          break;
        }
        case frontier::PropKind::LilyPad: {
          if(game.winter())break;
          circle(x,y,5*s,"#405c4d","#2d3b38");
          if((it->variant&1)==0)circle(x+2*s,y-1*s,2*s,"#e6d58b","#7e8c5b");
          break;
        }
        case frontier::PropKind::Wildflower: {
          if(game.winter())break;
          const char*blossom=it->variant==0?"#f7edd0":it->variant==1?"#f2cf6c":"#9ed4e8";
          for(int i=0;i<4;++i){
            const int fx=x+((i*5+it->variant*3)%11-5)*s;
            const int fy=y+((i*7+it->variant)%7-3)*s;
            rect(fx,fy,2*s,2*s,blossom);
          }
          break;
        }
        case frontier::PropKind::StandingStone: {
          rect(x-5*s,y-18*s,10*s,19*s,"#7d8388","#2e3138");
          rect(x-3*s,y-21*s,6*s,4*s,"#a7aca8","#2e3138");
          if(inSight){FogClipScope clip(*this);rect(x-1*s,y-13*s,2*s,6*s,"#84c7c0");}
          break;
        }
        case frontier::PropKind::StoneWell: {
          circle(x,y-2*s,7*s,"#8b8f91","#2e3138");
          circle(x,y-3*s,4*s,"#4c778c","#2e3138");
          rect(x-6*s,y-16*s,2*s,13*s,"#7b573f","#2e272c");
          rect(x+4*s,y-16*s,2*s,13*s,"#7b573f","#2e272c");
          RRPoint cap[]={{static_cast<short>(x-9*s),static_cast<short>(y-15*s)},{static_cast<short>(x),static_cast<short>(y-22*s)},{static_cast<short>(x+9*s),static_cast<short>(y-15*s)}};
          polygon(cap,3,"#b46b54","#2e272c");
          break;
        }
      }
    }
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
    static const char*beast[]={"...........","..#.....#..",".###...###.",".#ttttttt#.","..#ttttt#..",".###ttt###.","..#ttttt#..","..#d...d#..","..#d...d#..","..##...##.."};
    static const char*dragon[]={"##..#gg#..##","###.####.###",".###tttt###.",".#ttgttgtt#.",".##tttttt##.","..#tttttt#..","..#cggggc#..","..##t##t##..","...#d..d#...","...##..##..."};
    if(u.kind==UnitKind::Warden)rows=warden;
    else if(u.kind==UnitKind::Spearman||u.kind==UnitKind::Swordsman||u.kind==UnitKind::OrcBrute||u.kind==UnitKind::DreadWarlord||u.kind==UnitKind::DwarfWarrior)rows=guard;
    else if(u.kind==UnitKind::Archer||u.kind==UnitKind::ShadowArcher)rows=archer;
    else if(u.kind==UnitKind::Sunweaver)rows=mage;
    else if(u.kind==UnitKind::PrismPaladin)rows=paladin;
    else if(u.kind==UnitKind::Raider||u.kind==UnitKind::Skeleton)rows=raider;
    else if(u.kind==UnitKind::Wolf||u.kind==UnitKind::Bear||u.kind==UnitKind::Fox)rows=beast;
    else if(u.kind==UnitKind::ElderDragon)rows=dragon;
    const char*base=u.kind==UnitKind::Skeleton?"#d4d6d1":u.kind==UnitKind::DwarfWarrior?"#9e6e4a":u.kind==UnitKind::Wolf?"#7c7f85":u.kind==UnitKind::Bear?"#6b4832":u.kind==UnitKind::Fox?"#d46a34":u.kind==UnitKind::WanderingMerchant?"#e0b44c":u.kind==UnitKind::ElderDragon?"#b8353b":u.faction==Faction::Rival?"#3d78a8":u.faction==Faction::Enemy?"#8a5059":u.kind==UnitKind::Warden||u.kind==UnitKind::PrismPaladin?"#d9ad45":u.kind==UnitKind::Spearman?"#507f9d":u.kind==UnitKind::Swordsman?"#929da6":u.kind==UnitKind::Archer?"#5c8954":u.kind==UnitKind::Sunweaver?"#9671b5":"#b18b58";
    const bool walking=u.pathIndex<u.path.size();const int gait=walking&&((static_cast<int>(game.elapsed()*8)+u.id)&1)?1:-1;
    for(int row=0;row<10;++row)for(int col=0;col<12;++col){const char p=rows[row][col];if(p=='.'||p=='\0')continue;const char*shade=p=='#'?"#28262d":p=='h'?(u.kind==UnitKind::Skeleton?"#eaece6":u.faction==Faction::Enemy?"#95685d":"#d4aa82"):p=='g'?"#e4bd5c":p=='a'?"#b2b9b8":p=='w'?"#e9ddb8":p=='d'?"#4c3c39":p=='c'?(u.faction==Faction::Enemy||u.faction==Faction::Boss?"#5c414c":"#bb5556"):base;const int step=walking&&p=='d'&&row>=7?(col<6?gait:-gait)*cell:0;rect(x+(col-6)*cell+step,ground-10*cell+row*cell,cell,cell,shade);}
  }
#ifdef RR_HAS_SDL
  struct UnitSpriteSelection { std::string key; const ArtImage* image{}; bool flip{}; bool working{}; };
  bool selectUnitSprite(const Unit& u, UnitSpriteSelection& out) const {
    const bool moving = u.pathIndex < u.path.size();
    int frames = 0;
    std::string prefix;
    bool flip = false, working = false;
    if (u.kind == UnitKind::Villager) {
      working = !moving && u.order == UnitOrder::Gather && std::hypot(u.x - u.targetX, u.y - u.targetY) < 30;
      frames = working ? 8 : moving ? 8 : 11;
      if (u.id % 2 == 0) prefix = working ? "worker_alt_work_" : moving ? "worker_alt_walk_" : "worker_alt_idle_";
      else prefix = working ? "worker_work_" : moving ? "worker_walk_" : "worker_idle_";
      if (working) flip = u.gatherX < u.x;
      else if (moving) flip = u.path[u.pathIndex].first < u.x;
    } else if (u.kind == UnitKind::Spearman) {
      frames = moving ? 8 : 12;
      prefix = moving ? "knight_walk_" : "knight_idle_";
      flip = moving && u.path[u.pathIndex].first < u.x;
    } else if (u.kind == UnitKind::Raider || u.kind == UnitKind::OrcBrute ||
               u.kind == UnitKind::ShadowArcher || u.kind == UnitKind::DreadWarlord) {
      const bool attacking = u.order == UnitOrder::Attack || u.attackTimer > 0;
      frames = attacking ? 11 : 9;
      prefix = attacking ? "slime_attack_" : "slime_idle_";
      if (attacking && u.id % 6 == 0) { prefix = "slime_hurt_"; frames = 9; }
      flip = moving && u.path[u.pathIndex].first < u.x;
    } else {
      return false;
    }
    const double rate = prefix.find("slime_attack") != std::string::npos ? 9.0
                      : prefix.find("slime_hurt") != std::string::npos ? 6.0
                      : prefix.find("_work_") != std::string::npos ? 6.0
                      : moving ? 1.3 : .75;
    const int frame = (static_cast<int>(game.elapsed() * rate) + u.id) % frames;
    std::string key = prefix + std::to_string(frame);
    const auto it = artImages.find(key);
    if (it == artImages.end()) return false;
    out = {std::move(key), &it->second, flip, working};
    return true;
  }
#endif
  bool drawUnitSprite(const Unit&u,int x,int ground,double z){
#ifdef RR_HAS_SDL
    UnitSpriteSelection sel;
    if(!selectUnitSprite(u,sel))return false;
    const int w=std::max(1,static_cast<int>(std::round(sel.image->width*z))),h=std::max(1,static_cast<int>(std::round(sel.image->height*z)));
    return drawArt(sel.key,x-w/2,ground+static_cast<int>(6*z)-h,w,h,sel.flip);
#else
    (void)u;(void)x;(void)ground;(void)z;return false;
#endif
  }
  void drawUnitShadow(const Unit& u) {
    const double z = viewZoom();
    const double scale = u.kind == UnitKind::DreadWarlord ? 1.25 : 1.0;
    const int x = worldX(u.x), y = surfaceY(u.x, u.y);
#ifdef RR_HAS_SDL
    UnitSpriteSelection sel;
    if (selectUnitSprite(u, sel)) {
      const int footY = y + static_cast<int>(6 * z);
      if (u.kind == UnitKind::Villager) {
        // Keep the shadow sized to the villager's body rather than the wide
        // walk/mining swing frame padding.
        const int cy = footY - static_cast<int>(std::lround((sel.working ? 2.5 : 1.5) * z));
        drawShadow(shadow::ellipseForWidth(x, cy, 18.0 * z, 1.55, 0.46, 0.55));
      } else if (u.kind == UnitKind::Spearman) {
        // The spearknight's outstretched spear shifts the body and shield ~7 px
        // left of the frame center (mirrored when flipped).
        const int cx = x + static_cast<int>(std::lround((sel.flip ? 7.0 : -7.0) * z));
        const int cy = footY - static_cast<int>(std::lround(1.5 * z));
        drawShadow(shadow::ellipseForWidth(cx, cy, 26.0 * z, 1.45, 0.44, 0.56));
      } else {
        const double bodyW = std::min(22.0, sel.image->width * 0.85) * z;
        const int cy = footY - static_cast<int>(std::lround(1.5 * z));
        drawShadow(shadow::ellipseForWidth(x, cy, bodyW, 1.50, 0.44, 0.55));
      }
      return;
    }
#endif
    const int cell = std::max(2, static_cast<int>(std::round(3 * z * scale)));
    const int bodyCols = u.kind == UnitKind::PrismPaladin ? 9
                       : (u.kind == UnitKind::Warden || u.kind == UnitKind::Villager || u.kind == UnitKind::Raider) ? 7
                       : 8;
    // Pixel-unit feet occupy columns 3..7 of the 0..11 grid (center 5.5).
    drawShadow(shadow::ellipseForWidth(x - cell / 2, y - cell / 3, bodyCols * cell, 1.35, 0.44, 0.55));
  }
  // Draw a dedicated Arc Lands atlas sprite for a building, fitted to the
  // footprint width and anchored to the footline, so structures read as the
  // pixel-art buildings from the teaser pack instead of vector blocks.
  bool drawBuildingSprite(const std::string&key,int boxX,int footY,int w){
    auto it=artImages.find(key);if(it==artImages.end())return false;
    const double scale=static_cast<double>(w)/it->second.width;
    const int sw=std::max(1,static_cast<int>(std::round(it->second.width*scale)));
    const int sh=std::max(1,static_cast<int>(std::round(it->second.height*scale)));
    return drawArt(key,boxX+(w-sw)/2,footY-sh,sw,sh,false,1.0);
  }
  struct BuildingLayout { int x{}, y{}, w{}, h{}, footY{}; };
  BuildingLayout buildingLayout(const Building& b, double z) const {
    const bool keepLike = b.kind == BuildingKind::Keep || b.kind == BuildingKind::Stronghold;
    const bool towerLike = b.kind == BuildingKind::Watchtower || b.kind == BuildingKind::EnemyTower;
    const double widthScale = keepLike ? 1.28 : .95;
    const double heightScale = keepLike ? 1.25 : towerLike ? 1.45 : 1.0;
    const int w = std::max(10, static_cast<int>(b.width * TileSize * z * widthScale));
    const int h = std::max(10, static_cast<int>(b.height * TileSize * z * heightScale));
    const int x = worldX(b.x) - w / 2;
    const int footY = surfaceY(b.x, b.y, b.height * TileSize * .5);
    return {x, footY - h, w, h, footY};
  }
  const char* buildingSpriteKey(const Building& b) const {
#ifdef RR_HAS_SDL
    const char* key = nullptr;
    if (b.kind == BuildingKind::Cottage && b.buildProgress >= 1) key = "cottage";
    else if (b.kind == BuildingKind::Barracks && b.buildProgress >= 1) key = "barracks";
    else if (b.kind == BuildingKind::SunSanctum && b.buildProgress >= 1) key = "sunsanctum";
    else if (b.kind == BuildingKind::StoneWall) key = "wooden_wall";
    if (key && artImages.find(key) != artImages.end()) return key;
#else
    (void)b;
#endif
    return nullptr;
  }
  void drawBuildingShadow(const Building& b) {
    const double z = viewZoom();
    const BuildingLayout box = buildingLayout(b, z);
    const int cx = box.x + box.w / 2;
    const bool keepLike = b.kind == BuildingKind::Keep || b.kind == BuildingKind::Stronghold;
    const bool built = b.buildProgress >= 1.0;
    double baseW = box.w;
    double widthScale = keepLike ? 1.34 : 1.36;
    double aspect = keepLike ? 0.33 : (b.width > b.height ? 0.31 : (b.kind == BuildingKind::StoneWall ? 0.40 : 0.35));
    int cy = box.footY - static_cast<int>(std::lround(1.5 * z));
    double opacity = built ? (keepLike ? 0.60 : 0.58) : 0.48;
#ifdef RR_HAS_SDL
    if (const char* key = buildingSpriteKey(b)) {
      const ArtImage& art = artImages.at(key);
      if (b.kind == BuildingKind::Cottage) {
        const double cw = std::round(art.width * z);
        const double ch = std::round(art.height * z);
        baseW = cw * 0.90;
        widthScale = 1.36;
        aspect = 0.35;
        cy = box.footY - static_cast<int>(std::lround(ch * 0.03));
      } else if (b.kind == BuildingKind::Barracks) {
        const double sh = std::round(art.height * (static_cast<double>(box.w) / art.width));
        baseW = box.w;
        widthScale = 1.34;
        aspect = 0.34;
        cy = box.footY - static_cast<int>(std::lround(sh * 0.035));
      } else if (b.kind == BuildingKind::SunSanctum) {
        const double sh = std::round(art.height * (static_cast<double>(box.w) / art.width));
        baseW = box.w * 0.90;
        widthScale = 1.36;
        aspect = 0.35;
        cy = box.footY - static_cast<int>(std::lround(sh * 0.03));
      } else if (b.kind == BuildingKind::StoneWall) {
        baseW = box.w;
        widthScale = 1.38;
        aspect = 0.40;
        cy = box.footY - static_cast<int>(std::lround(1.5 * z));
        opacity = built ? 0.52 : 0.44;
      }
    }
#endif
    drawShadow(shadow::ellipseForWidth(cx, cy, baseW, widthScale, aspect, opacity));
  }
  void drawBuilding(const Building&b){const double z=viewZoom();{const BuildingLayout box=buildingLayout(b,z);const int w=box.w,h=box.h,x=box.x,footY=box.footY,y=box.y;const char*base=b.faction==Faction::Enemy?"#49364a":"#8a6846";const bool hostile=b.faction==Faction::Enemy;
      switch(b.kind){case BuildingKind::Keep:base="#bd934e";break;case BuildingKind::Cottage:base="#a87848";break;case BuildingKind::LumberCamp:base="#786348";break;case BuildingKind::Quarry:base="#858077";break;case BuildingKind::Windmill:base="#b79850";break;case BuildingKind::Barracks:base="#95744b";break;case BuildingKind::ArcheryRange:base="#7b7054";break;case BuildingKind::Watchtower:case BuildingKind::EnemyTower:base="#6a6674";break;case BuildingKind::Blacksmith:base="#75645f";break;case BuildingKind::SunSanctum:base="#b1955c";break;case BuildingKind::StoneWall:base="#797c7a";break;case BuildingKind::Stronghold:base="#633d50";break;case BuildingKind::EnemyHut:base="#79505a";break;case BuildingKind::DwarfHall:base="#7f6c58";break;case BuildingKind::Crypt:base="#4e525f";break;case BuildingKind::WildDen:base="#5f4c38";break;}
      const bool tower=b.kind==BuildingKind::Watchtower||b.kind==BuildingKind::EnemyTower;const bool wall=b.kind==BuildingKind::StoneWall;const int roofH=wall?0:std::max(5,h/3);
      if(!buildingSpriteKey(b))rect(x+2,y+h-4,w-4,4,"#323039");
      rect(x+3,y+roofH,w-6,h-roofH-3,b.buildProgress<1?"#625f56":base,"#28272b");
      if(!wall&&!tower){const char*roof=hostile?"#8c5261":(b.kind==BuildingKind::Keep||b.kind==BuildingKind::Windmill||b.kind==BuildingKind::SunSanctum?"#d2af62":"#c19359");
        RRPoint points[5]={{static_cast<short>(x),static_cast<short>(y+roofH+2)},{static_cast<short>(x+w/2),static_cast<short>(y)},{static_cast<short>(x+w),static_cast<short>(y+roofH+2)},{static_cast<short>(x+w-4),static_cast<short>(y+roofH+8)},{static_cast<short>(x+4),static_cast<short>(y+roofH+8)}};polygon(points,5,roof,"#28272b");for(int row=std::max(4,static_cast<int>(4*z));row<roofH;row+=std::max(4,static_cast<int>(5*z))){const int half=std::max(1,(w/2-7)*row/std::max(1,roofH));line(x+w/2-half,y+row,x+w/2+half,y+row,hostile?"#a65a61":"#a8784e");for(int chip=-half+4;chip<half-2;chip+=std::max(8,static_cast<int>(12*z)))rect(x+w/2+chip,y+row-2,std::max(2,static_cast<int>(3*z)),std::max(1,static_cast<int>(2*z)),hostile?"#bd7276":(b.kind==BuildingKind::Keep||b.kind==BuildingKind::Windmill||b.kind==BuildingKind::SunSanctum?"#e2c577":"#d0a16a"));}
      }
      if(b.buildProgress<1){const char*scaffold=hostile?"#9b7358":"#c3965f";for(int px:{x+5,x+w/2-1,x+w-7})rect(px,y+roofH,2,std::max(3,h-roofH-4),scaffold,"#49373a");for(int row=1;row<=2;++row){const int beamY=y+roofH+row*std::max(1,(h-roofH-4)/3);line(x+4,beamY,x+w-4,beamY,scaffold);}line(x+5,y+h-5,x+w/2,y+roofH+3,scaffold);line(x+w-6,y+h-5,x+w/2,y+roofH+3,scaffold);}
      if(tower){const int tx=x+w/3,tw=w/3,ty=y-3;rect(tx,ty,tw,h/2+5,hostile?"#8c5261":"#b8b3a4","#28272b");rect(tx-3,y-5,tw+6,4,hostile?"#503a49":"#d5c99f","#28272b");for(int slot=1;slot<=3;++slot)rect(tx+slot*tw/4,ty+std::max(4,h/6),std::max(2,static_cast<int>(3*z)),std::max(5,static_cast<int>(7*z)),"#383239");rect(x+w/2-3,y+h-9,6,9,"#493b38","#28272b");if(b.kind==BuildingKind::Watchtower){line(x+w/2,y-6,x+w/2,y-18,"#463d38");rect(x+w/2,y-17,w/4,std::max(3,static_cast<int>(5*z)),"#d0c58b","#40383a");}}
      else if(b.kind==BuildingKind::Windmill&&b.buildProgress>=1){const int cx=x+w/2,cy=y+roofH/2,bladeRadius=std::max(8,w/3);const double phase=game.elapsed()*2.617993878;for(int blade=0;blade<4;++blade){const double angle=phase+blade*1.57079632679,dx=std::cos(angle),dy=std::sin(angle);const int tx=cx+static_cast<int>(dx*bladeRadius),ty=cy+static_cast<int>(dy*bladeRadius);line(cx,cy,tx,ty,"#493b3c");line(cx,cy,tx,ty,"#ede1bd");const int sx=cx+static_cast<int>(dx*bladeRadius*.52),sy=cy+static_cast<int>(dy*bladeRadius*.52),px=static_cast<int>(-dy*bladeRadius*.24),py=static_cast<int>(dx*bladeRadius*.24);line(sx,sy,sx+px,sy+py,"#8c714b");line(sx+2,sy+2,sx+px+2,sy+py+2,"#f0ddad");}circle(cx,cy,std::max(2,static_cast<int>(2*z)),"#6b5545","#332d32");}
      else if(b.kind==BuildingKind::Keep||b.kind==BuildingKind::Stronghold){const char*flag=hostile?"#d86b6a":"#f0d476";const char*stone=hostile?"#594352":"#9c8870";for(int side=0;side<2;++side){const int tw=std::max(8,w/5),th=static_cast<int>(h*(side==0?.53:.67)),tx=x+(side==0?w/12:w-w/12-tw),ty=y+h-th;rect(tx,ty,tw,th,stone,"#29282d");for(int cell=1;cell<4;++cell)rect(tx+cell*tw/4,ty+3*static_cast<int>(z),std::max(2,static_cast<int>(3*z)),std::max(2,static_cast<int>(3*z)),flag,"#332c2d");RRPoint cap[]={{static_cast<short>(tx-2),static_cast<short>(ty+4)},{static_cast<short>(tx+tw/2),static_cast<short>(ty-static_cast<int>(h*.16))},{static_cast<short>(tx+tw+2),static_cast<short>(ty+4)}};polygon(cap,3,hostile?"#8c5261":"#d2af62","#28272b");rect(tx+tw/2-2,ty+th/3,4,std::max(6,th/5),"#3b3338","#2c292e");}line(x+w/2,y-2,x+w/2,y-h/4,hostile?"#342938":"#453c35");rect(x+w/2,y-h/4,w/5,std::max(3,h/10),flag,"#332c2d");if(b.tier>=2&&!hostile){line(x+w/2,y-h/4,x+w/2,y-h/3,"#f1d17d");circle(x+w/2,y-h/3,3,"#f2d17a","#49373a");}}
      else if(b.kind==BuildingKind::Cottage){bool customCottage=false;
#ifdef RR_HAS_SDL
        if(b.buildProgress>=1){const auto art=artImages.find("cottage");if(art!=artImages.end()){const int cw=static_cast<int>(std::round(art->second.width*z)),ch=static_cast<int>(std::round(art->second.height*z));customCottage=drawArt("cottage",x+w/2-cw/2,y+h-ch,cw,ch);}}
#endif
        if(!customCottage)rect(x+w/2-3,y+h/2,6,std::max(4,h/4),"#493b38","#28272b");
        const int chimneyX=x+3*w/4,chimneyY=y+roofH/2;if(b.buildProgress>=1){rect(chimneyX-3,chimneyY-7,6,10,"#795247","#382f34");for(int puff=0;puff<3;++puff){const double age=std::fmod(game.elapsed()*.37+puff/3.0+std::fmod(b.x,100.0)*.02,1.0);const int px=chimneyX+static_cast<int>(age*21*z),py=chimneyY-static_cast<int>((8+age*28)*z),size=std::max(2,static_cast<int>((3+age*2)*z));rect(px,py,size*2,size,"#aaa9a3");rect(px+size,py-size,size,size,"#c0bdb2");}}}
      else if(b.kind==BuildingKind::Blacksmith){rect(x+w/2-3,y+h/2,6,std::max(4,h/4),"#493b38","#28272b");const int forgeX=x+w/4,forgeY=y+h/2;rect(forgeX-5,forgeY-9,10,12,"#49383b","#28272b");rect(forgeX-3,forgeY-5,6,5,(static_cast<int>(game.elapsed()*6)&1)?"#f09a56":"#d66b47");}
      else if(b.kind==BuildingKind::LumberCamp){rect(x+w/2-3,y+h/2,6,std::max(4,h/4),"#493b38","#28272b");for(int row=0;row<3;++row){const int lx=x+w/2+2,ly=y+h/2+row*4;rect(lx,ly,w/3,3,"#76533b","#342d32");line(lx+2,ly+1,lx+w/3-2,ly+1,"#b18557");}}
      else if(b.kind==BuildingKind::Barracks){bool drew=false;
#ifdef RR_HAS_SDL
      if(b.buildProgress>=1)drew=drawBuildingSprite("barracks",x,footY,w);
#endif
      if(!drew){rect(x+w/2-4,y+h/2,8,std::max(5,h/3),"#493b38","#28272b");const int bx=x+w*2/3,by=y+roofH/2;line(bx,by,bx,by-std::max(10,static_cast<int>(h/3)),"#493b38");rect(bx,by-std::max(10,static_cast<int>(h/3)),std::max(6,w/5),std::max(5,h/8),"#688b68","#28272b");}}
      else if(b.kind==BuildingKind::ArcheryRange){rect(x+w/2-4,y+h/2,8,std::max(5,h/3),"#493b38","#28272b");const int bx=x+w*2/3,by=y+roofH/2;line(bx,by,bx,by-std::max(10,static_cast<int>(h/3)),"#493b38");rect(bx,by-std::max(10,static_cast<int>(h/3)),std::max(6,w/5),std::max(5,h/8),"#4a8890","#28272b");const int tx=x+w-7,ty=y+h/2;circle(tx,ty,std::max(5,static_cast<int>(7*z)),"#a24f4e","#322c32");circle(tx,ty,std::max(2,static_cast<int>(4*z)),"#e4c58a","#322c32");circle(tx,ty,std::max(1,static_cast<int>(2*z)),"#a24f4e","#322c32");}
      else if(b.kind==BuildingKind::SunSanctum){bool drew=false;
#ifdef RR_HAS_SDL
      if(b.buildProgress>=1)drew=drawBuildingSprite("sunsanctum",x,footY,w);
#endif
      if(!drew){rect(x+w/2-4,y+h/2,8,std::max(5,h/3),"#554b4b","#28272b");const int cx=x+w/2,cy=y+roofH/2;RRPoint gem[]={{static_cast<short>(cx),static_cast<short>(cy-std::max(7,static_cast<int>(9*z)))},{static_cast<short>(cx+std::max(6,static_cast<int>(8*z))),static_cast<short>(cy)},{static_cast<short>(cx),static_cast<short>(cy+std::max(7,static_cast<int>(9*z)))},{static_cast<short>(cx-std::max(6,static_cast<int>(8*z))),static_cast<short>(cy)}};polygon(gem,4,"#4b8d87","#273d43");line(cx,cy-std::max(5,static_cast<int>(6*z)),cx,cy+std::max(5,static_cast<int>(6*z)),"#d9d39a");line(cx-std::max(5,static_cast<int>(6*z)),cy,cx+std::max(5,static_cast<int>(6*z)),cy,"#d9d39a");}}
      else if(b.kind!=BuildingKind::StoneWall){rect(x+w/2-3,y+h/2,6,std::max(4,h/4),"#493b38","#28272b");}
      if(wall){bool drew=false;
#ifdef RR_HAS_SDL
      drew=drawBuildingSprite("wooden_wall",x,footY,w);
#endif
      if(!drew)for(int crenel=0;crenel<3;++crenel)rect(x+5+crenel*(w-14)/2,y-4,std::max(4,w/5),5,"#92938d","#28272b");}
      if(b.buildProgress<1){const int bw=static_cast<int>(60*z),bh=std::max(3,static_cast<int>(7*z)),bx=x+w/2-bw/2,by=y-12*static_cast<int>(z);rect(bx,by,bw,bh,"#362d31");rect(bx,by,static_cast<int>(bw*b.buildProgress),bh,"#e2c66d");}
      else if(b.hp<b.maxHp||hostile){const int bw=static_cast<int>(std::clamp(w,34*static_cast<int>(z),64*static_cast<int>(z))),bh=std::max(3,static_cast<int>(7*z)),bx=x+w/2-bw/2,by=y-10*static_cast<int>(z);rect(bx,by,bw,bh,"#362d31");rect(bx,by,static_cast<int>(bw*b.hp/b.maxHp),bh,hostile?"#cc6b68":"#8fbd6a");}
      if(!b.queue.empty()){const int bw=static_cast<int>(52*z),bh=std::max(3,static_cast<int>(5*z)),bx=x+w/2-bw/2,by=y+h-4*static_cast<int>(z);rect(bx,by,bw,bh,"#332d32");const double progress=std::clamp(1.0-b.queue.front().remaining/trainingTime(b.queue.front().kind),0.0,1.0);rect(bx,by,static_cast<int>(bw*progress),bh,"#e1ba68");}
    }}
  void drawUnit(const Unit&u){const double z=viewZoom();const double scale=u.kind==UnitKind::ElderDragon?1.65:u.kind==UnitKind::DreadWarlord?1.25:u.kind==UnitKind::Bear?1.15:u.kind==UnitKind::Fox?0.8:1.0;const int x=worldX(u.x),y=surfaceY(u.x,u.y),cell=std::max(2,static_cast<int>(std::round(3*z*scale)));if(u.selected)cEllipse(x,y+static_cast<int>(2*z),std::max(2,static_cast<int>(16*z*scale)),std::max(2,static_cast<int>(9*z*scale)),argb("#b8cc73"),false,std::max(1,static_cast<int>(z)));if(!drawUnitSprite(u,x,y,z))drawPixelUnit(u,x,y,cell);if(u.kind==UnitKind::WanderingMerchant){const int cw=static_cast<int>(12*z),ch=static_cast<int>(8*z);rect(x+static_cast<int>(8*z),y-ch,cw,ch,"#d9ad45","#29272d");rect(x+static_cast<int>(10*z),y-ch-static_cast<int>(3*z),cw-static_cast<int>(4*z),static_cast<int>(3*z),"#a54a42","#29272d");}if(u.kind==UnitKind::Villager&&u.carry>0){const char*bundle=u.carryKind==NodeKind::Tree?"#9b6943":u.carryKind==NodeKind::Gold?"#e6bf65":u.carryKind==NodeKind::Berry?"#bc635c":"#a7aaa5";const int bw=static_cast<int>(12*z),bh=static_cast<int>(9*z),bx=x-bw/2,by=y-10*cell+static_cast<int>(2*z);rect(bx,by,bw,bh,"#29272d");rect(bx+static_cast<int>(2*z),by+static_cast<int>(2*z),bw-static_cast<int>(4*z),bh-static_cast<int>(4*z),bundle);}if(u.hp<u.maxHp||u.selected||u.kind==UnitKind::DreadWarlord||u.kind==UnitKind::ElderDragon||u.kind==UnitKind::WanderingMerchant){const bool isBoss=u.kind==UnitKind::DreadWarlord||u.kind==UnitKind::ElderDragon;const int bw=static_cast<int>((u.kind==UnitKind::ElderDragon?56:u.kind==UnitKind::DreadWarlord?44:28)*z),bh=std::max(3,static_cast<int>(5*z)),bx=x-bw/2,by=y-10*cell-bh-3;rect(bx,by,bw,bh,"#30282d");const char*hpCol=u.faction==Faction::Merchant?"#efc35a":u.faction==Faction::Wildlife?"#d99552":u.faction==Faction::Rival?"#5098cc":(u.faction==Faction::Enemy||isBoss)?"#c45f57":"#92bd75";rect(bx,by,static_cast<int>(bw*u.hp/u.maxHp),bh,hpCol);}}
  // ---------------------------------------------------------------------
  // Floating HUD panels, mirroring the browser prototype: stockpile bar,
  // objectives, raid watch, minimap, inspector and a tabbed command dock.
  // ---------------------------------------------------------------------
  // Zoom presets and placement helpers retained from the compact footer HUD.
  // Zoom keeps the world point under the cursor fixed and always moves through
  // whole magnification steps. The camera is stored in world pixels; the screen
  // cascade is world -> canvas (integer zoom) -> window (nearest-neighbour).
  void zoomStep(int step){const double cx=camX+canvasW/(2*viewZoom()),cy=camY+canvasH/(2*viewZoom());zoom=std::clamp(std::round(zoom)+step,1.0,6.0);camX=cx-canvasW/(2*viewZoom());camY=cy-canvasH/(2*viewZoom());clampCamera();}
  void zoomAt(int x,int y,double factor){const double oldZoom=viewZoom(),bs=blitScale(),cx=(x-viewportOffsetX())/bs,cy=(y-viewportOffsetY())/bs,wx=camX+cx/oldZoom,wy=camY+cy/oldZoom;const int step=factor>1?1:-1;zoom=std::clamp(std::round(zoom)+step,1.0,6.0);camX=wx-cx/viewZoom();camY=wy-cy/viewZoom();clampCamera();}
  void togglePlacement(BuildingKind kind){if(!game.isBuildingUnlocked(kind)){techMenu=true;placing=flareMode=attackMode=moveMode=rallyMode=false;uiAudio().playClick();return;}placement=kind;placing=true;flareMode=attackMode=moveMode=rallyMode=false;uiAudio().playClick();}
  void useTech(int n){if(n<0||n>=9)return;if(game.research(TechList[n])){techMenu=false;uiAudio().playBuildComplete();}}
  void panel(int x,int y,int w,int h,const char*fill="#242732"){rect(x,y,w,h,fill,"#5c5557");line(x+1,y+1,x+w-2,y+1,"#5c5557");rect(x+2,y+h-2,w-4,1,"#181c25");}
  void bevel(int x,int y,int w,int h,const char*fill,const char*outline="#4c4c55"){rect(x,y,w,h,fill,outline);}
  void frameRect(int x,int y,int w,int h,const char*outline,int thickness=2){const std::uint32_t o=argb(outline);for(int i=0;i<thickness;++i){const int bx=tx(x+i),by=ty(y+i),bw=tw(std::max(0,w-2*i)),bh=tw(std::max(0,h-2*i));cFill(bx,by,bw,1,o);cFill(bx,by+bh-1,bw,1,o);cFill(bx,by,1,bh,o);cFill(bx+bw-1,by,1,bh,o);}}
  void pixelText(int x,int y,const std::string&s,const char*shade,bool shadow=true){if(shadow)text(x+1,y+1,s,"#151923");text(x,y,s,shade);}
  int textWidth(const std::string&s)const{return measureText(s)*u;}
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
    rect(0,0,uiW,HEADER,"#232732");rect(0,0,uiW,30,"#1d212b");rect(0,HEADER-6,uiW,4,"#171a22");rect(0,HEADER-2,uiW,1,"#8d7755");
    for(int x=0;x<uiW;x+=64)line(x,HEADER-8,x+32,HEADER-8,"#2b303b");
    iconSun(34,36,3);pixelText(56,26,"RADIANT REALMS","#f4e8cb");text(57,44,"ARC LANDS  /  VERDANT FRONTIER","#a89d84");
    const auto&r=game.resources();
    struct Entry{int value;const char*label;const char*shade;int icon;};
    const Entry entries[4]={{r.wood,"WOOD","#d7c194",0},{r.stone,"STONE","#c1c7c3",1},{r.food,"FOOD","#b9d17b",2},{r.gold,"GOLD","#efc35a",3}};
    int rx=330;for(const auto&e:entries){rect(rx-8,10,92,52,"#1a1e27","#3c3a44");
      {const char*resKey=e.icon==0?"res_0":e.icon==1?"res_1":e.icon==2?"res_2":"res_3";const int rs=22,offX=e.icon==3?6:2;const auto rit=artImages.find(resKey);if(rit!=artImages.end())drawArt(resKey,rx+offX,24,rs,rs);else if(e.icon==0)iconWood(rx+2,28,2);else if(e.icon==1)iconStone(rx+2,28,2);else if(e.icon==2)iconFood(rx+2,28,2);else iconCoin(rx+2,28,2);}
      text(rx+18,24,e.label,"#8f8a92");pixelText(rx+18,40,std::to_string(e.value),e.shade);rx+=100;}
    rect(rx-8,10,110,52,"#1a1e27","#3c3a44");iconPeople(rx+8,28,1);text(rx+24,24,"POPULATION","#8f8a92");
    pixelText(rx+24,40,std::to_string(game.population())+" / "+std::to_string(game.populationCap()),"#f4e8cb");
    const int sec=static_cast<int>(game.elapsed());const bool rain=game.weather()==Weather::Rain,snow=game.weather()==Weather::Snow;
    const int cx=uiW-330;
    if(rain)iconRain(cx+8,40,1);else if(snow)iconSnow(cx+8,40,1);else iconSun(cx+8,38,2);
    text(cx+24,24,std::string(game.winter()?"WINTER":"SUMMER")+(rain?" / RAIN":snow?" / SNOW":" / CLEAR"),"#d5d0bd");
    text(cx+24,42,"DAY "+std::to_string(1+sec/120)+"   "+std::to_string(sec/60)+":"+(sec%60<10?"0":"")+std::to_string(sec%60),"#a8a69c");
    const int bw[5]={44,30,34,34,26};const int bx=uiW-12-196;int bxv=bx;
    bevel(bxv,10,bw[0],22,"#2f3542");text(bxv+7,25,game.paused()?"PLAY":"HOLD","#d7d1c3");
    bevel(bxv+48,10,bw[1],22,"#2f3542");text(bxv+56,25,"x"+std::to_string(game.speed()),"#d7d1c3");
    bevel(bxv+82,10,bw[2],22,"#2f3542");text(bxv+88,25,"HORN","#d7d1c3");
    bevel(bxv+120,10,bw[3],22,audioMuted()?"#4a3238":"#2f3542");text(bxv+126,25,audioMuted()?"SFX0":"SFX1",audioMuted()?"#8d6a6d":"#d7d1c3");
    bevel(bxv+158,10,bw[4],22,"#2f3542");text(bxv+167,25,"?","#d7d1c3");
  }

  void drawObjectives(){
    const int x=24,y=HEADER+16,w=244;
    panel(x,y,w,136);
    text(x+14,y+18,"THE VERDANT FRONTIER","#e8bf79");
    pixelText(x+14,y+34,std::string("ARC LANDS"),"#f4e8cb");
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
    const int w=200,x=uiW-w-24,y=HEADER+16;
    panel(x,y,w,62);
    rect(x+10,y+14,34,34,"#40323b","#76564f");iconSwords(x+27,y+31,1);
    text(x+52,y+18,"NEXT RAID","#b8a59a");
    pixelText(x+52,y+31,clockString(game.waveTimer()),game.waveTimer()<16?"#e36f63":"#e3a087");
    text(x+w-14-6*static_cast<int>(("WAVE "+std::to_string(game.wave()+1)).size()),y+18,"WAVE "+std::to_string(game.wave()+1),"#ad9b98");
    const double interval=105.0;
    rect(x+10,y+52,w-20,3,"#352e39");rect(x+10,y+52,static_cast<int>((w-20)*std::clamp(game.waveTimer()/interval,0.0,1.0)),3,"#a5695d");
    text(x+10,y+50,"","#ad9b98");
  }



  void drawSelectionHighlights(){
    const Building*b=selectedBuilding();
    if(!b)return;
    const int x=worldX(b->x),y=surfaceY(b->x,b->y,-b->height*TileSize*.5)-26;
    const std::string label=name(b->kind);rect(x-textWidth(label)/2-4,y-11,textWidth(label)+8,13,"#1b202c","#8d7755");text(x-textWidth(label)/2,y,label,"#f0d48a");
  }

  void drawInspector(){
    const int w=288,x=24,y=uiH-278;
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
    const std::string detail=b?(b->faction==Faction::Enemy?"Dread Horde":b->kind==BuildingKind::Keep?"Town center / Tier "+std::string(b->tier==1?"I":"II"):b->buildProgress<1?"Under construction":game.canRepair(b->id)?"Damaged":"Economy"):unit?(unit->kind==UnitKind::Villager?(unit->fleeing()?std::string("Worker / sheltering"):unit->order==UnitOrder::Build&&game.canRepair(unit->targetId)?std::string("Worker / repairing"):std::string("Worker / ")+workerRoleName(unit->role)):unit->kind==UnitKind::Warden?"Radiant champion":"Royal army"):node?"Resource deposit":"No unit selected";
    text(x+68,y+22,detail,"#c8a978");pixelText(x+68,y+38,title,"#f4e8cb",false);
    if(b||unit||node){
      const double hp=b?b->hp:unit?unit->hp:node?node->amount:0, maxHp=b?b->maxHp:unit?unit->maxHp:node?std::max(1,node->amount):1;
      rect(x+68,y+52,150,6,"#161a22","#3a3c46");const double ratio=std::clamp((b&&b->buildProgress<1)?b->buildProgress:hp/std::max(1.0,maxHp),0.0,1.0);
      rect(x+69,y+53,static_cast<int>(148*ratio),4,(b&&b->faction==Faction::Enemy)||(unit&&unit->faction==Faction::Enemy)?"#c45f57":"#92bd75");
      text(x+68,y+72,(b&&b->buildProgress<1)?(std::to_string(static_cast<int>(b->buildProgress*100))+"%"):(std::to_string(static_cast<int>(std::ceil(hp)))+" / "+std::to_string(static_cast<int>(maxHp))),"#9ba0a8");
      if(b&&!b->queue.empty()){const double progress=std::clamp(1.0-b->queue.front().remaining/trainingTime(b->queue.front().kind),0.0,1.0);rect(x+10,y+76,w-20,4,"#161a22","#3a3c46");rect(x+11,y+77,static_cast<int>((w-22)*progress),2,"#7dd0d8");text(x+10,y+90,name(b->queue.front().kind)+" in training"+(b->queue.size()>1?" +"+std::to_string(b->queue.size()-1):""),"#9ba0a8");}
      const std::string hint=b?(b->faction==Faction::Enemy?"Order your army to attack.":b->buildProgress<1?"A villager will build this.":(b->kind==BuildingKind::Keep&&b->tier<2?"U - raise to Citadel II":game.canRepair(b->id)?"Send villagers to repair it.":"V R K E M P - queue units")):unit?(unit->kind==UnitKind::Villager?"F1-F5 - worker role":"Right-click - order"):"Order a villager here.";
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
    const int x=24,y=HEADER+186,w=232;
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
    const int w=std::min(uiW-2*24,980),x=(uiW-w)/2,h=118,y=uiH-h-12;
    panel(x,y,w,h);
    const char*tabs[3]={"BUILD","ARMY","RESEARCH"};
    for(int i=0;i<3;++i){const int bx=x+10+i*84;const bool hot=hudHover(bx,y+6,78,20);bevel(bx,y+6,78,20,dockTab==i?"#3f4b38":hot?"#353b45":"#292d38",dockTab==i?"#d0df8e":hot?"#c8a978":"#4c4c55");text(bx+10,y+20,tabs[i],dockTab==i||hot?"#f4e8cb":"#b9b5aa");}
    const std::string hint=dockTab==1?std::to_string(game.selectedCount())+" IN COMPANY":"POP "+std::to_string(game.population())+" / "+std::to_string(game.populationCap())+"   KILLS "+std::to_string(game.kills());
    text(x+w-92-textWidth(hint),y+20,hint,"#8f9499");
    if(dockTab==0){
      static const char*labels[8]={"Cottage","Lumber Camp","Quarry","Windmill","Barracks","Archery","Tower","Smith"};
      static const char*notes[8]={"Housing","Wood","Stone","Food","Spears","Archers","Vision","Steel"};
      const int slotW=(w-24-70)/8;
      for(int i=0;i<8;++i){const int bx=x+12+i*slotW,by=y+32;const BuildingKind kind=BuildKeys[i];const bool available=game.isBuildingUnlocked(kind);const bool active=placing&&placement==kind;
        const bool hot=hudHover(bx,by,slotW-4,44);rect(bx,by,slotW-4,44,active?"#3f4b38":hot&&available?"#353b45":available?"#292d38":"#24272f",active?"#d0df8e":hot&&available?"#c8a978":available?"#786749":"#46434a");
        text(bx+4,by+12,std::string(1,static_cast<char>('1'+i))+"  "+labels[i],available?"#e0d4bb":"#77767a");
        costBadge(bx+4,by+30,buildingCost(kind),game.resources());
        text(bx+slotW-46,by+30,notes[i],available?"#7f7d86":"#4f4e55");
        if(!available)iconLock(bx+slotW-18,by+8,1);}
      const int lcX=x+w-78,lcY=y+6;const bool lcReady=game.isBuildingUnlocked(BuildingKind::LumberCamp);const bool lcActive=placing&&placement==BuildingKind::LumberCamp;
      const bool lcHot=hudHover(lcX,lcY,66,100);rect(lcX,lcY,66,100,lcActive?"#3f4b38":lcHot?"#353b45":"#262b35",lcActive?"#d0df8e":lcHot?"#e0c58b":!game.builtLumberCamp()?"#c8a978":"#786749");
      iconWood(lcX+22,lcY+22,1);text(lcX+8,lcY+44,"LUMBER",lcReady?"#e0d4bb":"#77767a");costBadge(lcX+8,lcY+58,buildingCost(BuildingKind::LumberCamp),game.resources());
      text(lcX+8,lcY+80,game.builtLumberCamp()?"BUILT":"OBJECTIVE",game.builtLumberCamp()?"#84b57b":"#e8bf79");
      text(x+12,y+h-8,"Place buildings on explored, flat ground; a nearby villager walks over to construct them. Wall spans Stone Wall tiles.","#8f9499");
    } else if(dockTab==1){
      static const char*labels[6]={"Villager","Spearman","Knight","Archer","Mage","Paladin"};
      static const char*hotkeys[6]={"V","R","K","E","M","P"};
      static const char*notes[6]={"Gathers","Front line","Heavy","Ranged","Arcane","Elite"};
      const int slotW=(w-24)/6;
      for(int i=0;i<6;++i){const int bx=x+12+i*slotW,by=y+32;const UnitKind kind=TrainKeys[i];
        const bool hot=hudHover(bx,by,slotW-6,44);rect(bx,by,slotW-6,44,hot?"#353b45":"#292d38",hot?"#c8a978":"#786749");
        text(bx+6,by+12,std::string("[")+hotkeys[i]+"]  "+labels[i],"#e0d4bb");
        text(bx+6,by+30,unitCostText(kind),"#b9b5aa");
        text(bx+slotW-54,by+30,notes[i],"#7f7d86");}
      text(x+12,y+h-8,"Right-click to move, gather or attack. F army, X attack-move, Q Solar Flare, G/B/N stance, Ctrl+M mute.","#8f9499");
    } else {
      const int slotW=(w-24)/9;
      for(int i=0;i<9;++i){const int bx=x+12+i*slotW,by=y+32;const bool done=game.researched(TechList[i]);
        const bool hot=hudHover(bx,by,slotW-4,44);rect(bx,by,slotW-4,44,done?"#2f4030":hot?"#353b45":"#292d38",done?"#849175":hot?"#c8a978":"#786749");
        text(bx+4,by+11,std::string(1,static_cast<char>('1'+i))+" "+std::string(TechNames[i]).substr(0,12),done?"#a8bc8b":"#e0d4bb");
        if(!done)costBadge(bx+4,by+30,techCost(TechList[i]),game.resources());else text(bx+4,by+30,"RESEARCHED","#84b57b");}
      text(x+12,y+h-8,"Research unlocks troop recipes and advanced structures. Click a card or press its number. T opens the codex.","#8f9499");
    }
  }
  void drawModeHint(){
    std::string mode;if(finishing)mode="";else if(placing)mode="PLACE "+name(placement)+"  -  left-click a free site";else if(flareMode)mode="SOLAR FLARE  -  left-click to cast";else if(rallyMode)mode="RALLY POINT  -  right-click explored ground";else if(attackMode)mode="ATTACK ORDER  -  choose a destination";else if(moveMode)mode="MOVE ORDER  -  choose a destination";
    int y=HEADER+8;
    if(!mode.empty()){const int w=textWidth(mode)+30;rect(uiW/2-w/2,y,w,22,"#24262f","#79664c");text(uiW/2-w/2+12,y+15,mode,"#ecd18f");y+=28;}
    if(!game.banner().empty()){const std::string&b=game.banner();const int w=textWidth(b)+26;rect(uiW/2-w/2,y,w,22,"#24262f","#79664c");text(uiW/2-w/2+12,y+15,b,"#ecd18f");}
  }

  void drawPauseWinOverlays(){
    if(game.paused()&&!game.relicChoicePending()){rect(uiW/2-78,uiH/2-24,156,48,"#252a32","#f0d48a");centeredText(uiW/2,uiH/2+6,"PAUSED","#f0d48a");}
    if(game.won()||game.defeated()){rect(uiW/2-240,uiH/2-70,480,140,"#252a32","#d1aa63");centeredText(uiW/2,uiH/2-30,game.won()?"REALM SECURED":"THE KEEP HAS FALLEN","#f0d48a");
      centeredText(uiW/2,uiH/2,game.won()?"Press Enter to start a new settlement":"Press Enter to restore the settlement","#e4dcc8");
      centeredText(uiW/2,uiH/2+26,std::to_string(game.kills())+" enemies defeated  /  "+clockString(game.elapsed())+" elapsed","#bcb5a7");}
  }

  void drawSectionLabel(int x,int y,const std::string&label){
    text(x,y,label,"#8f9499");const int w=textWidth(label);line(x+w+10,y-3,x+212,y-3,"#3d3c46");
  }
  void drawObjectivesModern(){
    const int x=24,y=HeaderH+16,w=232;
    panel(x,y,w,158);
    text(x+14,y+18,"THE VERDANT FRONTIER","#e8bf79");
    pixelText(x+14,y+34,std::string("ARC LANDS"),"#f4e8cb");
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
    text(x+14,y+144,"ARC LANDS     WAVE "+std::to_string(game.wave()+1),"#6f7079");
  }

  std::vector<std::uint32_t> minimapCache; std::uint32_t minimapSignature{};
  void drawMinimapTerrain(int px,int py,int mapW,int mapH){
    const std::uint32_t signature=static_cast<std::uint32_t>(game.elapsed()*4)|(game.winter()?0x40000000u:0u)|(0x80000000u);
    if(minimapCache.size()!=static_cast<size_t>(mapW)*mapH||minimapSignature!=signature||minimapCache.empty()){
      minimapCache.assign(static_cast<size_t>(mapW)*mapH,0xff141821u);
      for(int my=0;my<mapH;++my)for(int mx=0;mx<mapW;++mx){
        const int tx=std::min(game.width()-1,mx*game.width()/mapW),ty=std::min(game.height()-1,my*game.height()/mapH);const auto&t=game.tile(tx,ty);
        std::uint32_t shade=argb("#141821");
        if(t.seen){
          switch(t.terrain){
            case Terrain::Grass:shade=argb("#66844c");break;case Terrain::Meadow:shade=argb("#829b55");break;
            case Terrain::Dirt:shade=argb("#98764d");break;case Terrain::Cobble:shade=argb("#77736c");break;
            case Terrain::Water:shade=game.winter()?argb("#a5c0c5"):argb("#365d71");break;
            case Terrain::Cliff:shade=argb("#71614e");break;case Terrain::Sand:shade=argb("#b69b66");break;
            case Terrain::Corrupted:shade=argb("#4e455d");break;case Terrain::Void:break;
          }
          if (t.elevated() && t.terrain != Terrain::Water)
            shade = argb(t.slope() ? "#b8c56b" : hills::rim(game, tx, ty) ? "#67657e" : "#99aa59");
          if (!t.visible) shade = argb(t.elevated() ? "#4b4a54" : fogTerrainShade(t.terrain));
        }
        minimapCache[static_cast<size_t>(my)*mapW+mx]=shade;
      }
      minimapSignature=signature;
    }
    const int originX=tx(px),originY=ty(py),pixel=tw(1);
    for(int my=0;my<mapH;++my)for(int mx=0;mx<mapW;++mx){
      const std::uint32_t shade=minimapCache[static_cast<size_t>(my)*mapW+mx];
      cFill(originX+mx*pixel,originY+my*pixel,pixel,pixel,shade);
    }
  }
  void drawMinimapPanel(){
    const int mapW=196,mapH=104,px=ViewW-mapW-24,py=HeaderH+118;
    panel(px-8,py-26,mapW+16,mapH+74);
    text(px,py-12,"REALM MAP","#c8a978");
    int explored=0,total=0;for(int ty=0;ty<game.height();++ty)for(int tx=0;tx<game.width();++tx){const auto&t=game.tile(tx,ty);if(t.terrain==Terrain::Void)continue;++total;if(t.seen)++explored;}
    text(px+mapW-34,py-12,std::to_string(total?explored*100/total:0)+"%","#8f9499");
    rect(px-4,py-4,mapW+8,mapH+8,"#141821","#8d7755");
    // The map is painted straight into the pixel canvas: one canvas pixel per
    // sample, so the minimap is as crisp as the world. It refreshes four times a
    // second into a small cached buffer to avoid rescanning the map every frame.
    drawMinimapContents(px,py,mapW,mapH);
    const int buttonY=py+mapH+8;bevel(px,buttonY,60,18,"#292d38");text(px+8,buttonY+12,"HOME","#d7d1c3");bevel(px+66,buttonY,26,18,"#292d38");text(px+75,buttonY+12,"-","#d7d1c3");bevel(px+96,buttonY,26,18,"#292d38");text(px+103,buttonY+12,"+","#d7d1c3");
  }
  void drawMinimapContents(int px,int py,int mapW,int mapH){
    drawMinimapTerrain(px,py,mapW,mapH);
    for(const auto&n:game.nodes())if(n.amount>0&&(n.kind==NodeKind::Stone||n.kind==NodeKind::Gold)&&game.tile(static_cast<int>(n.x/TileSize),static_cast<int>(n.y/TileSize)).seen){const int x=px+static_cast<int>(n.x/(game.width()*TileSize)*mapW),y=py+static_cast<int>(n.y/(game.height()*TileSize)*mapH);rect(x,y,2,2,n.kind==NodeKind::Gold?"#f1c953":"#c1c8c4");}
    for(const auto&b:game.buildings()){if(b.faction!=Faction::Player&&!visible(b))continue;const int x=px+static_cast<int>(b.x/(game.width()*TileSize)*mapW),y=py+static_cast<int>(b.y/(game.height()*TileSize)*mapH),bw=std::max(3,b.width*mapW/game.width()),bh=std::max(3,b.height*mapH/game.height());const char*bc=b.faction==Faction::Player?"#edd192":b.faction==Faction::Rival?"#5098cc":b.faction==Faction::Wildlife?"#c78f54":"#d67b70";rect(x-bw/2,y-bh/2,bw,bh,bc);}
    for(const auto&u:game.units()){if(u.faction!=Faction::Player&&!game.tile(static_cast<int>(u.x/TileSize),static_cast<int>(u.y/TileSize)).visible)continue;const int x=px+static_cast<int>(u.x/(game.width()*TileSize)*mapW),y=py+static_cast<int>(u.y/(game.height()*TileSize)*mapH);const char*uc=u.faction==Faction::Player?"#f2d16f":u.faction==Faction::Merchant?"#efc35a":u.faction==Faction::Wildlife?"#d99552":u.faction==Faction::Rival?"#5098cc":u.faction==Faction::Boss?"#ff8533":"#ff4655";rect(x,y,u.faction==Faction::Boss?3:2,u.faction==Faction::Boss?3:2,uc);}
    const double z=viewZoom();const int rawX=static_cast<int>(camX/(game.width()*TileSize)*mapW),rawY=static_cast<int>(camY/(game.height()*TileSize)*mapH),rawW=std::max(4,static_cast<int>(canvasW/z/(game.width()*TileSize)*mapW)),rawH=std::max(4,static_cast<int>(canvasH/z/(game.height()*TileSize)*mapH)),vx=std::max(0,rawX),vy=std::max(0,rawY),vr=std::min(mapW,rawX+rawW),vb=std::min(mapH,rawY+rawH);
    if(vr>vx&&vb>vy)frameRect(px+vx,py+vy,vr-vx,vb-vy,"#e0cf9a",1);
  }
  void reactToOutcome(){
    if(game.won()&&!victoryShown){victoryShown=true;uiAudio().playVictory();finishing=true;}
    if(game.defeated()&&!defeatShown){defeatShown=true;uiAudio().playAscend();finishing=true;}
    if(!game.won()&&!game.defeated())finishing=false;
  }
  void edgePan(){
    if(dragging||mouseX<=0||mouseY<=0)return;
    const double header=hudTopPixels(),dockTop=hudBottomPixels();
    const int margin=std::max(4,static_cast<int>(6*blitScale()));
    if(mouseY>=header&&mouseY<dockTop){if(mouseX<margin)panDirX-=1;else if(mouseX>ViewW-margin)panDirX+=1;}
    if(mouseX>=0&&mouseX<ViewW&&mouseY>=header&&mouseY<ViewH){if(mouseY<header+margin)panDirY-=1;else if(mouseY>ViewH-margin)panDirY+=1;}
    if(mouseY>header-32*blitScale()&&mouseY<header+margin+2&&mouseX<24*blitScale())panDirY-=0.6;
  }
  // ---------------------------------------------------------------------
  // HUD elements share the same fixed 16:9 canvas as the world. The 1280x720
  // layout scales uniformly into 960x540 before the completed frame is enlarged.
  // ---------------------------------------------------------------------
  void drawHud(){
    u=std::min(static_cast<double>(canvasW)/DesignW,static_cast<double>(canvasH)/DesignH);
    uiW=DesignW;uiH=DesignH;
    uiOffX=(canvasW-static_cast<int>(std::lround(uiW*u)))/2;uiOffY=(canvasH-static_cast<int>(std::lround(uiH*u)))/2;
    HEADER=HeaderH;FOOTER=FooterH;
    uiMode=true;drawHudPanels();uiMode=false;
  }
  void drawHudPanels(){
    drawArcLandsHud();drawModeHint();drawPauseWinOverlays();
    if(techMenu)drawTechMenu();
    if(helpMenu)drawHelp();
    if(merchantMenu&&game.merchantPresent())drawMerchantMenu();
    if(game.relicChoicePending())drawRelicMenu();
  }
  void arcFrame(int x,int y,int w,int h){
    rect(x,y,w,h,"#26385f","#a9b5c3");
    frameRect(x+2,y+2,w-4,h-4,"#101a32",1);
    line(x+4,y+3,x+w-5,y+3,"#627796");
    line(x+4,y+h-4,x+w-5,y+h-4,"#465d83");
  }
  bool hudArt(const std::string&key,int x,int y,int w,int h){return drawArt(key,tx(x),ty(y),tw(w),tw(h));}
  void arcTab(int x,int y,int w,int h,bool active,int index){
    rect(x,y,w,h,active?"#aab8ca":"#344970",active?"#172544":"#152544");
    rect(x+2,y+2,w-4,h-4,active?"#eee7cc":"#26395f");
    const int cx=x+w/2,cy=y+h/2;
    if(index==0){circle(cx,cy,5,"#627b9a","#162440");circle(cx,cy,2,"#aab5c2",nullptr);}
    else if(index==1)iconWheat(cx,cy+3,1);
    else if(index==2)iconSwords(cx,cy,1);
    else if(index==3)iconShield(cx,cy,1);
    else if(index==4)iconSun(cx,cy,1);
  }
  void drawArcLandsHud(){
    const int x=8,top=6,h=48;
    // Two compact upper-left trays: realm/resources, then worker and army tools.
    arcFrame(x,top,302,h);
    for(int i=0;i<3;++i)arcTab(x+8+i*34,top+8,28,30,dockTab==i,i);
    line(x+113,top+7,x+113,top+h-7,"#a9b5c3");
    const auto&r=game.resources();
    struct Res{int value;const char*key;};
    const Res resources[]={{r.wood,"res_0"},{r.stone,"res_1"},{r.food,"res_2"},{r.gold,"res_3"}};
    for(int i=0;i<4;++i){const int bx=x+119+i*44;rect(bx,top+7,42,34,"#1b2b4d","#172440");
      if(!hudArt(resources[i].key,bx+4,top+9,20,20)){if(i==0)iconWood(bx+11,top+20,1);else if(i==1)iconStone(bx+12,top+20,1);else if(i==2)iconFood(bx+12,top+20,1);else iconCoin(bx+12,top+20,1);}
      pixelText(bx+3,top+37,std::to_string(resources[i].value),"#f0e7ce");}
    arcFrame(316,top,292,h);
    arcTab(324,top+8,28,30,false,1);arcTab(358,top+8,28,30,false,2);arcTab(392,top+8,28,30,false,3);
    line(427,top+7,427,top+h-7,"#a9b5c3");
    for(int i=0;i<4;++i){const int bx=435+i*39;rect(bx,top+8,36,30,"#1b2b4d","#172440");
      if(i==0){iconPeople(bx+18,top+22,1);pixelText(bx+8,top+36,std::to_string(game.population()),"#f0e7ce");}
      else if(i==1){iconShield(bx+18,top+22,1);pixelText(bx+12,top+36,std::to_string(game.selectedCount()),"#f0e7ce");}
      else if(i==2){iconSun(bx+18,top+22,1);pixelText(bx+12,top+36,std::to_string(game.kills()),"#f0e7ce");}
      else {pixelText(bx+6,top+26,game.paused()?">":"||","#f0e7ce");pixelText(bx+8,top+37,"SPACE","#c0c9d6");}}
    // Compact top-right level status badge: selected clan, mode, iron/copper, and live event/merchant cues.
    arcFrame(614,top,338,h);
    const auto& cs=clanSpec(game.playerClan());
    const auto& ext=game.extendedResources();
    pixelText(624,top+20,std::string(cs.name)+" ("+gameModeName(game.gameMode())+")",cs.accentHex);
    std::string sub="FE "+std::to_string(ext.iron)+"  CU "+std::to_string(ext.copper);
    if(game.bloodMoonActive())sub="BLOOD MOON  /  "+sub;
    else if(game.blizzardActive())sub="BLIZZARD  /  "+sub;
    else if(game.merchantPresent())sub="[L] MERCHANT  /  "+sub;
    text(624,top+38,sub,game.bloodMoonActive()?"#e36f63":game.merchantPresent()?"#efc35a":"#c0c9d6");

    const int y=uiH-54;
    arcFrame(8,y,310,48);
    arcTab(16,y+8,28,30,false,0);arcTab(50,y+8,28,30,false,4);arcTab(84,y+8,28,30,false,2);
    line(119,y+7,119,y+41,"#a9b5c3");
    text(128,y+17,"HAPPINESS","#d8dfeb");pixelText(204,y+17,"75 / 99","#f0e7ce");
    text(128,y+34,"POPULATION","#d8dfeb");pixelText(204,y+34,std::to_string(game.population())+" / "+std::to_string(game.populationCap()),"#f0e7ce");
    text(269,y+17,"BEDS","#d8dfeb");pixelText(269,y+34,std::to_string(std::max(0,game.populationCap()-game.population())),"#f0e7ce");

    const int dockX=324,dockW=std::min(uiW-dockX-8,518);
    arcFrame(dockX,y,dockW,48);
    for(int i=0;i<3;++i)arcTab(dockX+8+i*34,y+8,28,30,dockTab==i,i+1);
    line(dockX+113,y+7,dockX+113,y+41,"#a9b5c3");
    const int count=6,slotW=std::max(38,(dockW-126)/count);
    for(int i=0;i<count;++i){const int bx=dockX+119+i*slotW;rect(bx,y+8,slotW-4,30,"#21365d","#172440");
      if(dockTab==0){
        if(i==0)hudArt("cottage",bx+5,y+9,24,24);
        else if(i==1)iconWood(bx+17,y+22,1);
        else if(i==2)iconStone(bx+17,y+22,1);
        else if(i==3)iconWheat(bx+17,y+22,1);
        else if(i==4)hudArt("barracks",bx+5,y+9,24,24);
        else iconSwords(bx+17,y+22,1);
        pixelText(bx+slotW-16,y+34,std::to_string(i+1),"#d7dbe0");
      }else if(dockTab==1){iconPeople(bx+slotW/2-2,y+21,1);pixelText(bx+slotW/2-7,y+35,std::string(1,"VRKEMP"[i]),"#f0e7ce");}
      else{iconSun(bx+slotW/2-2,y+21,1);pixelText(bx+slotW/2-7,y+35,std::to_string(i+1),"#f0e7ce");}
    }
    // Small fast controls live at the far edge and remain visible without covering the map.
  }
  bool compactHudClick(int x,int y,unsigned state){
    const int cx=static_cast<int>(std::lround((x-uiOffX)/std::max(.001,u)));
    const int cy=static_cast<int>(std::lround((y-uiOffY)/std::max(.001,u)));
    if(cy>=6&&cy<54){
      if(cx>=16&&cx<110){dockTab=std::clamp((cx-16)/34,0,2);uiAudio().playClick();return true;}
      if(cx>=324&&cx<426){dockTab=std::clamp((cx-324)/34,0,2);uiAudio().playClick();return true;}
      if(cx>=552&&cx<590){game.togglePause();return true;}
      if(cx>=614&&cx<952&&game.merchantPresent()){merchantMenu=!merchantMenu;techMenu=helpMenu=false;return true;}
      if(cx>=0&&cx<608)return true;
      return false;
    }
    const int bottom=uiH-54;
    if(cy>=bottom&&cy<uiH){
      if(cx>=16&&cx<44){centerOnKeep();return true;}
      if(cx>=50&&cx<78){techMenu=true;return true;}

      const int dockX=324,dockW=std::min(uiW-dockX-8,518);
      if(cx>=dockX&&cx<dockX+113){if(cx>=dockX+8&&cx<dockX+110)dockTab=std::clamp((cx-dockX-8)/34,0,2);return true;}
      if(cx>=dockX+119&&cx<dockX+dockW){
        const int slotW=std::max(38,(dockW-126)/6),i=(cx-dockX-119)/slotW;
        if(i<0||i>=6)return true;
        if(dockTab==0)togglePlacement(BuildKeys[i]);
        else if(dockTab==1){placing=flareMode=attackMode=moveMode=rallyMode=false;game.recruit(TrainKeys[i]);}
        else useTech(i);
        (void)state;return true;
      }
      return cx>=8&&cx<318;
    }
    return false;
  }
  // The editor uses the same canvas, atlas, type and beveled trays as the game.
  void editorFrame(SDL_Rect box) { arcFrame(box.x, box.y, box.w, box.h); }

  void editorIcon(const Brush& brush, int x, int y) {
    auto sprite = [&](const char* key) {
      const auto art = artImages.find(key);
      if (art == artImages.end()) return;
      const auto& image = art->second;
      const double scale = std::min(35.0 / image.width, 27.0 / image.height);
      const int w = int(image.width * scale), h = int(image.height * scale);
      drawArt(key, x - w / 2, y - h / 2, w, h);
    };
    if (const auto* terrain = std::get_if<Terrain>(&brush)) {
      rect(x - 18, y - 12, 36, 24, "#3f6377", "#101a32");
      if (*terrain == Terrain::Water) {
        for (int i = 0; i < 4; ++i) rect(x - 13 + (i * 13) % 19, y - 8 + i * 5, 9, 2, "#6f9cac");
      } else drawArt(groundFill(*terrain, 2, 0), x - 17, y - 11, 34, 22);
      return;
    }
    if (const auto* tool = std::get_if<Tool>(&brush)) {
      if (*tool == Tool::Lower) {
        rect(x - 16, y + 9, 32, 4, "#92c969");
        line(x, y - 11, x, y + 5, "#e7c978", 3);
        for (int d : {-1, 1}) line(x, y + 5, x + d * 7, y - 2, "#e7c978", 3);
      } else {
        const bool slope = *tool == Tool::Slope;
        drawArt("meadow_0", x - 17, y - 12, 34, 24);
        drawArt(slope ? "hill_rim_7" : "hill_rim_15", x - 17, y - 12, 34, 16);
        if (slope) {
          drawArt("hill_face_3", x - 17, y + 4, 11, 8);
          drawArt("hill_face_3", x + 6, y + 4, 11, 8);
        } else drawArt("hill_face_3", x - 17, y + 4, 34, 8);
      }
      return;
    }
    const auto& prop = std::get<PropKind>(brush);
    if (const auto* deco = std::get_if<DecorationKind>(&prop)) sprite(decorationKey(*deco));
    if (const auto* deposit = std::get_if<Deposit>(&prop)) {
      if (*deposit == Deposit::Berries) iconFood(x, y, 2);
      else if (*deposit == Deposit::Oak) sprite("oak_tree");
      else if (*deposit == Deposit::Fir) sprite("fir_tree");
      else {
        sprite("stone_big");
        if (*deposit == Deposit::Gold) iconCoin(x + 8, y + 5, 2);
      }
    }
    if (const auto* u = std::get_if<UnitKind>(&prop)) {
      Unit unit;
      unit.kind = *u;
      unit.faction = defaultUnitFaction(*u);
      if (!drawUnitSprite(unit, x, y + 8, 1)) drawPixelUnit(unit, x, y + 10, 2);
    }
    if (const auto* b = std::get_if<BuildingKind>(&prop)) {
      using B = BuildingKind;
      switch (*b) {
        case B::Cottage: sprite("cottage"); break;
        case B::Barracks: case B::EnemyHut: sprite("barracks"); break;
        case B::SunSanctum: sprite("sunsanctum"); break;
        case B::StoneWall: sprite("wooden_wall"); break;
        case B::LumberCamp: iconWood(x - 5, y + 4, 2); break;
        case B::Quarry: iconStone(x, y, 3); break;
        case B::Windmill: iconWheat(x, y + 6, 2); break;
        case B::ArcheryRange: iconSwords(x, y, 2); break;
        case B::Blacksmith: iconShield(x, y, 2); break;
        default: {
          const bool tower = *b == B::Watchtower || *b == B::EnemyTower;
          const char* flag = *b == B::WildDen ? "#c78f54" : isHostileBuildingKind(*b) ? "#d96c73" : "#ffce62";
          const int w = tower ? 6 : 13;
          rect(x - w, y - 4, 2 * w, 16, "#a08d77", "#191b2b");
          for (int i = -w; i < w; i += 6) rect(x + i, y - 7, 4, 5, "#baafa0", "#191b2b");
          rect(x - 2, y + 4, 5, 8, "#191b2b");
          rect(x, y - 13, 1, 10, "#191b2b");
          rect(x + 1, y - 13, 8, 5, flag);
        }
      }
    }
  }

  void editorButton(const EditorButton& button) {
    auto [x, y, w, h] = button.box;
    const bool hover = button.enabled && EditorUI::hit(button.box, uiMouseX(), uiMouseY());
    const bool selected = button.active;
    const bool swatch = button.action == EditorAction::Pick;
    const char* edge = selected ? "#ffce60" : hover ? "#eac97c" : "#101a32";
    const char* fill = selected ? "#eee7cc" : hover ? "#435c86" : "#1b2b4d";
    rect(x, y, w, h, fill, edge);
    if (selected || hover) frameRect(x + 1, y + 1, w - 2, h - 2, edge, 1);
    if (swatch) {
      editorIcon(editor->swatch(button.index).brush, x + w / 2, y + 17);
      text(x + 5, y + 12, std::to_string(button.index + 1), selected ? "#886333" : "#aab8ca");
    }
    const char* ink = !button.enabled ? "#7586a2" : selected ? "#172544" : hover ? "#ffe095" : "#e2e6eb";
    cText(x + (w - measureText(button.text)) / 2, swatch ? y + h - 6 : y + (h + 7) / 2,
          button.text, argb(ink), !selected && button.enabled);
  }

  std::pair<int, int> editorTile() const {
    const double z = viewZoom();
    const int x = int(std::floor((std::round(camX * z) + uiMouseX()) / (TileSize * z)));
    const double py = (std::round(camY * z) + uiMouseY()) / z;
    const int y = int(std::floor(py / TileSize));
    // Pick against the initial surface throughout a stroke. Lowering a tile
    // must not also lower the tile newly uncovered behind it.
    const auto& map = editor->document.strokeBase();
    const int lift = hills::edgeLift(map.cell(x, y + 1), map.cell(x, y));
    return {x, py >= (y + 1) * TileSize - lift ? y + 1 : y};
  }

  void drawBrush(const Brush& brush, const Target& target, int tx, int ty) {
    const int r = editor->brushRadius();
    const bool remove = brush == Brush{Tool::Erase} || brush == Brush{Tool::Lower};
    const TileRect a = r ? TileRect{tx - r, ty - r, 2 * r + 1, 2 * r + 1} : target.area;
    const int x = worldX(a.x * TileSize), w = worldX((a.x + a.w) * TileSize) - x;
    const int y = worldY(hills::span(game, tx, a.y).top);
    const int h = worldY(hills::span(game, tx, a.y + a.h - 1).bottom) - y;
    const bool good = target.valid() && !remove;
    if (r) {
      for (int j = ty - r; j <= ty + r; ++j) for (int i = tx - r; i <= tx + r; ++i) {
        const bool valid = editor->document.level().preview(brush, i, j).valid();
        const auto row = hills::span(game, i, j);
        const int sx = worldX(i * TileSize), sy = worldY(row.top);
        cBlend(sx, sy, worldX((i + 1) * TileSize) - sx, worldY(row.bottom) - sy,
               valid ? 0xffffed91 : 0xffff5266, 82);
      }
    } else cBlend(x, y, w, h, good ? 0xffffed91 : 0xffff5266, 78);
    if (good && std::holds_alternative<PropKind>(brush) && w >= 24) editorIcon(brush, x + w / 2, y + h / 2);
    frameRect(x, y, w, h, good ? "#ffed9d" : "#ff9392", 2);
  }

  void drawEditorDialog() {
    cBlend(0, 0, canvasW, canvasH, 0xff091124, 156);
    editorFrame(EditorUI::Modal);
    const auto& title = editor->title;
    cText(480 - measureText(title), 165, title, 0xffffda85, true, 2);
    if (editor->dialog == EditorUI::Dialog::Guide) {
      int y = 194;
      for (const char* line : {"WASD / arrows / middle drag    Pan", "Wheel   Zoom     H   Center     G   Grid",
           "Left click or drag   Apply the selected tool", "Right click / E   Erase in the current layer",
            "Tab   Next group    1-7   Select    [ ]   Size", "Hills   Raise 1-3 levels; slope terrace edges",
           "Ctrl Z / Y   Undo / redo    Ctrl S   Save", "Ctrl N / O   New / open    Ctrl Shift S   Save as",
           "Playtest needs a Keep and an enemy building.", "Esc   Return from playtest or exit the editor"}) {
        pixelText(324, y, line, "#eee7cc");
        y += 18;
      }
    }
    if (editor->dialog == EditorUI::Dialog::Confirm)
      cText(480 - 72, 232, "This cannot be undone.", 0xffe4e8ec, true);
  }

  void drawEditor() {
    const auto& ed = *editor;
    if (ed.dialog != EditorUI::Dialog::None) {
      drawEditorDialog();
      for (const auto& b : ed.buttons()) editorButton(b);
      return;
    }
    const bool world = !dragging && !minimapDragging && ed.overWorld(uiMouseX(), uiMouseY());
    const auto [tx, ty] = editorTile();
    const auto brush = ed.brush(ed.strokeButton == Button3);
    const auto target = ed.document.level().preview(brush, tx, ty);
    if (world && terrainAt(tx, ty) != Terrain::Void) drawBrush(brush, target, tx, ty);
    editorFrame(EditorUI::Title);
    iconSun(26, 24, 2);
    pixelText(47, 20, "Level editor", "#ffda85");
    const std::string label = ed.slot ? "Level " + std::to_string(ed.slot) : "Untitled";
    text(47, 33, label + (ed.document.dirty() ? "*" : "") + " / " + std::to_string(game.width()) + " tiles", "#d3deec");
    editorFrame(EditorUI::Toolbar);
    editorFrame(EditorUI::Dock);
    editorFrame(EditorUI::MapFrame);
    const auto map = EditorUI::Map;
    drawMinimapContents(map.x, map.y, map.w, map.h);
    for (const auto& b : ed.buttons()) editorButton(b);

    rect(581, 479, 1, 46, "#7389a9");
    std::string tool = ed.erasing || ed.strokeButton == Button3 ? "Eraser" : ed.selected().label;
    if (const auto* prop = std::get_if<PropKind>(&brush)) {
      if (const auto* b = std::get_if<BuildingKind>(prop)) tool = name(*b);
      if (const auto* u = std::get_if<UnitKind>(prop)) tool = name(*u);
    }
    pixelText(594, 487, tool, "#ffda85");
    if (world) text(747, 487, "X" + std::to_string(tx) + " Y" + std::to_string(ty), "#b5cbe7");
    if (ed.tab <= 1) {
      text(594, 506, "Brush size", "#e1e6eb");
      const std::string size = std::to_string(2 * ed.radius + 1);
      text(702, 506, size + "x" + size, "#e1e6eb");
    } else {
      std::string hint = "Left: place    Right: remove";
      if (brush == Brush{Tool::Erase}) hint = "Drag across props to remove them";
      text(594, 506, hint, "#e1e6eb");
    }
    std::string help = ed.tab == 0 ? "Drag to paint    Right: grass" : "Tab: group    1-7: tool";
    if (ed.tab == 1) help = brush == Brush{Tool::Slope} ? "Ramp to dry ground one level below" : "Raise +1 (max 3)   Right: lower -1";
    const bool error = world && !target.valid() && !ed.document.painting();
    text(594, 523, !ed.message.empty() ? ed.message : error ? target.error : help,
         !ed.message.empty() ? "#ffda85" : error ? "#ffafa4" : "#b5cbe7");
  }

  void syncEditor() {
    if (!editor->refresh) return;
    game.startLevel(editor->document.level(), LevelMode::Edit);
    minimapSignature = 0;
    editor->refresh = false;
  }

  void editorCenter(double x = .5, double y = .5) {
    camVX = camVY = 0;
    camX = x * game.width() * TileSize - canvasW / (2 * viewZoom());
    camY = y * game.height() * TileSize - canvasH / (2 * viewZoom());
    clampCamera();
  }

  void launchChoice() {
    if (menu.choice == MainMenu::Choice::Editor) {
      editor.emplace(std::filesystem::path(savePath).parent_path() / "levels");
      syncEditor();
      editorCenter();
    } else {
      game.setPlayerClan(menu.clan);
      if (game.authored()) {
        game.restart();
        if (!game.load(savePath)) game.restart();
      }
      centerOnKeep();
    }
  }

  void clearInput() {
    camVX = camVY = 0;
    panUp = panDown = panLeft = panRight = dragging = minimapDragging = selectDragging = false;
    placing = flareMode = attackMode = moveMode = rallyMode = techMenu = helpMenu = merchantMenu = false;
    hasLastUnitClick = victoryShown = defeatShown = finishing = false;
  }

  void endPlaytest() {
    clearInput();
    editor->testing = false;
    editor->refresh = true;
    syncEditor();
    camX = editor->savedX;
    camY = editor->savedY;
    zoom = editor->savedZoom;
    dockTab = 0;
  }

  void editorResult(EditorUI::Result result) {
    using Result = EditorUI::Result;
    if (result != Result::Stay || editor->dialog != EditorUI::Dialog::None) clearInput();
    switch (result) {
      case Result::Stay: break;
      case Result::Center: syncEditor(); zoom = 1; editorCenter(); break;
      case Result::Menu: editor.reset(); menu = {}; zoom = 1; break;
      case Result::Quit: exitRequested = true; break;
      case Result::Play:
        editor->savedX = camX;
        editor->savedY = camY;
        editor->savedZoom = zoom;
        editor->testing = true;
        game.startLevel(editor->document.level(), LevelMode::Play);
        zoom = 1;
        centerOnKeep();
        break;
    }
  }

  void paintEditor() {
    if (!editor->document.painting()) return;
    if (!editor->overWorld(uiMouseX(), uiMouseY())) {
      editor->document.interrupt();
      return;
    }
    const auto [x, y] = editorTile();
    editor->refresh |= editor->document.paint(x, y);
  }

  void editorInput(RRUiEvent& event) {
    auto& ed = *editor;
    if (event.type == KeyRelease) { keyUp(event.xkey); return; }
    if (event.type == KeyPress) {
      const auto k = event.xkey.keycode;
      if (ed.dialog == EditorUI::Dialog::None && !(event.xkey.state & ControlMask)) {
        if (k == RRKey_w || k == RRKey_Up) panUp = true;
        else if (k == RRKey_s || k == RRKey_Down) panDown = true;
        else if (k == RRKey_a || k == RRKey_Left) panLeft = true;
        else if (k == RRKey_d || k == RRKey_Right) panRight = true;
        else if (k == RRKey_h) editorCenter();
        else if (k == RRKey_minus) zoomStep(-1);
        else if (k == RRKey_plus || k == RRKey_equal) zoomStep(1);
      }
      editorResult(ed.key(event.xkey));
      return;
    }
    if (event.type == MotionNotify) {
      mouseX = event.xmotion.x;
      mouseY = event.xmotion.y;
      if (dragging) {
        camX -= (mouseX - lastX) / (viewZoom() * blitScale());
        camY -= (mouseY - lastY) / (viewZoom() * blitScale());
        lastX = mouseX;
        lastY = mouseY;
        clampCamera();
      } else if (minimapDragging) panEditorMap();
      else paintEditor();
      return;
    }
    if (event.type != ButtonPress && event.type != ButtonRelease) return;
    mouseX = event.xbutton.x;
    mouseY = event.xbutton.y;
    const int x = uiMouseX(), y = uiMouseY();
    const auto button = event.xbutton.button;
    if (event.type == ButtonRelease) {
      if (button == ed.strokeButton) {
        paintEditor();
        ed.finishStroke();
      }
      if (button == Button1) minimapDragging = false;
      if (button == Button1 || button == Button2) dragging = false;
      return;
    }
    if (dragging || minimapDragging || ed.strokeButton) return;
    if (button == Button1) {
      for (const auto& b : ed.buttons()) {
        if (!EditorUI::hit(b.box, x, y)) continue;
        if (b.enabled) {
          uiAudio().playClick();
          editorResult(ed.act(b.action, b.index));
        }
        return;
      }
      if (ed.dialog == EditorUI::Dialog::None && EditorUI::hit(EditorUI::Map, x, y)) {
        minimapDragging = true;
        panEditorMap();
        return;
      }
    }
    if (!ed.overWorld(x, y)) return;
    if (button == Button4 || button == Button5) {
      zoomAt(mouseX, mouseY, button == Button4 ? 1.15 : 1 / 1.15);
    } else if (button == Button2 || (button == Button1 && (event.xbutton.state & Mod1Mask))) {
      camVX = camVY = 0;
      dragging = true;
      lastX = mouseX;
      lastY = mouseY;
    } else if (button == Button1 || button == Button3) {
      ed.message.clear();
      ed.strokeButton = button;
      ed.document.begin(ed.brush(button == Button3), ed.brushRadius());
      paintEditor();
    }
  }

  void panEditorMap() {
    const auto map = EditorUI::Map;
    editorCenter((uiMouseX() - map.x) / double(map.w), (uiMouseY() - map.y) / double(map.h));
  }

  void menuInput(const RRUiEvent& event) {
    const auto previous = menu.choice;
    if (event.type == MotionNotify) {
      mouseX = event.xmotion.x;
      mouseY = event.xmotion.y;
      if (menu.choice == MainMenu::Choice::Map) menu.motion(uiMouseX(), uiMouseY());
    } else if (event.type == ButtonPress || event.type == ButtonRelease) {
      mouseX = event.xbutton.x;
      mouseY = event.xbutton.y;
      const int ux = uiMouseX(), uy = uiMouseY();
      const SDL_Point pt{ux, uy};
      if (menu.choice == MainMenu::Choice::Map && event.xbutton.button == Button1 &&
          SDL_PointInRect(&pt, &MainMenu::ClanBar)) {
        // Clan pill is a screen-space overlay above the pannable parchment:
        // never start a map drag from it.
        if (event.type == ButtonRelease) {
          menu.cycleClan(1);
          uiAudio().playClick();
        }
        if (menu.map.panning) menu.map.endDrag(ux, uy);
        return;
      }
      menu.button(event.type, event.xbutton.button, ux, uy);
    } else if (event.type == KeyPress) {
      menu.keyDown(event.xkey.keycode);
    }
    if (previous != menu.choice) uiAudio().playClick();
    if (!menu.active()) launchChoice();
  }


// ===== Campaign map helpers (parchment on table) =====
static unsigned campaignHash(int x, int y) {
  unsigned h = static_cast<unsigned>(x * 374761393 + y * 668265263);
  h = (h ^ (h >> 13)) * 1274126177u;
  return h ^ (h >> 16);
}
void drawCampaignTable() {
  // Wooden table viewed straight from above: horizontal planks + grain.
  cFill(0, 0, canvasW, canvasH, 0xff4a3222);
  static const std::uint32_t plankCols[] = {0xff6b4a33u, 0xff62452fu, 0xff6f4e35u, 0xff5f4330u, 0xff6a4932u};
  const int planks = 5;
  const int ph = (canvasH + planks - 1) / planks;
  for (int p = 0; p < planks; ++p) {
    const int y0 = p * ph;
    cFill(0, y0, canvasW, ph, plankCols[p % 5]);
    // Subtle plank shading: darker at bottom of each plank.
    cBlend(0, y0 + ph - 6, canvasW, 6, 0xff2e1f12u, 70);
    cBlend(0, y0, canvasW, 2, 0xffffd9a8u, 22);
  }
  // Plank separators.
  for (int p = 1; p < planks; ++p) cFill(0, p * ph - 1, canvasW, 3, 0xff3a2618u);
  // Grain lines: sparse horizontal streaks stable in screen space.
  for (int i = 0; i < 90; ++i) {
    const unsigned h = campaignHash(i, 7);
    const int y = static_cast<int>(h % static_cast<unsigned>(canvasH));
    const int x = static_cast<int>((h >> 8) % static_cast<unsigned>(canvasW));
    const int len = 40 + static_cast<int>((h >> 16) % 90u);
    const int x1 = std::min(canvasW - 1, x + len);
    cBlend(x, y, x1 - x, 1, 0xff3f2a1cu, 55 + static_cast<int>((h >> 20) % 40u));
    if ((h & 7u) == 0) cBlend(x, y + 1, x1 - x, 1, 0xffffd9a8u, 18);
  }
  // Knots.
  static const int knotPos[][2] = {{140, 90}, {720, 150}, {380, 300}, {850, 330}, {180, 460}, {620, 490}};
  for (auto& kp : knotPos) {
    const int kx = kp[0], ky = kp[1];
    cEllipse(kx, ky, 9, 6, 0xff4a3222u, true);
    cEllipse(kx, ky, 9, 6, 0xff3a2618u, false, 1);
    cEllipse(kx, ky, 5, 3, 0xff7a5a3au, true);
    cEllipse(kx, ky, 2, 1, 0xff2e1f12u, true);
  }
  // Soft vignette so the parchment pops.
  for (int i = 0; i < 26; i += 2) {
    const int a = static_cast<int>((1.0 - static_cast<double>(i) / 26.0) * 52);
    cBlend(0, i, canvasW, 2, 0xff101010u, a);
    cBlend(0, canvasH - 2 - i, canvasW, 2, 0xff101010u, a);
  }
  for (int i = 0; i < 26; i += 2) {
    const int a = static_cast<int>((1.0 - static_cast<double>(i) / 26.0) * 30);
    cBlend(i, 0, 2, canvasH, 0xff101010u, a);
    cBlend(canvasW - 2 - i, 0, 2, canvasH, 0xff101010u, a);
  }
}
void drawCampaignPaperBase() {
  const auto& m = menu.map;
  const int px = -m.camX, py = -m.camY;
  const int pw = WorldMap::WorldW, ph = WorldMap::WorldH;
  // Drop shadow on the table.
  cBlend(px + 8, py + 10, pw, ph, 0xff101010u, 110);
  cBlend(px + 4, py + 5, pw, ph, 0xff101010u, 60);
  // Parchment base.
  cFill(px, py, pw, ph, 0xffe8d3a0u);
  // Aged stains.
  static const int stainPos[][3] = {{220, 220, 46}, {1250, 300, 60}, {700, 850, 52}, {1400, 850, 34}, {480, 540, 28}};
  for (auto& s : stainPos) {
    const int sx = px + s[0], sy = py + s[1], r = s[2];
    cBlend(sx - r, sy - r / 2, r * 2, r, 0xffc9a86au, 34);
    cBlend(sx - r + 6, sy - r / 2 + 4, r * 2 - 12, r - 8, 0xfff0d0a0u, 30);
  }
  // Torn / deckle paper edge: jittered dark outline + light inner lip.
  // Jitter is hashed on world coords so it sticks to the paper while panning.
  const int x0 = std::max(0, px), x1 = std::min(canvasW, px + pw);
  const int y0 = std::max(0, py), y1 = std::min(canvasH, py + ph);
  for (int sx = x0; sx < x1; sx += 2) {
    const int wx = sx + m.camX;
    const int jt = static_cast<int>(campaignHash(wx, 11) % 5u);
    const int jb = static_cast<int>(campaignHash(wx, 77) % 5u);
    // Top edge.
    cFill(sx, py + jt, 2, 4, 0xff8a6b48u);
    cFill(sx, py + jt + 4, 2, 2, 0xfff5e0b8u);
    // Bottom edge.
    cFill(sx, py + ph - 6 - jb, 2, 4, 0xff8a6b48u);
    cFill(sx, py + ph - 8 - jb, 2, 2, 0xfff5e0b8u);
  }
  for (int sy = y0; sy < y1; sy += 2) {
    const int wy = sy + m.camY;
    const int jl = static_cast<int>(campaignHash(31, wy) % 5u);
    const int jr = static_cast<int>(campaignHash(93, wy) % 5u);
    cFill(px + jl, sy, 4, 2, 0xff8a6b48u);
    cFill(px + jl + 4, sy, 2, 2, 0xfff5e0b8u);
    cFill(px + pw - 6 - jr, sy, 4, 2, 0xff8a6b48u);
    cFill(px + pw - 8 - jr, sy, 2, 2, 0xfff5e0b8u);
  }
  // Outer dark outline (4 sides, clipped).
  cFill(px, py, pw, 2, 0xff5a4632u);
  cFill(px, py + ph - 2, pw, 2, 0xff5a4632u);
  cFill(px, py, 2, ph, 0xff5a4632u);
  cFill(px + pw - 2, py, 2, ph, 0xff5a4632u);
  // Brass pins at the four corners (world-locked).
  auto pin = [&](int wx, int wy) {
    const int sx = wx - m.camX, sy = wy - m.camY;
    cFill(sx - 5, sy - 4, 10, 8, 0xff3a2a1au);
    cFill(sx - 4, sy - 5, 8, 10, 0xff8a6b30u);
    cFill(sx - 3, sy - 4, 6, 8, 0xffd9a441u);
    cFill(sx - 3, sy - 4, 6, 2, 0xfff5e0b8u);
    cFill(sx - 1, sy - 2, 2, 2, 0xff5a3a10u);
  };
  pin(26, 26); pin(pw - 26, 26); pin(26, ph - 26); pin(pw - 26, ph - 26);
}
void drawCampaignTerrain() {
  const auto& m = menu.map;
  const int px = -m.camX, py = -m.camY;
  const int inset = WorldMap::PaperInset;
  const int mx = px + inset, my = py + inset;
  const int mw = WorldMap::WorldW - inset * 2, mh = WorldMap::WorldH - inset * 2;
  // Base meadow/grass paint.
  cFill(mx, my, mw, mh, 0xffa8ad6au);
  // Patch dithering for hand-painted feel.
  for (int i = 0; i < 46; ++i) {
    const unsigned h = campaignHash(i * 3 + 1, 913);
    const int wx = inset + 20 + static_cast<int>(h % static_cast<unsigned>(mw - 40));
    const int wy = inset + 20 + static_cast<int>((h >> 9) % static_cast<unsigned>(mh - 40));
    const int s = 10 + static_cast<int>((h >> 17) % 18u);
    const std::uint32_t col = (i & 1) ? 0xff9aa65eu : 0xffb3b272u;
    cFill(px + wx, py + wy, s, s / 2 + 3, col);
  }
  // Dirt speckles.
  for (int i = 0; i < 40; ++i) {
    const unsigned h = campaignHash(i * 7 + 5, 411);
    const int wx = inset + static_cast<int>(h % static_cast<unsigned>(mw));
    const int wy = inset + static_cast<int>((h >> 8) % static_cast<unsigned>(mh));
    if (((h >> 16) & 3u) == 0) cFill(px + wx, py + wy, 2, 2, 0xff8f7a52u);
  }
  auto ellipseW = [&](int wx, int wy, int rx, int ry, std::uint32_t col, bool solid, int thick = 2) {
    cEllipse(px + wx, py + wy, rx, ry, col, solid, thick);
  };
  // --- Desert expanse (center, like the reference parchment) ---
  ellipseW(800, 640, 300, 195, 0xffd9c08au, true);
  ellipseW(800, 640, 300, 195, 0xffb89a67u, false, 2);
  ellipseW(800, 630, 230, 145, 0xffe2cb95u, true);
  ellipseW(760, 600, 90, 34, 0xffc9a86au, true);
  ellipseW(880, 690, 110, 40, 0xffc9a86au, true);
  // Dune strokes.
  for (int i = 0; i < 7; ++i) {
    const int wy = 560 + i * 28;
    cFill(px + 620 + (i & 1) * 20, py + wy, 120 - i * 8, 2, 0xffb89a67u);
  }
  // --- Water: bottom sea + right coast + lakes (mini pixel-blue) ---
  // Bottom sea strip with sandy shore.
  cFill(mx, my + mh - 46, mw, 46, 0xff6fa8b8u);
  cFill(mx, my + mh - 50, mw, 5, 0xffd9c08au);
  cFill(mx, my + mh - 46, mw, 2, 0xff4a7a8au);
  // Right coast.
  cFill(mx + mw - 72, my + 180, 72, mh - 180 - 46, 0xff6fa8b8u);
  cFill(mx + mw - 78, my + 180, 6, mh - 180 - 46, 0xffd9c08au);
  // Lakes.
  ellipseW(350, 450, 52, 30, 0xff6fa8b8u, true);
  ellipseW(350, 450, 52, 30, 0xff4a7a8au, false, 2);
  ellipseW(1250, 430, 66, 36, 0xff6fa8b8u, true);
  ellipseW(1250, 430, 66, 36, 0xff4a7a8au, false, 2);
  ellipseW(620, 300, 30, 18, 0xff6fa8b8u, true);
  // Wave ticks on the sea.
  for (int i = 0; i < 26; ++i) {
    const unsigned h = campaignHash(i, 551);
    const int wx = inset + static_cast<int>(h % static_cast<unsigned>(mw));
    const int wy = inset + mh - 40 + static_cast<int>((h >> 8) % 36u);
    cFill(px + wx, py + wy, 7, 1, 0xfff0f6f6u);
    if ((h & 3u) == 0) cFill(px + wx + 2, py + wy + 2, 3, 1, 0xff4a7a8au);
  }
  // Right-coast waves.
  for (int i = 0; i < 10; ++i) {
    const int wy = 240 + i * 62;
    cFill(px + mw - 52 + inset, py + wy, 8, 1, 0xfff0f6f6u);
  }
  // --- Rivers from the northern peaks to the sea ---
  auto river = [&](int x0, int y0, int x1, int y1, int x2, int y2) {
    // Quadratic bezier sampled as thick pixels.
    for (int s = 0; s <= 40; ++s) {
      const double t = s / 40.0;
      const double ax = (1 - t) * (1 - t) * x0 + 2 * (1 - t) * t * x1 + t * t * x2;
      const double ay = (1 - t) * (1 - t) * y0 + 2 * (1 - t) * t * y1 + t * t * y2;
      cFill(px + static_cast<int>(ax) - 2, py + static_cast<int>(ay) - 2, 5, 5, 0xff4a7a8au);
      cFill(px + static_cast<int>(ax) - 1, py + static_cast<int>(ay) - 1, 3, 3, 0xff6fa8b8u);
    }
  };
  river(760, 120, 700, 340, 640, 520);
  river(640, 520, 600, 700, 560, 990);
  river(1150, 130, 1220, 380, 1330, 640);
  // Tiny bridges where campaign paths cross rivers (wooden mini-bridges).
  auto bridge = [&](int wx, int wy) {
    cFill(px + wx - 10, py + wy - 3, 20, 6, 0xff7a5a3au);
    cFill(px + wx - 10, py + wy - 3, 20, 1, 0xff4a3222u);
    cFill(px + wx - 10, py + wy + 2, 20, 1, 0xff4a3222u);
    for (int b = -8; b <= 8; b += 4) cFill(px + wx + b, py + wy - 3, 1, 6, 0xff4a3222u);
  };
  bridge(648, 470); bridge(590, 740);
  // --- Forests (mini pixel clusters like the sprite sheet) ---
  auto forest = [&](int wx, int wy, int r, unsigned seed) {
    cEllipse(px + wx, py + wy, r, r * 2 / 3, 0xff5a7038u, true);
    cEllipse(px + wx, py + wy, r, r * 2 / 3, 0xff3f5a2eu, false, 2);
    for (int t = 0; t < 11; ++t) {
      const unsigned h = campaignHash(static_cast<int>(seed) + t * 13, 271);
      const int ox = static_cast<int>(h % static_cast<unsigned>(r * 2)) - r;
      const int oy = static_cast<int>((h >> 7) % static_cast<unsigned>(r)) - r / 2;
      const int tx = px + wx + ox, ty = py + wy + oy;
      cFill(tx - 2, ty - 2, 5, 5, 0xff2f4a26u);
      cFill(tx - 2, ty - 2, 5, 2, 0xff6b8a4au);
      cFill(tx - 1, ty + 1, 2, 2, 0xff1e3319u);
    }
    // Dead snag for character.
    if ((seed & 1u) == 0) {
      cFill(px + wx + r / 2, py + wy - 8, 2, 10, 0xff4a3222u);
      cFill(px + wx + r / 2 - 3, py + wy - 5, 3, 1, 0xff4a3222u);
    }
  };
  forest(250, 350, 46, 11); forest(470, 290, 38, 23); forest(650, 440, 30, 37);
  forest(300, 660, 34, 41); forest(950, 380, 44, 53); forest(1260, 640, 30, 67);
  forest(700, 880, 36, 71); forest(1010, 880, 28, 83);
  // --- Mountain ranges (stepped mini peaks + snow caps) ---
  auto peak = [&](int wx, int wy, int s) {
    const int sx = px + wx, sy = py + wy;
    // Stepped pyramid.
    cFill(sx - s, sy - 6, s * 2, 6, 0xff6a6a72u);
    cFill(sx - s + 3, sy - 10, s * 2 - 6, 4, 0xff7d7d88u);
    cFill(sx - s / 2, sy - 14, s, 4, 0xff8a8a96u);
    cFill(sx - 4, sy - 17, 8, 3, 0xfff2f2f2u);
    cFill(sx - s, sy, s * 2, 2, 0xff4a4a52u);
    cFill(sx - 1, sy - 6, 2, 6, 0xff4a4a52u);
  };
  // Northern range.
  peak(560, 150, 22); peak(640, 130, 28); peak(730, 145, 24); peak(820, 125, 30);
  peak(910, 145, 24); peak(1000, 130, 28); peak(1090, 150, 22); peak(1180, 140, 24);
  // Eastern escarpment.
  peak(1420, 260, 20); peak(1440, 340, 24); peak(1420, 420, 20); peak(1445, 500, 22);
  // Mesa buttes inside the desert.
  auto butte = [&](int wx, int wy, int w) {
    const int sx = px + wx, sy = py + wy;
    cFill(sx - w / 2, sy - 14, w, 14, 0xffb8784au);
    cFill(sx - w / 2, sy - 14, w, 3, 0xffd9a068u);
    cFill(sx - w / 2 + 4, sy - 10, 3, 10, 0xff8a5a34u);
    cFill(sx - w / 2, sy, w, 2, 0xff7a4a2au);
  };
  butte(900, 620, 44); butte(720, 700, 34); butte(980, 740, 30);
  // Farm fields near settlements.
  auto field = [&](int wx, int wy) {
    const int sx = px + wx, sy = py + wy;
    cFill(sx - 18, sy - 10, 36, 20, 0xffc9a86au);
    cFill(sx - 18, sy - 10, 36, 20, 0xff8a6b48u);
    // Use local inset fill by overdrawing interior.
    cFill(sx - 17, sy - 9, 34, 18, 0xffd9b878u);
    for (int r = -6; r <= 6; r += 4) cFill(sx - 17, sy + r, 34, 1, 0xffb89a67u);
  };
  field(180, 740); field(790, 740); field(1360, 720);
  // Region ink labels (hand-lettered feel, scale 1).
  cText(px + 170, py + 250, "WHISPERING WOODS", 0xff5a4632u, false, 1);
  cText(px + 700, py + 90, "ASHEN PEAKS", 0xff4a4a52u, false, 1);
  cText(px + 700, py + 560, "SUNSCORCH EXPANSE", 0xff8a6b48u, false, 1);
  cText(px + 1330, py + 900, "TIDEHAVEN COAST", 0xff4a7a8au, false, 1);
  // Compass rose on the parchment corner.
  {
    const int cx = px + WorldMap::WorldW - 120, cy = py + WorldMap::WorldH - 120;
    cEllipse(cx, cy, 22, 22, 0xff8a6b48u, false, 2);
    cEllipse(cx, cy, 18, 18, 0xfff5e0b8u, true);
    cEllipse(cx, cy, 18, 18, 0xff8a6b48u, false, 1);
    cFill(cx - 1, cy - 16, 3, 32, 0xff8a2a2au);
    cFill(cx - 8, cy - 1, 17, 3, 0xff4a4a52u);
    cText(cx - 4, cy - 22, "N", 0xff8a2a2au, false, 1);
  }
  // Little ships for flavor.
  auto ship = [&](int wx, int wy) {
    const int sx = px + wx, sy = py + wy;
    cFill(sx - 8, sy, 16, 4, 0xff5a3a28u);
    cFill(sx - 2, sy - 12, 2, 12, 0xff4a3222u);
    cFill(sx + 1, sy - 12, 9, 8, 0xfff5e0b8u);
    cFill(sx + 1, sy - 12, 9, 1, 0xff8a6b48u);
  };
  ship(300, 1005); ship(1450, 880); ship(1255, 430);
}
void drawDottedEdge(int x0, int y0, int x1, int y1, std::uint32_t col, int dot, int gap, int phase, int alpha) {
  // Gentle curved dotted campaign trail (quadratic bezier).
  const double dx = x1 - x0, dy = y1 - y0;
  const double len = std::max(1.0, std::hypot(dx, dy));
  const double nx = -dy / len, ny = dx / len;
  const double bend = std::min(46.0, len * 0.16);
  const double cx = (x0 + x1) * 0.5 + nx * bend;
  const double cy = (y0 + y1) * 0.5 + ny * bend;
  const int steps = static_cast<int>(len / (dot + gap)) + 6;
  for (int s = 0; s <= steps; ++s) {
    const int idx = s + phase;
    if ((idx % ((dot + gap) / 2 + 1)) > 1) {
      // Gap: skip most samples to form dashes/dots.
      if ((s % 2) == 0) continue;
    }
    // Denser sampling near ends would bunch; use even t.
    const double t = static_cast<double>(s) / steps;
    // Only draw the "on" part of a 5-on / 4-off dot pattern.
    const int pat = (s + phase) % 9;
    if (pat >= 5) continue;
    const double ax = (1 - t) * (1 - t) * x0 + 2 * (1 - t) * t * cx + t * t * x1;
    const double ay = (1 - t) * (1 - t) * y0 + 2 * (1 - t) * t * cy + t * t * y1;
    const int ix = static_cast<int>(std::round(ax)), iy = static_cast<int>(std::round(ay));
    if (alpha >= 255) cFill(ix - dot / 2, iy - dot / 2, dot, dot, col);
    else cBlend(ix - dot / 2, iy - dot / 2, dot, dot, col, alpha);
  }
  // Arrow nib pointing into the target (small triangle).
  const double t = 0.92;
  const double ax = (1 - t) * (1 - t) * x0 + 2 * (1 - t) * t * cx + t * t * x1;
  const double ay = (1 - t) * (1 - t) * y0 + 2 * (1 - t) * t * cy + t * t * y1;
  const double ang = std::atan2(y1 - ay, x1 - ax);
  const int ax0 = static_cast<int>(std::round(ax)), ay0 = static_cast<int>(std::round(ay));
  for (int k = 0; k < 5; ++k) {
    const int ox = static_cast<int>(std::round(std::cos(ang) * k * 1.6));
    const int oy = static_cast<int>(std::round(std::sin(ang) * k * 1.6));
    const int w = 5 - k;
    if (alpha >= 255) cFill(ax0 + ox - w / 2, ay0 + oy - 1, w, 3, col);
    else cBlend(ax0 + ox - w / 2, ay0 + oy - 1, w, 3, col, alpha);
  }
}
void drawCampaignPaths(double time) {
  const auto& m = menu.map;
  const int phase = static_cast<int>(time * 6.0) % 9;
  for (const auto& e : WorldMap::Edges) {
    const auto& a = WorldMap::Levels[static_cast<size_t>(e.first)];
    const auto& b = WorldMap::Levels[static_cast<size_t>(e.second)];
    const int x0 = a.x - m.camX, y0 = a.y - m.camY;
    const int x1 = b.x - m.camX, y1 = b.y - m.camY;
    const bool aDone = m.isCompleted(e.first);
    const bool bDone = m.isCompleted(e.second);
    const bool bOpen = m.isUnlocked(e.second);
    if (aDone && bDone) {
      // Completed trail: solid gold dots.
      drawDottedEdge(x0, y0, x1, y1, 0xffd9a441u, 4, 4, 0, 255);
    } else if (aDone && bOpen) {
      // Next-up trail: marching cream dots with soft glow.
      drawDottedEdge(x0, y0, x1, y1, 0xff8a6b48u, 6, 4, 0, 140);
      drawDottedEdge(x0, y0, x1, y1, 0xfff5e6c0u, 4, 5, phase, 255);
    } else {
      // Locked / future trail: faint grey dots.
      drawDottedEdge(x0, y0, x1, y1, 0xff7a7a7au, 3, 6, 0, 150);
    }
  }
}
void drawCampaignMarkers(double time) {
  const auto& m = menu.map;
  for (int i = 0; i < static_cast<int>(WorldMap::Levels.size()); ++i) {
    const auto& lv = WorldMap::Levels[static_cast<size_t>(i)];
    const int sx = lv.x - m.camX, sy = lv.y - m.camY;
    if (sx < -60 || sy < -60 || sx > canvasW + 60 || sy > canvasH + 60) continue;
    const bool done = m.isCompleted(i);
    const bool open = m.isUnlocked(i);
    const bool focus = m.focus() == i;
    const bool down = focus && m.pressed == i;
    const int bob = open && !done ? static_cast<int>(std::round(2 * std::sin(time * 3 + i * 1.1))) : 0;
    const int rise = down ? -1 : (focus ? 3 : 0) + bob;
    // Ground shadow on the parchment.
    cEllipse(sx, sy + 16, 14, 5, 0xff8a6b48u, true);
    cEllipse(sx, sy + 16, 10, 3, 0xff5a4632u, true);
    // Status ring.
    const std::uint32_t ring = done ? 0xffd9a441u : open ? 0xfff5e6c0u : 0xff7a7a7au;
    const int rr = (i == WorldMap::TestLevel ? 24 : 20) + (focus ? 3 : 0);
    cEllipse(sx, sy - rise, rr, rr, ring, false, focus ? 3 : 2);
    if (focus && open && !done) {
      const int pulse = 4 + static_cast<int>(2 * std::sin(time * 4));
      cEllipse(sx, sy - rise, rr + pulse, rr + pulse, 0xfff5e6c0u, false, 1);
    }
    // Base sprite.
    if (done) {
      drawArt("map_focus", sx - 20, sy - 20 - rise, 40, 40);
      // Gold check.
      cLine(sx - 9, sy - 1 - rise, sx - 2, sy + 6 - rise, 0xff1b7a3au, 3);
      cLine(sx - 2, sy + 6 - rise, sx + 10, sy - 8 - rise, 0xff1b7a3au, 3);
      cLine(sx - 9, sy - 2 - rise, sx - 2, sy + 5 - rise, 0xfff5e6c0u, 2);
      cLine(sx - 2, sy + 5 - rise, sx + 10, sy - 9 - rise, 0xfff5e6c0u, 2);
    } else if (open) {
      if (i == WorldMap::TestLevel) {
        drawArt("map_play", sx - 24, sy - 24 - rise, 48, 48);
      } else {
        drawArt("map_focus", sx - 20, sy - 20 - rise, 40, 40);
        // Small exclamation / star to invite the next stop.
        cFill(sx - 2, sy - 10 - rise, 4, 6, 0xfff5e6c0u);
        cFill(sx - 2, sy - 2 - rise, 4, 4, 0xfff5e6c0u);
      }
    } else {
      drawArt("map_lock", sx - 20, sy - 20 - rise, 40, 40);
    }
    // Name plate under every marker (parchment chip).
    {
      const int ty = sy + 24 - (down ? 1 : 0) + (focus ? -1 : 0);
      const int tw = measureText(lv.name) + 12;
      const int tx = sx - tw / 2;
      const std::uint32_t chip = focus ? 0xff1b2b4du : 0xffe8d3a0u;
      const std::uint32_t ink = done ? 0xffd9a441u : open ? (focus ? 0xfffbf2d0u : 0xff3a2a1au) : 0xff6a6a72u;
      const std::uint32_t edge = done ? 0xffd9a441u : open ? 0xff5a4632u : 0xff7a7a7au;
      // Chip with 1px edge.
      cFill(tx - 1, ty - 1, tw + 2, 15, edge);
      cFill(tx, ty, tw, 13, chip);
      cText(tx + 6, ty + 11, lv.name, ink, false, 1);
      if (!open) {
        // Tiny lock reason: show required count.
        const int need = m.predecessorCount(i);
        if (need > 1) {
          std::string req = "NEEDS " + std::to_string(need) + " ROUTES";
          const int rw = measureText(req) + 8;
          cFill(sx - rw / 2 - 1, ty + 14 - 1, rw + 2, 11, edge);
          cFill(sx - rw / 2, ty + 14, rw, 9, 0xff2b2b33u);
          cText(sx - rw / 2 + 4, ty + 21, req, 0xff9aa0b0u, false, 1);
        }
      } else if (done) {
        cText(sx - measureText("DONE") / 2, ty + 22, "DONE", 0xff1b7a3au, false, 1);
      }
    }
    // Focused caption card above (extra detail).
    if (focus) {
      const int cw = 190, ch = 40;
      const int cx = std::clamp(sx - cw / 2, 4, canvasW - cw - 4);
      int cy = sy - 66 - rise;
      if (cy < 78) cy = sy + 40;
      cBlend(cx, cy, cw, ch, 0xff182238u, 232);
      const std::uint32_t edge = done ? 0xffd9a441u : open ? 0xfff5e6c0u : 0xff7a7a7au;
      cFill(cx, cy, cw, 1, edge); cFill(cx, cy + ch - 1, cw, 1, edge);
      cFill(cx, cy, 1, ch, edge); cFill(cx + cw - 1, cy, 1, ch, edge);
      std::string status = done ? "COMPLETED" : open ? (i == WorldMap::TestLevel ? "PLAYABLE - ENTER" : "AVAILABLE - COMING SOON") : "LOCKED";
      const std::uint32_t scol = done ? 0xff8fd9a0u : open ? 0xffe8bf79u : 0xff9aa0b0u;
      cText(cx + 8, cy + 14, lv.name, 0xfffbf2d0u, true, 1);
      cText(cx + 8, cy + 28, status, scol, true, 1);
    }
  }
}
void drawCampaignMinimap() {
  const int mmX = 832, mmY = 456, mmW = 110, mmH = 74;
  cFill(mmX - 2, mmY - 14, mmW + 4, mmH + 18, 0xff1b2b4du);
  cFill(mmX - 2, mmY - 14, mmW + 4, 1, 0xffd9a441u);
  cFill(mmX - 2, mmY + mmH + 3, mmW + 4, 1, 0xffd9a441u);
  cFill(mmX - 2, mmY - 14, 1, mmH + 18, 0xffd9a441u);
  cFill(mmX + mmW + 1, mmY - 14, 1, mmH + 18, 0xffd9a441u);
  cText(mmX + 2, mmY - 3, "CAMPAIGN CHART", 0xffd9a441u, false, 1);
  // Parchment tint.
  cFill(mmX, mmY, mmW, mmH, 0xffc9b083u);
  // Edges scaled.
  for (const auto& e : WorldMap::Edges) {
    const auto& a = WorldMap::Levels[static_cast<size_t>(e.first)];
    const auto& b = WorldMap::Levels[static_cast<size_t>(e.second)];
    const int x0 = mmX + a.x * mmW / WorldMap::WorldW;
    const int y0 = mmY + a.y * mmH / WorldMap::WorldH;
    const int x1 = mmX + b.x * mmW / WorldMap::WorldW;
    const int y1 = mmY + b.y * mmH / WorldMap::WorldH;
    const bool ok = menu.map.isCompleted(e.first) && menu.map.isCompleted(e.second);
    cLine(x0, y0, x1, y1, ok ? 0xff7a5a20u : 0xff8a7a5au, 1);
  }
  // Level dots.
  for (int i = 0; i < static_cast<int>(WorldMap::Levels.size()); ++i) {
    const auto& lv = WorldMap::Levels[static_cast<size_t>(i)];
    const int dx = mmX + lv.x * mmW / WorldMap::WorldW;
    const int dy = mmY + lv.y * mmH / WorldMap::WorldH;
    const bool done = menu.map.isCompleted(i);
    const bool open = menu.map.isUnlocked(i);
    const std::uint32_t col = done ? 0xff1b7a3au : open ? 0xffb83030u : 0xff6a6a72u;
    cFill(dx - 2, dy - 2, 5, 5, 0xff2b2118u);
    cFill(dx - 1, dy - 1, 3, 3, col);
    if (menu.map.focus() == i) cEllipse(dx, dy, 5, 5, 0xfff5e6c0u, false, 1);
  }
  // Viewport rect.
  const int vx = mmX + menu.map.camX * mmW / WorldMap::WorldW;
  const int vy = mmY + menu.map.camY * mmH / WorldMap::WorldH;
  const int vw = WorldMap::ViewW * mmW / WorldMap::WorldW;
  const int vh = WorldMap::ViewH * mmH / WorldMap::WorldH;
  cFill(vx, vy, vw, 1, 0xfff5e6c0u); cFill(vx, vy + vh - 1, vw, 1, 0xfff5e6c0u);
  cFill(vx, vy, 1, vh, 0xfff5e6c0u); cFill(vx + vw - 1, vy, 1, vh, 0xfff5e6c0u);
}

  void drawWorldMap() {
    const double time = SDL_GetTicks() * .001;
    // Table fills the whole viewport; the parchment world pans above it.
    drawCampaignTable();
    drawCampaignPaperBase();
    drawCampaignTerrain();
    drawCampaignPaths(time);
    drawCampaignMarkers(time);
    // Screen-space chrome stays pinned while the world pans underneath.
    drawArt("map_title", 316, 6, 328, 68);
    const auto& map = menu.map;
    const auto& back = WorldMap::BackButton;
    const int lift = map.hovered == WorldMap::Back ? (map.pressed == WorldMap::Back ? -1 : 2) : 0;
    drawArt("map_back", back.x, back.y - lift, back.w, back.h);
    // Northgard-style Clan selector pill at top right (press C or click to cycle).
    {
      const auto& bar = MainMenu::ClanBar;
      const auto& cs = clanSpec(menu.clan);
      const std::uint32_t edge = argb(cs.accentHex);
      cFill(bar.x, bar.y, bar.w, bar.h, 0xff1b2b4d);
      cFill(bar.x, bar.y, bar.w, 2, edge);
      cFill(bar.x, bar.y + bar.h - 2, bar.w, 2, edge);
      cFill(bar.x, bar.y, 2, bar.h, edge);
      cFill(bar.x + bar.w - 2, bar.y, 2, bar.h, edge);
      cText(bar.x + 12, bar.y + 16, std::string(cs.name) + "  [C]", 0xfffbf2d0, true);
      cText(bar.x + 12, bar.y + 30, cs.bonus, 0xffd7d1c3, true);
    }
    // Drag hint directly under the Back button.
    {
      cBlend(18, 64, 224, 22, 0xff10151bu, 170);
      cFill(18, 64, 224, 1, 0xffd9a441u);
      cFill(18, 85, 224, 1, 0xffd9a441u);
      cFill(18, 64, 1, 22, 0xffd9a441u);
      cFill(241, 64, 1, 22, 0xffd9a441u);
      cText(26, 79, "DRAG TO EXPLORE - WASD", 0xfff5e6c0u, true, 1);
    }
    // Bottom info card: focused level + branch gating + controls.
    {
      const int focusIdx = std::clamp(map.focus(), 0, static_cast<int>(kWorldLevelDescriptors.size()) - 1);
      const auto& desc = kWorldLevelDescriptors[static_cast<size_t>(focusIdx)];
      const bool done = map.isCompleted(focusIdx);
      const bool open = map.isUnlocked(focusIdx);
      int doneCount = 0;
      for (int i = 0; i < static_cast<int>(WorldMap::Levels.size()); ++i) if (map.isCompleted(i)) ++doneCount;
      cBlend(140, 470, 680, 62, 0xff182238u, 228);
      const std::uint32_t edge = done ? 0xff8fd9a0u : open ? 0xffe8bf79u : 0xff7a8699u;
      cFill(140, 470, 680, 1, edge);
      cFill(140, 531, 680, 1, edge);
      cFill(140, 470, 1, 62, edge);
      cFill(819, 470, 1, 62, edge);
      std::string status = done ? "COMPLETED" : open ? "AVAILABLE" : "LOCKED";
      std::string modeTag = std::to_string(doneCount) + "/" + std::to_string(static_cast<int>(WorldMap::Levels.size())) +
                            "  " + std::string(desc.name) + "  |  " + gameModeName(desc.mode) +
                            (desc.mode == GameMode::PvP ? std::string(" - ") + pvpFormatName(desc.pvpFormat) : std::string(" Campaign")) +
                            "  [" + status + "]";
      cText(152, 486, modeTag, done ? 0xff8fd9a0u : open ? 0xffe8bf79u : 0xff9aa0b0u, true);
      cText(152, 500, std::string("Factions: ") + desc.nonHumanSummary + "   |   Events: " + desc.eventSummary, 0xffe1d3b8, true);
      std::string gate;
      if (done) gate = "Route charted. Press X to reopen, R to reset campaign.";
      else if (!open) {
        gate = "Locked - complete: ";
        bool first = true;
        for (const auto& e : WorldMap::Edges) {
          if (e.second == focusIdx && !map.isCompleted(e.first)) {
            if (!first) gate += " + ";
            gate += WorldMap::Levels[static_cast<size_t>(e.first)].name;
            first = false;
          }
        }
        gate += "  (all branches required)";
      } else if (focusIdx == WorldMap::TestLevel) gate = "ENTER to play. X toggles DONE (debug, no backing yet).";
      else gate = "Coming soon (no level yet). X toggles DONE to demo merges. R resets.";
      // Truncate gate to fit card width (approx 110 chars at scale 1).
      if (gate.size() > 108) gate = gate.substr(0, 105) + "...";
      cText(152, 514, gate, 0xffb9c2cfu, true);
      cText(152, 526, "Drag map - WASD pans - Tab cycles - C clan - Esc back", 0xff8a94a6u, false, 1);
    }
    drawCampaignMinimap();
    presentFrame();
  }


  void drawMainMenu() {
    clearFrame(0xff0c1429);
    drawArt("menu_valley", 0, 0, canvasW, canvasH);

    // Sunlit pollen drifts through the foreground, clear of the title and buttons.
    // Palette-colored pixels keep the daylight scene crisp instead of adding a
    // translucent glow that would soften the surrounding pixel clusters.
    const double time = SDL_GetTicks() * .001;
    for (int i = 0; i < 18; ++i) {
      const double phase = time * .45 + i * 2.4;
      const int x = 500 + (i * 71) % 430 + static_cast<int>(6 * std::sin(phase));
      const int y = 338 + (i * 47) % 172 + static_cast<int>(8 * std::cos(phase * .7));
      const double light = .5 + .5 * std::sin(phase * 1.6);
      if (light > .28) cFill(x, y, 1, 1, 0xfffbf2d0);
      if (light > .82) cFill(x + 1, y, 1, 1, 0xffefc15f);
    }

    if (!drawArt("menu_title", 45, 60, 406, 246))
      cText(91, 209, "Radiant Realms", 0xffffdf86, true, 4);
    const auto& map = MainMenu::Map;
    const auto& editor = MainMenu::Editor;
    const auto hover = MainMenu::hit(uiMouseX(), uiMouseY());
    const int lift = hover == MainMenu::Choice::Map ? (menu.pressed == hover ? -2 : 2) : 0;
    if (!drawArt("menu_map", map.x, map.y - lift, map.w, map.h)) {
      cFill(map.x, map.y - lift, map.w, map.h, 0xffffcd48);
      cText(map.x + 90, map.y + 31 - lift, "World Map", 0xff431e18, false, 2);
    }
    const int liftEditor = hover == MainMenu::Choice::Editor ? (menu.pressed == hover ? -2 : 2) : 0;
    if (!drawArt("menu_editor", editor.x, editor.y - liftEditor, editor.w, editor.h)) {
      cFill(editor.x, editor.y - liftEditor, editor.w, editor.h, 0xff34405c);
      cText(editor.x + 74, editor.y + 34 - liftEditor, "Level Editor", 0xffffda85, false, 2);
    }
    presentFrame();
  }

  // Per-stage render timing, reported by RR_BENCH when a capture run exits.
  long long stageNs[3]{}; long long benchFrames{};
  void render(){if(!editing())reactToOutcome();
    const auto worldStart=std::chrono::steady_clock::now();
    drawWorld();
    const auto hudStart=std::chrono::steady_clock::now();
    if (editing()) drawEditor();
    else {
      drawHud();
      if (editor) editorButton({EditorUI::Back, EditorAction::Menu, "Back to editor [Esc]"});
    }
    const auto presentStart=std::chrono::steady_clock::now();
    presentFrame();
    const auto end=std::chrono::steady_clock::now();
    stageNs[0]+=std::chrono::duration_cast<std::chrono::nanoseconds>(hudStart-worldStart).count();
    stageNs[1]+=std::chrono::duration_cast<std::chrono::nanoseconds>(presentStart-hudStart).count();
    stageNs[2]+=std::chrono::duration_cast<std::chrono::nanoseconds>(end-presentStart).count();
    ++benchFrames;}
  void overlayCard(const char*title,const char*subtitle){rect(uiW/2-255,uiH/2-250,510,500,"#282933","#b99a67");rect(uiW/2-255,uiH/2-250,510,58,"#37323b","#b99a67");text(uiW/2-224,uiH/2-214,title,"#f1d28c");text(uiW/2-224,uiH/2-195,subtitle,"#c2b9a8");}
  void drawTechMenu(){overlayCard("ROYAL CODEX","Click a technology or press 1-9 | Escape closes");int y=uiH/2-157;for(int i=0;i<9;++i){Technology t=TechList[i];const bool done=game.researched(t);const char*shade=done?"#84b57b":"#e8dcc4";text(uiW/2-220,y,"["+std::to_string(i+1)+"]  "+std::string(TechNames[i])+(done?"  (DONE)":""),shade);y+=36;}text(uiW/2-220,uiH/2+186,"Sanctum and Prismatic Rites require Keep Tier II; troop recipes need their blueprint.","#aaa79d");}

  void drawHelp(){overlayCard("FRONTIER FIELD GUIDE","Controls and strategy");const char*rows[]={"WASD / arrows     Pan camera; wheel zooms around the pointer.","Left-click           Select units, place buildings, or cast the Flare.","Right-click          Move selected troops; click enemies to engage.","1-0                   Select building placement; Escape cancels.","V / R / K / E       Train villagers, spearmen, knights, archers.","M / P                 Train Sunweavers and Prism Paladins.","F / Z / X / Q         Army select / move / attack / Solar Flare.","T / U / J             Research / upgrade / field guide.","Space                  Pause. F1-F5 assign worker resource roles.","Explore outward: fog hides enemy camps until your scouts approach.","Villagers gather finite nearby deposits and return to settlement.","Winter freezes lakes; rain and snow reduce vision."};int y=uiH/2-155;for(auto row:rows){text(uiW/2-222,y,row,"#ded6c5");y+=27;}text(uiW/2-220,uiH/2+188,"Press Escape or J to close.","#e7c978");}
  void drawRelicMenu(){overlayCard("CHOOSE A RELIC","Choose one permanent boon for this realm");const auto&choices=game.relicChoices();for(size_t i=0;i<choices.size();++i){const int y=uiH/2-153+static_cast<int>(i)*84;text(uiW/2-220,y,"["+std::to_string(i+1)+"]  "+relicName(choices[i]),"#f0d48a");text(uiW/2-185,y+24,relicDescription(choices[i]),"#d5d0c5");}text(uiW/2-220,uiH/2+181,"Choice pauses the realm until selected.","#aaa79d");}
  void drawMerchantMenu(){overlayCard("WANDERING MERCHANT","Trade goods from the caravan trailer | Escape closes");const auto&offers=game.merchantOffers();int y=uiH/2-145;for(size_t i=0;i<offers.size();++i){text(uiW/2-220,y,"["+std::to_string(i+1)+"]  "+std::string(offers[i].label),"#f0d48a");y+=48;}text(uiW/2-220,uiH/2+186,"Press 1-5 to trade with the merchant caravan.","#aaa79d");}
  std::string relicDescription(Relic r)const{switch(r){case Relic::VanguardBanner:return "Spearmen and Knights deal +5 damage.";case Relic::SunfeatherQuiver:return "Archers, Mages and towers attack faster.";case Relic::GoldenHarvest:return "Villagers carry more from each resource node.";case Relic::Hearthstone:return "+8 population capacity.";case Relic::LionheartCrest:return "Melee troops regenerate health over time.";case Relic::ArclandsConduit:return "Solar Flare recharges faster.";case Relic::RadiantPrism:return "Your troops and towers deal bonus damage.";}return "";}
  void keyDown(RRKeyEvent&e){const RRKeySym k=rrKeySymbol(&e,0);const bool shift=(e.state&ShiftMask)!=0;
    if(k==RRKey_Tab){dockTab=(dockTab+1)%3;return;}
    if((e.state&ControlMask)&&(k=='m'||k=='M')){setAudioMuted(!audioMuted());if(!audioMuted())uiAudio().playClick();return;}
    if(k==RRKey_w||k==RRKey_Up)panUp=true;
    if(k==RRKey_s||k==RRKey_Down)panDown=true;
    if(k==RRKey_a||k==RRKey_Left)panLeft=true;
    if(k==RRKey_d||k==RRKey_Right)panRight=true;
    if(e.keycode&&e.type==KeyPress&&e.state&ControlMask)return;
    if(game.relicChoicePending()){if(k>=RRKey_1&&k<=RRKey_3){int i=static_cast<int>(k-RRKey_1);if(i<static_cast<int>(game.relicChoices().size()))game.chooseRelic(game.relicChoices()[i]);}return;}
    if(techMenu){if(k>=RRKey_1&&k<=RRKey_9)useTech(static_cast<int>(k-RRKey_1));else if(k==RRKey_Escape||k==RRKey_t)techMenu=false;return;}

    if(merchantMenu){if(k>=RRKey_1&&k<=RRKey_5)game.tradeWithMerchant(static_cast<int>(k-RRKey_1));else if(k==RRKey_Escape||k==RRKey_l||k==RRKey_L)merchantMenu=false;return;}
    if(helpMenu){if(k==RRKey_Escape||k==RRKey_j||k==RRKey_question)helpMenu=false;return;}
    if(game.won()||game.defeated()){
      if(k==RRKey_Return||k==RRKey_KP_Enter){
        if (editor) game.startLevel(editor->document.level(), LevelMode::Play);
        else game.restart();
        centerOnKeep();
      }
      return;
    }
    if(k==RRKey_Escape){placing=flareMode=attackMode=moveMode=rallyMode=false;game.clearSelection();}
    else if(k==RRKey_space)game.togglePause();else if(k==RRKey_plus||k==RRKey_equal||k==RRKey_minus)game.toggleSpeed();else if(k==RRKey_y||k==RRKey_Y)game.callWaveEarly();else if(k==RRKey_h||k==RRKey_H)centerOnKeep();else if(k==RRKey_t||k==RRKey_T){techMenu=true;rallyMode=moveMode=attackMode=false;}else if(k==RRKey_j||k==RRKey_J||k==RRKey_question){helpMenu=true;rallyMode=moveMode=attackMode=false;}else if((k==RRKey_l||k==RRKey_L)&&game.merchantPresent()){merchantMenu=!merchantMenu;techMenu=helpMenu=rallyMode=moveMode=attackMode=false;}
    else if(k==RRKey_u||k==RRKey_U)game.upgradeKeep();else if(k==RRKey_f||k==RRKey_F)game.selectArmy();else if(k==RRKey_z||k==RRKey_Z){if(game.selectedCount()==0)game.selectArmy();moveMode=!moveMode;placing=flareMode=attackMode=rallyMode=false;}else if(k==RRKey_x||k==RRKey_X){if(game.selectedCount()==0)game.selectArmy();attackMode=!attackMode;placing=flareMode=moveMode=rallyMode=false;}
    else if(k==RRKey_q||k==RRKey_Q){const bool hasReadyWarden=game.heroCooldown()<=0&&std::any_of(game.units().begin(),game.units().end(),[](const Unit&u){return u.faction==Faction::Player&&u.kind==UnitKind::Warden;});if(hasReadyWarden){flareMode=!flareMode;placing=attackMode=moveMode=rallyMode=false;}}
    else if(k==RRKey_g||k==RRKey_G)game.setArmyStance(ArmyStance::Aggressive);else if(k==RRKey_b||k==RRKey_B)game.setArmyStance(ArmyStance::Hold);else if(k==RRKey_n||k==RRKey_N)game.setArmyStance(ArmyStance::Defend);
    else if((k==RRKey_r||k==RRKey_R)&&shift){if(game.canSetRallyPoint(game.selectedBuildingId())){rallyMode=true;placing=flareMode=attackMode=moveMode=false;}}else if(k==RRKey_v||k==RRKey_V)game.recruit(UnitKind::Villager);else if(k==RRKey_r||k==RRKey_R)game.recruit(UnitKind::Spearman);else if(k==RRKey_k||k==RRKey_K)game.recruit(UnitKind::Swordsman);else if(k==RRKey_e||k==RRKey_E)game.recruit(UnitKind::Archer);else if(k==RRKey_m||k==RRKey_M)game.recruit(UnitKind::Sunweaver);else if(k==RRKey_p||k==RRKey_P)game.recruit(UnitKind::PrismPaladin);
    else if(k>=RRKey_1&&k<=RRKey_9)togglePlacement(BuildKeys[static_cast<int>(k-RRKey_1)]);else if(k==RRKey_0)togglePlacement(BuildKeys[9]);
    else if(k>=RRKey_F1&&k<=RRKey_F5){const int i=static_cast<int>(k-RRKey_F1);const WorkerRole role=static_cast<WorkerRole>(i+1);game.assignWorkerRole(role,shift?-1:1);}
    else if(k==RRKey_bracketleft)game.adjustWorkerRole(selectedRole,-1);else if(k==RRKey_bracketright)game.adjustWorkerRole(selectedRole,1);
  }
  void keyUp(RRKeyEvent&e){const RRKeySym k=rrKeySymbol(&e,0);if(k==RRKey_w||k==RRKey_Up)panUp=false;if(k==RRKey_s||k==RRKey_Down)panDown=false;if(k==RRKey_a||k==RRKey_Left)panLeft=false;if(k==RRKey_d||k==RRKey_Right)panRight=false;}
  void click(int x,int y,unsigned state){const int bx=uiW-12-196;rallyMode=false;worldAt(static_cast<int>(x*blitScale()),static_cast<int>(y*blitScale()));if(game.relicChoicePending()){if(y>=uiH/2-180&&y<uiH/2+100){const int i=(y-(uiH/2-153))/84;if(i>=0&&i<static_cast<int>(game.relicChoices().size()))game.chooseRelic(game.relicChoices()[i]);}return;}if(techMenu){const int first=uiH/2-157;if(x>=uiW/2-235&&x<=uiW/2+235&&y>=first-12&&y<first+9*36){const int row=(y-first+18)/36;if(row>=0&&row<9)useTech(row);}else if(y<uiH/2-250||y>uiH/2+250||x<uiW/2-255||x>uiW/2+255)techMenu=false;return;}if(merchantMenu){const int first=uiH/2-145;if(x>=uiW/2-235&&x<=uiW/2+235&&y>=first-16&&y<first+static_cast<int>(game.merchantOffers().size())*48){const int row=(y-first+16)/48;game.tradeWithMerchant(row);}else if(y<uiH/2-250||y>uiH/2+250||x<uiW/2-255||x>uiW/2+255)merchantMenu=false;return;}if(helpMenu){if(y<uiH/2-250||y>uiH/2+250||x<uiW/2-255||x>uiW/2+255)helpMenu=false;return;}if(y<HEADER){if(y>=10&&y<34){if(x>=bx&&x<bx+44)game.togglePause();else if(x>=bx+48&&x<bx+78)game.toggleSpeed();else if(x>=bx+82&&x<bx+116&&!game.paused()&&!game.won()&&!game.defeated())game.callWaveEarly();else if(x>=bx+120&&x<bx+154){setAudioMuted(!audioMuted());if(!audioMuted())uiAudio().playClick();}else if(x>=bx+158&&x<bx+184)helpMenu=true;}return;}if(onMinimap(x,y)){panFromMinimap(x,y);minimapDragging=true;return;}
    {const int mapW=196,px=uiW-mapW-24,py=HEADER+118,buttonY=py+104+8;if(y>=buttonY&&y<buttonY+18&&x>=px&&x<px+126){if(x<px+64)centerOnKeep();else if(x<px+96)zoomAt(uiW/2,uiH/2,1/1.15);else zoomAt(uiW/2,uiH/2,1.15);return;}}{const int dockW=std::min(uiW-2*24,980),dockX=(uiW-dockW)/2,dockY=uiH-130,dockH=118;if(y>=dockY&&y<dockY+dockH){if(y<dockY+27){const int i=(x-dockX-10)/84;if(i>=0&&i<3&&(x-dockX-10)%84<78){dockTab=i;uiAudio().playClick();}}else if(y>=dockY+32&&y<dockY+78){if(dockTab==0){const int slotW=(dockW-24-70)/8;if(x>=dockX+dockW-78&&x<dockX+dockW-12)togglePlacement(BuildingKind::LumberCamp);else{const int i=(x-dockX-12)/slotW;if(i>=0&&i<8&&(x-dockX-12)%slotW<slotW-4)togglePlacement(BuildKeys[i]);}}else if(dockTab==1){const int slotW=(dockW-24)/6;const int i=(x-dockX-12)/slotW;if(i>=0&&i<6&&(x-dockX-12)%slotW<slotW-6){placing=flareMode=attackMode=moveMode=rallyMode=false;game.recruit(TrainKeys[i]);}}else{const int slotW=(dockW-24)/9;const int i=(x-dockX-12)/slotW;if(i>=0&&i<9&&(x-dockX-12)%slotW<slotW-4)useTech(i);}}return;}}
    if(y>=uiH-24){return;}if(y<HEADER+16)return;
    if(x<264&&y>=HEADER+16&&y<HEADER+164)return;
    if(x>=uiW-232&&y>=HEADER+16&&y<HEADER+80)return;
    if(x>=24&&x<24+288&&y>=ViewH-278&&y<ViewH-150)return;
    if(flareMode){game.solarFlare(mouseWX,mouseWY);flareMode=false;return;}if(placing){if(game.place(placement,mouseWX,mouseWY)&&(!(state&ShiftMask)||!game.canAfford(placement)))placing=false;}else{const Unit*hit=nullptr;double nearest=24;for(const auto&u:game.units())if(u.faction==Faction::Player&&visible(u.x,u.y)){const double d=std::hypot(mouseWX-u.x,mouseWY-u.y);if(d<nearest){nearest=d;hit=&u;}}bool sameKind=false;if(hit){const auto now=std::chrono::steady_clock::now();sameKind=hasLastUnitClick&&hit->kind==lastUnitKind&&std::chrono::duration_cast<std::chrono::milliseconds>(now-lastUnitClick).count()<320;lastUnitClick=now;lastUnitKind=hit->kind;hasLastUnitClick=true;}game.selectAt(mouseWX,mouseWY,state&ShiftMask,sameKind);}}
};
}

int runFrontend() {
  SoundEngine& gameAudio=uiAudio();
  RRDisplay* display=rrOpenDisplay(nullptr);
  if(!display){std::cerr<<"Could not initialize the game display.\n";return 1;}
  const int screen=rrDefaultScreen(display);
  RRWindow window=rrCreateWindow(display,rrRootWindow(display,screen),40,40,ViewW,ViewH,1,rrBlack(display,screen),rrBlack(display,screen));
  if(!window){std::cerr<<"Could not create the SDL_GPU game window: "<<SDL_GetError()<<"\n";rrCloseDisplay(display);return 1;}
  rrSetWindowTitle(display,window,"Radiant Realms - Arc Lands");
  rrSelectInput(display,window,ExposureMask|KeyPressMask|KeyReleaseMask|ButtonPressMask|ButtonReleaseMask|PointerMotionMask|StructureNotifyMask);
  RRAtom wmDelete=rrQuitToken(display,"WM_DELETE_WINDOW",False);rrRegisterQuit(display,window,&wmDelete,1);
  RRSizeHints hints{};hints.flags=PMinSize;hints.min_width=DesignW;hints.min_height=DesignH;rrSetMinimumSize(display,window,&hints);
  rrShowWindow(display,window);
  StudioSplash studioSplash;
  if (!std::getenv("RR_SCREENSHOT")) beginStudioSplash(studioSplash, display, window);
  Frontend ui(display,screen,window);
  if(!ui.graphicsReady){
    std::cerr<<"Could not initialize the required SDL_GPU scene renderer.\n";
    studioSplash.renderer.reset();
    ui.shutdownGraphics();rrDestroyWindow(display,window);rrCloseDisplay(display);return 1;
  }
  gameAudio.open();
  if (studioSplash.renderer) {
    finishStudioSplash(studioSplash, display, window);
    SDL_WaitForGPUIdle(display->gpu);
    studioSplash.renderer.reset();
  }
  bool running=true;
  auto previous=std::chrono::steady_clock::now(),lastSave=previous;
  while(running && !ui.exitRequested){
    const auto frameStart=std::chrono::steady_clock::now();
    while(rrPollEvents(display)){
      RRUiEvent e;rrNextEvent(display,&e);
      if(e.type==ClientMessage&&static_cast<RRAtom>(e.xclient.data.l[0])==wmDelete){
        if (ui.editor && ui.editor->document.dirty()) {
          if (ui.editor->testing) ui.endPlaytest();
          ui.editorResult(ui.editor->act(EditorAction::Quit));
        } else running=false;
      }
      else if(e.type==ConfigureNotify){if(e.xconfigure.width!=ViewW||e.xconfigure.height!=ViewH)ui.resizeView(e.xconfigure.width,e.xconfigure.height);}
      else if(ui.menu.active())ui.menuInput(e);
      else if(ui.editing())ui.editorInput(e);
      else if(ui.editor && ((e.type==KeyPress && e.xkey.keycode==RRKey_Escape) ||
              (e.type==ButtonPress && e.xbutton.button==Button1 &&
               EditorUI::hit(EditorUI::Back,ui.canvasX(e.xbutton.x),ui.canvasY(e.xbutton.y)))))ui.endPlaytest();
      else if(e.type==KeyPress)ui.keyDown(e.xkey);
      else if(e.type==KeyRelease){RRUiEvent next{};if(rrPollEvents(display)&&rrPeekEvent(display,&next)&&next.type==KeyPress&&next.xkey.keycode==e.xkey.keycode&&next.xkey.time==e.xkey.time){rrNextEvent(display,&next);continue;}ui.keyUp(e.xkey);}
      else if(e.type==ButtonPress){
        if(e.xbutton.button==Button4)ui.zoomAt(e.xbutton.x,e.xbutton.y,1.15);
        else if(e.xbutton.button==Button5)ui.zoomAt(e.xbutton.x,e.xbutton.y,1/1.15);
        else if(e.xbutton.button==Button3){const bool onMap=ui.onMinimap(ui.uiMouseX(),ui.uiMouseY());const bool inWorld=ui.inWorldScreen(e.xbutton.x,e.xbutton.y);if(inWorld&&!onMap&&!ui.techMenu&&!ui.helpMenu&&!ui.game.relicChoicePending()&&!ui.placing&&!ui.flareMode){ui.worldAt(e.xbutton.x,e.xbutton.y);if(ui.rallyMode){if(ui.game.setRallyPoint(ui.game.selectedBuildingId(),ui.mouseWX,ui.mouseWY))ui.rallyMode=false;}else ui.game.command(ui.mouseWX,ui.mouseWY,ui.attackMode,ui.moveMode);ui.attackMode=ui.moveMode=false;}}
        else if(e.xbutton.button==Button2||(e.xbutton.button==Button1&&(e.xbutton.state&Mod1Mask))){ui.dragging=true;ui.lastX=e.xbutton.x;ui.lastY=e.xbutton.y;}
        else if(e.xbutton.button==Button1){ui.worldAt(e.xbutton.x,e.xbutton.y);ui.selectDragging=true;ui.selectStartX=e.xbutton.x;ui.selectStartY=e.xbutton.y;ui.selectStartWX=ui.mouseWX;ui.selectStartWY=ui.mousePlaneY;}
      }
      else if(e.type==ButtonRelease){
        if(e.xbutton.button==Button2)ui.dragging=false;
        if(e.xbutton.button==Button1&&ui.minimapDragging)ui.minimapDragging=false;
        if(e.xbutton.button==Button1){
          ui.dragging=false;ui.worldAt(e.xbutton.x,e.xbutton.y);
          if(ui.selectDragging){
            const bool box=std::abs(e.xbutton.x-ui.selectStartX)>7||std::abs(e.xbutton.y-ui.selectStartY)>7;
            const int hx=ui.uiMouseX(),hy=ui.uiMouseY();const bool inWorld=ui.inWorldScreen(e.xbutton.x,e.xbutton.y)&&!ui.onMinimap(hx,hy);
            const bool startInWorld=ui.inWorldScreen(ui.selectStartX,ui.selectStartY)&&!ui.onMinimap(ui.canvasX(ui.selectStartX),ui.canvasY(ui.selectStartY));
            if((ui.moveMode||ui.attackMode)&&inWorld&&(!box||startInWorld)&&!ui.placing&&!ui.flareMode&&!ui.techMenu&&!ui.helpMenu&&!ui.game.relicChoicePending()){ui.worldAt(e.xbutton.x,e.xbutton.y);ui.game.command(ui.mouseWX,ui.mouseWY,ui.attackMode,ui.moveMode);ui.attackMode=ui.moveMode=false;}
            else if(box){if(startInWorld&&inWorld&&!ui.placing&&!ui.flareMode&&!ui.techMenu&&!ui.helpMenu&&!ui.game.relicChoicePending())ui.game.selectRectangle(ui.selectStartWX,ui.selectStartWY,ui.mouseWX,ui.mousePlaneY,(e.xbutton.state&ShiftMask)!=0);}
            else if(ui.game.relicChoicePending()||ui.techMenu||ui.helpMenu)
              ui.click(static_cast<int>((hx-ui.uiOffX)/ui.u),static_cast<int>((hy-ui.uiOffY)/ui.u),e.xbutton.state);
            else if(!ui.compactHudClick(hx,hy,e.xbutton.state))ui.worldClick(hx,hy,e.xbutton.state);
          }
          ui.selectDragging=false;
        }
      }
      else if(e.type==MotionNotify){
        if(ui.mouseX!=e.xmotion.x||ui.mouseY!=e.xmotion.y){ui.mouseX=e.xmotion.x;ui.mouseY=e.xmotion.y;}
        if(ui.dragging){const double z=ui.viewZoom()*ui.blitScale();ui.camX-=(e.xmotion.x-ui.lastX)/z;ui.camY-=(e.xmotion.y-ui.lastY)/z;ui.lastX=e.xmotion.x;ui.lastY=e.xmotion.y;ui.camVX=0;ui.camVY=0;}
        ui.worldAt(e.xmotion.x,e.xmotion.y);
        if(ui.minimapDragging)ui.panFromMinimap(ui.uiMouseX(),ui.uiMouseY());
      }
    }
    const auto now=std::chrono::steady_clock::now();const double dt=std::chrono::duration<double>(now-previous).count();previous=now;
    if (ui.menu.active()) {
      lastSave = now;
      if (ui.menu.choice == MainMenu::Choice::Map) ui.drawWorldMap();
      else ui.drawMainMenu();
    } else {
      // Smooth, inertial camera: ease the camera velocity toward the input
      // direction so panning glides into motion and settles instead of snapping.
      // The zoom stays at integer steps (pixel-perfect / crisp); only the motion
      // is eased, which is what makes the view feel smooth.
      ui.panDirX=static_cast<double>(static_cast<int>(ui.panRight)-static_cast<int>(ui.panLeft));
      ui.panDirY=static_cast<double>(static_cast<int>(ui.panDown)-static_cast<int>(ui.panUp));
      if (!ui.editing()) ui.edgePan();
      if(ui.panDirX!=0&&ui.panDirY!=0){ui.panDirX*=0.70710678;ui.panDirY*=0.70710678;}
      const double panSpeed=560.0/ui.zoom;
      const double targetVX=ui.panDirX*panSpeed,targetVY=ui.panDirY*panSpeed;
      const double k=1.0-std::exp(-std::min(dt,.05)*9.0);
      ui.camVX+=(targetVX-ui.camVX)*k;
      ui.camVY+=(targetVY-ui.camVY)*k;
      ui.camX+=ui.camVX*std::min(dt,.05);
      ui.camY+=ui.camVY*std::min(dt,.05);
      ui.clampCamera();
      if (ui.editing()) {
        ui.paintEditor();
        ui.syncEditor();
      } else ui.game.update(std::min(dt,.05));
      gameAudio.serviceStream();
      if(!ui.editor && std::chrono::duration<double>(now-lastSave).count()>8){ui.game.save(ui.savePath);lastSave=now;}
      ui.render();
    }
#ifdef RR_HAS_SDL
    if(std::getenv("RR_SCREENSHOT")&&ui.shotFrames==0){
      // Optional synthetic click so offline captures can exercise panels/docks.
      if (const char* click = std::getenv("RR_SCREENSHOT_CLICK")) {
        int cx = 0, cy = 0;
        if (std::sscanf(click, "%d,%d", &cx, &cy) == 2) {
          ui.mouseX = static_cast<int>(cx * ui.blitScale() + ui.viewportOffsetX());
          ui.mouseY = static_cast<int>(cy * ui.blitScale() + ui.viewportOffsetY());
          if (ui.menu.active()) {
            ui.menu.button(ButtonPress, Button1, cx, cy);
            ui.menu.button(ButtonRelease, Button1, cx, cy);
            if (!ui.menu.active()) ui.launchChoice();
          } else if (ui.editing()) {
            for (int type : {ButtonPress, ButtonRelease}) {
              RRUiEvent ev{};
              ev.type = type;
              ev.xbutton = {type, Button1, 0, ui.mouseX, ui.mouseY};
              if (ui.editing()) ui.editorInput(ev);
            }
          } else ui.click(cx, cy, 0);
        }
      }
      if (const char* key = std::getenv("RR_SCREENSHOT_KEY")) {
        RRKeyEvent ev{};
        ev.type = KeyPress;
        ev.keycode = static_cast<unsigned>(std::toupper(static_cast<unsigned char>(key[0])));
        if (ui.menu.active()) {
          ui.menu.keyDown(ev.keycode);
          if (!ui.menu.active()) ui.launchChoice();
        } else if (ui.editing()) ui.editorResult(ui.editor->key(ev));
        else ui.keyDown(ev);
      }
      if (const char* advance = std::getenv("RR_SCREENSHOT_ADVANCE"); advance && !ui.menu.active() && !ui.editing()) {
        const double seconds = std::atof(advance);
        for (double t = 0; t < seconds; t += 1.0/20.0) ui.game.update(1.0/20.0);
        ui.centerOnKeep();
      }
    }
    if(std::getenv("RR_SCREENSHOT")){static const char*shotEnv=std::getenv("RR_SCREENSHOT_FRAMES");const int frames=shotEnv?std::max(1,std::atoi(shotEnv)):1;
      if(++ui.shotFrames>=frames){saveScreenshot(ui.gpuCanvas.get(),ui.canvasW,ui.canvasH);running=false;
        if(ui.benchFrames&&std::getenv("RR_BENCH"))std::cout<<"world "<<(ui.stageNs[0]/1000/ui.benchFrames)<<" hud "<<(ui.stageNs[1]/1000/ui.benchFrames)<<" present "<<(ui.stageNs[2]/1000/ui.benchFrames)<<" us/frame over "<<ui.benchFrames<<" frames\n";}}
#endif
    // VSync paces accelerated rendering; only cap frames when SDL_GPU cannot
    // enable swapchain synchronization.
    if(!display->vsync){const auto elapsed=std::chrono::steady_clock::now()-frameStart;const auto target=std::chrono::duration<double>(1.0/60.0);if(elapsed<target)SDL_DelayPrecise(static_cast<Uint64>((target-elapsed).count()*1'000'000'000.0));}
  }
  // Preserve first-run save creation, but never rewrite a campaign from the menu.
  std::error_code error;
  if (!ui.game.authored() && (!ui.menu.active() || (!std::getenv("RR_SCREENSHOT") && !std::filesystem::exists(ui.savePath, error) && !error)))
    ui.game.save(ui.savePath);
  gameAudio.close();ui.shutdownGraphics();rrDestroyWindow(display,window);rrCloseDisplay(display);return 0;
}

} // namespace radiant
