#include "radiant/engine.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <iostream>
#include <thread>
#include <string>
#ifdef RR_HAS_X11
#include <X11/Xlib.h>
#include <X11/keysym.h>
#include <unordered_map>
#endif

using namespace radiant;

#ifndef RR_HAS_X11
int main() {
  Engine game;
  std::cout << "Radiant Realms — Frontier prototype (terminal mode)\n"
            << "This build was compiled without X11. Build on a desktop Linux system for the windowed game.\n"
            << "Core simulation initialized: " << game.width() << "x" << game.height() << " tiles, "
            << game.units().size() << " starting units, " << game.nodes().size() << " finite resource deposits.\n";
  return 0;
}
#else
namespace {
constexpr int WindowW = 1280, WindowH = 800;
struct Frontend {
  Display* display{}; Window window{}; GC gc{}; int screen{};
  Engine game;
  double camX{}, camY{}, zoom{1.0};
  bool dragging{}, attackMode{};
  bool panUp{}, panDown{}, panLeft{}, panRight{};
  int lastX{}, lastY{};
  BuildingKind* placementPtr{};
  BuildingKind placement{BuildingKind::LumberCamp}; bool placing{};
  std::unordered_map<std::string, unsigned long> colors;

  explicit Frontend(Display* d, int s, Window w, GC g) : display(d), window(w), gc(g), screen(s) {
    const auto it=std::find_if(game.buildings().begin(),game.buildings().end(),[](const Building& b){return b.kind==BuildingKind::Keep;});
    camX=it->x-WindowW*.50; camY=it->y-WindowH*.53;
  }
  unsigned long color(const std::string& hex) {
    auto it=colors.find(hex); if(it!=colors.end()) return it->second;
    XColor c{}; Colormap cmap=DefaultColormap(display,screen);
    if(!XParseColor(display,cmap,hex.c_str(),&c) || !XAllocColor(display,cmap,&c)) return BlackPixel(display,screen);
    colors[hex]=c.pixel; return c.pixel;
  }
  void rect(int x,int y,int w,int h,const char* fill,const char* stroke=nullptr) {
    XSetForeground(display,gc,color(fill)); XFillRectangle(display,window,gc,x,y,std::max(1,w),std::max(1,h));
    if(stroke){XSetForeground(display,gc,color(stroke));XDrawRectangle(display,window,gc,x,y,std::max(1,w),std::max(1,h));}
  }
  void text(int x,int y,const std::string& s,const char* shade="#f2e5c5") {
    XSetForeground(display,gc,color(shade)); XDrawString(display,window,gc,x,y,s.c_str(),static_cast<int>(s.size()));
  }
  void line(int x1,int y1,int x2,int y2,const char* shade) {XSetForeground(display,gc,color(shade));XDrawLine(display,window,gc,x1,y1,x2,y2);}
  bool visibleAt(double wx,double wy) const {const auto& t=game.tile(static_cast<int>(wx/TileSize),static_cast<int>(wy/TileSize));return t.visible;}
  bool seenAt(double wx,double wy) const {return game.tile(static_cast<int>(wx/TileSize),static_cast<int>(wy/TileSize)).seen;}
  void circle(int x,int y,int r,const char* fill,const char* outline) {
    XSetForeground(display,gc,color(fill));XFillArc(display,window,gc,x-r,y-r,r*2,r*2,0,360*64);
    XSetForeground(display,gc,color(outline));XDrawArc(display,window,gc,x-r,y-r,r*2,r*2,0,360*64);
  }
  void render() {
    rect(0,0,WindowW,WindowH,"#10141b");
    const double z=zoom;
    const int left=std::max(0,static_cast<int>(camX/TileSize)-1), top=std::max(0,static_cast<int>(camY/TileSize)-1);
    const int right=std::min(game.width(),static_cast<int>((camX+WindowW/z)/TileSize)+2), bottom=std::min(game.height(),static_cast<int>((camY+WindowH/z)/TileSize)+2);
    for(int ty=top;ty<bottom;++ty) for(int tx=left;tx<right;++tx) {
      const auto& t=game.tile(tx,ty); const int sx=static_cast<int>((tx*TileSize-camX)*z), sy=static_cast<int>((ty*TileSize-camY)*z), sz=static_cast<int>(TileSize*z+1);
      if(!t.seen){rect(sx,sy,sz,sz,"#080a10");continue;}
      const char* c="#64864c";
      switch(t.terrain){case Terrain::Grass:c="#66844c";break;case Terrain::Meadow:c="#7c9951";break;case Terrain::Dirt:c="#98764d";break;case Terrain::Water:c=game.winter()?"#9dbac0":"#365d71";break;case Terrain::Hill:c="#849052";break;case Terrain::Cliff:c="#71614e";break;case Terrain::Sand:c="#b69b66";break;}
      if(!t.visible) c="#343c37";
      rect(sx,sy,sz,sz,c);
      if(t.visible && t.terrain==Terrain::Hill){rect(sx+sz/4,sy+sz/5,sz/2,sz/2,"#99a45b","#313b31");}
      if(t.visible && t.terrain==Terrain::Water && (tx+ty)%3==0) line(sx+4,sy+sz/2,sx+sz-4,sy+sz/2,"#62869a");
      if(t.visible && t.terrain!=Terrain::Water && (tx*7+ty*3)%6==0) rect(sx+sz/2,sy+sz/2,2,2,"#a6a66b");
    }
    if(game.weather()!=Weather::Clear){
      const double phase=game.elapsed()*38.0;
      for(int i=0;i<72;++i){const int x=(i*173+static_cast<int>(phase*(game.weather()==Weather::Rain?2:0.35)))%WindowW;const int y=(i*97+static_cast<int>(phase*2.1))%WindowH;if(y>98&&y<WindowH-110){if(game.weather()==Weather::Rain)line(x,y,x-3,y+8,"#a6bac0");else rect(x,y,2,2,"#e5eadb");}}
    }
    for(const auto& n:game.nodes()) if(n.amount>0 && visibleAt(n.x,n.y)) {
      const int x=static_cast<int>((n.x-camX)*z),y=static_cast<int>((n.y-camY)*z),r=std::max(3,static_cast<int>(6*z));
      switch(n.kind){case NodeKind::Tree:rect(x-r/2,y-r,r,r*2,"#31503c","#202d2b");circle(x,y-r/2,r/2,"#477246","#202d2b");break;
        case NodeKind::Stone:rect(x-r,y-r/2,r*2,r,"#929393","#3b4142");break;
        case NodeKind::Berry:circle(x,y,r,"#c75a55","#533947");break;case NodeKind::Gold:circle(x,y,r,"#e7bd51","#594b35");break;}
    }
    for(const auto& b:game.buildings()) {
      if(!visibleAt(b.x,b.y)) continue;
      const int w=static_cast<int>(b.width*TileSize*z*.72),h=static_cast<int>(b.height*TileSize*z*.62),x=static_cast<int>((b.x-camX)*z-w/2),y=static_cast<int>((b.y-camY)*z-h/2);
      const char* base=b.faction==Faction::Enemy?"#49364a":"#8a6846";
      switch(b.kind){case BuildingKind::Keep:base="#bd934e";break;case BuildingKind::Barracks:base="#95744b";break;case BuildingKind::Watchtower:base="#6a6674";break;case BuildingKind::Stronghold:base="#633d50";break;case BuildingKind::Cottage:base="#a87848";break;case BuildingKind::LumberCamp:base="#786348";break;}
      rect(x,y,w,h,b.buildProgress<1?"#625f56":base,"#28272b");
      rect(x+w/5,y+h/5,w*3/5,h/4,b.faction==Faction::Enemy?"#8c5261":"#d7b96c","#332c2d");
      if(b.buildProgress<1) rect(x,y+h+3,static_cast<int>(w*b.buildProgress),3,"#e2c66d");
      if(b.hp<b.maxHp){rect(x,y-6,w,4,"#362d31");rect(x,y-6,static_cast<int>(w*b.hp/b.maxHp),4,b.faction==Faction::Enemy?"#cc6b68":"#8fbd6a");}
    }
    for(const auto& u:game.units()) if(visibleAt(u.x,u.y)) {
      const int x=static_cast<int>((u.x-camX)*z),y=static_cast<int>((u.y-camY)*z),r=std::max(4,static_cast<int>((u.kind==UnitKind::Warden?8:6)*z));
      const char* fill=u.faction==Faction::Enemy?"#b2545a":u.kind==UnitKind::Warden?"#f0cb62":u.kind==UnitKind::Spearman?"#79a9b5":"#ded0a2";
      circle(x,y,r,fill,u.selected?"#fff0aa":"#292d31");
      if(u.selected){XSetForeground(display,gc,color("#f5da78"));XDrawArc(display,window,gc,x-r-3,y-r-3,(r+3)*2,(r+3)*2,0,360*64);}
      if(u.hp<u.maxHp){rect(x-r,y-r-5,r*2,3,"#30282d");rect(x-r,y-r-5,static_cast<int>(r*2*u.hp/u.maxHp),3,u.faction==Faction::Enemy?"#c45f57":"#92bd75");}
    }
    if(placing){const int x=static_cast<int>((mouseWorldX-camX)*z),y=static_cast<int>((mouseWorldY-camY)*z),sz=static_cast<int>(footprintSize(placement)*TileSize*z*.7);rect(x-sz/2,y-sz/2,sz,sz,"#cba959","#fff0a0");}
    drawHud();
    XFlush(display);
  }
  double mouseWorldX{},mouseWorldY{};
  int footprintSize(BuildingKind k) const {return (k==BuildingKind::Barracks||k==BuildingKind::Keep||k==BuildingKind::Stronghold)?3:2;}
  void drawHud() {
    rect(0,0,WindowW,66,"#20242c");rect(0,64,WindowW,2,"#d1aa63");
    text(22,28,"RADIANT REALMS", "#f2d17a");text(23,47,"FRONTIER CAMPAIGN  /  CHAPTER I", "#aaa89c");
    const auto& r=game.resources();
    text(355,29,"WOOD  "+std::to_string(r.wood),"#d7c194");text(480,29,"STONE  "+std::to_string(r.stone),"#c1c7c3");text(615,29,"FOOD  "+std::to_string(r.food),"#b9d17b");text(740,29,"GOLD  "+std::to_string(r.gold),"#efc35a");
    const int sec=static_cast<int>(game.elapsed());
    const std::string weather=game.weather()==Weather::Rain?"RAIN":game.weather()==Weather::Snow?"SNOW":"CLEAR";
    text(985,28,std::string(game.winter()?"WINTER":"SUMMER")+" · "+weather+"  /  "+std::to_string(sec/60)+":"+(sec%60<10?"0":"")+std::to_string(sec%60),"#d5d0bd");
    text(23,89,"WASD / ARROWS: PAN    WHEEL: ZOOM    LEFT CLICK: SELECT / PLACE    RIGHT CLICK: MOVE OR ATTACK", "#e0d3b4");
    // Small, unobtrusive map view.
    const int mx=WindowW-150,my=89,scale=2;rect(mx-5,my-5,game.width()*scale+10,game.height()*scale+10,"#171a20","#b8a277");
    for(int y=0;y<game.height();++y)for(int x=0;x<game.width();++x){const auto&t=game.tile(x,y);if(!t.seen)continue;rect(mx+x*scale,my+y*scale,scale,scale,t.visible?"#93a971":"#404942");}
    const int count=game.selectedCount();
    rect(0,WindowH-108,WindowW,108,"#20242c");rect(0,WindowH-110,WindowW,2,"#d1aa63");
    std::string action=placing?"Placement: "+name(placement)+"  — click a clear site (Esc cancels)":attackMode?"Attack order: right-click an enemy or destination":"Select a company and right-click to move. Explore the dark frontier.";
    text(24,WindowH-80,action,"#f0d48a");
    text(24,WindowH-52,"[1] Cottage  [2] Lumber Camp  [3] Barracks  [4] Watchtower     [V] Villager  [R] Spearman  [F] Army  [X] Attack", "#d7d1c3");
    text(24,WindowH-26,"[SPACE] Pause   [H] Keep   [ESC] Cancel   Selected: "+std::to_string(count)+"     Raid wave "+std::to_string(game.wave()+1)+" approaches periodically.","#a9a89f");
    if(game.paused()){rect(WindowW/2-100,WindowH/2-30,200,60,"#252a32","#f0d48a");text(WindowW/2-34,WindowH/2+5,"PAUSED","#f0d48a");}
    if(game.defeated()||game.won()){rect(WindowW/2-180,WindowH/2-52,360,104,"#252a32","#d1aa63");text(WindowW/2-120,WindowH/2-8,game.won()?"THE STRONGHOLD HAS FALLEN":"THE KEEP HAS FALLEN", "#f0d48a");text(WindowW/2-74,WindowH/2+22,"Press N to begin anew", "#e4dcc8");}
  }
  void panToKeep(){for(const auto& b:game.buildings())if(b.kind==BuildingKind::Keep){camX=b.x-WindowW*.5;camY=b.y-WindowH*.53;}}
  void key(XKeyEvent& e) {
    KeySym k=XLookupKeysym(&e,0);
    if(k==XK_w||k==XK_Up)panUp=true; if(k==XK_s||k==XK_Down)panDown=true;
    if(k==XK_a||k==XK_Left)panLeft=true; if(k==XK_d||k==XK_Right)panRight=true;
    if((k==XK_1)||(k==XK_2)||(k==XK_3)||(k==XK_4)){
      placing=true; attackMode=false;
      placement=k==XK_1?BuildingKind::Cottage:k==XK_2?BuildingKind::LumberCamp:k==XK_3?BuildingKind::Barracks:BuildingKind::Watchtower;
    } else if(k==XK_Escape){placing=false;attackMode=false;}
    else if(k==XK_v||k==XK_V)game.recruit(UnitKind::Villager);
    else if(k==XK_r||k==XK_R)game.recruit(UnitKind::Spearman);
    else if(k==XK_f||k==XK_F)game.selectArmy();
    else if(k==XK_x||k==XK_X){attackMode=!attackMode;placing=false;}
    else if(k==XK_space)game.togglePause();
    else if(k==XK_h||k==XK_H)panToKeep();
    else if(k==XK_n||k==XK_N){if(game.won()||game.defeated()){game.restart();panToKeep();}}
  }
  void keyUp(XKeyEvent& e) {
    const KeySym k=XLookupKeysym(&e,0);
    if(k==XK_w||k==XK_Up)panUp=false; if(k==XK_s||k==XK_Down)panDown=false;
    if(k==XK_a||k==XK_Left)panLeft=false; if(k==XK_d||k==XK_Right)panRight=false;
  }
  void mouseWorld(int x,int y){mouseWorldX=camX+x/zoom;mouseWorldY=camY+y/zoom;}
};
}

