#pragma once
// Minimal SDL3-backed compatibility layer for the existing immediate-mode game UI.
// All platforms share this window, input, primitive drawing, and image path.
// X11-flavoured names are retained to keep the game frontend compact. The game
// owns a direct SDL_GPU device for native rendering and keeps SDL_Render as a
// compatibility path for captures and machines without a supported GPU backend.
#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>
#include <algorithm>
#include <cmath>
#include <array>
#include <cctype>
#include <cstdlib>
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
struct RRDisplay { SDL_Window* window{}; SDL_Renderer* renderer{}; SDL_GPUDevice* gpu{}; std::deque<RRUiEvent> events; int width{1280},height{720}; bool vsync{}; };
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

inline RRDisplay* rrOpenDisplay(const char*){if(!SDL_Init(SDL_INIT_VIDEO|SDL_INIT_EVENTS))return nullptr;return new RRDisplay{};}
inline int rrDefaultScreen(RRDisplay*){return 0;} inline RRWindow rrRootWindow(RRDisplay*,int){return nullptr;} inline unsigned long rrBlack(RRDisplay*,int){return 0;}
inline RRWindow rrCreateWindow(RRDisplay*d,RRWindow,int,int,unsigned w,unsigned h,unsigned long,unsigned long,unsigned long){
  d->window=SDL_CreateWindow("Radiant Realms - Arc Lands",static_cast<int>(w),static_cast<int>(h),SDL_WINDOW_FULLSCREEN|SDL_WINDOW_HIGH_PIXEL_DENSITY);
  if(!d->window)return nullptr;
  // The native game owns its SDL_GPU device and draws the scene directly into
  // the swapchain. Renderer mode stays available for screenshots and headless
  // UI checks, where SDL_RenderReadPixels provides a reliable capture target.
  const bool forceRenderer=std::getenv("RR_FORCE_RENDERER")||std::getenv("RR_SCREENSHOT");
  if(!forceRenderer){
    d->gpu=SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV|SDL_GPU_SHADERFORMAT_DXIL|SDL_GPU_SHADERFORMAT_MSL,false,nullptr);
    if(d->gpu&&SDL_ClaimWindowForGPUDevice(d->gpu,d->window)){
      SDL_SetGPUSwapchainParameters(d->gpu,d->window,SDL_GPU_SWAPCHAINCOMPOSITION_SDR,SDL_GPU_PRESENTMODE_VSYNC);
      SDL_SetGPUAllowedFramesInFlight(d->gpu,2);
      d->vsync=true;const char*driver=SDL_GetGPUDeviceDriver(d->gpu);
      SDL_Log("Radiant Realms renderer: SDL_GPU (%s)",driver?driver:"unknown backend");
    }else if(d->gpu){SDL_DestroyGPUDevice(d->gpu);d->gpu=nullptr;}
  }
  if(!d->gpu){
    SDL_Log("Direct SDL_GPU unavailable; using SDL_Render fallback (%s)",SDL_GetError());
    d->renderer=SDL_CreateRenderer(d->window,nullptr);
    if(d->renderer){SDL_Log("Radiant Realms renderer: %s",SDL_GetRendererName(d->renderer));d->vsync=SDL_SetRenderVSync(d->renderer,1);}
  }
  if(!d->gpu&&!d->renderer){SDL_DestroyWindow(d->window);d->window=nullptr;return nullptr;}
  SDL_GetWindowSize(d->window,&d->width,&d->height);
  return d->window;
}
inline int rrSetWindowTitle(RRDisplay*,RRWindow w,const char*t){SDL_SetWindowTitle(w,t);return 0;} inline int rrSelectInput(RRDisplay*,RRWindow,long){return 0;} inline RRAtom rrQuitToken(RRDisplay*,const char*,int){return 1;} inline int rrRegisterQuit(RRDisplay*,RRWindow,RRAtom*,int){return 0;} inline void rrSetMinimumSize(RRDisplay*d,RRWindow,RRSizeHints*h){if(d&&d->window&&h&&(h->flags&PMinSize))SDL_SetWindowMinimumSize(d->window,h->min_width,h->min_height);}
inline RRGC rrCreateGC(RRDisplay*d,RRWindow,unsigned long,void*){return new GCData{d};} inline int rrShowWindow(RRDisplay*,RRWindow w){SDL_ShowWindow(w);return 0;}
// SDL3 folds window events into the generic SDL_EVENT_* space and replaces the
// per-device constants with an SDL_EventType enum, so the translation table is
// simply re-pointed rather than restructured.
inline unsigned rrModifiers(){const SDL_Keymod m=SDL_GetModState();return static_cast<unsigned>((m&SDL_KMOD_SHIFT?ShiftMask:0)|(m&SDL_KMOD_CTRL?ControlMask:0)|(m&SDL_KMOD_ALT?Mod1Mask:0));}
inline int rrPollEvents(RRDisplay*d){SDL_Event e;while(SDL_PollEvent(&e)){RRUiEvent x{};switch(e.type){case SDL_EVENT_QUIT:x.type=ClientMessage;x.xclient.data.l[0]=1;break;case SDL_EVENT_WINDOW_RESIZED:case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:x.type=ConfigureNotify;x.xconfigure.width=e.window.data1;x.xconfigure.height=e.window.data2;d->width=e.window.data1;d->height=e.window.data2;break;case SDL_EVENT_KEY_DOWN:case SDL_EVENT_KEY_UP:if(e.type==SDL_EVENT_KEY_DOWN&&e.key.repeat)continue;x.type=e.type==SDL_EVENT_KEY_DOWN?KeyPress:KeyRelease;x.xkey={x.type,static_cast<unsigned>(e.key.key<128?std::toupper(e.key.key):e.key.key),rrModifiers(),static_cast<unsigned long>(e.key.timestamp)};break;case SDL_EVENT_MOUSE_BUTTON_DOWN:case SDL_EVENT_MOUSE_BUTTON_UP:x.type=e.type==SDL_EVENT_MOUSE_BUTTON_DOWN?ButtonPress:ButtonRelease;x.xbutton={x.type,static_cast<unsigned>(e.button.button==SDL_BUTTON_LEFT?Button1:e.button.button==SDL_BUTTON_MIDDLE?Button2:e.button.button==SDL_BUTTON_RIGHT?Button3:e.button.button),rrModifiers(),static_cast<int>(e.button.x),static_cast<int>(e.button.y)};break;case SDL_EVENT_MOUSE_WHEEL:{const int wheelY=e.wheel.direction==SDL_MOUSEWHEEL_FLIPPED?-e.wheel.integer_y:e.wheel.integer_y;x.type=ButtonPress;x.xbutton={ButtonPress,static_cast<unsigned>(wheelY>0?Button4:Button5),0,0,0};float mx=0,my=0;SDL_GetMouseState(&mx,&my);x.xbutton.x=static_cast<int>(mx);x.xbutton.y=static_cast<int>(my);break;}case SDL_EVENT_MOUSE_MOTION:x.type=MotionNotify;x.xmotion={0,static_cast<int>(e.motion.x),static_cast<int>(e.motion.y)};break;default:continue;}d->events.push_back(x);}return static_cast<int>(d->events.size());}
inline int rrNextEvent(RRDisplay*d,RRUiEvent*x){if(d->events.empty())rrPollEvents(d);if(!d->events.empty()){*x=d->events.front();d->events.pop_front();}return 0;} inline int rrPeekEvent(RRDisplay*d,RRUiEvent*x){if(d->events.empty())rrPollEvents(d);if(!d->events.empty())*x=d->events.front();return d->events.empty()?0:1;} inline RRKeySym rrKeySymbol(RRKeyEvent*e,int){return e?e->keycode:0;}
inline int rrSetColor(RRDisplay*,RRGC g,unsigned long p){if(g)g->c={static_cast<Uint8>((p>>16)&255),static_cast<Uint8>((p>>8)&255),static_cast<Uint8>(p&255),255};return 0;}
inline int rrParseColor(RRDisplay*,unsigned long,const char*s,RRColor*c){unsigned r,g,b;if(!s||std::sscanf(s,"#%2x%2x%2x",&r,&g,&b)!=3)return 0;c->red=r*257;c->green=g*257;c->blue=b*257;return 1;} inline int rrAllocateColor(RRDisplay*,unsigned long,RRColor*c){c->pixel=((c->red/257)<<16)|((c->green/257)<<8)|(c->blue/257);return 1;} inline unsigned long rrDefaultPalette(RRDisplay*,int){return 0;}
inline int rrFillRect(RRDisplay*d,RRWindow,RRGC g,int x,int y,unsigned w,unsigned h){SDL_SetRenderDrawColor(d->renderer,g->c.r,g->c.g,g->c.b,255);SDL_FRect r{static_cast<float>(x),static_cast<float>(y),static_cast<float>(w),static_cast<float>(h)};SDL_RenderFillRect(d->renderer,&r);return 0;} 
inline int rrDrawLine(RRDisplay*d,RRWindow,RRGC g,int x,int y,int xx,int yy){SDL_SetRenderDrawColor(d->renderer,g->c.r,g->c.g,g->c.b,255);if(!g->dashed){SDL_SetRenderScale(d->renderer,1,1);for(int i=0;i<std::max(1,g->width);++i)SDL_RenderLine(d->renderer,x+i,y,xx+i,yy);}else for(int i=0;i<1000;++i){double t=i/1000.0;if(t>1)break;if((i/8)%2==0)SDL_RenderPoint(d->renderer,static_cast<float>(x+(int)((xx-x)*t)),static_cast<float>(y+(int)((yy-y)*t)));}return 0;} 


