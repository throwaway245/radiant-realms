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
#ifdef RR_HAS_X11
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#ifdef RR_HAS_PNG_RENDER
#include <png.h>
#include <X11/extensions/Xrender.h>
#endif
#elif defined(RR_HAS_WIN32)
#include "radiant/win32_x11_compat.hpp"
#include <gdiplus.h>
#include <memory>
#endif

using namespace radiant;

#if !defined(RR_HAS_X11) && !defined(RR_HAS_WIN32)
int main() {
  Engine game;
  std::cout << "Radiant Realms - C++ campaign engine (headless build)\n"
            << "This build has no X11 frontend. Install X11 development libraries for the playable window.\n"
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

struct Frontend {
#ifdef RR_HAS_PNG_RENDER
  struct ArtImage{Pixmap pixmap{};int width{},height{};std::unordered_map<std::string,Picture> scaled;};
  std::unordered_map<std::string,ArtImage> artImages;Picture windowPicture{},artGhostMask{};XRenderPictFormat* argbFormat{};
#elif defined(RR_HAS_WIN32)
  struct ArtImage { std::unique_ptr<Gdiplus::Bitmap> bitmap; int width{},height{},cropX{},cropY{}; };
  std::unordered_map<std::string,ArtImage> artImages;
  ULONG_PTR gdiplusToken{};
#endif
  Display* display{}; Window window{}; GC gc{}; int screen{}; Engine game;
  double camX{},camY{},zoom{1},mouseWX{},mouseWY{};
  bool panUp{},panDown{},panLeft{},panRight{},dragging{},selectDragging{},attackMode{},moveMode{},placing{},flareMode{},rallyMode{};
  bool techMenu{},campaignMenu{},helpMenu{};
  BuildingKind placement{BuildingKind::LumberCamp}; WorkerRole selectedRole{WorkerRole::Wood};
  int lastX{},lastY{},selectStartX{},selectStartY{};double selectStartWX{},selectStartWY{};std::string savePath;std::unordered_map<std::string,unsigned long> colors;std::chrono::steady_clock::time_point lastUnitClick{};UnitKind lastUnitKind{UnitKind::Villager};bool hasLastUnitClick{};
  explicit Frontend(Display*d,int s,Window w,GC g):display(d),window(w),gc(g),screen(s),game(0,0,245){
    const auto path=saveFilePath();ensureParentDirectory(path);savePath=path.string();
#ifdef RR_HAS_PNG_RENDER
    const auto*visualFormat=XRenderFindVisualFormat(display,DefaultVisual(display,screen));if(visualFormat)windowPicture=XRenderCreatePicture(display,window,const_cast<XRenderPictFormat*>(visualFormat),0,nullptr);argbFormat=XRenderFindStandardFormat(display,PictStandardARGB32);XRenderColor ghostAlpha{65535,65535,65535,51000};artGhostMask=XRenderCreateSolidFill(display,&ghostAlpha);loadArt("fir_tree.png","fir_tree",false);loadArt("fir_tree.png","fir_tree_dim",true);loadArt("oak_tree.png","oak_tree",false);loadArt("oak_tree.png","oak_tree_dim",true);loadArt("stone_big.png","stone_big",false);loadArt("stone_big.png","stone_big_dim",true);loadArt("stone_small.png","stone_small",false);loadArt("stone_small.png","stone_small_dim",true);loadArt("hovel.png","cottage",false,0,0,0,0,true);loadArt("wagon.png","wagon",false);loadArt("crate.png","crate",false);loadArt("jar.png","jar",false);loadArt("mushroom.png","mushroom",false);for(int frame=0;frame<11;++frame){loadArt("citizen_idle.png",("worker_idle_"+std::to_string(frame)).c_str(),false,frame*19,0,19,27);loadArt("citizen_idle_2.png",("worker_alt_idle_"+std::to_string(frame)).c_str(),false,frame*19,0,19,27);}for(int frame=0;frame<8;++frame){loadArt("citizen_walk.png",("worker_walk_"+std::to_string(frame)).c_str(),false,frame*32,0,32,30);loadArt("citizen_walk_2.png",("worker_alt_walk_"+std::to_string(frame)).c_str(),false,frame*32,0,32,30);loadArt("spearknight_walk.png",("knight_walk_"+std::to_string(frame)).c_str(),false,frame*48,0,48,33);}for(int frame=0;frame<12;++frame)loadArt("spearknight_idle.png",("knight_idle_"+std::to_string(frame)).c_str(),false,frame*46,0,46,32);
#endif
#ifdef RR_HAS_WIN32
    Gdiplus::GdiplusStartupInput startup; Gdiplus::GdiplusStartup(&gdiplusToken,&startup,nullptr);
    loadArt("fir_tree.png","fir_tree",false);loadArt("fir_tree.png","fir_tree_dim",true);loadArt("oak_tree.png","oak_tree",false);loadArt("oak_tree.png","oak_tree_dim",true);loadArt("stone_big.png","stone_big",false);loadArt("stone_big.png","stone_big_dim",true);loadArt("stone_small.png","stone_small",false);loadArt("stone_small.png","stone_small_dim",true);loadArt("hovel.png","cottage",false,0,0,0,0,true);loadArt("wagon.png","wagon",false);loadArt("crate.png","crate",false);loadArt("jar.png","jar",false);loadArt("mushroom.png","mushroom",false);for(int frame=0;frame<11;++frame){loadArt("citizen_idle.png",("worker_idle_"+std::to_string(frame)).c_str(),false,frame*19,0,19,27);loadArt("citizen_idle_2.png",("worker_alt_idle_"+std::to_string(frame)).c_str(),false,frame*19,0,19,27);}for(int frame=0;frame<8;++frame){loadArt("citizen_walk.png",("worker_walk_"+std::to_string(frame)).c_str(),false,frame*32,0,32,30);loadArt("citizen_walk_2.png",("worker_alt_walk_"+std::to_string(frame)).c_str(),false,frame*32,0,32,30);loadArt("spearknight_walk.png",("knight_walk_"+std::to_string(frame)).c_str(),false,frame*48,0,48,33);}for(int frame=0;frame<12;++frame)loadArt("spearknight_idle.png",("knight_idle_"+std::to_string(frame)).c_str(),false,frame*46,0,46,32);
#endif
    if(!game.load(savePath))game.startRealm(1);centerOnKeep();
  }
  ~Frontend(){
#ifdef RR_HAS_PNG_RENDER
    for(auto&entry:artImages){for(const auto&scaled:entry.second.scaled)XRenderFreePicture(display,scaled.second);if(entry.second.pixmap)XFreePixmap(display,entry.second.pixmap);}if(windowPicture)XRenderFreePicture(display,windowPicture);if(artGhostMask)XRenderFreePicture(display,artGhostMask);
#elif defined(RR_HAS_WIN32)
    artImages.clear(); if(gdiplusToken) Gdiplus::GdiplusShutdown(gdiplusToken);
#endif
  }
#ifdef RR_HAS_PNG_RENDER
  bool loadArt(const char*file,const char*key,bool dim,int cropX=0,int cropY=0,int cropW=0,int cropH=0,bool hearth=false){if(!argbFormat)return false;png_image image{};image.version=PNG_IMAGE_VERSION;const std::string path=std::string(RR_ART_DIR)+"/"+file;if(!png_image_begin_read_from_file(&image,path.c_str()))return false;const int sourceW=static_cast<int>(image.width),sourceH=static_cast<int>(image.height);if(cropW<=0)cropW=sourceW;if(cropH<=0)cropH=sourceH;if(cropX<0||cropY<0||cropW<=0||cropH<=0||cropX+cropW>sourceW||cropY+cropH>sourceH){png_image_free(&image);return false;}image.format=PNG_FORMAT_RGBA;std::vector<png_byte> rgba(PNG_IMAGE_SIZE(image));if(!png_image_finish_read(&image,nullptr,rgba.data(),0,nullptr)){png_image_free(&image);return false;}const int w=cropW,h=cropH;Pixmap pixmap=XCreatePixmap(display,window,w,h,32);XImage*xi=XCreateImage(display,DefaultVisual(display,screen),32,ZPixmap,0,nullptr,w,h,32,0);if(!xi){XFreePixmap(display,pixmap);png_image_free(&image);return false;}xi->data=static_cast<char*>(std::calloc(static_cast<size_t>(xi->bytes_per_line),static_cast<size_t>(h)));if(!xi->data){XDestroyImage(xi);XFreePixmap(display,pixmap);png_image_free(&image);return false;}for(int y=0;y<h;++y)for(int x=0;x<w;++x){const size_t i=(static_cast<size_t>(y+cropY)*sourceW+(x+cropX))*4;unsigned r=rgba[i],g=rgba[i+1],b=rgba[i+2],a=rgba[i+3];if(dim){r=r*.48+34;g=g*.48+34;b=b*.48+38;}else if(hearth&&b>r+37&&g>r+13&&r<112){const unsigned oldR=r,oldB=b;r=std::min(255u,static_cast<unsigned>(oldR*.54+oldB*.54+49));g=std::min(255u,static_cast<unsigned>(g*.65+11));b=std::min(255u,static_cast<unsigned>(oldB*.32+16));}r=(r*a+127)/255;g=(g*a+127)/255;b=(b*a+127)/255;XPutPixel(xi,x,y,(a<<24)|(r<<16)|(g<<8)|b);}GC imageGc=XCreateGC(display,pixmap,0,nullptr);XPutImage(display,pixmap,imageGc,xi,0,0,0,0,w,h);XFreeGC(display,imageGc);XDestroyImage(xi);artImages[key]={pixmap,w,h,{}};png_image_free(&image);return true;}
  bool drawArt(const std::string&key,int x,int y,int w,int h,bool flip=false,double opacity=1.0){ auto it=artImages.find(key);if(it==artImages.end()||!windowPicture||w<=0||h<=0)return false;auto&a=it->second;const std::string variant=std::to_string(w)+"x"+std::to_string(h)+(flip?"f":"n");auto cached=a.scaled.find(variant);Picture picture;if(cached!=a.scaled.end())picture=cached->second;else{const double sx=static_cast<double>(a.width)/w,sy=static_cast<double>(a.height)/h;XTransform transform={{{XDoubleToFixed(flip?-sx:sx),0,XDoubleToFixed(flip?a.width:0)},{0,XDoubleToFixed(sy),0},{0,0,XDoubleToFixed(1)}}};picture=XRenderCreatePicture(display,a.pixmap,argbFormat,0,nullptr);XRenderSetPictureTransform(display,picture,&transform);XRenderSetPictureFilter(display,picture,FilterNearest,nullptr,0);a.scaled.emplace(variant,picture);}XRenderComposite(display,PictOpOver,picture,opacity<.999?artGhostMask:None,windowPicture,0,0,0,0,x,y,w,h);return true;}
#elif defined(RR_HAS_WIN32)
  bool loadArt(const char*file,const char*key,bool dim,int cropX=0,int cropY=0,int cropW=0,int cropH=0,bool hearth=false){const std::string path=std::string(RR_ART_DIR)+"/"+file;auto image=std::make_unique<Gdiplus::Bitmap>(std::wstring(path.begin(),path.end()).c_str());if(image->GetLastStatus()!=Gdiplus::Ok)return false;const int sw=static_cast<int>(image->GetWidth()),sh=static_cast<int>(image->GetHeight());if(cropW<=0)cropW=sw;if(cropH<=0)cropH=sh;if(cropX<0||cropY<0||cropX+cropW>sw||cropY+cropH>sh)return false;artImages[key]={std::move(image),cropW,cropH,cropX,cropY};return true;}
  bool drawArt(const std::string&key,int x,int y,int w,int h,bool flip=false,double opacity=1.0){auto it=artImages.find(key);if(it==artImages.end()||w<=0||h<=0)return false;Gdiplus::Graphics graphics(display->backDc);graphics.SetInterpolationMode(Gdiplus::InterpolationModeNearestNeighbor);graphics.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);if(flip){graphics.TranslateTransform(static_cast<Gdiplus::REAL>(2*x+w),0);graphics.ScaleTransform(-1,1);}Gdiplus::Rect dest(x,y,w,h);Gdiplus::ImageAttributes attributes;const auto alpha=static_cast<BYTE>(std::clamp(opacity,0.0,1.0)*255);Gdiplus::ColorMatrix matrix{{{1,0,0,0,0},{0,1,0,0,0},{0,0,1,0,0},{0,0,0,alpha/255.0f,0},{0,0,0,0,1}}};attributes.SetColorMatrix(&matrix,Gdiplus::ColorMatrixFlagsDefault,Gdiplus::ColorAdjustTypeBitmap);const auto&a=it->second;return graphics.DrawImage(it->second.bitmap.get(),dest,a.cropX,a.cropY,a.width,a.height,Gdiplus::UnitPixel,&attributes)==Gdiplus::Ok;}
#endif
  unsigned long color(const std::string&hex){auto it=colors.find(hex);if(it!=colors.end())return it->second;XColor c{};auto cmap=DefaultColormap(display,screen);if(!XParseColor(display,cmap,hex.c_str(),&c)||!XAllocColor(display,cmap,&c))return BlackPixel(display,screen);colors[hex]=c.pixel;return c.pixel;}
  void rect(int x,int y,int w,int h,const char*fill,const char*outline=nullptr){XSetForeground(display,gc,color(fill));XFillRectangle(display,window,gc,x,y,std::max(1,w),std::max(1,h));if(outline){XSetForeground(display,gc,color(outline));XDrawRectangle(display,window,gc,x,y,std::max(1,w),std::max(1,h));}}
  void text(int x,int y,const std::string&s,const char*shade="#f2e5c5"){XSetForeground(display,gc,color(shade));XDrawString(display,window,gc,x,y,s.c_str(),static_cast<int>(s.size()));}
  void line(int x1,int y1,int x2,int y2,const char*shade){XSetForeground(display,gc,color(shade));XDrawLine(display,window,gc,x1,y1,x2,y2);}
  void polygon(XPoint*points,int count,const char*fill,const char*outline){XSetForeground(display,gc,color(fill));XFillPolygon(display,window,gc,points,count,Convex,CoordModeOrigin);if(outline){XSetForeground(display,gc,color(outline));XDrawLines(display,window,gc,points,count,CoordModeOrigin);XDrawLine(display,window,gc,points[count-1].x,points[count-1].y,points[0].x,points[0].y);}}
  void circle(int x,int y,int r,const char*fill,const char*outline){XSetForeground(display,gc,color(fill));XFillArc(display,window,gc,x-r,y-r,r*2,r*2,0,360*64);XSetForeground(display,gc,color(outline));XDrawArc(display,window,gc,x-r,y-r,r*2,r*2,0,360*64);}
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
  void drawWorld(){

    const double z=viewZoom();rect(0,0,ViewW,ViewH,"#10151b");
    const int left=clampi(static_cast<int>(camX/TileSize)-1,0,game.width()-1),top=clampi(static_cast<int>(camY/TileSize)-1,0,game.height()-1);
    const int right=clampi(static_cast<int>((camX+ViewW/z)/TileSize)+2,0,game.width()),bottom=clampi(static_cast<int>((camY+ViewH/z)/TileSize)+2,0,game.height());
    for(int ty=top;ty<bottom;++ty)for(int tx=left;tx<right;++tx){const auto&t=game.tile(tx,ty);const int sx=static_cast<int>((tx*TileSize-camX)*z),sy=static_cast<int>((ty*TileSize-camY)*z),sz=std::max(1,static_cast<int>(TileSize*z+1));
      if(!t.seen||t.terrain==Terrain::Void){rect(sx,sy,sz,sz,"#080a10");continue;}const char*c="#66844c";
      switch(t.terrain){case Terrain::Grass:c="#66844c";break;case Terrain::Meadow:c="#829b55";break;case Terrain::Dirt:c="#98764d";break;case Terrain::Cobble:c="#77736c";break;case Terrain::Water:c=game.winter()?"#a5c0c5":"#365d71";break;case Terrain::Hill:c="#85914e";break;case Terrain::Cliff:c="#71614e";break;case Terrain::Ramp:c="#a99a61";break;case Terrain::Sand:c="#b69b66";break;case Terrain::Corrupted:c="#4e455d";break;case Terrain::Void:c="#080a10";break;}
      if(!t.visible)c=fogTerrainShade(t.terrain);rect(sx,sy,sz,sz,c);drawTerrainDetails(t.terrain,tx,ty,sx,sy,sz,z,t.visible);if(t.terrain==Terrain::Cliff){const int face=hillFaceRow(tx,ty);if(face>=0)drawHillFace(tx,ty,sx,sy,sz,z,t.visible,face);}
      if(t.visible&&t.terrain==Terrain::Hill)rect(sx+sz/5,sy+sz/5,sz*3/5,sz*3/5,"#9aa55a","#384535");
      if(t.visible&&t.terrain==Terrain::Ramp)rect(sx+sz/4,sy+sz/4,sz/2,sz/2,"#c9b771","#625b42");
      if(t.visible&&t.terrain==Terrain::Water&&game.winter()){
        const int shore=std::max(1,static_cast<int>(4*z));
        if(game.tile(tx,ty-1).terrain!=Terrain::Water)rect(sx,sy,sz,shore,"#c6d5ce");
        if(game.tile(tx,ty+1).terrain!=Terrain::Water)rect(sx,sy+sz-shore,sz,shore,"#c6d5ce");
        if(game.tile(tx-1,ty).terrain!=Terrain::Water)rect(sx,sy,shore,sz,"#c6d5ce");
        if(game.tile(tx+1,ty).terrain!=Terrain::Water)rect(sx+sz-shore,sy,shore,sz,"#c6d5ce");
        if((tx*31+ty*17)%3!=0){const int ix=sx+static_cast<int>((8+(tx*7+ty*3)%12)*z),iy=sy+static_cast<int>((7+(tx*5+ty*11)%14)*z);line(ix,iy,ix+static_cast<int>(9*z),iy+static_cast<int>(2*z),"#6e929f");line(ix+static_cast<int>(9*z),iy+static_cast<int>(2*z),ix+static_cast<int>(13*z),iy+static_cast<int>(8*z),"#6e929f");line(ix-2,iy-3,ix+static_cast<int>(5*z),iy-2,"#c6d5ce");}
      }
      if(t.visible&&t.terrain==Terrain::Water&&!game.winter()&&(tx+ty)%3==0)line(sx+3,sy+sz/2,sx+sz-3,sy+sz/2,"#67889a");
      if(t.visible&&t.terrain!=Terrain::Water&&(tx*7+ty*3)%6==0)rect(sx+sz/2,sy+sz/2,2,2,"#b2ac69");
    }
    drawBuildingRange();drawGroundEffects();const double sortStart=camY-180,sortEnd=camY+ViewH/z+120,sortStep=12.0/z;for(double layerY=sortStart;layerY<sortEnd;layerY+=sortStep){drawFrontierProps(layerY,layerY+12);drawNodes(layerY,layerY+12);drawBuildings(layerY,layerY+12);drawUnits(layerY,layerY+12);}drawBuildingSelection();drawProjectiles();drawEffects();
    if(placing&&mouseInsideWorld()){const auto footprint=specFootprint(placement);const int w=std::max(10,static_cast<int>(footprint.first*TileSize*z)),h=std::max(10,static_cast<int>(footprint.second*TileSize*z)),x=static_cast<int>((mouseWX-camX)*z),y=static_cast<int>((mouseWY-camY)*z);const bool valid=game.canPlace(placement,mouseWX,mouseWY)&&game.canAfford(placement);rect(x-w/2,y-h/2,w,h,valid?"#607d48":"#8f4d4d",valid?"#d0df8e":"#e7a09a");
#ifdef RR_HAS_PNG_RENDER
      if(placement==BuildingKind::Cottage){const auto art=artImages.find("cottage");if(art!=artImages.end()){const int cw=static_cast<int>(art->second.width*z),ch=static_cast<int>(art->second.height*z);drawArt("cottage",x-cw/2,y+h/2-ch,cw,ch,false,.78);}}
#endif
    }
    if(flareMode&&mouseInsideWorld()){const int x=static_cast<int>((mouseWX-camX)*z),y=static_cast<int>((mouseWY-camY)*z);XSetForeground(display,gc,color("#ffe17a"));XDrawArc(display,window,gc,x-static_cast<int>(118*z),y-static_cast<int>(118*z),static_cast<unsigned>(236*z),static_cast<unsigned>(236*z),0,360*64);}
    if(selectDragging){const int x=std::min(selectStartX,static_cast<int>((mouseWX-camX)*z)),y=std::min(selectStartY,static_cast<int>((mouseWY-camY)*z));const int w=std::abs(selectStartX-static_cast<int>((mouseWX-camX)*z)),h=std::abs(selectStartY-static_cast<int>((mouseWY-camY)*z));XSetForeground(display,gc,color("#f0d17b"));XDrawRectangle(display,window,gc,x,y,w,h);}
    const double worldCx=game.width()*TileSize*.5,worldCy=game.height()*TileSize*.5,worldRadius=std::min(game.width(),game.height())*TileSize*.5;
    const int radius=static_cast<int>(std::round(worldRadius*z)),cx=static_cast<int>(std::round((worldCx-camX)*z)),cy=static_cast<int>(std::round((worldCy-camY)*z));
    XSetLineAttributes(display,gc,std::max(1u,static_cast<unsigned>(std::round(6*z))),LineSolid,CapButt,JoinMiter);
    XSetForeground(display,gc,color("#34312f"));XDrawArc(display,window,gc,cx-radius,cy-radius,static_cast<unsigned>(radius*2),static_cast<unsigned>(radius*2),0,360*64);
    XSetLineAttributes(display,gc,0,LineSolid,CapButt,JoinMiter);
    drawWeather();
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
      XPoint outer[]={{static_cast<short>(x),static_cast<short>(y-31*s)},{static_cast<short>(x+7*s),static_cast<short>(y-28*s)},{static_cast<short>(x+13*s),static_cast<short>(y-23*s)},{static_cast<short>(x+16*s),static_cast<short>(y-17*s)},{static_cast<short>(x+17*s),static_cast<short>(y-10*s)},{static_cast<short>(x+14*s),static_cast<short>(y-5*s)},{static_cast<short>(x-14*s),static_cast<short>(y-5*s)},{static_cast<short>(x-17*s),static_cast<short>(y-10*s)},{static_cast<short>(x-16*s),static_cast<short>(y-17*s)},{static_cast<short>(x-13*s),static_cast<short>(y-23*s)},{static_cast<short>(x-7*s),static_cast<short>(y-28*s)}};
      polygon(outer,11,inSight?"#344d3e":"#29352e","#202d2b");
      XPoint inner[]={{static_cast<short>(x),static_cast<short>(y-28*s)},{static_cast<short>(x+11*s),static_cast<short>(y-23*s)},{static_cast<short>(x+14*s),static_cast<short>(y-16*s)},{static_cast<short>(x+13*s),static_cast<short>(y-9*s)},{static_cast<short>(x-13*s),static_cast<short>(y-9*s)},{static_cast<short>(x-14*s),static_cast<short>(y-16*s)},{static_cast<short>(x-11*s),static_cast<short>(y-23*s)}};
      polygon(inner,7,inSight?"#608251":"#3b4c3d",nullptr);
      rect(x-8*s,y-24*s,5*s,4*s,inSight?"#86a65a":"#4a5745");rect(x+2*s,y-20*s,7*s,4*s,inSight?"#779a53":"#465440");
    }else{
      XPoint outer[]={{static_cast<short>(x),static_cast<short>(y-39*s)},{static_cast<short>(x+5*s),static_cast<short>(y-30*s)},{static_cast<short>(x+8*s),static_cast<short>(y-24*s)},{static_cast<short>(x+10*s),static_cast<short>(y-17*s)},{static_cast<short>(x+12*s),static_cast<short>(y-8*s)},{static_cast<short>(x+10*s),static_cast<short>(y-5*s)},{static_cast<short>(x-10*s),static_cast<short>(y-5*s)},{static_cast<short>(x-12*s),static_cast<short>(y-8*s)},{static_cast<short>(x-10*s),static_cast<short>(y-17*s)},{static_cast<short>(x-8*s),static_cast<short>(y-24*s)},{static_cast<short>(x-5*s),static_cast<short>(y-30*s)}};
      polygon(outer,11,inSight?"#31503c":"#26352c","#202d2b");
      XPoint inner[]={{static_cast<short>(x),static_cast<short>(y-36*s)},{static_cast<short>(x+4*s),static_cast<short>(y-28*s)},{static_cast<short>(x+7*s),static_cast<short>(y-21*s)},{static_cast<short>(x+9*s),static_cast<short>(y-9*s)},{static_cast<short>(x-9*s),static_cast<short>(y-9*s)},{static_cast<short>(x-7*s),static_cast<short>(y-21*s)},{static_cast<short>(x-4*s),static_cast<short>(y-28*s)}};
      polygon(inner,7,inSight?"#56804b":"#344536",nullptr);
      XPoint light[]={{static_cast<short>(x-2*s),static_cast<short>(y-31*s)},{static_cast<short>(x+2*s),static_cast<short>(y-31*s)},{static_cast<short>(x+6*s),static_cast<short>(y-17*s)},{static_cast<short>(x-6*s),static_cast<short>(y-17*s)}};
      polygon(light,4,inSight?"#7a9b55":"#46533c",nullptr);
    }
  }
  void drawTreeSprite(int x,int y,int s,bool inSight,bool oak,int tileX,int tileY){
#if defined(RR_HAS_PNG_RENDER) || defined(RR_HAS_WIN32)
    const char*key=oak?(inSight?"oak_tree":"oak_tree_dim"):(inSight?"fir_tree":"fir_tree_dim");auto it=artImages.find(key);if(it!=artImages.end()){static const double scales[]={.50,.55,.46,.61,.53,.43};std::uint32_t hash=static_cast<std::uint32_t>(tileX)*1664525u+static_cast<std::uint32_t>(tileY)*1013904223u;hash^=hash>>16;const unsigned variant=hash%6;const double z=viewZoom(),scale=scales[variant];const int w=std::max(1,static_cast<int>(std::round(it->second.width*scale*3*z))),h=std::max(1,static_cast<int>(std::round(it->second.height*scale*3*z)));XSetForeground(display,gc,color("#34343a"));XFillArc(display,window,gc,x-static_cast<int>(w*.31),y+static_cast<int>(3*z),static_cast<unsigned>(std::max(2,static_cast<int>(w*.62))),static_cast<unsigned>(std::max(2,static_cast<int>(9*z))),0,360*64);if(drawArt(key,x-w/2,y+static_cast<int>(16*z)-h,w,h,variant%2==0))return;}
#endif
    drawTree(x,y,s,inSight,oak);
  }
  bool drawRockSprite(int x,int y,bool inSight){
#if defined(RR_HAS_PNG_RENDER) || defined(RR_HAS_WIN32)
    const char*key=inSight?"stone_big":"stone_big_dim";auto it=artImages.find(key);if(it!=artImages.end()){const double z=viewZoom();const int w=static_cast<int>(std::round(it->second.width*.8*3*z)),h=static_cast<int>(std::round(it->second.height*.8*3*z));XSetForeground(display,gc,color("#34343a"));XFillArc(display,window,gc,x-static_cast<int>(w*.34),y+static_cast<int>(3*z),static_cast<unsigned>(std::max(2,static_cast<int>(w*.68))),static_cast<unsigned>(std::max(2,static_cast<int>(10*z))),0,360*64);if(!drawArt(key,x-w/2,y+static_cast<int>(16*z)-h,w,h))return false;auto small=artImages.find(inSight?"stone_small":"stone_small_dim");if(small!=artImages.end()){const int sw=static_cast<int>(std::round(small->second.width*.64*3*z)),sh=static_cast<int>(std::round(small->second.height*.64*3*z));drawArt(inSight?"stone_small":"stone_small_dim",x-static_cast<int>(20*z),y+static_cast<int>(16*z)-sh,sw,sh);}return true;}
#endif
    return false;
  }
  void drawNodes(double layerMin=-1e30,double layerMax=1e30){const double z=viewZoom();const int s=std::max(1,static_cast<int>(std::round(3*z)));for(const auto&n:game.nodes())if(n.amount>0&&game.tile(static_cast<int>(n.x/TileSize),static_cast<int>(n.y/TileSize)).seen){const double sortY=n.y+12;if(sortY<layerMin||sortY>=layerMax)continue;const int x=static_cast<int>((n.x-camX)*z),y=static_cast<int>((n.y-camY)*z);const bool inSight=visible(n.x,n.y);if(n.kind==NodeKind::Tree){drawTreeSprite(x,y,s,inSight,n.oak,static_cast<int>(n.x/TileSize),static_cast<int>(n.y/TileSize));}else if(n.kind==NodeKind::Stone||n.kind==NodeKind::Gold){if(!drawRockSprite(x,y,inSight)){const char*rock=inSight?"#85898a":"#4b5050";const char*light=inSight?"#b7b7ad":"#62645e";rect(x-10*s,y-8*s,20*s,8*s,rock,"#3b4142");rect(x-8*s,y-14*s,16*s,8*s,light,"#3b4142");rect(x-3*s,y-19*s,9*s,7*s,rock,"#3b4142");}if(n.kind==NodeKind::Gold){rect(x-6*s,y-11*s,3*s,2*s,inSight?"#efc56d":"#77603b");rect(x+3*s,y-15*s,3*s,2*s,inSight?"#c18a48":"#665137");rect(x+5*s,y-7*s,3*s,2*s,inSight?"#efc56d":"#77603b");if(inSight&&static_cast<int>(game.elapsed()*4+n.x/TileSize)%5==0){const int glitter=std::max(2,static_cast<int>(2*z));rect(x-static_cast<int>(3*z),y-static_cast<int>(18*z),glitter,glitter,"#fff1be");}}}else{circle(x-5*s,y-6*s,7*s,inSight?"#476951":"#303d35","#28352c");circle(x+5*s,y-7*s,7*s,inSight?"#7e9d56":"#46533c","#28352c");circle(x,y-9*s,7*s,inSight?"#60814e":"#3c4b39","#28352c");const char*berry=inSight?"#bc635c":"#6c4849";circle(x-5*s,y-6*s,2*s,berry,"#533947");circle(x+5*s,y-7*s,2*s,berry,"#533947");circle(x+2*s,y-10*s,2*s,berry,"#533947");}if(game.selectedNode()==&n){XSetLineAttributes(display,gc,std::max(1u,static_cast<unsigned>(std::round(3*z))),LineSolid,CapButt,JoinMiter);XSetForeground(display,gc,color("#f5da78"));XDrawArc(display,window,gc,x-static_cast<int>(22*z),y-static_cast<int>(13*z),static_cast<unsigned>(44*z),static_cast<unsigned>(26*z),0,360*64);XSetLineAttributes(display,gc,1,LineSolid,CapButt,JoinMiter);}}}
  void drawFrontierProps(double layerMin=-1e30,double layerMax=1e30){
    if(game.realmId()!=1)return;const auto keep=std::find_if(game.buildings().begin(),game.buildings().end(),[&](const Building&b){return b.id==game.keepId();});if(keep==game.buildings().end())return;
    const double z=viewZoom();const int s=std::max(1,static_cast<int>(std::round(2*z)));
    auto point=[&](double dx,double dy){return std::pair<int,int>{static_cast<int>((keep->x+dx*TileSize-camX)*z),static_cast<int>((keep->y+dy*TileSize-camY)*z)};};auto inLayer=[&](double dy){const double worldY=keep->y+dy*TileSize;return worldY>=layerMin&&worldY<layerMax;};
    auto barrel=[&](int x,int y){rect(x-5*s,y-8*s,10*s,14*s,"#80533f","#362d32");rect(x-4*s,y-7*s,8*s,3*s,"#bd8d59");rect(x-4*s,y+3*s,8*s,2*s,"#4a3b38");rect(x-3*s,y-5*s,2*s,8*s,"#a8754b");};
    auto fence=[&](double dx,double dy){if(!inLayer(dy))return;auto [x,y]=point(dx,dy);rect(x-9*s,y-7*s,3*s,13*s,"#77523e","#382f32");rect(x+6*s,y-7*s,3*s,13*s,"#77523e","#382f32");rect(x-7*s,y-5*s,14*s,3*s,"#b18252","#443337");rect(x-7*s,y+1*s,14*s,3*s,"#946747","#443337");};
    if(inLayer(2.75)){auto [wx,wy]=point(-2.65,2.75);
#if defined(RR_HAS_PNG_RENDER) || defined(RR_HAS_WIN32)
      const auto wagon=artImages.find("wagon");if(wagon!=artImages.end()){const int ww=static_cast<int>(wagon->second.width*.87*z),wh=static_cast<int>(wagon->second.height*.87*z);drawArt("wagon",wx-ww/2,wy-wh,ww,wh);}else
#endif
      {XSetForeground(display,gc,color("#36343a"));XFillArc(display,window,gc,wx-15*s,wy-6*s,30*s,12*s,0,360*64);circle(wx,wy-4*s,9*s,"#777773","#38343a");circle(wx,wy-4*s,5*s,"#397e8f","#36343a");rect(wx-10*s,wy-20*s,3*s,16*s,"#8a6548","#3c3033");rect(wx+7*s,wy-20*s,3*s,16*s,"#8a6548","#3c3033");XPoint roof[]={{static_cast<short>(wx-14*s),static_cast<short>(wy-18*s)},{static_cast<short>(wx),static_cast<short>(wy-29*s)},{static_cast<short>(wx+14*s),static_cast<short>(wy-18*s)}};polygon(roof,3,"#a54d48","#372e34");}}
    if(inLayer(3.04)){auto [cx,cy]=point(1.95,3.04);rect(cx-14*s,cy-14*s,26*s,12*s,"#9c7047","#40343a");rect(cx-13*s,cy-14*s,24*s,3*s,"#c3975c");line(cx+10*s,cy-9*s,cx+19*s,cy-3*s,"#8b6245");circle(cx-8*s,cy,4*s,"#49373a","#2e2c32");circle(cx+8*s,cy,4*s,"#49373a","#2e2c32");circle(cx-8*s,cy,2*s,"#bd9259","#3b3033");circle(cx+8*s,cy,2*s,"#bd9259","#3b3033");}
    for(const auto&at:std::initializer_list<std::pair<double,double>>{{2.62,3.30},{-5.08,.04},{5.55,.55},{-3.74,3.74}}){if(!inLayer(at.second))continue;auto [x,y]=point(at.first,at.second);barrel(x,y);if(at.first==2.62)barrel(x+8*s,y-3*s);}
    for(const auto&at:std::initializer_list<std::pair<double,double>>{{-6.13,3.45},{-7.02,3.45},{5.96,-3.75},{6.91,-3.75},{7.86,-3.75},{8.81,-3.75},{-3.04,-2.27},{-2.16,-2.27},{.89,-2.27},{1.77,-2.27}})fence(at.first,at.second);
    for(const auto&at:std::initializer_list<std::pair<double,double>>{{-.94,1.51},{.97,1.51},{5.42,3.43},{6.64,3.43}}){if(!inLayer(at.second))continue;auto [x,y]=point(at.first,at.second);rect(x-2*s,y-13*s,4*s,13*s,"#80563f","#342c32");rect(x-4*s,y-16*s,8*s,4*s,"#d66b47","#49343a");rect(x-2*s,y-20*s,4*s,5*s,"#ffe182");}
    for(const auto&at:std::initializer_list<std::pair<double,double>>{{6.52,-1.46},{8.11,-1.46},{7.39,-2.78}}){if(!inLayer(at.second))continue;auto [x,y]=point(at.first,at.second);rect(x-14*s,y-10*s,28*s,19*s,"#754d43","#3e3337");for(int row=0;row<3;++row){const int ry=y-7*s+row*6*s;line(x-11*s,ry,x+11*s,ry,"#d0ae60");for(int col=-2;col<=2;++col)rect(x+col*4*s,ry-3*s,2*s,3*s,"#eed58a");}}
    for(const auto&at:std::initializer_list<std::pair<double,double>>{{-9.5,2.07},{-7.07,3.78},{-6.12,5.94},{2.56,4.2},{7.86,5.75},{9.14,2.72},{13.7,4.0},{-11.96,-3.91}}){if(!inLayer(at.second))continue;auto [x,y]=point(at.first,at.second);for(int i=0;i<6;++i){const int rx=x+(i-3)*3*s,top=y-(4+(i*7)%7)*s;line(rx,y,rx-((i%3)-1)*2*s,top,i%2?"#58815f":"#80a058");if(i%2==0)rect(rx-2*s,top,4*s,3*s,"#a28657");}
#if defined(RR_HAS_PNG_RENDER) || defined(RR_HAS_WIN32)
      if(at.first==-7.07||at.first==7.86){const auto mushroom=artImages.find("mushroom");if(mushroom!=artImages.end()){const int mw=static_cast<int>(mushroom->second.width*1.1*z),mh=static_cast<int>(mushroom->second.height*1.1*z);drawArt("mushroom",x+3*s,y-mh,mw,mh);}}
#endif
    }
    for(const auto&at:std::initializer_list<std::pair<double,double>>{{-8.2,-4.12},{-8.95,-3.98},{.55,-4.08},{1.75,-3.92},{10.24,-4.0},{10.86,-4.39},{-8.92,6.36},{11.42,4.66}}){if(!inLayer(at.second))continue;auto [x,y]=point(at.first,at.second);circle(x,y-3*s,8*s,"#64666a","#37343b");circle(x-3*s,y-7*s,4*s,"#888783","#37343b");rect(x-7*s,y,14*s,3*s,"#494b50");}
    for(const auto&at:std::initializer_list<std::pair<double,double>>{{-9.34,3.64},{-10.98,-.5},{-4.48,5.41},{1.46,5.91},{10.7,3.63}}){if(!inLayer(at.second))continue;auto [x,y]=point(at.first,at.second);circle(x,y,5*s,"#405c4d","#2d3b38");circle(x+2*s,y-1*s,2*s,"#e6d58b","#7e8c5b");}
    for(const auto&at:std::initializer_list<std::pair<double,double>>{{-7.31,-.54},{-8.31,2.17},{-12.26,-2.2},{8.08,1.3},{12.12,-1.11}}){if(!inLayer(at.second))continue;auto [x,y]=point(at.first,at.second);XPoint rock[]={{static_cast<short>(x-6*s),static_cast<short>(y)},{static_cast<short>(x-4*s),static_cast<short>(y-5*s)},{static_cast<short>(x+2*s),static_cast<short>(y-7*s)},{static_cast<short>(x+7*s),static_cast<short>(y-3*s)},{static_cast<short>(x+6*s),static_cast<short>(y+2*s)},{static_cast<short>(x-5*s),static_cast<short>(y+2*s)}};polygon(rock,6,"#85898a","#3b4142");rect(x-3*s,y-4*s,3*s,2*s,"#b7b7ad");}
    for(const auto&at:std::initializer_list<std::pair<double,double>>{{-6.96,-1.61},{-8.25,-2.14},{-1.15,-8.35},{2.46,-3.31},{10.68,-2.92},{13.54,.25}}){if(!inLayer(at.second))continue;auto [x,y]=point(at.first,at.second);rect(x-2*s,y-6*s,4*s,6*s,"#e2c9a2");XPoint cap[]={{static_cast<short>(x-6*s),static_cast<short>(y-5*s)},{static_cast<short>(x-4*s),static_cast<short>(y-10*s)},{static_cast<short>(x+4*s),static_cast<short>(y-10*s)},{static_cast<short>(x+6*s),static_cast<short>(y-5*s)}};polygon(cap,4,"#b65e58","#49353a");rect(x-2*s,y-9*s,2*s,2*s,"#ead4bd");}
    for(const auto&at:std::initializer_list<std::pair<double,double>>{{-5.38,3.22},{4.53,3.45},{6.42,-.74},{1.82,-.48}}){if(!inLayer(at.second))continue;auto [x,y]=point(at.first,at.second);const bool useJar=at.first==-5.38||at.first==6.42;bool usedSprite=false;
#if defined(RR_HAS_PNG_RENDER) || defined(RR_HAS_WIN32)
      const std::string key=useJar?"jar":"crate";const auto supply=artImages.find(key);if(supply!=artImages.end()){const double scale=useJar?1.12:1.3;const int sw=static_cast<int>(supply->second.width*scale*z),sh=static_cast<int>(supply->second.height*scale*z);usedSprite=drawArt(key,x-sw/2,y-sh,sw,sh);}
#endif
      if(!usedSprite){rect(x-7*s,y-8*s,14*s,12*s,"#986747","#3c3033");rect(x-6*s,y-7*s,12*s,3*s,"#c0945e");line(x-5*s,y-1*s,x+5*s,y-1*s,"#d5b170");rect(x-2*s,y-4*s,4*s,4*s,"#6a5040");}}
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
#if defined(RR_HAS_PNG_RENDER) || defined(RR_HAS_WIN32)
    const bool moving=u.pathIndex<u.path.size();int frames=0;std::string prefix;if(u.kind==UnitKind::Villager){frames=moving?8:11;prefix=u.id%2==0?(moving?"worker_alt_walk_":"worker_alt_idle_"):(moving?"worker_walk_":"worker_idle_");}else if(u.kind==UnitKind::Spearman){frames=moving?8:12;prefix=moving?"knight_walk_":"knight_idle_";}else return false;const int frame=(static_cast<int>(game.elapsed()*(moving?1.3:.75))+u.id)%frames;const std::string key=prefix+std::to_string(frame);auto it=artImages.find(key);if(it==artImages.end())return false;const int w=std::max(1,static_cast<int>(std::round(it->second.width*z))),h=std::max(1,static_cast<int>(std::round(it->second.height*z)));const bool flip=moving&&u.path[u.pathIndex].first<u.x;return drawArt(key,x-w/2,ground+static_cast<int>(6*z)-h,w,h,flip);
#else
    (void)u;(void)x;(void)ground;(void)z;return false;
#endif
  }
  void drawBuildings(double layerMin=-1e30,double layerMax=1e30){const double z=viewZoom();for(const auto&b:game.buildings()){const double sortY=b.y+b.height*TileSize*.5-4;if(sortY<layerMin||sortY>=layerMax)continue;if(b.faction==Faction::Enemy&&!visible(b))continue;const bool keepLike=b.kind==BuildingKind::Keep||b.kind==BuildingKind::Stronghold,towerLike=b.kind==BuildingKind::Watchtower||b.kind==BuildingKind::EnemyTower;const double widthScale=keepLike?1.28:.95,heightScale=keepLike?1.25:towerLike?1.45:1.0;const int w=std::max(10,static_cast<int>(b.width*TileSize*z*widthScale)),h=std::max(10,static_cast<int>(b.height*TileSize*z*heightScale)),x=static_cast<int>((b.x-camX)*z-w/2),footY=static_cast<int>((b.y+b.height*TileSize*.5-camY)*z),y=footY-h;const char*base=b.faction==Faction::Enemy?"#49364a":"#8a6846";const bool hostile=b.faction==Faction::Enemy;
      switch(b.kind){case BuildingKind::Keep:base="#bd934e";break;case BuildingKind::Cottage:base="#a87848";break;case BuildingKind::LumberCamp:base="#786348";break;case BuildingKind::Quarry:base="#858077";break;case BuildingKind::Windmill:base="#b79850";break;case BuildingKind::Barracks:base="#95744b";break;case BuildingKind::ArcheryRange:base="#7b7054";break;case BuildingKind::Watchtower:case BuildingKind::EnemyTower:base="#6a6674";break;case BuildingKind::Blacksmith:base="#75645f";break;case BuildingKind::SunSanctum:base="#b1955c";break;case BuildingKind::StoneWall:base="#797c7a";break;case BuildingKind::Stronghold:base="#633d50";break;case BuildingKind::EnemyHut:base="#79505a";break;}
      const bool tower=b.kind==BuildingKind::Watchtower||b.kind==BuildingKind::EnemyTower;const bool wall=b.kind==BuildingKind::StoneWall;const int roofH=wall?0:std::max(5,h/3);
      rect(x+2,y+h-4,w-4,4,"#323039");
      rect(x+3,y+roofH,w-6,h-roofH-3,b.buildProgress<1?"#625f56":base,"#28272b");
      if(!wall&&!tower){const char*roof=hostile?"#8c5261":(b.kind==BuildingKind::Keep||b.kind==BuildingKind::Windmill||b.kind==BuildingKind::SunSanctum?"#d2af62":"#c19359");
        XPoint points[5]={{static_cast<short>(x),static_cast<short>(y+roofH+2)},{static_cast<short>(x+w/2),static_cast<short>(y)},{static_cast<short>(x+w),static_cast<short>(y+roofH+2)},{static_cast<short>(x+w-4),static_cast<short>(y+roofH+8)},{static_cast<short>(x+4),static_cast<short>(y+roofH+8)}};XSetForeground(display,gc,color(roof));XFillPolygon(display,window,gc,points,5,Convex,CoordModeOrigin);XSetForeground(display,gc,color("#28272b"));XDrawLines(display,window,gc,points,5,CoordModeOrigin);XDrawLine(display,window,gc,points[4].x,points[4].y,points[0].x,points[0].y);for(int row=std::max(4,static_cast<int>(4*z));row<roofH;row+=std::max(4,static_cast<int>(5*z))){const int half=std::max(1,(w/2-7)*row/std::max(1,roofH));line(x+w/2-half,y+row,x+w/2+half,y+row,hostile?"#a65a61":"#a8784e");for(int chip=-half+4;chip<half-2;chip+=std::max(8,static_cast<int>(12*z)))rect(x+w/2+chip,y+row-2,std::max(2,static_cast<int>(3*z)),std::max(1,static_cast<int>(2*z)),hostile?"#bd7276":(b.kind==BuildingKind::Keep||b.kind==BuildingKind::Windmill||b.kind==BuildingKind::SunSanctum?"#e2c577":"#d0a16a"));}
      }
      if(b.buildProgress<1){const char*scaffold=hostile?"#9b7358":"#c3965f";for(int px:{x+5,x+w/2-1,x+w-7})rect(px,y+roofH,2,std::max(3,h-roofH-4),scaffold,"#49373a");for(int row=1;row<=2;++row){const int beamY=y+roofH+row*std::max(1,(h-roofH-4)/3);line(x+4,beamY,x+w-4,beamY,scaffold);}line(x+5,y+h-5,x+w/2,y+roofH+3,scaffold);line(x+w-6,y+h-5,x+w/2,y+roofH+3,scaffold);}
      if(tower){const int tx=x+w/3,tw=w/3,ty=y-3;rect(tx,ty,tw,h/2+5,hostile?"#8c5261":"#b8b3a4","#28272b");rect(tx-3,y-5,tw+6,4,hostile?"#503a49":"#d5c99f","#28272b");for(int slot=1;slot<=3;++slot)rect(tx+slot*tw/4,ty+std::max(4,h/6),std::max(2,static_cast<int>(3*z)),std::max(5,static_cast<int>(7*z)),"#383239");rect(x+w/2-3,y+h-9,6,9,"#493b38","#28272b");if(b.kind==BuildingKind::Watchtower){line(x+w/2,y-6,x+w/2,y-18,"#463d38");rect(x+w/2,y-17,w/4,std::max(3,static_cast<int>(5*z)),"#d0c58b","#40383a");}}
      else if(b.kind==BuildingKind::Windmill&&b.buildProgress>=1){const int cx=x+w/2,cy=y+roofH/2,bladeRadius=std::max(8,w/3);const double phase=game.elapsed()*2.617993878;for(int blade=0;blade<4;++blade){const double angle=phase+blade*1.57079632679,dx=std::cos(angle),dy=std::sin(angle);const int tx=cx+static_cast<int>(dx*bladeRadius),ty=cy+static_cast<int>(dy*bladeRadius);line(cx,cy,tx,ty,"#493b3c");line(cx,cy,tx,ty,"#ede1bd");const int sx=cx+static_cast<int>(dx*bladeRadius*.52),sy=cy+static_cast<int>(dy*bladeRadius*.52),px=static_cast<int>(-dy*bladeRadius*.24),py=static_cast<int>(dx*bladeRadius*.24);line(sx,sy,sx+px,sy+py,"#8c714b");line(sx+2,sy+2,sx+px+2,sy+py+2,"#f0ddad");}circle(cx,cy,std::max(2,static_cast<int>(2*z)),"#6b5545","#332d32");}
      else if(b.kind==BuildingKind::Keep||b.kind==BuildingKind::Stronghold){const char*flag=hostile?"#d86b6a":"#f0d476";const char*stone=hostile?"#594352":"#9c8870";for(int side=0;side<2;++side){const int tw=std::max(8,w/5),th=static_cast<int>(h*(side==0?.53:.67)),tx=x+(side==0?w/12:w-w/12-tw),ty=y+h-th;rect(tx,ty,tw,th,stone,"#29282d");for(int cell=1;cell<4;++cell)rect(tx+cell*tw/4,ty+3*static_cast<int>(z),std::max(2,static_cast<int>(3*z)),std::max(2,static_cast<int>(3*z)),flag,"#332c2d");XPoint cap[]={{static_cast<short>(tx-2),static_cast<short>(ty+4)},{static_cast<short>(tx+tw/2),static_cast<short>(ty-static_cast<int>(h*.16))},{static_cast<short>(tx+tw+2),static_cast<short>(ty+4)}};polygon(cap,3,hostile?"#8c5261":"#d2af62","#28272b");rect(tx+tw/2-2,ty+th/3,4,std::max(6,th/5),"#3b3338","#2c292e");}line(x+w/2,y-2,x+w/2,y-h/4,hostile?"#342938":"#453c35");rect(x+w/2,y-h/4,w/5,std::max(3,h/10),flag,"#332c2d");if(b.tier>=2&&!hostile){line(x+w/2,y-h/4,x+w/2,y-h/3,"#f1d17d");circle(x+w/2,y-h/3,3,"#f2d17a","#49373a");}}
      else if(b.kind==BuildingKind::Cottage){bool customCottage=false;
#if defined(RR_HAS_PNG_RENDER) || defined(RR_HAS_WIN32)
        if(b.buildProgress>=1){const auto art=artImages.find("cottage");if(art!=artImages.end()){const int cw=static_cast<int>(std::round(art->second.width*z)),ch=static_cast<int>(std::round(art->second.height*z));customCottage=drawArt("cottage",x+w/2-cw/2,y+h-ch,cw,ch);}}
#endif
        if(!customCottage)rect(x+w/2-3,y+h/2,6,std::max(4,h/4),"#493b38","#28272b");const int chimneyX=x+3*w/4,chimneyY=y+roofH/2;if(b.buildProgress>=1){rect(chimneyX-3,chimneyY-7,6,10,"#795247","#382f34");for(int puff=0;puff<3;++puff){const double age=std::fmod(game.elapsed()*.37+puff/3.0+std::fmod(b.x,100.0)*.02,1.0);const int px=chimneyX+static_cast<int>(age*21*z),py=chimneyY-static_cast<int>((8+age*28)*z),size=std::max(2,static_cast<int>((3+age*2)*z));rect(px,py,size*2,size,"#aaa9a3");rect(px+size,py-size,size,size,"#c0bdb2");}}}
      else if(b.kind==BuildingKind::Blacksmith){rect(x+w/2-3,y+h/2,6,std::max(4,h/4),"#493b38","#28272b");const int forgeX=x+w/4,forgeY=y+h/2;rect(forgeX-5,forgeY-9,10,12,"#49383b","#28272b");rect(forgeX-3,forgeY-5,6,5,(static_cast<int>(game.elapsed()*6)&1)?"#f09a56":"#d66b47");}
      else if(b.kind==BuildingKind::LumberCamp){rect(x+w/2-3,y+h/2,6,std::max(4,h/4),"#493b38","#28272b");for(int row=0;row<3;++row){const int lx=x+w/2+2,ly=y+h/2+row*4;rect(lx,ly,w/3,3,"#76533b","#342d32");line(lx+2,ly+1,lx+w/3-2,ly+1,"#b18557");}}
      else if(b.kind==BuildingKind::Barracks||b.kind==BuildingKind::ArcheryRange){rect(x+w/2-4,y+h/2,8,std::max(5,h/3),"#493b38","#28272b");const int bx=x+w*2/3,by=y+roofH/2;line(bx,by,bx,by-std::max(10,static_cast<int>(h/3)),"#493b38");rect(bx,by-std::max(10,static_cast<int>(h/3)),std::max(6,w/5),std::max(5,h/8),b.kind==BuildingKind::ArcheryRange?"#4a8890":"#688b68","#28272b");if(b.kind==BuildingKind::ArcheryRange){const int tx=x+w-7,ty=y+h/2;circle(tx,ty,std::max(5,static_cast<int>(7*z)),"#a24f4e","#322c32");circle(tx,ty,std::max(2,static_cast<int>(4*z)),"#e4c58a","#322c32");circle(tx,ty,std::max(1,static_cast<int>(2*z)),"#a24f4e","#322c32");}}
      else if(b.kind==BuildingKind::SunSanctum){rect(x+w/2-4,y+h/2,8,std::max(5,h/3),"#554b4b","#28272b");const int cx=x+w/2,cy=y+roofH/2;XPoint gem[]={{static_cast<short>(cx),static_cast<short>(cy-std::max(7,static_cast<int>(9*z)))},{static_cast<short>(cx+std::max(6,static_cast<int>(8*z))),static_cast<short>(cy)},{static_cast<short>(cx),static_cast<short>(cy+std::max(7,static_cast<int>(9*z)))},{static_cast<short>(cx-std::max(6,static_cast<int>(8*z))),static_cast<short>(cy)}};polygon(gem,4,"#4b8d87","#273d43");line(cx,cy-std::max(5,static_cast<int>(6*z)),cx,cy+std::max(5,static_cast<int>(6*z)),"#d9d39a");line(cx-std::max(5,static_cast<int>(6*z)),cy,cx+std::max(5,static_cast<int>(6*z)),cy,"#d9d39a");}
      else if(b.kind!=BuildingKind::StoneWall){rect(x+w/2-3,y+h/2,6,std::max(4,h/4),"#493b38","#28272b");}
      if(wall){for(int crenel=0;crenel<3;++crenel)rect(x+5+crenel*(w-14)/2,y-4,std::max(4,w/5),5,"#92938d","#28272b");}
      if(b.buildProgress<1){const int bw=static_cast<int>(60*z),bh=std::max(3,static_cast<int>(7*z)),bx=x+w/2-bw/2,by=y-12*static_cast<int>(z);rect(bx,by,bw,bh,"#362d31");rect(bx,by,static_cast<int>(bw*b.buildProgress),bh,"#e2c66d");}
      else if(b.hp<b.maxHp||hostile){const int bw=static_cast<int>(std::clamp(w,34*static_cast<int>(z),64*static_cast<int>(z))),bh=std::max(3,static_cast<int>(7*z)),bx=x+w/2-bw/2,by=y-10*static_cast<int>(z);rect(bx,by,bw,bh,"#362d31");rect(bx,by,static_cast<int>(bw*b.hp/b.maxHp),bh,hostile?"#cc6b68":"#8fbd6a");}
      if(!b.queue.empty()){const int bw=static_cast<int>(52*z),bh=std::max(3,static_cast<int>(5*z)),bx=x+w/2-bw/2,by=y+h-4*static_cast<int>(z);rect(bx,by,bw,bh,"#332d32");const double progress=std::clamp(1.0-b.queue.front().remaining/trainingTime(b.queue.front().kind),0.0,1.0);rect(bx,by,static_cast<int>(bw*progress),bh,"#e1ba68");}
    }}
  void drawUnits(double layerMin=-1e30,double layerMax=1e30){const double z=viewZoom();for(const auto&u:game.units())if(u.faction!=Faction::Enemy||visible(u.x,u.y)){if(u.y<layerMin||u.y>=layerMax)continue;const double scale=u.kind==UnitKind::DreadWarlord?1.25:1.0;const int x=static_cast<int>((u.x-camX)*z),y=static_cast<int>((u.y-camY)*z),cell=std::max(2,static_cast<int>(std::round(3*z*scale)));const int shadowW=static_cast<int>(24*z*scale),shadowH=static_cast<int>(12*z*scale);XSetForeground(display,gc,color("#34343a"));XFillArc(display,window,gc,x-shadowW/2,y+3-shadowH/2,shadowW,shadowH,0,360*64);if(u.selected){const int rx=static_cast<int>(16*z*scale),ry=static_cast<int>(9*z*scale);XSetForeground(display,gc,color("#b8cc73"));XDrawArc(display,window,gc,x-rx,y+static_cast<int>(2*z)-ry,rx*2,ry*2,0,360*64);}if(!drawUnitSprite(u,x,y,z))drawPixelUnit(u,x,y,cell);if(u.kind==UnitKind::Villager&&u.carry>0){const char*bundle=u.carryKind==NodeKind::Tree?"#9b6943":u.carryKind==NodeKind::Gold?"#e6bf65":u.carryKind==NodeKind::Berry?"#bc635c":"#a7aaa5";const int bw=static_cast<int>(12*z),bh=static_cast<int>(9*z),bx=x-bw/2,by=y-10*cell+static_cast<int>(2*z);rect(bx,by,bw,bh,"#29272d");rect(bx+static_cast<int>(2*z),by+static_cast<int>(2*z),bw-static_cast<int>(4*z),bh-static_cast<int>(4*z),bundle);}if(u.hp<u.maxHp||u.selected||u.kind==UnitKind::DreadWarlord){const int bw=static_cast<int>((u.kind==UnitKind::DreadWarlord?44:28)*z),bh=std::max(3,static_cast<int>(5*z)),bx=x-bw/2,by=y-10*cell-bh-3;rect(bx,by,bw,bh,"#30282d");rect(bx,by,static_cast<int>(bw*u.hp/u.maxHp),bh,u.faction==Faction::Enemy?"#c45f57":"#92bd75");}}}
  const Building* selectedBuilding()const{for(const auto&b:game.buildings())if(b.id==game.selectedBuildingId())return &b;return nullptr;}
  void drawBuildingRange(){const auto*b=selectedBuilding();if(!b||!visible(*b))return;double range=b->kind==BuildingKind::Watchtower?275:b->kind==BuildingKind::Stronghold?255:b->kind==BuildingKind::EnemyTower?250:0;if(range<=0)return;if(game.tile(static_cast<int>(b->x/TileSize),static_cast<int>(b->y/TileSize)).terrain==Terrain::Hill)range+=48;const double z=viewZoom();const int x=static_cast<int>((b->x-camX)*z),y=static_cast<int>((b->y-camY)*z),r=static_cast<int>(range*z);XSetLineAttributes(display,gc,std::max(1u,static_cast<unsigned>(2*z)),LineOnOffDash,CapButt,JoinMiter);XSetDashes(display,gc,0,"\x06\x06",2);XSetForeground(display,gc,color("#d9c86b"));XDrawArc(display,window,gc,x-r,y-r,static_cast<unsigned>(r*2),static_cast<unsigned>(r*2),0,360*64);XSetLineAttributes(display,gc,0,LineSolid,CapButt,JoinMiter);}
  void drawBuildingSelection(){const auto*b=selectedBuilding();if(!b||!visible(*b))return;const double z=viewZoom();const int cx=static_cast<int>((b->x-camX)*z),cy=static_cast<int>((b->y-camY)*z),hx=static_cast<int>(b->width*TileSize*z/2),hy=static_cast<int>(b->height*TileSize*z/2);const char*shade=b->faction==Faction::Player?"#f8e5a9":"#d86b6a";for(int dx:{-1,1})for(int dy:{-1,1}){const int x=cx+dx*hx,y=cy+dy*hy;line(x+(dx>0?-15:0),y,x+(dx>0?1:16),y,shade);line(x,y+(dy>0?-11:0),x,y+(dy>0?1:12),shade);}}
  void drawGroundEffects(){const double z=viewZoom();for(const auto&e:game.groundEffects())if(visible(e.x,e.y)){const double progress=1.0-e.life/std::max(.001,e.maxLife),scale=e.kind==GroundEffectKind::SolarFlare?.72+.28*progress:.4+.7*progress;const int x=static_cast<int>((e.x-camX)*z),y=static_cast<int>((e.y-camY)*z),rx=std::max(2,static_cast<int>(std::round(e.radius*scale*z))),ry=e.kind==GroundEffectKind::SolarFlare?rx:std::max(2,static_cast<int>(std::round(e.radius*.65*scale*z)));XSetLineAttributes(display,gc,std::max(1u,static_cast<unsigned>(std::round((e.kind==GroundEffectKind::SolarFlare?4:3)*z))),LineSolid,CapButt,JoinMiter);XSetForeground(display,gc,color(e.color));XDrawArc(display,window,gc,x-rx,y-ry,static_cast<unsigned>(rx*2),static_cast<unsigned>(ry*2),0,360*64);if(e.kind==GroundEffectKind::SolarFlare){XSetForeground(display,gc,color("#fff4c4"));line(x-7*static_cast<int>(z),y,x+7*static_cast<int>(z),y,"#fff4c4");line(x,y-7*static_cast<int>(z),x,y+7*static_cast<int>(z),"#fff4c4");}XSetLineAttributes(display,gc,0,LineSolid,CapButt,JoinMiter);}}
  void drawProjectiles(){const double z=viewZoom();for(const auto&p:game.projectiles())if(visible(p.x,p.y)){const int x=static_cast<int>((p.x-camX)*z),y=static_cast<int>((p.y-camY)*z);const char*shade=p.kind==UnitKind::Sunweaver?"#d6a7ff":p.faction==Faction::Enemy?"#d9827c":"#f5df9a";if(p.kind==UnitKind::Sunweaver){circle(x,y,std::max(4,static_cast<int>(5*z)),"#553b75","#342b3d");circle(x,y,std::max(2,static_cast<int>(3*z)),"#f3d8ff","#a989cf");}else{const double dx=p.targetX-p.x,dy=p.targetY-p.y,len=std::max(1.0,std::hypot(dx,dy)),ux=dx/len,uy=dy/len,px=-uy,py=ux;const int tailX=x-static_cast<int>(ux*7*z),tailY=y-static_cast<int>(uy*7*z),tipX=x+static_cast<int>(ux*3*z),tipY=y+static_cast<int>(uy*3*z);line(tailX+static_cast<int>(px*2*z),tailY+static_cast<int>(py*2*z),tipX+static_cast<int>(px*2*z),tipY+static_cast<int>(py*2*z),"#393239");line(tailX,tailY,tipX,tipY,shade);line(tipX,tipY,tipX-static_cast<int>((ux+px*.8)*4*z),tipY-static_cast<int>((uy+py*.8)*4*z),"#f0e2c1");line(tipX,tipY,tipX-static_cast<int>((ux-px*.8)*4*z),tipY-static_cast<int>((uy-py*.8)*4*z),shade);}}}
  void drawEffects(){const double z=viewZoom();for(const auto&p:game.particles())if(visible(p.x,p.y)){const int x=static_cast<int>((p.x-camX)*z),y=static_cast<int>((p.y-camY-p.z)*z),size=std::max(1,static_cast<int>(std::round(p.size*z)));rect(x-1,y-1,size+2,size+2,"#28262d");rect(x,y,size,size,p.color.c_str());}for(const auto&t:game.floatingTexts())if(visible(t.x,t.y+20)){const int x=static_cast<int>((t.x-camX)*z),y=static_cast<int>((t.y-camY)*z);text(x+1,y+1,t.text,"#28262d");text(x,y,t.text,t.color.c_str());}}
  bool onMinimap(int x,int y)const{const int size=128,mx=ViewW-size-16,my=HeaderH+16;return x>=mx-4&&x<mx+size+4&&y>=my-4&&y<my+size+4;}
  void drawMap(){
    const int mw=128,mh=128,mx=ViewW-mw-16,my=HeaderH+16;
    rect(mx-4,my-4,mw+8,mh+8,"#181a21","#b8a277");
    for(int ty=0;ty<game.height();++ty)for(int tx=0;tx<game.width();++tx){const auto&t=game.tile(tx,ty);if(!t.seen)continue;const int x0=tx*mw/game.width(),x1=std::max(x0+1,(tx+1)*mw/game.width()),y0=ty*mh/game.height(),y1=std::max(y0+1,(ty+1)*mh/game.height());const char*shade="#66844c";switch(t.terrain){case Terrain::Grass:shade="#66844c";break;case Terrain::Meadow:shade="#829b55";break;case Terrain::Dirt:shade="#98764d";break;case Terrain::Cobble:shade="#77736c";break;case Terrain::Water:shade=game.winter()?"#a5c0c5":"#365d71";break;case Terrain::Hill:shade="#85914e";break;case Terrain::Cliff:shade="#71614e";break;case Terrain::Ramp:shade="#a99a61";break;case Terrain::Sand:shade="#b69b66";break;case Terrain::Corrupted:shade="#4e455d";break;case Terrain::Void:shade="#080a10";break;}if(!t.visible)shade=fogTerrainShade(t.terrain);rect(mx+x0,my+y0,x1-x0,y1-y0,shade);}
    for(const auto&n:game.nodes())if(n.amount>0&&(n.kind==NodeKind::Stone||n.kind==NodeKind::Gold)&&game.tile(static_cast<int>(n.x/TileSize),static_cast<int>(n.y/TileSize)).seen){const int x=mx+static_cast<int>(n.x/(game.width()*TileSize)*mw),y=my+static_cast<int>(n.y/(game.height()*TileSize)*mh);rect(x-1,y-1,3,3,n.kind==NodeKind::Gold?"#f1c953":"#c1c8c4");}
    for(const auto&b:game.buildings()){if(b.faction==Faction::Enemy&&!visible(b))continue;const int x=mx+static_cast<int>(b.x/(game.width()*TileSize)*mw),y=my+static_cast<int>(b.y/(game.height()*TileSize)*mh),w=std::max(3,b.width*mw/game.width()),h=std::max(3,b.height*mh/game.height());rect(x-w/2,y-h/2,w,h,b.faction==Faction::Player?"#edd192":"#d67b70");}
    for(const auto&u:game.units()){const auto&t=game.tile(static_cast<int>(u.x/TileSize),static_cast<int>(u.y/TileSize));if(u.faction==Faction::Enemy&&!t.visible)continue;const int x=mx+static_cast<int>(u.x/(game.width()*TileSize)*mw),y=my+static_cast<int>(u.y/(game.height()*TileSize)*mh);rect(x-1,y-1,3,3,u.faction==Faction::Player?"#f2d16f":"#ff4655");}
    const double z=viewZoom();const int rawX=static_cast<int>(camX/(game.width()*TileSize)*mw),rawY=static_cast<int>(camY/(game.height()*TileSize)*mh),rawW=static_cast<int>(ViewW/z/(game.width()*TileSize)*mw),rawH=static_cast<int>(ViewH/z/(game.height()*TileSize)*mh),vx=std::max(0,rawX),vy=std::max(0,rawY),vr=std::min(mw,rawX+rawW),vb=std::min(mh,rawY+rawH);if(vr>vx&&vb>vy){XSetForeground(display,gc,color("#e0cf9a"));XDrawRectangle(display,window,gc,mx+vx,my+vy,vr-vx,vb-vy);}
  }
  void drawObjectives(){
    const int x=14,y=HeaderH+34,w=236,h=82;rect(x,y,w,h,"#20242c","#8f7854");text(x+10,y+18,"CHAPTER OBJECTIVES","#f0d48a");
    text(x+10,y+38,std::string(game.builtLumberCamp()?"[x] ":"[ ] ")+"Build a Lumber Camp",game.builtLumberCamp()?"#9fc77b":"#d9d4c8");
    const bool trained=game.trainedSoldiers()>=2;text(x+10,y+56,std::string(trained?"[x] ":"[ ] ")+"Train two soldiers  "+std::to_string(std::min(2,game.trainedSoldiers()))+"/2",trained?"#9fc77b":"#d9d4c8");
    const bool secured=game.enemyBuildingsRemaining()==0;text(x+10,y+74,std::string(secured?"[x] ":"[ ] ")+"Defeat the Dread Horde",secured?"#9fc77b":"#d9d4c8");
  }
  void drawHud(){
    rect(0,0,ViewW,HeaderH,"#20242c");rect(0,HeaderH-2,ViewW,2,"#d1aa63");
    text(20,28,"RADIANT REALMS","#f2d17a");text(21,49,game.realmName()+"  /  Chapter "+std::to_string(game.realmId()),"#b9b5aa");
    const auto&r=game.resources();text(340,28,"WOOD  "+std::to_string(r.wood),"#d7c194");text(465,28,"STONE  "+std::to_string(r.stone),"#c1c7c3");text(590,28,"FOOD  "+std::to_string(r.food),"#b9d17b");text(705,28,"GOLD  "+std::to_string(r.gold),"#efc35a");
    const int sec=static_cast<int>(game.elapsed());const std::string season=game.winter()?"WINTER":"SUMMER",weather=game.weather()==Weather::Rain?"RAIN":game.weather()==Weather::Snow?"SNOW":"CLEAR";text(842,28,season+" / "+weather,"#d5d0bd");text(842,49,"Day "+std::to_string(1+sec/120)+" | "+std::to_string(sec/60)+":"+(sec%60<10?"0":"")+std::to_string(sec%60),"#aaa89c");text(1000,49,"Wave "+std::to_string(game.waveNumber()+1)+" / "+std::to_string(static_cast<int>(game.waveTimer()))+"s | x"+std::to_string(game.speed()),"#d8c697");const int ctlY=5;rect(1030,ctlY,70,20,"#30343d","#786749");text(1036,ctlY+14,game.paused()?"RESUME":"PAUSE","#e0d4bb");rect(1106,ctlY,54,20,"#30343d","#786749");text(1110,ctlY+14,"x"+std::to_string(game.speed())+" SPEED","#e0d4bb");rect(1166,ctlY,54,20,"#30343d","#786749");text(1177,ctlY+14,"HORN","#e0d4bb");
    const double flareReadyIn=game.heroCooldown();std::string selectedInfo="Pop "+std::to_string(game.population())+" / "+std::to_string(game.populationCap())+"   |   Army "+std::to_string(game.selectedCount())+" selected   |   Keep Tier "+std::to_string(game.keepTier())+"   |   Camps "+std::to_string(game.campsRazed())+"   |   Kills "+std::to_string(game.kills())+"   |   Flare "+(flareReadyIn<=0?std::string("READY"):std::to_string(static_cast<int>(std::ceil(flareReadyIn)))+"s");
    for(const auto&b:game.buildings())if(b.id==game.selectedBuildingId()){selectedInfo+="   |   "+name(b.kind)+"  "+std::to_string(static_cast<int>(b.hp))+" HP";if(!b.queue.empty())selectedInfo+="  |  Queue "+std::to_string(b.queue.size());}
    if(const Node*n=game.selectedNode()){const char*kind=n->kind==NodeKind::Tree?"Wood":n->kind==NodeKind::Stone?"Stone":n->kind==NodeKind::Berry?"Berries":"Gold";selectedInfo+="   |   "+std::string(kind)+" deposit  "+std::to_string(n->amount);}
    text(20,HeaderH+24,selectedInfo,"#e1d3b8");drawMap();drawObjectives();
    rect(0,ViewH-FooterH,ViewW,FooterH,"#20242c");rect(0,ViewH-FooterH,ViewW,2,"#d1aa63");
    std::string mode=placing?"PLACE  "+name(placement)+" - left-click a free site":flareMode?"SOLAR FLARE  - left-click to cast (Q)":rallyMode?"RALLY POINT  - right-click explored ground":attackMode?"ATTACK ORDER  - choose a destination":moveMode?"MOVE ORDER  - choose a destination":"Right-click: move / focus target  |  Z: move order  |  X: attack order  |  F: select army";
    text(20,ViewH-FooterH+25,mode,"#f0d48a");
    const char*buildingLabels[]={"Cottage","Lumber","Quarry","Windmill","Barracks","Archery","Tower","Smith","Sanctum","Wall"};
    for(int i=0;i<10;++i){const int bx=12+i*126,by=ViewH-FooterH+34;const bool available=game.isBuildingUnlocked(BuildKeys[i]);const std::string key=i==9?"0":std::to_string(i+1);rect(bx,by,120,22,placing&&placement==BuildKeys[i]?"#4c583f":available?"#30343d":"#272a31",available?"#786749":"#46434a");text(bx+6,by+15,key+" "+buildingLabels[i],available?"#e0d4bb":"#77767a");}
    const char*trainLabels[]={"V Villager","R Spearman","K Knight","E Archer","M Mage","P Paladin"};
    for(int i=0;i<6;++i){const int bx=12+i*210,by=ViewH-FooterH+61;rect(bx,by,204,22,"#30343d","#786749");text(bx+7,by+15,trainLabels[i],"#d7d1c3");}
    text(20,ViewH-FooterH+99,"WASD pan | wheel zoom | Z move order | Space pause | +/- speed | Y raid horn | H Keep | Q Flare | G/B/N stance | F1-F5 workers","#9da39e");
    if(!game.banner().empty()){rect(ViewW/2-230,HeaderH+4,460,26,"#24262f","#79664c");text(ViewW/2-220,HeaderH+22,game.banner(),"#ecd18f");}
    if(game.paused()&&!game.relicChoicePending()){rect(ViewW/2-78,ViewH/2-24,156,48,"#252a32","#f0d48a");text(ViewW/2-30,ViewH/2+6,"PAUSED","#f0d48a");}
    if(game.won()||game.defeated()){rect(ViewW/2-220,ViewH/2-62,440,124,"#252a32","#d1aa63");text(ViewW/2-170,ViewH/2-15,game.won()?"REALM SECURED":"THE KEEP HAS FALLEN","#f0d48a");text(ViewW/2-175,ViewH/2+15,game.won()?"Press C for the next unlocked chapter":"Press Enter to retry this chapter","#e4dcc8");text(ViewW/2-110,ViewH/2+40,std::to_string(game.kills())+" enemies defeated","#bcb5a7");}
    if(techMenu)drawTechMenu();if(campaignMenu)drawCampaignMenu();if(helpMenu)drawHelp();if(game.relicChoicePending())drawRelicMenu();
  }
  void overlayCard(const char*title,const char*subtitle){rect(ViewW/2-255,ViewH/2-250,510,500,"#282933","#b99a67");rect(ViewW/2-255,ViewH/2-250,510,58,"#37323b","#b99a67");text(ViewW/2-224,ViewH/2-214,title,"#f1d28c");text(ViewW/2-224,ViewH/2-195,subtitle,"#c2b9a8");}
  void drawTechMenu(){overlayCard("ROYAL CODEX","Click a technology or press 1-9 | Escape closes");int y=ViewH/2-157;for(int i=0;i<9;++i){Technology t=TechList[i];const bool done=game.researched(t);const char*shade=done?"#84b57b":"#e8dcc4";text(ViewW/2-220,y,"["+std::to_string(i+1)+"]  "+std::string(TechNames[i])+(done?"  (DONE)":""),shade);y+=36;}text(ViewW/2-220,ViewH/2+186,"Sanctum and Prismatic Rites require Keep Tier II; troop recipes need their blueprint.","#aaa79d");}
  void drawCampaignMenu(){overlayCard("FRONTIER CAMPAIGN","Click a realm or press 1-3 | locked chapters require victory");for(int i=0;i<3;++i){const bool open=i+1<=game.unlockedRealm();const int y=ViewH/2-155+i*72;text(ViewW/2-220,y,"["+std::to_string(i+1)+"]  "+std::string(RealmNames[i])+(open?"":"  (LOCKED)"),open?"#f0d48a":"#77777a");text(ViewW/2-185,y+23,i==0?"Meadow frontier | establish a first settlement":i==1?"Amber canyon | stronger enemy camps":"Obsidian border | final campaign realm","#b5b1a6");}text(ViewW/2-220,ViewH/2+105,"Your active realm will be replaced when you travel.","#aaa79d");}
  void drawHelp(){overlayCard("FRONTIER FIELD GUIDE","Controls and strategy");const char*rows[]={"WASD / arrows     Pan camera; wheel zooms around the pointer.","Left-click           Select units, place buildings, or cast the Flare.","Right-click          Move selected troops; click enemies to engage.","1-0                   Select building placement; Escape cancels.","V / R / K / E       Train villagers, spearmen, knights, archers.","M / P                 Train Sunweavers and Prism Paladins.","F / Z / X / Q         Army select / move / attack / Solar Flare.","T / U / C / J       Research / upgrade / campaign / guide.","Space                  Pause. F1-F5 assign worker resource roles.","Explore outward: fog hides enemy camps until your scouts approach.","Villagers gather finite nearby deposits and return to settlement.","Winter freezes lakes; rain and snow reduce vision."};int y=ViewH/2-155;for(auto row:rows){text(ViewW/2-222,y,row,"#ded6c5");y+=27;}text(ViewW/2-220,ViewH/2+188,"Press Escape or J to close.","#e7c978");}
  void drawRelicMenu(){overlayCard("CHOOSE A RELIC","Choose one permanent boon for this realm");const auto&choices=game.relicChoices();for(size_t i=0;i<choices.size();++i){const int y=ViewH/2-153+static_cast<int>(i)*84;text(ViewW/2-220,y,"["+std::to_string(i+1)+"]  "+relicName(choices[i]),"#f0d48a");text(ViewW/2-185,y+24,relicDescription(choices[i]),"#d5d0c5");}text(ViewW/2-220,ViewH/2+181,"Choice pauses the realm until selected.","#aaa79d");}
  std::string relicDescription(Relic r)const{switch(r){case Relic::VanguardBanner:return "Spearmen and Knights deal +5 damage.";case Relic::SunfeatherQuiver:return "Archers, Mages and towers attack faster.";case Relic::GoldenHarvest:return "Villagers carry more from each resource node.";case Relic::Hearthstone:return "+8 population capacity.";case Relic::LionheartCrest:return "Melee troops regenerate health over time.";case Relic::ArclandsConduit:return "Solar Flare recharges faster.";case Relic::RadiantPrism:return "Your troops and towers deal bonus damage.";}return "";}
  void render(){rect(0,0,ViewW,ViewH,"#080a10");drawWorld();drawHud();XFlush(display);}
  void zoomAt(int x,int y,double factor){const double oldZoom=viewZoom(),wx=camX+x/oldZoom,wy=camY+y/oldZoom;const int step=factor>1?1:-1;zoom=std::clamp(std::round(zoom)+step,1.0,4.0);const double newZoom=viewZoom();camX=wx-x/newZoom;camY=wy-y/newZoom;clampCamera();}
  void useTech(int n){if(n<0||n>=9)return;if(game.research(TechList[n]))techMenu=false;}
  void togglePlacement(BuildingKind kind){if(!game.isBuildingUnlocked(kind)){techMenu=true;placing=flareMode=attackMode=moveMode=rallyMode=false;return;}if(placing&&placement==kind)placing=false;else{placement=kind;placing=true;}game.clearSelection();flareMode=attackMode=moveMode=rallyMode=false;}
  void keyDown(XKeyEvent&e){const KeySym k=XLookupKeysym(&e,0);const bool shift=(e.state&ShiftMask)!=0;
    if(k==XK_w||k==XK_Up)panUp=true;if(k==XK_s||k==XK_Down)panDown=true;if(k==XK_a||k==XK_Left)panLeft=true;if(k==XK_d||k==XK_Right)panRight=true;if(e.keycode&&e.type==KeyPress&&e.state&ControlMask)return;
    if(game.relicChoicePending()){if(k>=XK_1&&k<=XK_3){int i=static_cast<int>(k-XK_1);if(i<static_cast<int>(game.relicChoices().size()))game.chooseRelic(game.relicChoices()[i]);}return;}
    if(techMenu){if(k>=XK_1&&k<=XK_9)useTech(static_cast<int>(k-XK_1));else if(k==XK_Escape||k==XK_t)techMenu=false;return;}
    if(campaignMenu){if(k>=XK_1&&k<=XK_3){const int id=static_cast<int>(k-XK_0);if(id<=game.unlockedRealm()){game.startRealm(id);campaignMenu=false;centerOnKeep();}}else if(k==XK_Escape||k==XK_c)campaignMenu=false;return;}
    if(helpMenu){if(k==XK_Escape||k==XK_j||k==XK_question)helpMenu=false;return;}
    if(game.won()||game.defeated()){if(k==XK_Return||k==XK_KP_Enter){game.restart();centerOnKeep();}else if(k==XK_c){campaignMenu=true;}return;}
    if(k==XK_Escape){placing=flareMode=attackMode=moveMode=rallyMode=false;game.clearSelection();}
    else if(k==XK_space)game.togglePause();else if(k==XK_plus||k==XK_equal||k==XK_minus)game.toggleSpeed();else if(k==XK_y||k==XK_Y)game.callWaveEarly();else if(k==XK_h||k==XK_H)centerOnKeep();else if(k==XK_t||k==XK_T){techMenu=true;rallyMode=moveMode=attackMode=false;}else if(k==XK_c||k==XK_C){campaignMenu=true;rallyMode=moveMode=attackMode=false;}else if(k==XK_j||k==XK_J||k==XK_question){helpMenu=true;rallyMode=moveMode=attackMode=false;}
    else if(k==XK_u||k==XK_U)game.upgradeKeep();else if(k==XK_f||k==XK_F)game.selectArmy();else if(k==XK_z||k==XK_Z){if(game.selectedCount()==0)game.selectArmy();moveMode=!moveMode;placing=flareMode=attackMode=rallyMode=false;}else if(k==XK_x||k==XK_X){if(game.selectedCount()==0)game.selectArmy();attackMode=!attackMode;placing=flareMode=moveMode=rallyMode=false;}
    else if(k==XK_q||k==XK_Q){const bool hasReadyWarden=game.heroCooldown()<=0&&std::any_of(game.units().begin(),game.units().end(),[](const Unit&u){return u.faction==Faction::Player&&u.kind==UnitKind::Warden;});if(hasReadyWarden){flareMode=!flareMode;placing=attackMode=moveMode=rallyMode=false;}}
    else if(k==XK_g||k==XK_G)game.setArmyStance(ArmyStance::Aggressive);else if(k==XK_b||k==XK_B)game.setArmyStance(ArmyStance::Hold);else if(k==XK_n||k==XK_N)game.setArmyStance(ArmyStance::Defend);
    else if((k==XK_r||k==XK_R)&&shift){if(game.canSetRallyPoint(game.selectedBuildingId())){rallyMode=true;placing=flareMode=attackMode=moveMode=false;}}else if(k==XK_v||k==XK_V)game.recruit(UnitKind::Villager);else if(k==XK_r||k==XK_R)game.recruit(UnitKind::Spearman);else if(k==XK_k||k==XK_K)game.recruit(UnitKind::Swordsman);else if(k==XK_e||k==XK_E)game.recruit(UnitKind::Archer);else if(k==XK_m||k==XK_M)game.recruit(UnitKind::Sunweaver);else if(k==XK_p||k==XK_P)game.recruit(UnitKind::PrismPaladin);
    else if(k>=XK_1&&k<=XK_9)togglePlacement(BuildKeys[static_cast<int>(k-XK_1)]);else if(k==XK_0)togglePlacement(BuildKeys[9]);
    else if(k>=XK_F1&&k<=XK_F5){const int i=static_cast<int>(k-XK_F1);const WorkerRole role=static_cast<WorkerRole>(i+1);game.assignWorkerRole(role,shift?-1:1);}
    else if(k==XK_bracketleft)game.adjustWorkerRole(selectedRole,-1);else if(k==XK_bracketright)game.adjustWorkerRole(selectedRole,1);
  }
  void keyUp(XKeyEvent&e){const KeySym k=XLookupKeysym(&e,0);if(k==XK_w||k==XK_Up)panUp=false;if(k==XK_s||k==XK_Down)panDown=false;if(k==XK_a||k==XK_Left)panLeft=false;if(k==XK_d||k==XK_Right)panRight=false;}
  void click(int x,int y,unsigned state){rallyMode=false;worldAt(x,y);if(game.relicChoicePending()){if(y>=ViewH/2-180&&y<ViewH/2+100){const int i=(y-(ViewH/2-153))/84;if(i>=0&&i<static_cast<int>(game.relicChoices().size()))game.chooseRelic(game.relicChoices()[i]);}return;}if(techMenu){const int first=ViewH/2-157;if(x>=ViewW/2-235&&x<=ViewW/2+235&&y>=first-12&&y<first+9*36){const int row=(y-first+18)/36;if(row>=0&&row<9)useTech(row);}else if(y<ViewH/2-250||y>ViewH/2+250||x<ViewW/2-255||x>ViewW/2+255)techMenu=false;return;}if(campaignMenu){bool choseRealm=false;for(int i=0;i<3;++i){const int rowY=ViewH/2-155+i*72;if(x>=ViewW/2-235&&x<=ViewW/2+235&&y>=rowY-14&&y<=rowY+39){const int id=i+1;if(id<=game.unlockedRealm()){game.startRealm(id);campaignMenu=false;centerOnKeep();}choseRealm=true;break;}}if(!choseRealm&&(y<ViewH/2-250||y>ViewH/2+250||x<ViewW/2-255||x>ViewW/2+255))campaignMenu=false;return;}if(helpMenu){if(y<ViewH/2-250||y>ViewH/2+250||x<ViewW/2-255||x>ViewW/2+255)helpMenu=false;return;}if(y<HeaderH){if(y>=5&&y<26){if(x>=1030&&x<1100)game.togglePause();else if(x>=1106&&x<1160)game.toggleSpeed();else if(x>=1166&&x<1220&&!game.paused()&&!game.won()&&!game.defeated())game.callWaveEarly();}return;}if(onMinimap(x,y)){const int mw=128,mh=128,mx=ViewW-mw-16,my=HeaderH+16;const double wx=(x-mx)*game.width()*TileSize/mw,wy=(y-my)*game.height()*TileSize/mh;const double z=viewZoom();camX=wx-ViewW/(2*z);camY=wy-ViewH/(2*z);clampCamera();return;}if(y>=ViewH-FooterH){const int buildY=ViewH-FooterH+34,trainY=ViewH-FooterH+61;if(y>=buildY&&y<buildY+22&&x>=12){const int i=(x-12)/126;if(i>=0&&i<10&&(x-12)%126<120){togglePlacement(BuildKeys[i]);return;}}if(y>=trainY&&y<trainY+22&&x>=12){const int i=(x-12)/210;if(i>=0&&i<6&&(x-12)%210<204){placing=flareMode=attackMode=moveMode=rallyMode=false;game.recruit(TrainKeys[i]);return;}}return;}if(y<HeaderH+24)return;if(flareMode){game.solarFlare(mouseWX,mouseWY);flareMode=false;return;}if(placing){if(game.place(placement,mouseWX,mouseWY)&&(!(state&ShiftMask)||!game.canAfford(placement)))placing=false;}else{const Unit*hit=nullptr;double nearest=24;for(const auto&u:game.units())if(u.faction==Faction::Player&&visible(u.x,u.y)){const double d=std::hypot(mouseWX-u.x,mouseWY-u.y);if(d<nearest){nearest=d;hit=&u;}}bool sameKind=false;if(hit){const auto now=std::chrono::steady_clock::now();sameKind=hasLastUnitClick&&hit->kind==lastUnitKind&&std::chrono::duration_cast<std::chrono::milliseconds>(now-lastUnitClick).count()<320;lastUnitClick=now;lastUnitKind=hit->kind;hasLastUnitClick=true;}game.selectAt(mouseWX,mouseWY,state&ShiftMask,sameKind);}}
};
}