int main() {
  Display* display=XOpenDisplay(nullptr);
  if(!display){std::cerr<<"Could not open X display. Install X11 or run the terminal build.\n";return 1;}
  const int screen=DefaultScreen(display);
  Window window=XCreateSimpleWindow(display,RootWindow(display,screen),40,40,WindowW,WindowH,1,BlackPixel(display,screen),BlackPixel(display,screen));
  XStoreName(display,window,"Radiant Realms — Frontier Campaign");
  XSelectInput(display,window,ExposureMask|KeyPressMask|KeyReleaseMask|ButtonPressMask|ButtonReleaseMask|PointerMotionMask|StructureNotifyMask);
  Atom wmDelete=XInternAtom(display,"WM_DELETE_WINDOW",False);XSetWMProtocols(display,window,&wmDelete,1);
  GC gc=XCreateGC(display,window,0,nullptr);XMapWindow(display,window);
  Frontend ui(display,screen,window,gc);bool running=true;auto previous=std::chrono::steady_clock::now();
  while(running){
    while(XPending(display)){XEvent e;XNextEvent(display,&e);
      if(e.type==ClientMessage&&static_cast<Atom>(e.xclient.data.l[0])==wmDelete)running=false;
      else if(e.type==KeyPress)ui.key(e.xkey);
      else if(e.type==KeyRelease)ui.keyUp(e.xkey);
      else if(e.type==ButtonPress){
        ui.mouseWorld(e.xbutton.x,e.xbutton.y);
        if(e.xbutton.button==Button4)ui.zoom=std::min(2.25,ui.zoom*1.15);
        else if(e.xbutton.button==Button5)ui.zoom=std::max(.65,ui.zoom/1.15);
        else if(e.xbutton.button==Button2){ui.dragging=true;ui.lastX=e.xbutton.x;ui.lastY=e.xbutton.y;}
        else if(e.xbutton.button==Button1 && e.xbutton.y>98 && e.xbutton.y<WindowH-110){if(ui.placing){if(ui.game.place(ui.placement,ui.mouseWorldX,ui.mouseWorldY))ui.placing=false;}else ui.game.selectAt(ui.mouseWorldX,ui.mouseWorldY,e.xbutton.state&ShiftMask);}
        else if(e.xbutton.button==Button3 && e.xbutton.y>98 && e.xbutton.y<WindowH-110){ui.game.command(ui.mouseWorldX,ui.mouseWorldY,ui.attackMode);ui.attackMode=false;}
      }
      else if(e.type==ButtonRelease&&e.xbutton.button==Button2)ui.dragging=false;
      else if(e.type==MotionNotify){if(ui.dragging){ui.camX-=(e.xmotion.x-ui.lastX)/ui.zoom;ui.camY-=(e.xmotion.y-ui.lastY)/ui.zoom;ui.lastX=e.xmotion.x;ui.lastY=e.xmotion.y;}ui.mouseWorld(e.xmotion.x,e.xmotion.y);}
      else if(e.type==ConfigureNotify){/* Fixed reference viewport; OS may resize the window. */}
    }
    const auto now=std::chrono::steady_clock::now();const double dt=std::chrono::duration<double>(now-previous).count();previous=now;
    const double pan=470.0*std::min(dt,.05)/ui.zoom;
    ui.camX+=(static_cast<int>(ui.panRight)-static_cast<int>(ui.panLeft))*pan;
    ui.camY+=(static_cast<int>(ui.panDown)-static_cast<int>(ui.panUp))*pan;
    ui.game.update(std::min(dt,.05));ui.render();
    std::this_thread::sleep_for(std::chrono::milliseconds(16));
  }
  XFreeGC(display,gc);XDestroyWindow(display,window);XCloseDisplay(display);return 0;
}
#endif
