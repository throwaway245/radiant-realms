#pragma once
// Minimal SDL3-backed compatibility layer for the existing immediate-mode game UI.
// All platforms share this window, input, primitive drawing, and image path.
// The X11-flavoured names are retained to keep the game frontend compact; the
// default window renderer is SDL_GPU-backed, with SDL_Render as its common API.
#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>
#include <algorithm>
#include <cmath>
#include <array>
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <deque>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

using RRAtom=unsigned long; using RRKeySym=unsigned long; using RRWindow=SDL_Window*;
struct RRDisplay; struct GCData { RRDisplay* d{}; SDL_Color c{0,0,0,255}; int width{1}; bool dashed{}; }; using RRGC=GCData*;
struct RRPoint { short x{},y{}; }; struct RRColor { unsigned long pixel{}; unsigned short red{},green{},blue{}; };
struct RRSizeHints { long flags{}; int min_width{},min_height{}; };
struct RRKeyEvent { int type{}; unsigned int keycode{},state{}; unsigned long time{}; };
struct RRButtonEvent { int type{}; unsigned int button{},state{}; int x{},y{}; };
struct RRMotionEvent { int type{}; int x{},y{}; }; struct RRConfigureEvent { int width{},height{}; };
struct RRQuitEvent { struct { long l[5]{}; } data; };
struct RRUiEvent { int type{}; RRKeyEvent xkey{}; RRButtonEvent xbutton{}; RRMotionEvent xmotion{}; RRConfigureEvent xconfigure{}; RRQuitEvent xclient{}; };
struct RRImage { int width{},height{}; char* data{}; };
struct PixmapData { SDL_Texture* texture{}; int w{},h{}; }; using RRPixmap=PixmapData*;
struct PictureData { SDL_Texture* texture{}; bool window{}; bool flip{}; float alpha{1}; bool owns{}; }; using RRPicture=PictureData*;
struct RRRenderFormat{}; struct RRRenderColor { unsigned short red{},green{},blue{},alpha{}; };
using RRFixed=int; constexpr std::nullptr_t None=nullptr; struct RRTransform { RRFixed matrix[3][3]{}; };
// Fixed 16:9 pixel-art canvas for the entire game (world and UI). By default
// each canvas pixel is presented as a 2x2 block of real output pixels (1920x1080).
constexpr int RRCanvasW=960,RRCanvasH=540,RRDefaultPixelScale=2;
struct RRCanvasViewport { int x{},y{},w{RRCanvasW},h{RRCanvasH},intScale{1}; double scale{1.0}; };
inline RRCanvasViewport rrComputeCanvasViewport(int outputW,int outputH,int canvasW=RRCanvasW,int canvasH=RRCanvasH){
  outputW=std::max(1,outputW);outputH=std::max(1,outputH);
  const int fit=std::min(outputW/canvasW,outputH/canvasH);
  RRCanvasViewport vp{};
  if(fit>=1){vp.intScale=fit;vp.scale=static_cast<double>(fit);vp.w=canvasW*fit;vp.h=canvasH*fit;}
  else{vp.intScale=0;vp.scale=std::min(static_cast<double>(outputW)/canvasW,static_cast<double>(outputH)/canvasH);vp.w=std::max(1,static_cast<int>(std::lround(canvasW*vp.scale)));vp.h=std::max(1,static_cast<int>(std::lround(canvasH*vp.scale)));}
  vp.x=(outputW-vp.w)/2;vp.y=(outputH-vp.h)/2;return vp;
}
inline bool rrWindowToCanvas(double winX,double winY,int winW,int winH,int outputW,int outputH,const RRCanvasViewport&vp,int&canvasX,int&canvasY,int canvasW=RRCanvasW,int canvasH=RRCanvasH){
  const double px=winW>0?winX*(static_cast<double>(outputW)/winW):winX;
  const double py=winH>0?winY*(static_cast<double>(outputH)/winH):winY;
  canvasX=static_cast<int>(std::floor((px-vp.x)/vp.scale));
  canvasY=static_cast<int>(std::floor((py-vp.y)/vp.scale));
  return canvasX>=0&&canvasX<canvasW&&canvasY>=0&&canvasY<canvasH;
}
struct RRDisplay { SDL_Window* window{}; SDL_Renderer* renderer{}; std::deque<RRUiEvent> events; int width{RRCanvasW*RRDefaultPixelScale},height{RRCanvasH*RRDefaultPixelScale},pixelWidth{RRCanvasW*RRDefaultPixelScale},pixelHeight{RRCanvasH*RRDefaultPixelScale}; bool vsync{}; };
inline void rrRefreshDisplaySize(RRDisplay*d){
  if(!d||!d->window)return;
  SDL_GetWindowSize(d->window,&d->width,&d->height);
  if(!d->renderer||!SDL_GetRenderOutputSize(d->renderer,&d->pixelWidth,&d->pixelHeight)){d->pixelWidth=d->width;d->pixelHeight=d->height;}
}
constexpr int KeyPress=2,KeyRelease=3,ButtonPress=4,ButtonRelease=5,MotionNotify=6,ConfigureNotify=22,ClientMessage=33;
constexpr long PMinSize=1L; constexpr int False=0,True=1,Button1=1,Button2=2,Button3=3,Button4=4,Button5=5;
constexpr int LineSolid=0,LineOnOffDash=1,CapButt=0,JoinMiter=0; constexpr unsigned ShiftMask=1,ControlMask=2,Mod1Mask=4;
constexpr long ExposureMask=1,KeyPressMask=2,KeyReleaseMask=4,ButtonPressMask=8,ButtonReleaseMask=16,PointerMotionMask=32,StructureNotifyMask=64;
constexpr int CoordModeOrigin=0,Convex=0; constexpr int ZPixmap=2,FilterNearest=0,PictStandardARGB32=1,PictOpOver=3;
constexpr RRKeySym RRKey_0='0',RRKey_1='1',RRKey_2='2',RRKey_3='3',RRKey_4='4',RRKey_5='5',RRKey_6='6',RRKey_7='7',RRKey_8='8',RRKey_9='9';
#define RR_KEY(name,ch) constexpr RRKeySym RRKey_##name=ch
RR_KEY(a,'A');RR_KEY(b,'B');RR_KEY(c,'C');RR_KEY(d,'D');RR_KEY(e,'E');RR_KEY(f,'F');RR_KEY(g,'G');RR_KEY(h,'H');RR_KEY(j,'J');RR_KEY(k,'K');RR_KEY(m,'M');RR_KEY(n,'N');RR_KEY(p,'P');RR_KEY(q,'Q');RR_KEY(r,'R');RR_KEY(s,'S');RR_KEY(t,'T');RR_KEY(u,'U');RR_KEY(v,'V');RR_KEY(w,'W');RR_KEY(x,'X');RR_KEY(y,'Y');RR_KEY(z,'Z');
RR_KEY(A,'A');RR_KEY(B,'B');RR_KEY(C,'C');RR_KEY(D,'D');RR_KEY(E,'E');RR_KEY(F,'F');RR_KEY(G,'G');RR_KEY(H,'H');RR_KEY(J,'J');RR_KEY(K,'K');RR_KEY(M,'M');RR_KEY(N,'N');RR_KEY(P,'P');RR_KEY(Q,'Q');RR_KEY(R,'R');RR_KEY(T,'T');RR_KEY(U,'U');RR_KEY(V,'V');RR_KEY(X,'X');RR_KEY(Y,'Y');RR_KEY(Z,'Z');
#undef RR_KEY
constexpr RRKeySym RRKey_Up=SDLK_UP,RRKey_Down=SDLK_DOWN,RRKey_Left=SDLK_LEFT,RRKey_Right=SDLK_RIGHT,RRKey_Escape=SDLK_ESCAPE,RRKey_Return=SDLK_RETURN,RRKey_KP_Enter=SDLK_KP_ENTER,RRKey_space=SDLK_SPACE,RRKey_F1=SDLK_F1,RRKey_F2=SDLK_F2,RRKey_F3=SDLK_F3,RRKey_F4=SDLK_F4,RRKey_F5=SDLK_F5,RRKey_plus=SDLK_PLUS,RRKey_equal=SDLK_EQUALS,RRKey_minus=SDLK_MINUS,RRKey_bracketleft=SDLK_LEFTBRACKET,RRKey_bracketright=SDLK_RIGHTBRACKET,RRKey_question='?',RRKey_Tab=SDLK_TAB;
inline RRFixed rrDoubleToFixed(double v){return static_cast<RRFixed>(v*65536.0);}
inline RRDisplay* rrOpenDisplay(const char*){if(!SDL_Init(SDL_INIT_VIDEO|SDL_INIT_EVENTS))return nullptr;return new RRDisplay{};}
inline void* rrDefaultVisual(RRDisplay*,int){return nullptr;} inline int rrDefaultScreen(RRDisplay*){return 0;} inline RRWindow rrRootWindow(RRDisplay*,int){return nullptr;} inline unsigned long rrBlack(RRDisplay*,int){return 0;}
inline RRWindow rrCreateWindow(RRDisplay*d,RRWindow,int,int,unsigned w,unsigned h,unsigned long,unsigned long,unsigned long){
  d->window=SDL_CreateWindow("Radiant Realms - Frontier Campaign",static_cast<int>(w),static_cast<int>(h),SDL_WINDOW_RESIZABLE|SDL_WINDOW_HIGH_PIXEL_DENSITY);
  if(!d->window)return nullptr;
  // The frame is uploaded as a single nearest-neighbour canvas texture. Prefer
  // SDL3's GPU renderer explicitly so upload, scaling and presentation stay on
  // the GPU; retain SDL_Render's default driver for software/headless sessions.
  d->renderer=SDL_CreateGPURenderer(nullptr,d->window);
  if(d->renderer){SDL_GPUDevice*gpu=SDL_GetGPURendererDevice(d->renderer);const char*driver=gpu?SDL_GetGPUDeviceDriver(gpu):nullptr;SDL_Log("Radiant Realms renderer: SDL_GPU (%s)",driver?driver:"unknown backend");}
  else {
    SDL_Log("SDL_GPU renderer unavailable (%s); trying SDL_Render fallback",SDL_GetError());
    d->renderer=SDL_CreateRenderer(d->window,nullptr);
    if(d->renderer)SDL_Log("Radiant Realms renderer: %s",SDL_GetRendererName(d->renderer));
  }
  if(d->renderer){d->vsync=SDL_SetRenderVSync(d->renderer,1);if(!d->vsync)SDL_SetRenderVSync(d->renderer,0);}
  if(!d->renderer){SDL_DestroyWindow(d->window);d->window=nullptr;return nullptr;}
  rrRefreshDisplaySize(d);
  return d->window;
}
inline int rrSetWindowTitle(RRDisplay*,RRWindow w,const char*t){SDL_SetWindowTitle(w,t);return 0;} inline int rrSelectInput(RRDisplay*,RRWindow,long){return 0;} inline RRAtom rrQuitToken(RRDisplay*,const char*,int){return 1;} inline int rrRegisterQuit(RRDisplay*,RRWindow,RRAtom*,int){return 0;} inline void rrSetMinimumSize(RRDisplay*d,RRWindow,RRSizeHints*h){if(d&&d->window&&h&&(h->flags&PMinSize))SDL_SetWindowMinimumSize(d->window,h->min_width,h->min_height);}
inline RRGC rrCreateGC(RRDisplay*d,RRWindow,unsigned long,void*){return new GCData{d};} inline int rrShowWindow(RRDisplay*,RRWindow w){SDL_ShowWindow(w);return 0;}
// SDL3 folds window events into the generic SDL_EVENT_* space and replaces the
// per-device constants with an SDL_EventType enum, so the translation table is
// simply re-pointed rather than restructured.
inline unsigned rrModifiers(){const SDL_Keymod m=SDL_GetModState();return static_cast<unsigned>((m&SDL_KMOD_SHIFT?ShiftMask:0)|(m&SDL_KMOD_CTRL?ControlMask:0)|(m&SDL_KMOD_ALT?Mod1Mask:0));}
inline int rrPollEvents(RRDisplay*d){SDL_Event e;while(SDL_PollEvent(&e)){RRUiEvent x{};switch(e.type){case SDL_EVENT_QUIT:x.type=ClientMessage;x.xclient.data.l[0]=1;break;case SDL_EVENT_WINDOW_RESIZED:case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:rrRefreshDisplaySize(d);x.type=ConfigureNotify;x.xconfigure.width=d->width;x.xconfigure.height=d->height;break;case SDL_EVENT_KEY_DOWN:case SDL_EVENT_KEY_UP:if(e.type==SDL_EVENT_KEY_DOWN&&e.key.repeat)continue;x.type=e.type==SDL_EVENT_KEY_DOWN?KeyPress:KeyRelease;x.xkey={x.type,static_cast<unsigned>(e.key.key<128?std::toupper(e.key.key):e.key.key),rrModifiers(),static_cast<unsigned long>(e.key.timestamp)};break;case SDL_EVENT_MOUSE_BUTTON_DOWN:case SDL_EVENT_MOUSE_BUTTON_UP:x.type=e.type==SDL_EVENT_MOUSE_BUTTON_DOWN?ButtonPress:ButtonRelease;x.xbutton={x.type,static_cast<unsigned>(e.button.button==SDL_BUTTON_LEFT?Button1:e.button.button==SDL_BUTTON_MIDDLE?Button2:e.button.button==SDL_BUTTON_RIGHT?Button3:e.button.button),rrModifiers(),static_cast<int>(e.button.x),static_cast<int>(e.button.y)};break;case SDL_EVENT_MOUSE_WHEEL:{const int wheelY=e.wheel.direction==SDL_MOUSEWHEEL_FLIPPED?-e.wheel.integer_y:e.wheel.integer_y;x.type=ButtonPress;x.xbutton={ButtonPress,static_cast<unsigned>(wheelY>0?Button4:Button5),0,0,0};float mx=0,my=0;SDL_GetMouseState(&mx,&my);x.xbutton.x=static_cast<int>(mx);x.xbutton.y=static_cast<int>(my);break;}case SDL_EVENT_MOUSE_MOTION:x.type=MotionNotify;x.xmotion={0,static_cast<int>(e.motion.x),static_cast<int>(e.motion.y)};break;default:continue;}d->events.push_back(x);}return static_cast<int>(d->events.size());}
inline int rrNextEvent(RRDisplay*d,RRUiEvent*x){if(d->events.empty())rrPollEvents(d);if(!d->events.empty()){*x=d->events.front();d->events.pop_front();}return 0;} inline int rrPeekEvent(RRDisplay*d,RRUiEvent*x){if(d->events.empty())rrPollEvents(d);if(!d->events.empty())*x=d->events.front();return d->events.empty()?0:1;} inline RRKeySym rrKeySymbol(RRKeyEvent*e,int){return e?e->keycode:0;}
inline int rrSetColor(RRDisplay*,RRGC g,unsigned long p){if(g)g->c={static_cast<Uint8>((p>>16)&255),static_cast<Uint8>((p>>8)&255),static_cast<Uint8>(p&255),255};return 0;}
inline int rrParseColor(RRDisplay*,unsigned long,const char*s,RRColor*c){unsigned r,g,b;if(!s||std::sscanf(s,"#%2x%2x%2x",&r,&g,&b)!=3)return 0;c->red=r*257;c->green=g*257;c->blue=b*257;return 1;} inline int rrAllocateColor(RRDisplay*,unsigned long,RRColor*c){c->pixel=((c->red/257)<<16)|((c->green/257)<<8)|(c->blue/257);return 1;} inline unsigned long rrDefaultPalette(RRDisplay*,int){return 0;}
inline int rrFillRect(RRDisplay*d,RRWindow,RRGC g,int x,int y,unsigned w,unsigned h){SDL_SetRenderDrawColor(d->renderer,g->c.r,g->c.g,g->c.b,255);SDL_FRect r{static_cast<float>(x),static_cast<float>(y),static_cast<float>(w),static_cast<float>(h)};SDL_RenderFillRect(d->renderer,&r);return 0;} inline int rrDrawRect(RRDisplay*d,RRWindow,RRGC g,int x,int y,unsigned w,unsigned h){SDL_SetRenderDrawColor(d->renderer,g->c.r,g->c.g,g->c.b,255);SDL_FRect r{static_cast<float>(x),static_cast<float>(y),static_cast<float>(w),static_cast<float>(h)};for(int i=0;i<std::max(1,g->width);++i){SDL_RenderRect(d->renderer,&r);++r.x;++r.y;r.w-=2;r.h-=2;}return 0;}
inline int rrDrawLine(RRDisplay*d,RRWindow,RRGC g,int x,int y,int xx,int yy){SDL_SetRenderDrawColor(d->renderer,g->c.r,g->c.g,g->c.b,255);if(!g->dashed){SDL_SetRenderScale(d->renderer,1,1);for(int i=0;i<std::max(1,g->width);++i)SDL_RenderLine(d->renderer,x+i,y,xx+i,yy);}else for(int i=0;i<1000;++i){double t=i/1000.0;if(t>1)break;if((i/8)%2==0)SDL_RenderPoint(d->renderer,static_cast<float>(x+(int)((xx-x)*t)),static_cast<float>(y+(int)((yy-y)*t)));}return 0;} inline int rrDrawLines(RRDisplay*d,RRWindow w,RRGC g,RRPoint*p,int n,int){for(int i=1;i<n;++i)rrDrawLine(d,w,g,p[i-1].x,p[i-1].y,p[i].x,p[i].y);return 0;}
inline int rrFillPolygon(RRDisplay*d,RRWindow,RRGC g,RRPoint*p,int n,int,int){if(n<3)return 0;std::vector<SDL_Vertex> v;v.reserve(n);const SDL_FColor fill{static_cast<float>(g->c.r)/255.0f,static_cast<float>(g->c.g)/255.0f,static_cast<float>(g->c.b)/255.0f,1.0f};for(int i=0;i<n;++i)v.push_back({SDL_FPoint{static_cast<float>(p[i].x),static_cast<float>(p[i].y)},fill,SDL_FPoint{0,0}});std::vector<int> ix;for(int i=1;i<n-1;++i){ix.push_back(0);ix.push_back(i);ix.push_back(i+1);}SDL_RenderGeometry(d->renderer,nullptr,v.data(),n,ix.data(),static_cast<int>(ix.size()));return 0;}
inline int rrFillEllipse(RRDisplay*d,RRWindow,RRGC g,int x,int y,unsigned w,unsigned h,int,int){SDL_SetRenderDrawColor(d->renderer,g->c.r,g->c.g,g->c.b,255);for(int yy=0;yy<(int)h;++yy){double ny=(yy-h/2.0)/(h/2.0);int dx=(int)(w/2.0*std::sqrt(std::max(0.0,1-ny*ny)));SDL_RenderLine(d->renderer,x+w/2-dx,y+yy,x+w/2+dx,y+yy);}return 0;} inline int rrDrawEllipse(RRDisplay*d,RRWindow,RRGC g,int x,int y,unsigned w,unsigned h,int,int){SDL_SetRenderDrawColor(d->renderer,g->c.r,g->c.g,g->c.b,255);for(int a=0;a<360;++a){const double r=a*3.141592653589793/180;SDL_RenderPoint(d->renderer,static_cast<float>(x+w/2+(int)(w/2*cos(r))),static_cast<float>(y+h/2+(int)(h/2*sin(r))));}return 0;}
// Tiny legible 5x7 fallback glyphs; SDL_ttf is deliberately avoided to keep the native dependency small.
inline int rrDrawText(RRDisplay*d,RRWindow,RRGC g,int x,int y,const char*s,int n){
  static const auto glyph=[](char c){using G=std::array<unsigned char,7>;switch(c){
    case 'A':return G{14,17,17,31,17,17,17};case 'B':return G{30,17,17,30,17,17,30};case 'C':return G{14,17,16,16,16,17,14};case 'D':return G{30,17,17,17,17,17,30};case 'E':return G{31,16,16,30,16,16,31};case 'F':return G{31,16,16,30,16,16,16};case 'G':return G{14,17,16,23,17,17,15};case 'H':return G{17,17,17,31,17,17,17};case 'I':return G{14,4,4,4,4,4,14};case 'J':return G{7,2,2,2,18,18,12};case 'K':return G{17,18,20,24,20,18,17};case 'L':return G{16,16,16,16,16,16,31};case 'M':return G{17,27,21,21,17,17,17};case 'N':return G{17,25,21,19,17,17,17};case 'O':return G{14,17,17,17,17,17,14};case 'P':return G{30,17,17,30,16,16,16};case 'Q':return G{14,17,17,17,21,18,13};case 'R':return G{30,17,17,30,20,18,17};case 'S':return G{15,16,16,14,1,1,30};case 'T':return G{31,4,4,4,4,4,4};case 'U':return G{17,17,17,17,17,17,14};case 'V':return G{17,17,17,17,17,10,4};case 'W':return G{17,17,17,21,21,21,10};case 'X':return G{17,17,10,4,10,17,17};case 'Y':return G{17,17,10,4,4,4,4};case 'Z':return G{31,1,2,4,8,16,31};
    case '0':return G{14,17,19,21,25,17,14};case '1':return G{4,12,4,4,4,4,14};case '2':return G{14,17,1,2,4,8,31};case '3':return G{30,1,1,14,1,1,30};case '4':return G{2,6,10,18,31,2,2};case '5':return G{31,16,16,30,1,1,30};case '6':return G{14,16,16,30,17,17,14};case '7':return G{31,1,2,4,8,8,8};case '8':return G{14,17,17,14,17,17,14};case '9':return G{14,17,17,15,1,1,14};
    case '-':return G{0,0,0,31,0,0,0};case '+':return G{0,4,4,31,4,4,0};case ':':return G{0,4,4,0,4,4,0};case '.':return G{0,0,0,0,0,12,12};case ',':return G{0,0,0,0,4,4,8};case '/':return G{1,2,2,4,8,8,16};case '[':return G{14,8,8,8,8,8,14};case ']':return G{14,2,2,2,2,2,14};case '(':return G{2,4,8,8,8,4,2};case ')':return G{8,4,2,2,2,4,8};case '?':return G{14,17,1,2,4,0,4};case '%':return G{17,2,4,8,16,17,0};case '|':return G{4,4,4,4,4,4,4};case '=':return G{0,31,0,31,0,0,0};case '!':return G{4,4,4,4,4,0,4};case '_':return G{0,0,0,0,0,0,31};case '<':return G{2,4,8,16,8,4,2};case '>':return G{8,4,2,1,2,4,8};case '*':return G{0,17,10,31,10,17,0};case '&':return G{12,18,20,8,21,18,13};case '$':return G{4,15,20,14,5,30,4};case '#':return G{10,31,10,10,31,10,0};default:return G{};}};
  SDL_SetRenderDrawColor(d->renderer,g->c.r,g->c.g,g->c.b,255);int ox=x;for(int k=0;k<n;++k){const auto rows=glyph(static_cast<char>(std::toupper(static_cast<unsigned char>(s[k]))));for(int row=0;row<7;++row)for(int col=0;col<5;++col)if(rows[row]&(1<<(4-col))){const float px=static_cast<float>(ox+col),py=static_cast<float>(y-14+row*2);SDL_RenderPoint(d->renderer,px,py);SDL_RenderPoint(d->renderer,px,py+1);}ox+=6;}return 0;}
