#pragma once

// Small compatibility layer for the existing immediate-mode frontend. The game
// renderer is gradually being separated from X11; on Windows these Xlib-shaped
// calls are backed by a native Win32 window and GDI drawing surface.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <windowsx.h>

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <deque>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>

using Atom = unsigned long;
using KeySym = unsigned long;
using Pixmap = void*;
struct Display;
using Window = HWND;
struct GCData { COLORREF color{RGB(0, 0, 0)}; int width{1}; bool dashed{}; };
using GC = GCData*;
struct XPoint { short x{}, y{}; };
struct XColor { unsigned long pixel{}; unsigned short red{}, green{}, blue{}; };
struct XSizeHints { long flags{}; int min_width{}, min_height{}; };
struct XKeyEvent { int type{}; unsigned int keycode{}, state{}; unsigned long time{}; };
struct XButtonEvent { int type{}; unsigned int button{}, state{}; int x{}, y{}; };
struct XMotionEvent { int type{}; int x{}, y{}; };
struct XConfigureEvent { int width{}, height{}; };
struct XClientMessageEvent { struct { long l[5]{}; } data; };
struct XEvent {
  int type{};
  XKeyEvent xkey{};
  XButtonEvent xbutton{};
  XMotionEvent xmotion{};
  XConfigureEvent xconfigure{};
  XClientMessageEvent xclient{};
};
struct Display {
  HWND window{};
  HDC backDc{};
  HBITMAP backBitmap{};
  HGDIOBJ oldBitmap{};
  int bufferWidth{}, bufferHeight{}, minWidth{1280}, minHeight{720};
  std::deque<XEvent> events;
  std::unordered_map<COLORREF, HBRUSH> brushes;
  std::unordered_map<std::uint64_t, HPEN> pens;
};
inline void rrEnsureBuffer(Display* display, int width, int height);

constexpr int KeyPress = 2, KeyRelease = 3, ButtonPress = 4, ButtonRelease = 5;
constexpr int MotionNotify = 6, ConfigureNotify = 22, ClientMessage = 33;
constexpr long PMinSize = 1L;
constexpr int False = 0, True = 1;
constexpr int Button1 = 1, Button2 = 2, Button3 = 3, Button4 = 4, Button5 = 5;
constexpr int LineSolid = 0, LineOnOffDash = 1, CapButt = 0, JoinMiter = 0;
constexpr unsigned int ShiftMask = 1u << 0, ControlMask = 1u << 1, Mod1Mask = 1u << 2;
constexpr long ExposureMask = 1L, KeyPressMask = 2L, KeyReleaseMask = 4L,
               ButtonPressMask = 8L, ButtonReleaseMask = 16L,
               PointerMotionMask = 32L, StructureNotifyMask = 64L;
constexpr int CoordModeOrigin = 0, Convex = 0;

constexpr KeySym XK_0='0', XK_1='1', XK_2='2', XK_3='3', XK_4='4', XK_5='5', XK_6='6', XK_7='7', XK_8='8', XK_9='9';
constexpr KeySym XK_a='A', XK_b='B', XK_c='C', XK_d='D', XK_e='E', XK_f='F', XK_g='G', XK_h='H', XK_j='J', XK_k='K', XK_m='M', XK_n='N', XK_p='P', XK_q='Q', XK_r='R', XK_s='S', XK_t='T', XK_u='U', XK_v='V', XK_w='W', XK_x='X', XK_y='Y', XK_z='Z';
constexpr KeySym XK_A='A', XK_B='B', XK_C='C', XK_D='D', XK_E='E', XK_F='F', XK_G='G', XK_H='H', XK_J='J', XK_K='K', XK_M='M', XK_N='N', XK_P='P', XK_Q='Q', XK_R='R', XK_S='S', XK_T='T', XK_U='U', XK_V='V', XK_W='W', XK_X='X', XK_Y='Y', XK_Z='Z';
constexpr KeySym XK_Up=VK_UP, XK_Down=VK_DOWN, XK_Left=VK_LEFT, XK_Right=VK_RIGHT;
constexpr KeySym XK_Escape=VK_ESCAPE, XK_Return=VK_RETURN, XK_KP_Enter=VK_RETURN, XK_space=VK_SPACE;
constexpr KeySym XK_F1=VK_F1, XK_F2=VK_F2, XK_F3=VK_F3, XK_F4=VK_F4, XK_F5=VK_F5;
constexpr KeySym XK_plus=VK_OEM_PLUS, XK_equal=VK_OEM_PLUS, XK_minus=VK_OEM_MINUS;
constexpr KeySym XK_bracketleft=VK_OEM_4, XK_bracketright=VK_OEM_6, XK_question=VK_OEM_2;

