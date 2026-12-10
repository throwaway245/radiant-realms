#include "radiant/engine.hpp"

#include <cassert>
#include <iostream>

using namespace radiant;

int main() {
  Engine game(56, 40, 7);
  assert(game.width() == 56 && game.height() == 40);
  assert(game.units().size() >= 6);
  assert(game.buildings().size() >= 3);
  assert(!game.nodes().empty());
  assert(game.resources().wood == 120);
  assert(!game.canPlace(BuildingKind::Cottage, game.width() * TileSize / 2.0, game.height() * TileSize / 2.0));

  // Find a valid footprint rather than relying on a particular procedural map tile.
  double px = 0, py = 0;
  bool found = false;
  for (int y = 3; y < game.height() - 3 && !found; ++y) for (int x = 3; x < game.width() - 3; ++x) {
    const double wx = (x + .5) * TileSize, wy = (y + .5) * TileSize;
    if (game.canPlace(BuildingKind::Cottage, wx, wy)) { px = wx; py = wy; found = true; break; }
  }
  assert(found);
  const int beforeWood = game.resources().wood;
  assert(game.place(BuildingKind::Cottage, px, py));
  assert(game.resources().wood == beforeWood - 45);
  assert(!game.canPlace(BuildingKind::Cottage, px, py));

  const auto unitCount = game.units().size();
  assert(game.recruit(UnitKind::Spearman));
  assert(game.units().size() == unitCount + 1);
  assert(game.selectedCount() == 0);
  game.selectArmy();
  assert(game.selectedCount() >= 2);
  game.command(px, py);
  const auto before = game.elapsed();
  game.update(.5);
  assert(game.elapsed() > before);
  game.togglePause();
  const auto pausedAt = game.elapsed();
  game.update(1.0);
  assert(game.elapsed() == pausedAt);
  game.togglePause();
  game.restart();
  assert(game.elapsed() == 0);
  assert(game.resources().wood == 120);
  Engine climate(28, 20, 91);
  for (int i = 0; i < 650; ++i) climate.update(.05);
  assert(climate.weather() == Weather::Rain);
  std::cout << "Engine smoke tests passed.\n";
}
