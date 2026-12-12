#include "radiant/engine.hpp"
#include "radiant/frontend.hpp"

#include <iostream>

namespace radiant {
#if !defined(RR_HAS_SDL)
int runHeadless() {
  Engine game;
  std::cout << "Radiant Realms - C++ campaign engine (headless build)\n"
            << "Build with SDL3 to run the native game window.\n"
            << "Realm: " << game.realmName() << " | " << game.width() << "x" << game.height()
            << " tiles | " << game.units().size() << " units | " << game.nodes().size() << " finite deposits\n";
  return 0;
}
#endif
}

int main() {
#if defined(RR_HAS_SDL)
  return radiant::runFrontend();
#else
  return radiant::runHeadless();
#endif
}