inline int rrSetLineStyle(RRDisplay*,RRGC g,unsigned w,int style,int,int){g->width=std::max(1,(int)w);g->dashed=style==LineOnOffDash;return 0;} inline int rrSetDashes(RRDisplay*,RRGC,int,const char*,int){return 0;}
inline void rrRenderFreePicture(RRDisplay*,RRPicture p){if(!p)return;if(p->owns&&p->texture)SDL_DestroyTexture(p->texture);delete p;} inline RRPicture rrRenderCreatePicture(RRDisplay*d,RRPixmap p,RRRenderFormat*,int,void*){auto*q=new PictureData{};q->texture=p?p->texture:nullptr;return q;} inline RRPicture rrRenderCreatePicture(RRDisplay*d,RRWindow,RRRenderFormat*,int,void*){auto*q=new PictureData{};q->window=true;return q;} inline RRPicture rrRenderCreateSolidFill(RRDisplay*,RRRenderColor*c){auto*q=new PictureData{};q->alpha=c?c->alpha/65535.0f:1.0f;return q;} inline RRRenderFormat* rrRenderFindVisualFormat(RRDisplay*,void*){static RRRenderFormat f;return &f;} inline RRRenderFormat* rrRenderFindStandardFormat(RRDisplay*,int){static RRRenderFormat f;return &f;} inline void rrRenderSetPictureTransform(RRDisplay*,RRPicture p,RRTransform*t){p->flip=t->matrix[0][0]<0;} inline void rrRenderSetPictureFilter(RRDisplay*,RRPicture,int,void*,int){}
inline void rrRenderComposite(RRDisplay*d,int,RRPicture src,RRPicture mask,RRPicture dst,int,int,int,int,int x,int y,unsigned w,unsigned h){if(!src||!src->texture)return;if(mask)SDL_SetTextureAlphaMod(src->texture,static_cast<Uint8>(mask->alpha*255));SDL_FRect r{static_cast<float>(x),static_cast<float>(y),static_cast<float>(w),static_cast<float>(h)};SDL_RenderTextureRotated(d->renderer,src->texture,nullptr,&r,0,nullptr,src->flip?SDL_FLIP_HORIZONTAL:SDL_FLIP_NONE);if(mask)SDL_SetTextureAlphaMod(src->texture,255);(void)dst;}
inline RRPixmap rrCreatePixmap(RRDisplay*d,RRWindow,unsigned w,unsigned h,unsigned long){auto*p=new PixmapData{};p->w=w;p->h=h;p->texture=SDL_CreateTexture(d->renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STATIC,static_cast<int>(w),static_cast<int>(h));if(p->texture)SDL_SetTextureScaleMode(p->texture,SDL_SCALEMODE_NEAREST);SDL_SetTextureBlendMode(p->texture,SDL_BLENDMODE_BLEND);return p;} inline int rrFreePixmap(RRDisplay*,RRPixmap p){if(p){if(p->texture)SDL_DestroyTexture(p->texture);delete p;}return 0;}
inline RRImage* rrCreateImage(RRDisplay*,void*,int,int,int,char*,int w,int h,int,int){auto*i=new RRImage{};i->width=w;i->height=h;i->data=(char*)std::calloc((size_t)w*h,4);return i;} inline int rrPutPixel(RRImage*i,int x,int y,unsigned long p){if(i&&x>=0&&y>=0&&x<i->width&&y<i->height)reinterpret_cast<std::uint32_t*>(i->data)[y*i->width+x]=p;return 0;} inline int rrUploadImage(RRDisplay*,RRPixmap p,RRGC,RRImage*i,int,int,int,int,int w,int h){if(p&&i)SDL_UpdateTexture(p->texture,nullptr,i->data,static_cast<int>(i->width*4));(void)w;(void)h;return 0;} inline int rrDestroyImage(RRImage*i){if(i){std::free(i->data);delete i;}return 0;}
inline int rrPresent(RRDisplay*d){SDL_RenderPresent(d->renderer);return 0;} inline int rrFreeGC(RRDisplay*,RRGC g){delete g;return 0;} inline int rrDestroyWindow(RRDisplay*,RRWindow w){SDL_DestroyWindow(w);return 0;} inline int rrCloseDisplay(RRDisplay*d){if(d){if(d->renderer)SDL_DestroyRenderer(d->renderer);delete d;SDL_Quit();}return 0;}
