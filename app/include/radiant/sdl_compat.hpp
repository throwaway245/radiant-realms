#pragma once
// Thin SDL3 window, GPU/renderer setup, and input-event translation layer.
// All platforms share this path; the game owns a direct SDL_GPU device for
// native rendering and keeps SDL_Render as a fallback for headless captures
// and machines without a supported GPU backend.
#include <SDL3/SDL.h>

#include <cctype>
#include <cstdlib>
#include <deque>

using RRKeySym = unsigned long;
using RRWindow = SDL_Window*;

struct RRPoint {
  short x{}, y{};
};

struct RRKeyEvent {
  int type{};
  unsigned int keycode{}, state{};
  unsigned long time{};
};

struct RRButtonEvent {
  int type{};
  unsigned int button{}, state{};
  int x{}, y{};
};

struct RRMotionEvent {
  int type{};
  int x{}, y{};
};

struct RRConfigureEvent {
  int width{}, height{};
};

struct RRUiEvent {
  int type{};
  RRKeyEvent xkey{};
  RRButtonEvent xbutton{};
  RRMotionEvent xmotion{};
  RRConfigureEvent xconfigure{};
};

struct RRDisplay {
  SDL_Window* window{};
  SDL_Renderer* renderer{};
  SDL_GPUDevice* gpu{};
  std::deque<RRUiEvent> events;
  int width{1280}, height{720};
  bool vsync{};
};

constexpr int KeyPress = 2;
constexpr int KeyRelease = 3;
constexpr int ButtonPress = 4;
constexpr int ButtonRelease = 5;
constexpr int MotionNotify = 6;
constexpr int ConfigureNotify = 22;
constexpr int ClientMessage = 33;

constexpr unsigned Button1 = 1;
constexpr unsigned Button2 = 2;
constexpr unsigned Button3 = 3;
constexpr unsigned Button4 = 4;
constexpr unsigned Button5 = 5;

constexpr unsigned ShiftMask = 1;
constexpr unsigned ControlMask = 2;
constexpr unsigned Mod1Mask = 4;

constexpr RRKeySym RRKey_0 = '0', RRKey_1 = '1', RRKey_2 = '2', RRKey_3 = '3', RRKey_4 = '4';
constexpr RRKeySym RRKey_5 = '5', RRKey_6 = '6', RRKey_7 = '7', RRKey_8 = '8', RRKey_9 = '9';
constexpr RRKeySym RRKey_a = 'A', RRKey_b = 'B', RRKey_c = 'C', RRKey_d = 'D', RRKey_e = 'E';
constexpr RRKeySym RRKey_f = 'F', RRKey_g = 'G', RRKey_h = 'H', RRKey_j = 'J', RRKey_k = 'K';
constexpr RRKeySym RRKey_m = 'M', RRKey_n = 'N', RRKey_p = 'P', RRKey_q = 'Q', RRKey_r = 'R';
constexpr RRKeySym RRKey_s = 'S', RRKey_t = 'T', RRKey_u = 'U', RRKey_v = 'V', RRKey_w = 'W';
constexpr RRKeySym RRKey_x = 'X', RRKey_y = 'Y', RRKey_z = 'Z';
constexpr RRKeySym RRKey_Up = SDLK_UP;
constexpr RRKeySym RRKey_Down = SDLK_DOWN;
constexpr RRKeySym RRKey_Left = SDLK_LEFT;
constexpr RRKeySym RRKey_Right = SDLK_RIGHT;
constexpr RRKeySym RRKey_Escape = SDLK_ESCAPE;
constexpr RRKeySym RRKey_Return = SDLK_RETURN;
constexpr RRKeySym RRKey_KP_Enter = SDLK_KP_ENTER;
constexpr RRKeySym RRKey_space = SDLK_SPACE;
constexpr RRKeySym RRKey_F1 = SDLK_F1;
constexpr RRKeySym RRKey_F2 = SDLK_F2;
constexpr RRKeySym RRKey_F3 = SDLK_F3;
constexpr RRKeySym RRKey_F4 = SDLK_F4;
constexpr RRKeySym RRKey_F5 = SDLK_F5;
constexpr RRKeySym RRKey_plus = SDLK_PLUS;
constexpr RRKeySym RRKey_equal = SDLK_EQUALS;
constexpr RRKeySym RRKey_minus = SDLK_MINUS;
constexpr RRKeySym RRKey_bracketleft = SDLK_LEFTBRACKET;
constexpr RRKeySym RRKey_bracketright = SDLK_RIGHTBRACKET;
constexpr RRKeySym RRKey_question = '?';
constexpr RRKeySym RRKey_Tab = SDLK_TAB;