inline Display* rrDisplayForWindow(HWND window) {
  return reinterpret_cast<Display*>(GetWindowLongPtrA(window, GWLP_USERDATA));
}
inline unsigned int rrKeyFromVirtualKey(WPARAM key) {
  if (key >= 'A' && key <= 'Z') return static_cast<unsigned int>(key);
  if (key >= '0' && key <= '9') return static_cast<unsigned int>(key);
  return static_cast<unsigned int>(key);
}
inline unsigned int rrModifiers() {
  unsigned int state = 0;
  if (GetKeyState(VK_SHIFT) & 0x8000) state |= ShiftMask;
  if (GetKeyState(VK_CONTROL) & 0x8000) state |= ControlMask;
  if (GetKeyState(VK_MENU) & 0x8000) state |= Mod1Mask;
  return state;
}
inline void rrQueue(Display* display, const XEvent& event) {
  if (display) display->events.push_back(event);
}
inline LRESULT CALLBACK rrWindowProc(HWND hwnd, UINT message, WPARAM wp, LPARAM lp) {
  Display* display = rrDisplayForWindow(hwnd);
  if (message == WM_NCCREATE) {
    auto* create = reinterpret_cast<CREATESTRUCTA*>(lp);
    display = static_cast<Display*>(create->lpCreateParams);
    SetWindowLongPtrA(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(display));
    if (display) display->window = hwnd;
  }
  if (!display) return DefWindowProcA(hwnd, message, wp, lp);
  XEvent event{};
  switch (message) {
    case WM_CLOSE:
      event.type = ClientMessage; event.xclient.data.l[0] = 1; rrQueue(display, event); return 0;
    case WM_SIZE:
      rrEnsureBuffer(display, LOWORD(lp), HIWORD(lp));
      event.type = ConfigureNotify; event.xconfigure.width = LOWORD(lp); event.xconfigure.height = HIWORD(lp); rrQueue(display, event); return 0;
    case WM_SYSKEYDOWN:
      if (wp == VK_F4) { event.type = ClientMessage; event.xclient.data.l[0] = 1; rrQueue(display, event); return 0; }
      if ((static_cast<std::uintptr_t>(lp) & (std::uintptr_t{1} << 30)) != 0) return 0;
      [[fallthrough]];
    case WM_KEYDOWN:
      if ((static_cast<std::uintptr_t>(lp) & (std::uintptr_t{1} << 30)) != 0) return 0;
      event.type = KeyPress; event.xkey.type = KeyPress; event.xkey.keycode = rrKeyFromVirtualKey(wp); event.xkey.state = rrModifiers(); event.xkey.time = GetMessageTime(); rrQueue(display, event); return 0;
    case WM_KEYUP: case WM_SYSKEYUP:
      event.type = KeyRelease; event.xkey.type = KeyRelease; event.xkey.keycode = rrKeyFromVirtualKey(wp); event.xkey.state = rrModifiers(); event.xkey.time = GetMessageTime(); rrQueue(display, event); return 0;
    case WM_LBUTTONDOWN: case WM_MBUTTONDOWN: case WM_RBUTTONDOWN:
      SetCapture(hwnd); event.type = ButtonPress; event.xbutton.type = ButtonPress;
      event.xbutton.button = message == WM_LBUTTONDOWN ? Button1 : message == WM_MBUTTONDOWN ? Button2 : Button3;
      event.xbutton.state = rrModifiers(); event.xbutton.x = GET_X_LPARAM(lp); event.xbutton.y = GET_Y_LPARAM(lp); rrQueue(display, event); return 0;
    case WM_LBUTTONUP: case WM_MBUTTONUP: case WM_RBUTTONUP:
      ReleaseCapture(); event.type = ButtonRelease; event.xbutton.type = ButtonRelease;
      event.xbutton.button = message == WM_LBUTTONUP ? Button1 : message == WM_MBUTTONUP ? Button2 : Button3;
      event.xbutton.state = rrModifiers(); event.xbutton.x = GET_X_LPARAM(lp); event.xbutton.y = GET_Y_LPARAM(lp); rrQueue(display, event); return 0;
    case WM_MOUSEWHEEL: {
      POINT point{GET_X_LPARAM(lp), GET_Y_LPARAM(lp)}; ScreenToClient(hwnd, &point);
      event.type = ButtonPress; event.xbutton.type = ButtonPress;
      event.xbutton.button = GET_WHEEL_DELTA_WPARAM(wp) > 0 ? Button4 : Button5;
      event.xbutton.x = point.x; event.xbutton.y = point.y; rrQueue(display, event); return 0;
    }
    case WM_MOUSEMOVE:
      event.type = MotionNotify; event.xmotion.x = GET_X_LPARAM(lp); event.xmotion.y = GET_Y_LPARAM(lp); rrQueue(display, event); return 0;
    case WM_GETMINMAXINFO: {
      auto* limits = reinterpret_cast<MINMAXINFO*>(lp);
      RECT rect{0, 0, display->minWidth, display->minHeight};
      const DWORD style = static_cast<DWORD>(GetWindowLongPtrA(hwnd, GWL_STYLE));
      const DWORD exStyle = static_cast<DWORD>(GetWindowLongPtrA(hwnd, GWL_EXSTYLE));
      AdjustWindowRectEx(&rect, style, FALSE, exStyle);
      limits->ptMinTrackSize.x = rect.right - rect.left; limits->ptMinTrackSize.y = rect.bottom - rect.top; return 0;
    }
    case WM_PAINT: {
      PAINTSTRUCT ps{}; HDC dc = BeginPaint(hwnd, &ps);
      if (display->backDc) BitBlt(dc, 0, 0, display->bufferWidth, display->bufferHeight, display->backDc, 0, 0, SRCCOPY);
      EndPaint(hwnd, &ps); return 0;
    }
  }
  return DefWindowProcA(hwnd, message, wp, lp);
}
inline void rrEnsureBuffer(Display* display, int width, int height) {
  if (!display || width <= 0 || height <= 0 || (display->backDc && width == display->bufferWidth && height == display->bufferHeight)) return;
  HDC screen = GetDC(display->window);
  if (!display->backDc) display->backDc = CreateCompatibleDC(screen);
  if (display->backBitmap) { SelectObject(display->backDc, display->oldBitmap); DeleteObject(reinterpret_cast<HGDIOBJ>(display->backBitmap)); }
  display->backBitmap = CreateCompatibleBitmap(screen, width, height);
  display->oldBitmap = SelectObject(display->backDc, reinterpret_cast<HGDIOBJ>(display->backBitmap));
  display->bufferWidth = width; display->bufferHeight = height;
  ReleaseDC(display->window, screen);
}
inline HBRUSH rrBrush(Display* display, COLORREF color) {
  auto found = display->brushes.find(color);
  if (found != display->brushes.end()) return found->second;
  HBRUSH brush = CreateSolidBrush(color);
  display->brushes.emplace(color, brush);
  return brush;
}
inline HPEN rrPen(Display* display, COLORREF color, int width, bool dashed) {
  const std::uint64_t key = static_cast<std::uint64_t>(color) | (static_cast<std::uint64_t>(std::max(1, width)) << 32) | (static_cast<std::uint64_t>(dashed) << 48);
  auto found = display->pens.find(key);
  if (found != display->pens.end()) return found->second;
  HPEN pen = CreatePen(dashed ? PS_DASH : PS_SOLID, std::max(1, width), color);
  display->pens.emplace(key, pen);
  return pen;
}
inline Display* XOpenDisplay(const char*) { return new Display{}; }
inline int DefaultScreen(Display*) { return 0; }
inline HWND RootWindow(Display*, int) { return nullptr; }
inline unsigned long BlackPixel(Display*, int) { return RGB(0, 0, 0); }
inline Window XCreateSimpleWindow(Display* display, HWND, int x, int y, unsigned int width, unsigned int height, unsigned int, unsigned long, unsigned long) {
  static std::once_flag registration;
  std::call_once(registration, [] { WNDCLASSA cls{}; cls.lpfnWndProc = rrWindowProc; cls.hInstance = GetModuleHandleA(nullptr); cls.hCursor = LoadCursor(nullptr, IDC_ARROW); cls.hbrBackground = reinterpret_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)); cls.lpszClassName = "RadiantRealmsNativeWindow"; RegisterClassA(&cls); });
  RECT frame{0, 0, static_cast<LONG>(width), static_cast<LONG>(height)};
  AdjustWindowRectEx(&frame, WS_OVERLAPPEDWINDOW, FALSE, 0);
  HWND hwnd = CreateWindowExA(0, "RadiantRealmsNativeWindow", "Radiant Realms", WS_OVERLAPPEDWINDOW, x, y, frame.right-frame.left, frame.bottom-frame.top, nullptr, nullptr, GetModuleHandleA(nullptr), display);
  display->window = hwnd; return hwnd;
}
inline int XStoreName(Display*, HWND hwnd, const char* title) { return SetWindowTextA(hwnd, title) ? 1 : 0; }
inline int XSelectInput(Display*, HWND, long) { return 0; }
inline Atom XInternAtom(Display*, const char*, int) { return 1; }
inline int XSetWMProtocols(Display*, HWND, Atom*, int) { return 0; }
inline void XSetWMNormalHints(Display* display, HWND, XSizeHints* hints) { if (hints && (hints->flags & PMinSize)) { display->minWidth = hints->min_width; display->minHeight = hints->min_height; } }
inline GC XCreateGC(Display* display, HWND, unsigned long, void*) { RECT r{}; GetClientRect(display->window, &r); rrEnsureBuffer(display, r.right, r.bottom); return new GCData{}; }
inline int XMapWindow(Display*, HWND hwnd) { ShowWindow(hwnd, SW_SHOW); UpdateWindow(hwnd); return 0; }
inline int XPending(Display* display) {
  MSG message{};
  while (PeekMessageA(&message, nullptr, 0, 0, PM_REMOVE)) { if (message.message == WM_QUIT) { XEvent e{}; e.type = ClientMessage; e.xclient.data.l[0] = 1; rrQueue(display, e); } else { TranslateMessage(&message); DispatchMessageA(&message); } }
  return static_cast<int>(display->events.size());
}
inline int XNextEvent(Display* display, XEvent* event) { if (display->events.empty()) { XPending(display); } if (event && !display->events.empty()) { *event = display->events.front(); display->events.pop_front(); } return 0; }
inline int XPeekEvent(Display* display, XEvent* event) { if (display->events.empty()) XPending(display); if (event && !display->events.empty()) *event = display->events.front(); return display->events.empty() ? 0 : 1; }
inline KeySym XLookupKeysym(XKeyEvent* event, int) { return event ? event->keycode : 0; }
inline int XSetForeground(Display*, GC gc, unsigned long pixel) { if (gc) gc->color = static_cast<COLORREF>(pixel); return 0; }
inline int XParseColor(Display*, unsigned long, const char* text, XColor* color) {
  unsigned r=0,g=0,b=0; if (!text || std::sscanf(text, "#%2x%2x%2x", &r, &g, &b) != 3) return 0;
  color->red=static_cast<unsigned short>(r*257); color->green=static_cast<unsigned short>(g*257); color->blue=static_cast<unsigned short>(b*257); return 1;
}
inline int XAllocColor(Display*, unsigned long, XColor* color) { if (!color) return 0; color->pixel=RGB(color->red/257, color->green/257, color->blue/257); return 1; }
inline unsigned long DefaultColormap(Display*, int) { return 0; }
inline int XFillRectangle(Display* display, HWND, GC gc, int x, int y, unsigned int w, unsigned int h) { RECT r{x,y,x+static_cast<LONG>(w),y+static_cast<LONG>(h)}; FillRect(display->backDc,&r,rrBrush(display,gc->color)); return 0; }
inline int XDrawRectangle(Display* display, HWND, GC gc, int x, int y, unsigned int w, unsigned int h) { HPEN p=rrPen(display,gc->color,gc->width,false); HGDIOBJ old=SelectObject(display->backDc,reinterpret_cast<HGDIOBJ>(p)); HGDIOBJ brush=SelectObject(display->backDc,GetStockObject(HOLLOW_BRUSH)); Rectangle(display->backDc,x,y,x+static_cast<int>(w),y+static_cast<int>(h)); SelectObject(display->backDc,brush); SelectObject(display->backDc,old); return 0; }
inline int XDrawLine(Display* display, HWND, GC gc, int x1, int y1, int x2, int y2) { HPEN p=rrPen(display,gc->color,gc->width,gc->dashed); HGDIOBJ old=SelectObject(display->backDc,reinterpret_cast<HGDIOBJ>(p)); MoveToEx(display->backDc,x1,y1,nullptr); LineTo(display->backDc,x2,y2); SelectObject(display->backDc,old); return 0; }
inline int XDrawLines(Display* display, HWND, GC gc, XPoint* points, int count, int) { if (!points || count < 2) return 0; HPEN p=rrPen(display,gc->color,gc->width,gc->dashed); HGDIOBJ old=SelectObject(display->backDc,reinterpret_cast<HGDIOBJ>(p)); MoveToEx(display->backDc,points[0].x,points[0].y,nullptr); for(int i=1;i<count;++i) LineTo(display->backDc,points[i].x,points[i].y); SelectObject(display->backDc,old); return 0; }
inline int XFillPolygon(Display* display, HWND, GC gc, XPoint* points, int count, int, int) { if (!points || count < 3) return 0; std::unique_ptr<POINT[]> p(new POINT[count]); for(int i=0;i<count;++i)p[i]={points[i].x,points[i].y}; HBRUSH b=rrBrush(display,gc->color); HGDIOBJ oldB=SelectObject(display->backDc,reinterpret_cast<HGDIOBJ>(b)); HGDIOBJ oldP=SelectObject(display->backDc,GetStockObject(NULL_PEN)); Polygon(display->backDc,p.get(),count); SelectObject(display->backDc,oldP); SelectObject(display->backDc,oldB); return 0; }
inline int XFillArc(Display* display, HWND, GC gc, int x, int y, unsigned int w, unsigned int h, int, int) { HBRUSH b=rrBrush(display,gc->color); HGDIOBJ oldB=SelectObject(display->backDc,reinterpret_cast<HGDIOBJ>(b)); HGDIOBJ oldP=SelectObject(display->backDc,GetStockObject(NULL_PEN)); Ellipse(display->backDc,x,y,x+static_cast<int>(w),y+static_cast<int>(h)); SelectObject(display->backDc,oldP); SelectObject(display->backDc,oldB); return 0; }
inline int XDrawArc(Display* display, HWND, GC gc, int x, int y, unsigned int w, unsigned int h, int, int) { HPEN p=rrPen(display,gc->color,gc->width,gc->dashed); HGDIOBJ oldP=SelectObject(display->backDc,reinterpret_cast<HGDIOBJ>(p)); HGDIOBJ oldB=SelectObject(display->backDc,GetStockObject(HOLLOW_BRUSH)); Ellipse(display->backDc,x,y,x+static_cast<int>(w),y+static_cast<int>(h)); SelectObject(display->backDc,oldB); SelectObject(display->backDc,oldP); return 0; }
inline int XDrawString(Display* display, HWND, GC gc, int x, int baseline, const char* text, int length) { SetBkMode(display->backDc,TRANSPARENT); SetTextColor(display->backDc,gc->color); TextOutA(display->backDc,x,baseline-14,text,length); return 0; }
inline int XSetLineAttributes(Display*, GC gc, unsigned int width, int style, int, int) { if(gc){gc->width=std::max(1,static_cast<int>(width));gc->dashed=style==LineOnOffDash;} return 0; }
inline int XSetDashes(Display*, GC, int, const char*, int) { return 0; }
inline int XFlush(Display* display) { if(!display||!display->window||!display->backDc)return 0; RECT r{}; GetClientRect(display->window,&r); HDC dc=GetDC(display->window); BitBlt(dc,0,0,r.right,r.bottom,display->backDc,0,0,SRCCOPY); ReleaseDC(display->window,dc); return 0; }
inline int XFreeGC(Display*, GC gc) { delete gc; return 0; }
inline int XDestroyWindow(Display* display, HWND hwnd) { if(hwnd)DestroyWindow(hwnd); if(display)display->window=nullptr; return 0; }
inline int XCloseDisplay(Display* display) { if(display){if(display->backDc){if(display->oldBitmap)SelectObject(display->backDc,display->oldBitmap);DeleteDC(display->backDc);}if(display->backBitmap)DeleteObject(reinterpret_cast<HGDIOBJ>(display->backBitmap));for(auto&entry:display->brushes)DeleteObject(reinterpret_cast<HGDIOBJ>(entry.second));for(auto&entry:display->pens)DeleteObject(reinterpret_cast<HGDIOBJ>(entry.second));delete display;} return 0; }

#ifndef GET_X_LPARAM
#define GET_X_LPARAM(lp) ((int)(short)LOWORD(lp))
#define GET_Y_LPARAM(lp) ((int)(short)HIWORD(lp))
#endif
