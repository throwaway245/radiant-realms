cmake_minimum_required(VERSION 3.16)
project(RadiantRealms LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# FetchContent's modern timestamp behavior avoids stale extracted sources when
# a pinned archive URL changes. Keep compatibility with the minimum CMake 3.16.
if(POLICY CMP0135)
  cmake_policy(SET CMP0135 NEW)
endif()

include(FetchContent)
set(SKIP_INSTALL_ALL ON CACHE BOOL "" FORCE)
# SDL3 is pinned to the current GPU API used by the direct scene renderer. The
# game batches atlas sprites and UI primitives into SDL_GPU swapchain passes,
# with SDL_Render kept as a compatibility fallback.
set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_TEST OFF CACHE BOOL "" FORCE)
set(SDL_TESTS OFF CACHE BOOL "" FORCE)
set(SDL_EXAMPLES OFF CACHE BOOL "" FORCE)
set(SDL_INSTALL OFF CACHE BOOL "" FORCE)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
# SDL3 requires every enabled platform extension's headers to be present, which
# makes lean containers and minimal dev installs fail to configure. Probe the
# optional X11/Wayland extension headers and disable only the missing ones so a
# full desktop build keeps all backends while a minimal one still builds.
if(UNIX AND NOT APPLE AND NOT DEFINED SDL_X11)
  find_package(X11 QUIET)
  if(X11_FOUND)
    set(SDL_X11 ON CACHE BOOL "" FORCE)
    # X11_<pkg>_FOUND is only defined by SDL's own checks, so probe the headers
    # directly instead of relying on FindX11's component bookkeeping.
    foreach(_pair "XCURSOR;X11/extensions/Xcursor.h" "XRANDR;X11/extensions/Xrandr.h" "XINPUT;X11/extensions/XInput2.h" "XFIXES;X11/extensions/Xfixes.h" "XSCRNSAVER;X11/extensions/scrnsaver.h" "XSHAPE;X11/extensions/shape.h" "XTEST;X11/extensions/XTest.h")
      list(GET _pair 0 _name)
      list(GET _pair 1 _header)
      find_path(_x11_ext_${_name} NAMES ${_header} PATHS ${X11_INCLUDE_DIR} /usr/include /usr/local/include)
      if(NOT _x11_ext_${_name})
        set(SDL_X11_${_name} OFF CACHE BOOL "X11 ${_name} headers not installed" FORCE)
        message(STATUS "radiant-realms: SDL_X11_${_name}=OFF (missing ${_header})")
      endif()
    endforeach()
  else()
    set(SDL_X11 OFF CACHE BOOL "No X11 headers" FORCE)
  endif()
  find_path(_wayland_client_header wayland-client.h)
  if(NOT _wayland_client_header)
    set(SDL_WAYLAND OFF CACHE BOOL "No Wayland client headers" FORCE)
  endif()
endif()
# SDL3_image ships every format backend by default and, on MSVC, fetches its
# dependencies into an external/ folder the release archives do not contain.
# The game only loads PNGs, decoded by the stb_image copy bundled with
# SDL3_image, so enable PNG and turn off every backend that would pull in a
# system library or a vendored download at configure time.
set(SDLIMAGE_VENDORED OFF CACHE BOOL "" FORCE)
set(SDLIMAGE_STRICT OFF CACHE BOOL "" FORCE)
set(SDLIMAGE_TESTS OFF CACHE BOOL "" FORCE)
set(SDLIMAGE_SAMPLES OFF CACHE BOOL "" FORCE)
set(SDLIMAGE_INSTALL OFF CACHE BOOL "" FORCE)
set(SDLIMAGE_PNG ON CACHE BOOL "" FORCE)
set(SDLIMAGE_PNG_LIBPNG OFF CACHE BOOL "" FORCE)
# Same reasoning: these decoders need code that is not bundled in the archive.
foreach(_fmt AVIF JXL TIF WEBP SVG ANI GIF JPG)
  set(SDLIMAGE_${_fmt} OFF CACHE BOOL "" FORCE)
endforeach()
FetchContent_Declare(SDL3 URL https://codeload.github.com/libsdl-org/SDL/tar.gz/refs/tags/release-3.4.22)
FetchContent_MakeAvailable(SDL3)
FetchContent_Declare(SDL3_image URL https://codeload.github.com/libsdl-org/SDL_image/tar.gz/refs/tags/release-3.4.10)
FetchContent_MakeAvailable(SDL3_image)

# Shared settings for every first-party target. Keeping these on an interface
# target prevents drift between the engine, frontend, and test executables.
add_library(radiant_build_options INTERFACE)
target_compile_features(radiant_build_options INTERFACE cxx_std_17)
if(MSVC)
  target_compile_options(radiant_build_options INTERFACE /W4)
else()
  target_compile_options(radiant_build_options INTERFACE -Wall -Wextra -Wpedantic)
endif()

# Release builds define NDEBUG, but the lightweight test executables use assert.
add_library(radiant_test_options INTERFACE)
if(MSVC)
  target_compile_options(radiant_test_options INTERFACE /UNDEBUG)
else()
  target_compile_options(radiant_test_options INTERFACE -UNDEBUG)
endif()

function(radiant_add_test target)
  add_executable(${target} ${ARGN})
  target_link_libraries(${target} PRIVATE radiant_build_options radiant_test_options)
  add_test(NAME ${target} COMMAND ${target})
endfunction()

add_library(radiant_engine src/engine.cpp src/level.cpp src/level_editor.cpp src/presentation.cpp src/save.cpp src/sound.cpp)
target_include_directories(radiant_engine PUBLIC include)
target_link_libraries(radiant_engine PUBLIC radiant_build_options SDL3::SDL3)
target_compile_definitions(radiant_engine PRIVATE RR_HAS_SDL=1)

add_executable(radiant-realms src/main.cpp src/frontend.cpp src/editor_ui.cpp src/gpu_canvas.cpp)
target_link_libraries(radiant-realms PRIVATE radiant_build_options radiant_engine SDL3_image::SDL3_image)
target_compile_definitions(radiant-realms PRIVATE
  RR_HAS_SDL=1
  RR_ART_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets"
  RR_GPU_SHADER_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets/shaders")
if(WIN32)
  # SDL3 still pulls in the Windows platform libraries through its exported target.
  target_link_libraries(radiant-realms PRIVATE user32 gdi32 imm32 setupapi version winmm ole32 oleaut32 uuid)
endif()

enable_testing()
radiant_add_test(engine-tests tests/engine_tests.cpp)
target_link_libraries(engine-tests PRIVATE radiant_engine)

radiant_add_test(terrain-tests tests/terrain_tests.cpp)
target_link_libraries(terrain-tests PRIVATE radiant_engine)

radiant_add_test(level-tests tests/level_tests.cpp src/editor_ui.cpp)
target_link_libraries(level-tests PRIVATE radiant_engine SDL3_image::SDL3_image)

radiant_add_test(frontend-tests tests/frontend_tests.cpp)
target_include_directories(frontend-tests PRIVATE include)
target_link_libraries(frontend-tests PRIVATE SDL3::SDL3 SDL3_image::SDL3_image)
target_compile_definitions(frontend-tests PRIVATE RR_ART_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets")
set_tests_properties(frontend-tests PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy;RR_FORCE_RENDERER=1")