inline RRDisplay* rrOpenDisplay() {
  if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS)) return nullptr;
  return new RRDisplay{};
}

inline RRWindow rrCreateWindow(RRDisplay* d, int w, int h, const char* title = "Radiant Realms - Arc Lands") {
  d->window = SDL_CreateWindow(title, w, h, SDL_WINDOW_FULLSCREEN | SDL_WINDOW_HIGH_PIXEL_DENSITY);
  if (!d->window) return nullptr;

  // Renderer mode stays available for screenshots and headless UI checks, where
  // SDL_RenderReadPixels provides a reliable capture target.
  const bool forceRenderer = std::getenv("RR_FORCE_RENDERER") || std::getenv("RR_SCREENSHOT");
  if (!forceRenderer) {
    constexpr SDL_GPUShaderFormat formats =
        SDL_GPU_SHADERFORMAT_SPIRV | SDL_GPU_SHADERFORMAT_DXIL | SDL_GPU_SHADERFORMAT_MSL;
    d->gpu = SDL_CreateGPUDevice(formats, false, nullptr);
    if (d->gpu && SDL_ClaimWindowForGPUDevice(d->gpu, d->window)) {
      SDL_SetGPUSwapchainParameters(d->gpu, d->window, SDL_GPU_SWAPCHAINCOMPOSITION_SDR,
                                    SDL_GPU_PRESENTMODE_VSYNC);
      SDL_SetGPUAllowedFramesInFlight(d->gpu, 2);
      d->vsync = true;
      const char* driver = SDL_GetGPUDeviceDriver(d->gpu);
      SDL_Log("Radiant Realms renderer: SDL_GPU (%s)", driver ? driver : "unknown backend");
    } else if (d->gpu) {
      SDL_DestroyGPUDevice(d->gpu);
      d->gpu = nullptr;
    }
  }
  if (!d->gpu) {
    SDL_Log("Direct SDL_GPU unavailable; using SDL_Render fallback (%s)", SDL_GetError());
    d->renderer = SDL_CreateRenderer(d->window, nullptr);
    if (d->renderer) {
      SDL_Log("Radiant Realms renderer: %s", SDL_GetRendererName(d->renderer));
      d->vsync = SDL_SetRenderVSync(d->renderer, 1);
    }
  }
  if (!d->gpu && !d->renderer) {
    SDL_DestroyWindow(d->window);
    d->window = nullptr;
    return nullptr;
  }
  SDL_GetWindowSize(d->window, &d->width, &d->height);
  return d->window;
}

inline void rrSetMinimumSize(RRDisplay* d, int minWidth, int minHeight) {
  if (d && d->window) SDL_SetWindowMinimumSize(d->window, minWidth, minHeight);
}

inline void rrShowWindow(RRWindow w) { SDL_ShowWindow(w); }

inline unsigned rrModifiers() {
  const SDL_Keymod m = SDL_GetModState();
  return static_cast<unsigned>(((m & SDL_KMOD_SHIFT) ? ShiftMask : 0) |
                               ((m & SDL_KMOD_CTRL) ? ControlMask : 0) |
                               ((m & SDL_KMOD_ALT) ? Mod1Mask : 0));
}