// Tiny legible 5x7 fallback glyphs; SDL_ttf is deliberately avoided to keep the native dependency small.

inline int rrSetLineStyle(RRDisplay*,RRGC g,unsigned w,int style,int,int){g->width=std::max(1,(int)w);g->dashed=style==LineOnOffDash;return 0;} 
inline RRPicture rrRenderCreatePicture(RRDisplay*d,RRPixmap p,RRRenderFormat*,int,void*){auto*q=new PictureData{};q->texture=p?p->texture:nullptr;return q;} inline RRPicture rrRenderCreatePicture(RRDisplay*d,RRWindow,RRRenderFormat*,int,void*){auto*q=new PictureData{};q->window=true;return q;} 



inline int rrFreeGC(RRDisplay*,RRGC g){delete g;return 0;} inline int rrDestroyWindow(RRDisplay*d,RRWindow w){if(d&&d->gpu&&w){SDL_ReleaseWindowFromGPUDevice(d->gpu,w);d->window=nullptr;}SDL_DestroyWindow(w);return 0;} inline int rrCloseDisplay(RRDisplay*d){if(d){if(d->renderer)SDL_DestroyRenderer(d->renderer);if(d->gpu)SDL_DestroyGPUDevice(d->gpu);delete d;SDL_Quit();}return 0;}
inline bool rrUseRendererFallback(RRDisplay*d){if(!d||!d->window)return false;if(d->gpu){SDL_ReleaseWindowFromGPUDevice(d->gpu,d->window);SDL_DestroyGPUDevice(d->gpu);d->gpu=nullptr;}d->renderer=SDL_CreateRenderer(d->window,nullptr);if(d->renderer){d->vsync=SDL_SetRenderVSync(d->renderer,1);return true;}return false;}