int main() {
  Display* display=XOpenDisplay(nullptr);
  if(!display){std::cerr<<"Could not initialize the game display.\n";return 1;}
  const int screen=DefaultScreen(display);
  Window window=XCreateSimpleWindow(display,RootWindow(display,screen),40,40,ViewW,ViewH,1,BlackPixel(display,screen),BlackPixel(display,screen));
  if(!window){std::cerr<<"Could not create the game window.\n";XCloseDisplay(display);return 1;}
  XStoreName(display,window,"Radiant Realms - Frontier Campaign");
  XSelectInput(display,window,ExposureMask|KeyPressMask|KeyReleaseMask|ButtonPressMask|ButtonReleaseMask|PointerMotionMask|StructureNotifyMask);
  Atom wmDelete=XInternAtom(display,"WM_DELETE_WINDOW",False);XSetWMProtocols(display,window,&wmDelete,1);
  XSizeHints hints{};hints.flags=PMinSize;hints.min_width=DesignW;hints.min_height=DesignH;XSetWMNormalHints(display,window,&hints);
  GC gc=XCreateGC(display,window,0,nullptr);XMapWindow(display,window);
  Frontend ui(display,screen,window,gc);bool running=true;
  auto previous=std::chrono::steady_clock::now(),lastSave=previous;
  while(running){
    while(XPending(display)){
      XEvent e;XNextEvent(display,&e);
      if(e.type==ClientMessage&&static_cast<Atom>(e.xclient.data.l[0])==wmDelete)running=false;
      else if(e.type==ConfigureNotify){if(e.xconfigure.width!=ViewW||e.xconfigure.height!=ViewH)ui.resizeView(e.xconfigure.width,e.xconfigure.height);}
      else if(e.type==KeyPress)ui.keyDown(e.xkey);
      else if(e.type==KeyRelease){XEvent next{};if(XPending(display)&&XPeekEvent(display,&next)&&next.type==KeyPress&&next.xkey.keycode==e.xkey.keycode&&next.xkey.time==e.xkey.time){XNextEvent(display,&next);continue;}ui.keyUp(e.xkey);}
      else if(e.type==ButtonPress){
        if(e.xbutton.button==Button4)ui.zoomAt(e.xbutton.x,e.xbutton.y,1.15);
        else if(e.xbutton.button==Button5)ui.zoomAt(e.xbutton.x,e.xbutton.y,1/1.15);
        else if(e.xbutton.button==Button3){const bool onMinimap=ui.onMinimap(e.xbutton.x,e.xbutton.y);const bool inWorld=e.xbutton.y>HeaderH+24&&e.xbutton.y<ViewH-FooterH;if(inWorld&&!onMinimap&&!ui.techMenu&&!ui.campaignMenu&&!ui.helpMenu&&!ui.game.relicChoicePending()&&!ui.placing&&!ui.flareMode){ui.worldAt(e.xbutton.x,e.xbutton.y);if(ui.rallyMode){if(ui.game.setRallyPoint(ui.game.selectedBuildingId(),ui.mouseWX,ui.mouseWY))ui.rallyMode=false;}else ui.game.command(ui.mouseWX,ui.mouseWY,ui.attackMode,ui.moveMode);ui.attackMode=ui.moveMode=false;}}
        else if(e.xbutton.button==Button2||(e.xbutton.button==Button1&&(e.xbutton.state&Mod1Mask))){ui.dragging=true;ui.lastX=e.xbutton.x;ui.lastY=e.xbutton.y;}
        else if(e.xbutton.button==Button1){ui.worldAt(e.xbutton.x,e.xbutton.y);ui.selectDragging=true;ui.selectStartX=e.xbutton.x;ui.selectStartY=e.xbutton.y;ui.selectStartWX=ui.mouseWX;ui.selectStartWY=ui.mouseWY;}
      }
      else if(e.type==ButtonRelease){
        if(e.xbutton.button==Button2)ui.dragging=false;
        if(e.xbutton.button==Button1){
          ui.dragging=false;ui.worldAt(e.xbutton.x,e.xbutton.y);
          if(ui.selectDragging){
            const bool box=std::abs(e.xbutton.x-ui.selectStartX)>7||std::abs(e.xbutton.y-ui.selectStartY)>7;
            const bool inWorld=e.xbutton.y>HeaderH+24&&e.xbutton.y<ViewH-FooterH&&!ui.onMinimap(e.xbutton.x,e.xbutton.y);const bool startInWorld=ui.selectStartY>HeaderH+24&&ui.selectStartY<ViewH-FooterH&&!ui.onMinimap(ui.selectStartX,ui.selectStartY);
            if((ui.moveMode||ui.attackMode)&&inWorld&&(!box||startInWorld)&&!ui.placing&&!ui.flareMode&&!ui.techMenu&&!ui.campaignMenu&&!ui.helpMenu&&!ui.game.relicChoicePending()){ui.worldAt(e.xbutton.x,e.xbutton.y);ui.game.command(ui.mouseWX,ui.mouseWY,ui.attackMode,ui.moveMode);ui.attackMode=ui.moveMode=false;}
            else if(box){if(startInWorld&&inWorld&&!ui.placing&&!ui.flareMode&&!ui.techMenu&&!ui.campaignMenu&&!ui.helpMenu&&!ui.game.relicChoicePending())ui.game.selectRectangle(ui.selectStartWX,ui.selectStartWY,ui.mouseWX,ui.mouseWY,(e.xbutton.state&ShiftMask)!=0);}
            else ui.click(e.xbutton.x,e.xbutton.y,e.xbutton.state);
          }
          ui.selectDragging=false;
        }
      }
      else if(e.type==MotionNotify){
        if(ui.dragging){const double z=ui.viewZoom();ui.camX-=(e.xmotion.x-ui.lastX)/z;ui.camY-=(e.xmotion.y-ui.lastY)/z;ui.lastX=e.xmotion.x;ui.lastY=e.xmotion.y;}
        ui.worldAt(e.xmotion.x,e.xmotion.y);
      }
    }
    const auto now=std::chrono::steady_clock::now();const double dt=std::chrono::duration<double>(now-previous).count();previous=now;
    const int panX=static_cast<int>(ui.panRight)-static_cast<int>(ui.panLeft),panY=static_cast<int>(ui.panDown)-static_cast<int>(ui.panUp);const double pan=490*std::min(dt,.05)/ui.viewZoom()*(panX&&panY?std::sqrt(.5):1.0);
    ui.camX+=panX*pan;
    ui.camY+=panY*pan;
    ui.clampCamera();
    ui.game.update(std::min(dt,.05));
    if(std::chrono::duration<double>(now-lastSave).count()>8){ui.game.save(ui.savePath);lastSave=now;}
    ui.render();std::this_thread::sleep_for(std::chrono::milliseconds(16));
  }
  ui.game.save(ui.savePath);XFreeGC(display,gc);XDestroyWindow(display,window);XCloseDisplay(display);return 0;
}
#endif