inline int rrPollEvents(RRDisplay* d) {
  SDL_Event e;
  while (SDL_PollEvent(&e)) {
    RRUiEvent x{};
    switch (e.type) {
      case SDL_EVENT_QUIT:
        x.type = ClientMessage;
        break;
      case SDL_EVENT_WINDOW_RESIZED:
      case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
        x.type = ConfigureNotify;
        x.xconfigure.width = e.window.data1;
        x.xconfigure.height = e.window.data2;
        d->width = e.window.data1;
        d->height = e.window.data2;
        break;
      case SDL_EVENT_KEY_DOWN:
      case SDL_EVENT_KEY_UP: {
        if (e.type == SDL_EVENT_KEY_DOWN && e.key.repeat) continue;
        x.type = e.type == SDL_EVENT_KEY_DOWN ? KeyPress : KeyRelease;
        const unsigned keycode = static_cast<unsigned>(
            e.key.key < 128 ? std::toupper(static_cast<unsigned char>(e.key.key)) : e.key.key);
        x.xkey = {x.type, keycode, rrModifiers(), static_cast<unsigned long>(e.key.timestamp)};
        break;
      }
      case SDL_EVENT_MOUSE_BUTTON_DOWN:
      case SDL_EVENT_MOUSE_BUTTON_UP: {
        x.type = e.type == SDL_EVENT_MOUSE_BUTTON_DOWN ? ButtonPress : ButtonRelease;
        const unsigned button = e.button.button == SDL_BUTTON_LEFT   ? Button1
                              : e.button.button == SDL_BUTTON_MIDDLE ? Button2
                              : e.button.button == SDL_BUTTON_RIGHT  ? Button3
                                                                     : e.button.button;
        x.xbutton = {x.type, button, rrModifiers(),
                     static_cast<int>(e.button.x), static_cast<int>(e.button.y)};
        break;
      }
      case SDL_EVENT_MOUSE_WHEEL: {
        const int wheelY = e.wheel.direction == SDL_MOUSEWHEEL_FLIPPED
                               ? -e.wheel.integer_y
                               : e.wheel.integer_y;
        if (wheelY == 0) continue;
        float mx = 0, my = 0;
        SDL_GetMouseState(&mx, &my);
        x.type = ButtonPress;
        x.xbutton = {ButtonPress, wheelY > 0 ? Button4 : Button5, 0,
                     static_cast<int>(mx), static_cast<int>(my)};
        break;
      }
      case SDL_EVENT_MOUSE_MOTION:
        x.type = MotionNotify;
        x.xmotion = {MotionNotify, static_cast<int>(e.motion.x), static_cast<int>(e.motion.y)};
        break;
      default:
        continue;
    }
    d->events.push_back(x);
  }
  return static_cast<int>(d->events.size());
}

inline void rrNextEvent(RRDisplay* d, RRUiEvent* x) {
  if (d->events.empty()) rrPollEvents(d);
  if (!d->events.empty()) {
    *x = d->events.front();
    d->events.pop_front();
  }
}

inline bool rrPeekEvent(RRDisplay* d, RRUiEvent* x) {
  if (d->events.empty()) rrPollEvents(d);
  if (d->events.empty()) return false;
  *x = d->events.front();
  return true;
}

inline void rrDestroyWindow(RRDisplay* d, RRWindow w) {
  if (d && d->gpu && w) SDL_ReleaseWindowFromGPUDevice(d->gpu, w);
  if (d && d->window == w) d->window = nullptr;
  if (w) SDL_DestroyWindow(w);
}

inline void rrCloseDisplay(RRDisplay* d) {
  if (!d) return;
  if (d->renderer) SDL_DestroyRenderer(d->renderer);
  if (d->gpu) SDL_DestroyGPUDevice(d->gpu);
  delete d;
  SDL_Quit();
}

inline bool rrUseRendererFallback(RRDisplay* d) {
  if (!d || !d->window) return false;
  if (d->gpu) {
    SDL_ReleaseWindowFromGPUDevice(d->gpu, d->window);
    SDL_DestroyGPUDevice(d->gpu);
    d->gpu = nullptr;
  }
  d->renderer = SDL_CreateRenderer(d->window, nullptr);
  if (!d->renderer) return false;
  d->vsync = SDL_SetRenderVSync(d->renderer, 1);
  return true;
}
