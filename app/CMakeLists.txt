cmake_minimum_required(VERSION 3.16)
project(RadiantRealms LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(radiant_engine src/engine.cpp src/save.cpp)
target_include_directories(radiant_engine PUBLIC include)
target_compile_options(radiant_engine PRIVATE -Wall -Wextra -Wpedantic)

find_package(X11 QUIET)
if(X11_FOUND)
  add_executable(radiant-realms src/main.cpp)
  target_link_libraries(radiant-realms PRIVATE radiant_engine X11::X11)
  target_compile_definitions(radiant-realms PRIVATE RR_HAS_X11=1)
else()
  add_executable(radiant-realms src/main.cpp)
  target_link_libraries(radiant-realms PRIVATE radiant_engine)
  message(STATUS "X11 not found: building the terminal frontend")
endif()

enable_testing()
add_executable(engine-tests tests/engine_tests.cpp)
target_link_libraries(engine-tests PRIVATE radiant_engine)
# The regression suite uses assert expressions as checks (some also execute setup); keep them active in Release builds.
target_compile_options(engine-tests PRIVATE -UNDEBUG)
add_test(NAME engine-tests COMMAND engine-tests)
