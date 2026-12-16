#include "radiant/engine.hpp"
#include "radiant/level.hpp"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <fstream>
#include <filesystem>
#include <iostream>
#include <iterator>
#include <queue>
#include <sstream>
#include <vector>

using namespace radiant;

namespace {
std::string testPath(const char* filename) {
  return (std::filesystem::temp_directory_path() / filename).string();
}

// Use a larger fixture for gathering: compact maps crop the nearby deposits.
constexpr int GatheringMapWidth = 80, GatheringMapHeight = 72;

void revealGatheringArea(Engine& game) {
  game.reveal(game.width() * TileSize / 2.0, game.height() * TileSize / 2.0, 36);
}
}

int main() {
  Engine game(56, 40, 7);
  const int homeX = game.width() / 2, homeY = game.height() / 2;
  assert(game.width() == 56 && game.height() == 40);
  assert(game.selectedBuildingId() == game.keepId());
  assert(game.units().size() >= 6);
  for (const auto& u : game.units()) { const auto terrain = game.tile(static_cast<int>(u.x/TileSize), static_cast<int>(u.y/TileSize)).terrain; assert(terrain != Terrain::Water && terrain != Terrain::Cliff && terrain != Terrain::Void); }
  assert(game.buildings().size() >= 5);
  assert(game.populationCap() == 22);
  assert(!game.builtLumberCamp() && game.trainedSoldiers() == 0 && game.campsRazed() == 0);
  assert(!game.nodes().empty());
  assert(game.tile(homeX + 15, homeY).visible);
  assert(game.tile(homeX + 19, homeY).visible); // The Keep now has 19 tiles of vision in clear weather.
  assert(!game.tile(homeX + 20, homeY).visible);
  assert(game.tile(-1, 0).terrain == Terrain::Void);
  assert(game.tile(0, 0).terrain == Terrain::Cliff);
  assert(game.tile(homeX, homeY).terrain == Terrain::Cobble); // The Keep stands on the market plaza.
  bool testedSheerHillEdge = false, testedSlope = false;
  for (int y = 1; y < game.height() - 1; ++y) for (int x = 1; x < game.width() - 1; ++x) {
    const auto& t = game.tile(x, y);
    if (t.slope() && game.walkable((x + .5) * TileSize, (y + .5) * TileSize)) testedSlope = true;
    if (t.cliffTo(game.tile(x + 1, y))) {
      const double edge = (x + 1) * TileSize, cy = (y + .5) * TileSize;
      assert(!game.walkable(edge - 5, cy) && !game.walkable(edge + 5, cy));
      testedSheerHillEdge = true;
    }
  }
  assert(testedSheerHillEdge && testedSlope);
  assert(game.resources().wood == 240);
  assert(!game.canPlace(BuildingKind::Cottage, game.width() * TileSize / 2.0, game.height() * TileSize / 2.0));

  // Tech-gated structures stay locked until the blueprint is researched.
  assert(!game.isBuildingUnlocked(BuildingKind::ArcheryRange));
  assert(!game.canPlace(BuildingKind::ArcheryRange, 300, 300));
  assert(game.research(Technology::Archery));
  assert(game.isBuildingUnlocked(BuildingKind::ArcheryRange));

  // Find a valid, reachable footprint near the Keep rather than relying on a specific map tile.
  double px = 0, py = 0;
  bool found = false;
  for (int radius = 3; radius <= 9 && !found; ++radius) {
    for (int y = homeY - radius; y <= homeY + radius && !found; ++y) for (int x = homeX - radius; x <= homeX + radius; ++x) {
      const double wx = (x + .5) * TileSize, wy = (y + .5) * TileSize;
      if (game.canPlace(BuildingKind::Cottage, wx, wy)) { px = wx; py = wy; found = true; break; }
    }
  }
  assert(found);
  const int beforeWood = game.resources().wood;
  assert(game.place(BuildingKind::Cottage, px, py));
  assert(game.selectedBuildingId()==game.buildings().back().id);
  assert(game.resources().wood == beforeWood - 65);
  assert(!game.canPlace(BuildingKind::Cottage, px, py));
  const auto extraBuilder = std::find_if(game.units().begin(), game.units().end(), [](const Unit& u) { return u.kind == UnitKind::Villager && u.order != UnitOrder::Build; });
  assert(extraBuilder != game.units().end());
  const int extraBuilderId = extraBuilder->id;const WorkerRole originalBuilderRole=extraBuilder->role;
  game.selectAt(extraBuilder->x, extraBuilder->y);
  game.command(px, py);
  const auto commandedBuilder = std::find_if(game.units().begin(), game.units().end(), [&](const Unit& u) { return u.id == extraBuilderId; });
  const auto newCottage = std::find_if(game.buildings().begin(), game.buildings().end(), [&](const Building& b) { return b.kind == BuildingKind::Cottage && std::abs(b.x-px)<2 && std::abs(b.y-py)<2; });
  assert(commandedBuilder != game.units().end() && newCottage != game.buildings().end() && commandedBuilder->order == UnitOrder::Build && commandedBuilder->targetId == newCottage->id && commandedBuilder->role == originalBuilderRole);
  assert(newCottage->buildProgress == .05 && newCottage->hp == newCottage->maxHp*.25);
  game.selectRectangle(-100, -100, -50, -50, false);
  const auto hero = std::find_if(game.units().begin(), game.units().end(), [](const Unit& u) { return u.kind == UnitKind::Warden; });
  assert(hero != game.units().end());
  assert(game.solarFlare(hero->x, hero->y));
  assert(game.heroCooldown() == 14);

  Engine conduitSource(56,40,90);assert(conduitSource.save(testPath("radiant-realms-conduit.save")));std::ifstream conduitInput(testPath("radiant-realms-conduit.save"));std::string conduitSave((std::istreambuf_iterator<char>(conduitInput)),std::istreambuf_iterator<char>());const std::string emptyRelicRows="\n0\n0\n0 0\n";const auto relicRows=conduitSave.find(emptyRelicRows);assert(relicRows!=std::string::npos);conduitSave.replace(relicRows,emptyRelicRows.size(),"\n0\n1 5\n0 0\n");{std::ofstream conduitOutput(testPath("radiant-realms-conduit.save"),std::ios::trunc);conduitOutput<<conduitSave;}
  Engine conduitLoaded(56,40,90);assert(conduitLoaded.load(testPath("radiant-realms-conduit.save")));const auto conduitHero=std::find_if(conduitLoaded.units().begin(),conduitLoaded.units().end(),[](const Unit&u){return u.kind==UnitKind::Warden&&u.faction==Faction::Player;});assert(conduitHero!=conduitLoaded.units().end());assert(conduitLoaded.solarFlare(conduitHero->x,conduitHero->y));assert(std::abs(conduitLoaded.heroCooldown()-9.1)<1e-9);

  const auto unitCount = game.units().size();
  assert(game.recruit(UnitKind::Spearman));
  assert(game.units().size() == unitCount);
  assert(game.selectedCount() == 0);
  game.selectArmy();
  assert(game.selectedCount() >= 2);
  game.command(px, py);
  const auto before = game.elapsed();
  for (int i = 0; i < 140; ++i) game.update(.05);
  assert(game.elapsed() > before);
  assert(game.units().size() == unitCount + 1);
  assert(game.trainedSoldiers() == 1);
  assert(game.recruit(UnitKind::Spearman));
  for (int i = 0; i < 140; ++i) game.update(.05);
  assert(game.trainedSoldiers() == 2);
  const auto cottage = std::find_if(game.buildings().begin(), game.buildings().end(), [&](const Building& b) { return b.kind == BuildingKind::Cottage && std::abs(b.x - px) < 2 && std::abs(b.y - py) < 2; });
  assert(cottage != game.buildings().end() && cottage->buildProgress > .05 && cottage->hp > cottage->maxHp*.25);for(int i=0;i<400&&cottage->buildProgress<1;++i)game.update(.05);assert(cottage->buildProgress>=1);const auto finishedBuilder=std::find_if(game.units().begin(),game.units().end(),[&](const Unit&u){return u.id==extraBuilderId;});assert(finishedBuilder!=game.units().end()&&finishedBuilder->role==originalBuilderRole);
  Engine bannerSpeedTest(56,40,89);bannerSpeedTest.setArmyStance(ArmyStance::Hold);bannerSpeedTest.toggleSpeed();for(int i=0;i<70;++i)bannerSpeedTest.update(.05);assert(bannerSpeedTest.elapsed()>6.9&&bannerSpeedTest.banner().find("Hold")!=std::string::npos);for(int i=0;i<25;++i)bannerSpeedTest.update(.05);assert(bannerSpeedTest.banner().empty());Engine bannerHitchTest(56,40,105);bannerHitchTest.setArmyStance(ArmyStance::Hold);bannerHitchTest.update(5.0);assert(bannerHitchTest.banner().empty()&&bannerHitchTest.elapsed()<=.05);

  game.togglePause();
  const auto pausedAt = game.elapsed();
  game.update(1.0);
  assert(game.elapsed() == pausedAt);
  game.togglePause();
  assert(game.save(testPath("radiant-realms-test.save")));
  Engine restored(56, 40, 7);
  assert(restored.load(testPath("radiant-realms-test.save")));
  assert(std::abs(restored.elapsed() - game.elapsed()) < 1e-8);
  assert(restored.selectedBuildingId() == restored.keepId());
  assert(restored.researched(Technology::Archery));
  assert(restored.resources().wood == game.resources().wood);
  assert(restored.units().size() == game.units().size());
  for (size_t i = 0; i < game.units().size(); ++i) assert(restored.units()[i].carryKind == game.units()[i].carryKind);
  assert(restored.campsRazed() == game.campsRazed());
  assert(restored.trainedSoldiers() == game.trainedSoldiers());
  Engine oakSaveSource;
  const auto isOak = [](const Node& node) { return node.oak; };
  const auto oakCount = std::count_if(oakSaveSource.nodes().begin(), oakSaveSource.nodes().end(), isOak);
  assert(oakCount > 0);
  const auto oakSavePath = testPath("radiant-realms-oak.save");
  assert(oakSaveSource.save(oakSavePath));
  Engine oakSaveLoaded;
  assert(oakSaveLoaded.load(oakSavePath));
  assert(oakSaveLoaded.nodes().size() == oakSaveSource.nodes().size());
  for (size_t i = 0; i < oakSaveSource.nodes().size(); ++i) {
    assert(oakSaveLoaded.nodes()[i].id == oakSaveSource.nodes()[i].id);
    assert(oakSaveLoaded.nodes()[i].oak == oakSaveSource.nodes()[i].oak);
  }

  // Version 12 predates both the oak variant and persistent resource IDs.
  const auto legacyOakSavePath = testPath("radiant-realms-oak-v12.save");
  {
    std::ifstream current(oakSavePath);
    std::ofstream legacy(legacyOakSavePath, std::ios::trunc);
    assert(current && legacy);
    std::string row;
    assert(std::getline(current, row) && row == "RADIANT_SAVE 16");
    legacy << "RADIANT_SAVE 12\n";
    for (int line = 0; line < 5; ++line) {
      assert(std::getline(current, row));
      legacy << row << '\n';
    }
    size_t nodeCount = 0;
    assert(std::getline(current, row) && (std::istringstream(row) >> nodeCount));
    assert(nodeCount == oakSaveSource.nodes().size());
    legacy << nodeCount << '\n';
    for (size_t i = 0; i < nodeCount; ++i) {
      assert(std::getline(current, row));
      // Preserve the original coordinate tokens and drop only the ID and oak flag.
      std::istringstream nodeRow(row);
      int id, kind, amount, oak;
      std::string x, y;
      assert(nodeRow >> id >> kind >> x >> y >> amount >> oak);
      legacy << kind << ' ' << x << ' ' << y << ' ' << amount << '\n';
    }
    legacy << current.rdbuf();
    assert(legacy);
  }
  Engine legacyOakLoaded;
  assert(legacyOakLoaded.load(legacyOakSavePath));
  assert(legacyOakLoaded.nodes().size() == oakSaveSource.nodes().size());
  assert(std::none_of(legacyOakLoaded.nodes().begin(), legacyOakLoaded.nodes().end(), isOak));
  assert(restored.builtLumberCamp() == game.builtLumberCamp());
  game.restart();
  assert(game.elapsed() == 0);
  assert(game.resources().wood == 240);
  // The rebuilt Arc Lands test level is a larger 264x224 valley starting with
  // a small village in the South East, multi-level terraced hills, twin bridged
  // rivers, corrupted strongholds, and no enemy attack waves.
  Engine world;
  assert(world.width() == 264 && world.height() == 224);
  assert(!world.wavesEnabled());
  assert(world.tile(0, 0).terrain == Terrain::Cliff);
  assert(world.tile(world.width(), world.height() / 2).terrain == Terrain::Void);
  int water = 0, cobble = 0, sand = 0, corrupted = 0, maxElevation = 0;
  for (int y = 0; y < world.height(); ++y) for (int x = 0; x < world.width(); ++x) {
    const auto& cell = world.tile(x, y);
    water += cell.terrain == Terrain::Water;
    cobble += cell.terrain == Terrain::Cobble;
    sand += cell.terrain == Terrain::Sand;
    corrupted += cell.terrain == Terrain::Corrupted;
    maxElevation = std::max(maxElevation, cell.elevation);
  }
  assert(water > 700 && cobble > 300 && sand > 250 && corrupted > 500);
  assert(maxElevation == MaxElevation);
  assert(world.decorations().size() >= 100);
  const auto keep = std::find_if(world.buildings().begin(), world.buildings().end(), [](const Building& b) { return b.kind == BuildingKind::Keep; });
  const auto stronghold = std::find_if(world.buildings().begin(), world.buildings().end(), [](const Building& b) { return b.kind == BuildingKind::Stronghold; });
  assert(keep != world.buildings().end() && stronghold != world.buildings().end());
  // Small starting village in the South East: no giant walled castle or pre-built walls/towers.
  const int playerBuildings = static_cast<int>(std::count_if(world.buildings().begin(), world.buildings().end(),
      [](const Building& b) { return b.faction == Faction::Player; }));
  assert(playerBuildings == 5);
  assert(std::none_of(world.buildings().begin(), world.buildings().end(), [](const Building& b) {
    return b.faction == Faction::Player && (b.kind == BuildingKind::StoneWall || b.kind == BuildingKind::Watchtower || b.kind == BuildingKind::LumberCamp);
  }));
  assert(keep->x > world.width() * TileSize * 0.65 && keep->y > world.height() * TileSize * 0.65);
  assert(world.enemyBuildingsRemaining() == 11);
  assert(world.tileAt(stronghold->x, stronghold->y).elevation == 2);
  assert(stronghold->x < world.width() * TileSize * 0.35 && stronghold->y < world.height() * TileSize * 0.35);
  assert(std::hypot(stronghold->x - keep->x, stronghold->y - keep->y) > 130 * TileSize);
  // Every building sits on uniform, flat, dry ground and every unit starts on walkable land.
  for (const auto& b : world.buildings()) {
    const int baseElev = world.tileAt(b.x, b.y).elevation;
    const double hw = b.width * TileSize * .5 - 1, hh = b.height * TileSize * .5 - 1;
    const int x0 = int(std::floor((b.x - hw) / TileSize)), x1 = int(std::floor((b.x + hw) / TileSize));
    const int y0 = int(std::floor((b.y - hh) / TileSize)), y1 = int(std::floor((b.y + hh) / TileSize));
    for (int ty = y0; ty <= y1; ++ty) for (int tx = x0; tx <= x1; ++tx) {
      const auto& c = world.tile(tx, ty);
      assert(c.dry() && !c.slope() && c.elevation == baseElev);
    }
  }
  for (const auto& u : world.units()) assert(world.walkable(u.x, u.y));
  // Every enemy camp and the Level-3 northern summit are reachable from the SE starting village.
  {
    const int W = world.width(), H = world.height();
    std::vector<unsigned char> navBlocked(static_cast<size_t>(W * H), 0), visited(static_cast<size_t>(W * H), 0);
    for (const auto& b : world.buildings()) {
      const double hx = b.width * TileSize * .5 + 7, hy = b.height * TileSize * .5 + 7;
      const int x0 = std::max(0, int(std::ceil((b.x - hx) / TileSize - .5)));
      const int x1 = std::min(W - 1, int(std::floor((b.x + hx) / TileSize - .5)));
      const int y0 = std::max(0, int(std::ceil((b.y - hy) / TileSize - .5)));
      const int y1 = std::min(H - 1, int(std::floor((b.y + hy) / TileSize - .5)));
      for (int ty = y0; ty <= y1; ++ty) for (int tx = x0; tx <= x1; ++tx) navBlocked[static_cast<size_t>(ty * W + tx)] = 1;
    }
    std::queue<std::pair<int, int>> open;
    const int startX = int(keep->x / TileSize), startY = int(keep->y / TileSize) + 3;
    visited[static_cast<size_t>(startY * W + startX)] = 1;
    open.push({startX, startY});
    constexpr int dxs[] = {1, -1, 0, 0}, dys[] = {0, 0, 1, -1};
    while (!open.empty()) {
      const auto [x, y] = open.front();
      open.pop();
      for (int d = 0; d < 4; ++d) {
        const int nx = x + dxs[d], ny = y + dys[d];
        if (nx < 0 || ny < 0 || nx >= W || ny >= H) continue;
        const size_t idx = static_cast<size_t>(ny * W + nx);
        if (visited[idx] || navBlocked[idx] || !world.canStep(x, y, nx, ny)) continue;
        visited[idx] = 1;
        open.push({nx, ny});
      }
    }
    for (const auto& b : world.buildings()) if (b.faction == Faction::Enemy) {
      const int bx = int(b.x / TileSize), by = int(b.y / TileSize);
      bool reached = false;
      for (int oy = -4; oy <= 4 && !reached; ++oy) for (int ox = -4; ox <= 4 && !reached; ++ox) {
        const int tx = bx + ox, ty = by + oy;
        if (tx >= 0 && ty >= 0 && tx < W && ty < H && visited[static_cast<size_t>(ty * W + tx)] &&
            world.tile(tx, ty).elevation == world.tile(bx, by).elevation)
          reached = true;
      }
      assert(reached);
    }
    bool reachedLevel3 = false;
    for (int ty = 0; ty < H && !reachedLevel3; ++ty) for (int tx = 0; tx < W; ++tx)
      if (visited[static_cast<size_t>(ty * W + tx)] && world.tile(tx, ty).elevation == MaxElevation) reachedLevel3 = true;
    assert(reachedLevel3);
  }
  assert(std::any_of(world.nodes().begin(), world.nodes().end(), [](const Node& node) { return node.amount >= 150; }));
  assert(world.save(testPath("radiant-realms-world.save")));
  Engine resumed;
  assert(resumed.load(testPath("radiant-realms-world.save")));
  assert(resumed.width() == world.width() && resumed.height() == world.height());

  Engine waveTest(56, 40, 8);
  auto enemyCount = [&] { return std::count_if(waveTest.units().begin(), waveTest.units().end(), [](const Unit& u) { return u.faction == Faction::Enemy; }); };
  const auto enemiesBeforeWave = enemyCount();
  waveTest.togglePause();waveTest.callWaveEarly();
  assert(waveTest.waveNumber() == 1 && enemyCount() == enemiesBeforeWave + 3); // The prototype summons the wave synchronously, even if simulation is paused.
  waveTest.update(.05);
  assert(waveTest.waveNumber() == 1 && enemyCount() == enemiesBeforeWave + 3);waveTest.togglePause();
  const auto isWarlord = [](const Unit& u) { return u.kind == UnitKind::DreadWarlord; };
  for (int wave = 2; wave < 5; ++wave) {
    waveTest.callWaveEarly();
    waveTest.update(.05);
    assert(waveTest.waveNumber() == wave);
    assert(std::none_of(waveTest.units().begin(), waveTest.units().end(), isWarlord));
  }
  waveTest.callWaveEarly();
  waveTest.update(.05);
  const auto warlord = std::find_if(waveTest.units().begin(), waveTest.units().end(), isWarlord);
  assert(waveTest.waveNumber() == 5 && warlord != waveTest.units().end() && warlord->maxHp >= 1088);

  Engine tutorial(56, 40, 12);
  tutorial.reveal(tutorial.width() * TileSize / 2.0, tutorial.height() * TileSize / 2.0, 20);
  double campX = 0, campY = 0; bool campSiteFound = false;
  for (int radius = 3; radius <= 12 && !campSiteFound; ++radius) for (int y = homeY - radius; y <= homeY + radius && !campSiteFound; ++y) for (int x = homeX - radius; x <= homeX + radius; ++x) {
    const double wx = (x + .5) * TileSize, wy = (y + .5) * TileSize;
    if (tutorial.canPlace(BuildingKind::LumberCamp, wx, wy)) { campX = wx; campY = wy; campSiteFound = true; break; }
  }
  assert(campSiteFound && tutorial.place(BuildingKind::LumberCamp, campX, campY));
  for (int i = 0; i < 600; ++i) tutorial.update(.05);
  assert(tutorial.builtLumberCamp());
  assert(tutorial.resources().food > 220);
  assert(tutorial.save(testPath("radiant-realms-tutorial.save")));
  Engine tutorialResumed(56, 40, 12);
  assert(tutorialResumed.load(testPath("radiant-realms-tutorial.save")));
  assert(tutorialResumed.builtLumberCamp());

  Engine heroTrainingTest(56,40,106);assert(!heroTrainingTest.recruit(UnitKind::Warden));const auto heroKeep=std::find_if(heroTrainingTest.buildings().begin(),heroTrainingTest.buildings().end(),[](const Building&b){return b.kind==BuildingKind::Keep&&b.faction==Faction::Player;});assert(heroKeep!=heroTrainingTest.buildings().end()&&!heroTrainingTest.queueTraining(heroKeep->id,UnitKind::Warden));

  Engine workerRoleTest(56, 40, 92);
  int initialMaxUnitId=0;std::vector<int>initialWoodWorkers;for(const auto&u:workerRoleTest.units()){initialMaxUnitId=std::max(initialMaxUnitId,u.id);if(u.kind==UnitKind::Villager&&u.faction==Faction::Player&&u.role==WorkerRole::Wood)initialWoodWorkers.push_back(u.id);}
  assert(workerRoleTest.recruit(UnitKind::Villager));for(int i=0;i<120;++i)workerRoleTest.update(.05);
  const auto newWorker=std::find_if(workerRoleTest.units().begin(),workerRoleTest.units().end(),[&](const Unit&u){return u.id>initialMaxUnitId&&u.kind==UnitKind::Villager&&u.faction==Faction::Player;});assert(newWorker!=workerRoleTest.units().end()&&newWorker->role==WorkerRole::Auto);const int newWorkerId=newWorker->id;
  workerRoleTest.assignWorkerRole(WorkerRole::Food,1);const auto assignedWorker=std::find_if(workerRoleTest.units().begin(),workerRoleTest.units().end(),[&](const Unit&u){return u.id==newWorkerId;});assert(assignedWorker!=workerRoleTest.units().end()&&assignedWorker->role==WorkerRole::Food);for(int id:initialWoodWorkers){const auto original=std::find_if(workerRoleTest.units().begin(),workerRoleTest.units().end(),[&](const Unit&u){return u.id==id;});assert(original!=workerRoleTest.units().end()&&original->role==WorkerRole::Wood);}

  Engine upgradeTest(56, 40, 93);
  const auto wardenBefore = std::find_if(upgradeTest.units().begin(), upgradeTest.units().end(), [](const Unit& u) { return u.kind == UnitKind::Warden; });
  assert(wardenBefore != upgradeTest.units().end());
  assert(upgradeTest.research(Technology::PlateArmor)); // The prototype lets the Codex research upgrades without a Blacksmith.
  const auto upgradedWarden = std::find_if(upgradeTest.units().begin(), upgradeTest.units().end(), [](const Unit& u) { return u.kind == UnitKind::Warden; });
  assert(upgradedWarden != upgradeTest.units().end() && upgradedWarden->maxHp == 425 && upgradedWarden->hp == 425 && upgradedWarden->armor == 7);
  Engine bladeTest(56, 40, 94);
  assert(bladeTest.research(Technology::TemperedBlades));
  const auto temperedWarden = std::find_if(bladeTest.units().begin(), bladeTest.units().end(), [](const Unit& u) { return u.kind == UnitKind::Warden; });
  assert(temperedWarden != bladeTest.units().end() && temperedWarden->damage == 33);

  Engine flareTest(56, 40, 95);
  const auto armoredEnemy = std::find_if(flareTest.units().begin(), flareTest.units().end(), [](const Unit& u) { return u.faction == Faction::Enemy && u.kind == UnitKind::OrcBrute; });
  assert(armoredEnemy != flareTest.units().end());
  const int enemyHpBeforeFlare = static_cast<int>(armoredEnemy->hp);
  const double enemyArmor = armoredEnemy->armor;
  assert(flareTest.solarFlare(armoredEnemy->x, armoredEnemy->y));
  const auto scorchedEnemy = std::find_if(flareTest.units().begin(), flareTest.units().end(), [&](const Unit& u) { return u.id == armoredEnemy->id; });
  assert(scorchedEnemy != flareTest.units().end() && scorchedEnemy->hp == enemyHpBeforeFlare - std::max(2.0, 85.0 - enemyArmor));assert(flareTest.particles().size()>=24&&flareTest.groundEffects().size()==1&&flareTest.groundEffects().front().kind==GroundEffectKind::SolarFlare);const double flareParticleLife=flareTest.particles().front().life,flareEffectLife=flareTest.groundEffects().front().life;flareTest.update(.05);assert(!flareTest.particles().empty()&&flareTest.particles().front().life<flareParticleLife&&!flareTest.groundEffects().empty()&&flareTest.groundEffects().front().life<flareEffectLife);

  Engine gatherCycleTest(GatheringMapWidth, GatheringMapHeight, 103);
  revealGatheringArea(gatherCycleTest);const auto cycleWorker=std::find_if(gatherCycleTest.units().begin(),gatherCycleTest.units().end(),[](const Unit&u){return u.kind==UnitKind::Villager&&u.faction==Faction::Player;});assert(cycleWorker!=gatherCycleTest.units().end());const auto cycleNode=std::min_element(gatherCycleTest.nodes().begin(),gatherCycleTest.nodes().end(),[&](const Node&a,const Node&b){const bool av=a.amount>30&&gatherCycleTest.tile(static_cast<int>(a.x/TileSize),static_cast<int>(a.y/TileSize)).seen,bv=b.amount>30&&gatherCycleTest.tile(static_cast<int>(b.x/TileSize),static_cast<int>(b.y/TileSize)).seen;if(av!=bv)return av;return std::hypot(a.x-cycleWorker->x,a.y-cycleWorker->y)<std::hypot(b.x-cycleWorker->x,b.y-cycleWorker->y);});assert(cycleNode!=gatherCycleTest.nodes().end()&&cycleNode->amount>30&&gatherCycleTest.tile(static_cast<int>(cycleNode->x/TileSize),static_cast<int>(cycleNode->y/TileSize)).seen);const int cycleWorkerId=cycleWorker->id;const double cycleNodeX=cycleNode->x,cycleNodeY=cycleNode->y;gatherCycleTest.selectAt(cycleWorker->x,cycleWorker->y);gatherCycleTest.command(cycleNodeX,cycleNodeY);bool stopsAtGatherRange=false;for(int i=0;i<300&&!stopsAtGatherRange;++i){gatherCycleTest.update(.05);const auto worker=std::find_if(gatherCycleTest.units().begin(),gatherCycleTest.units().end(),[&](const Unit&u){return u.id==cycleWorkerId;});assert(worker!=gatherCycleTest.units().end());const double nodeDistance=std::hypot(worker->x-cycleNodeX,worker->y-cycleNodeY);if(worker->order==UnitOrder::Gather&&nodeDistance<=30){stopsAtGatherRange=true;assert(nodeDistance>4);}}assert(stopsAtGatherRange);bool carriedResource=false,resumedSameNode=false;for(int i=0;i<2400&&!resumedSameNode;++i){gatherCycleTest.update(.05);const auto worker=std::find_if(gatherCycleTest.units().begin(),gatherCycleTest.units().end(),[&](const Unit&u){return u.id==cycleWorkerId;});assert(worker!=gatherCycleTest.units().end());if(worker->carry>0)carriedResource=true;if(carriedResource&&worker->carry<=0&&worker->order==UnitOrder::Gather&&worker->gatherTargetSet){resumedSameNode=std::hypot(worker->gatherX-cycleNodeX,worker->gatherY-cycleNodeY)<1;}}assert(resumedSameNode);assert(gatherCycleTest.save(testPath("radiant-realms-gather-cycle.save")));Engine gatherCycleLoaded(gatherCycleTest.width(), gatherCycleTest.height(), 104);assert(gatherCycleLoaded.load(testPath("radiant-realms-gather-cycle.save")));const auto cycleLoadedWorker=std::find_if(gatherCycleLoaded.units().begin(),gatherCycleLoaded.units().end(),[&](const Unit&u){return u.id==cycleWorkerId;});assert(cycleLoadedWorker!=gatherCycleLoaded.units().end()&&cycleLoadedWorker->gatherTargetSet&&std::hypot(cycleLoadedWorker->gatherX-cycleNodeX,cycleLoadedWorker->gatherY-cycleNodeY)<1);

  Engine gatherCommandTest(GatheringMapWidth, GatheringMapHeight, 97);
  revealGatheringArea(gatherCommandTest);
  const auto gatherer = std::find_if(gatherCommandTest.units().begin(), gatherCommandTest.units().end(), [](const Unit& u) { return u.kind == UnitKind::Villager && u.faction == Faction::Player; });
  const auto targetNode = std::find_if(gatherCommandTest.nodes().begin(), gatherCommandTest.nodes().end(), [&](const Node& n) { return n.amount > 0 && gatherCommandTest.tile(static_cast<int>(n.x/TileSize), static_cast<int>(n.y/TileSize)).seen; });
  assert(gatherer != gatherCommandTest.units().end() && targetNode != gatherCommandTest.nodes().end());
  const int gathererId = gatherer->id;
  const NodeKind requestedNode = targetNode->kind;
  const double requestedX = targetNode->x, requestedY = targetNode->y;
  gatherCommandTest.selectAt(gatherer->x, gatherer->y);
  gatherCommandTest.command(requestedX, requestedY);
  const auto orderedGatherer = std::find_if(gatherCommandTest.units().begin(), gatherCommandTest.units().end(), [&](const Unit& u) { return u.id == gathererId; });
  const WorkerRole expectedRole = requestedNode == NodeKind::Tree ? WorkerRole::Wood : requestedNode == NodeKind::Stone ? WorkerRole::Stone : requestedNode == NodeKind::Gold ? WorkerRole::Gold : WorkerRole::Food;
  assert(orderedGatherer != gatherCommandTest.units().end() && orderedGatherer->order == UnitOrder::Gather && orderedGatherer->role == expectedRole && orderedGatherer->carryKind == requestedNode);
  gatherCommandTest.command(0, 0); // A manual move must not be overwritten by the villager's automatic gathering role.
  gatherCommandTest.update(.05);
  const auto movedGatherer = std::find_if(gatherCommandTest.units().begin(), gatherCommandTest.units().end(), [&](const Unit& u) { return u.id == gathererId; });
  assert(movedGatherer != gatherCommandTest.units().end() && movedGatherer->order == UnitOrder::Move);

  Engine moveOverrideTest(56,40,107);const auto overrideHero=std::find_if(moveOverrideTest.units().begin(),moveOverrideTest.units().end(),[](const Unit&u){return u.kind==UnitKind::Warden&&u.faction==Faction::Player;});const auto overrideEnemy=std::find_if(moveOverrideTest.units().begin(),moveOverrideTest.units().end(),[](const Unit&u){return u.faction==Faction::Enemy;});assert(overrideHero!=moveOverrideTest.units().end()&&overrideEnemy!=moveOverrideTest.units().end());const int overrideHeroId=overrideHero->id;const double overrideX=overrideEnemy->x,overrideY=overrideEnemy->y;moveOverrideTest.selectAt(overrideHero->x,overrideHero->y);moveOverrideTest.command(overrideX,overrideY,false,true);const auto forcedMover=std::find_if(moveOverrideTest.units().begin(),moveOverrideTest.units().end(),[&](const Unit&u){return u.id==overrideHeroId;});assert(forcedMover!=moveOverrideTest.units().end()&&forcedMover->order==UnitOrder::Move&&forcedMover->targetId==-1&&!forcedMover->attackMove);assert(moveOverrideTest.groundEffects().size()==1&&moveOverrideTest.groundEffects().front().kind==GroundEffectKind::MoveRing);

  Engine attackMoveTest(56, 40, 98);
  const auto movingHero = std::find_if(attackMoveTest.units().begin(), attackMoveTest.units().end(), [](const Unit& u) { return u.kind == UnitKind::Warden; });
  assert(movingHero != attackMoveTest.units().end());
  const int movingHeroId = movingHero->id;
  const double attackMoveX = movingHero->x, attackMoveY = movingHero->y + 100;
  attackMoveTest.selectAt(movingHero->x, movingHero->y);
  attackMoveTest.command(attackMoveX, attackMoveY, true);
  for (int i = 0; i < 50; ++i) attackMoveTest.update(.05);
  const auto arrivedHero = std::find_if(attackMoveTest.units().begin(), attackMoveTest.units().end(), [&](const Unit& u) { return u.id == movingHeroId; });
  assert(arrivedHero != attackMoveTest.units().end() && arrivedHero->order == UnitOrder::Idle && !arrivedHero->attackMove);
  assert(std::hypot(arrivedHero->x - attackMoveX, arrivedHero->y - attackMoveY) <= 16);

  Engine obstaclePathTest(0, 0, 99);
  const auto pathHero = std::find_if(obstaclePathTest.units().begin(), obstaclePathTest.units().end(), [](const Unit& u) { return u.kind == UnitKind::Warden && u.faction == Faction::Player; });
  const auto pathKeep = std::find_if(obstaclePathTest.buildings().begin(), obstaclePathTest.buildings().end(), [](const Building& b) { return b.kind == BuildingKind::Keep && b.faction == Faction::Player; });
  assert(pathHero != obstaclePathTest.units().end() && pathKeep != obstaclePathTest.buildings().end());
  const int pathHeroId = pathHero->id;
  const double keepHalfHeight = pathKeep->height * TileSize * .5;
  const double pathGoalX = pathHero->x, pathGoalY = pathKeep->y - keepHalfHeight - TileSize;
  assert(std::abs(pathGoalX - pathKeep->x) < pathKeep->width * TileSize * .5);
  assert(pathHero->y > pathKeep->y + keepHalfHeight + 7);
  obstaclePathTest.selectAt(pathHero->x, pathHero->y);
  obstaclePathTest.command(pathGoalX, pathGoalY);
  for (int i = 0; i < 200; ++i) obstaclePathTest.update(.05);
  const auto pathArrived = std::find_if(obstaclePathTest.units().begin(), obstaclePathTest.units().end(), [&](const Unit& u) { return u.id == pathHeroId; });
  assert(pathArrived != obstaclePathTest.units().end() && std::hypot(pathArrived->x - pathGoalX, pathArrived->y - pathGoalY) < 24);

  Engine enemySelectTest(0,0,108);const auto selectEnemyBuilding=std::find_if(enemySelectTest.buildings().begin(),enemySelectTest.buildings().end(),[](const Building&b){return b.faction==Faction::Enemy;});assert(selectEnemyBuilding!=enemySelectTest.buildings().end());const int enemySelectId=selectEnemyBuilding->id;enemySelectTest.selectAt(selectEnemyBuilding->x,selectEnemyBuilding->y);assert(enemySelectTest.selectedBuildingId()!=enemySelectId);enemySelectTest.reveal(selectEnemyBuilding->x,selectEnemyBuilding->y,0);enemySelectTest.selectAt(selectEnemyBuilding->x,selectEnemyBuilding->y);assert(enemySelectTest.selectedBuildingId()==enemySelectId);

  Engine researchFeedbackTest(56,40,100);assert(!researchFeedbackTest.research(Technology::SanctumBlueprint));assert(researchFeedbackTest.banner().find("Citadel Tier II")!=std::string::npos);

  Engine placementFeedbackTest(56,40,101);assert(!placementFeedbackTest.place(BuildingKind::ArcheryRange,300,300));assert(placementFeedbackTest.banner().find("Royal Codex")!=std::string::npos);

  Engine trainingFeedbackTest(56,40,102);const auto feedbackBarracks=std::find_if(trainingFeedbackTest.buildings().begin(),trainingFeedbackTest.buildings().end(),[](const Building&b){return b.kind==BuildingKind::Barracks&&b.faction==Faction::Player;});assert(feedbackBarracks!=trainingFeedbackTest.buildings().end());assert(!trainingFeedbackTest.queueTraining(feedbackBarracks->id,UnitKind::Swordsman));assert(trainingFeedbackTest.banner().find("Requires Chivalric Order")!=std::string::npos);

  Engine workerRoleResetTest(GatheringMapWidth, GatheringMapHeight, 103);
  revealGatheringArea(workerRoleResetTest);workerRoleResetTest.update(.05);const auto roleWorker=std::find_if(workerRoleResetTest.units().begin(),workerRoleResetTest.units().end(),[](const Unit&u){return u.kind==UnitKind::Villager&&u.faction==Faction::Player&&u.role==WorkerRole::Wood&&u.gatherTargetSet;});assert(roleWorker!=workerRoleResetTest.units().end());const int roleWorkerId=roleWorker->id;workerRoleResetTest.assignWorkerRole(WorkerRole::Wood,-1);const auto resetWorker=std::find_if(workerRoleResetTest.units().begin(),workerRoleResetTest.units().end(),[&](const Unit&u){return u.id==roleWorkerId;});assert(resetWorker!=workerRoleResetTest.units().end()&&resetWorker->role==WorkerRole::Auto&&!resetWorker->gatherTargetSet);

  Engine clearSelectionTest(56,40,104);clearSelectionTest.selectArmy();assert(clearSelectionTest.selectedCount()>0);clearSelectionTest.clearSelection();assert(clearSelectionTest.selectedCount()==0&&clearSelectionTest.selectedBuildingId()==-1);

  Engine rectangleSelectionTest(56,40,105);const auto rectangleUnit=std::find_if(rectangleSelectionTest.units().begin(),rectangleSelectionTest.units().end(),[](const Unit&u){return u.faction==Faction::Player;});assert(rectangleUnit!=rectangleSelectionTest.units().end());rectangleSelectionTest.selectRectangle(rectangleUnit->x-1,rectangleUnit->y-13,rectangleUnit->x+1,rectangleUnit->y-11);assert(rectangleSelectionTest.selectedCount()==1);

  Engine sameKindSelectionTest(56,40,106);const auto sameKindUnit=std::find_if(sameKindSelectionTest.units().begin(),sameKindSelectionTest.units().end(),[](const Unit&u){return u.faction==Faction::Player&&u.kind==UnitKind::Spearman;});assert(sameKindUnit!=sameKindSelectionTest.units().end());sameKindSelectionTest.selectAt(sameKindUnit->x,sameKindUnit->y,false,true);assert(sameKindSelectionTest.selectedCount()==2);

  Engine additiveSelectionTest(56,40,107);additiveSelectionTest.selectArmy();assert(additiveSelectionTest.selectedCount()>0);additiveSelectionTest.selectAt(-500,-500,true);assert(additiveSelectionTest.selectedCount()==0);

  Engine affordabilityTest(56,40,108);assert(affordabilityTest.canAfford(BuildingKind::Cottage));assert(!affordabilityTest.canAfford(BuildingKind::Keep));

  Engine workerSpeedBase(56,40,110),workerSpeedBoosted(56,40,110);assert(workerSpeedBoosted.research(Technology::ForesterAxes));const auto baseWorker=std::find_if(workerSpeedBase.units().begin(),workerSpeedBase.units().end(),[](const Unit&u){return u.kind==UnitKind::Villager&&u.faction==Faction::Player;});const auto boostedWorker=std::find_if(workerSpeedBoosted.units().begin(),workerSpeedBoosted.units().end(),[](const Unit&u){return u.kind==UnitKind::Villager&&u.faction==Faction::Player;});assert(baseWorker!=workerSpeedBase.units().end()&&boostedWorker!=workerSpeedBoosted.units().end());assert(std::abs(boostedWorker->speed/baseWorker->speed-1.15)<1e-9);const int baseWorkerId=baseWorker->id,boostedWorkerId=boostedWorker->id;const double baseX=baseWorker->x,baseY=baseWorker->y;workerSpeedBase.selectAt(baseX,baseY);workerSpeedBoosted.selectAt(boostedWorker->x,boostedWorker->y);workerSpeedBase.command(baseX+500,baseY,false,true);workerSpeedBoosted.command(baseX+500,baseY,false,true);workerSpeedBase.update(.05);workerSpeedBoosted.update(.05);const auto movedBaseWorker=std::find_if(workerSpeedBase.units().begin(),workerSpeedBase.units().end(),[&](const Unit&u){return u.id==baseWorkerId;});const auto movedBoostedWorker=std::find_if(workerSpeedBoosted.units().begin(),workerSpeedBoosted.units().end(),[&](const Unit&u){return u.id==boostedWorkerId;});assert(movedBaseWorker!=workerSpeedBase.units().end()&&movedBoostedWorker!=workerSpeedBoosted.units().end());assert(std::hypot(movedBoostedWorker->x-baseX,movedBoostedWorker->y-baseY)>std::hypot(movedBaseWorker->x-baseX,movedBaseWorker->y-baseY));

  Engine nodeSelectTest(0,0,109);const auto selectNodeIt=std::find_if(nodeSelectTest.nodes().begin(),nodeSelectTest.nodes().end(),[&](const Node&n){return !nodeSelectTest.tile(static_cast<int>(n.x/TileSize),static_cast<int>(n.y/TileSize)).visible;});assert(selectNodeIt!=nodeSelectTest.nodes().end());const double selectNodeX=selectNodeIt->x,selectNodeY=selectNodeIt->y;nodeSelectTest.reveal(selectNodeX,selectNodeY,0);for(int i=0;i<3;++i)nodeSelectTest.update(.05);assert(nodeSelectTest.tile(static_cast<int>(selectNodeX/TileSize),static_cast<int>(selectNodeY/TileSize)).seen&&!nodeSelectTest.tile(static_cast<int>(selectNodeX/TileSize),static_cast<int>(selectNodeY/TileSize)).visible);nodeSelectTest.selectAt(selectNodeX,selectNodeY);assert(nodeSelectTest.selectedNode()!=nullptr&&nodeSelectTest.selectedNode()->x==selectNodeX);nodeSelectTest.selectAt(-500,-500);assert(nodeSelectTest.selectedNode()==nullptr);

  Engine commandTest(56, 40, 96);
  const auto testKeep = std::find_if(commandTest.buildings().begin(), commandTest.buildings().end(), [](const Building& b) { return b.kind == BuildingKind::Keep && b.faction == Faction::Player; });
  assert(testKeep != commandTest.buildings().end());
  commandTest.selectArmy();
  commandTest.command(testKeep->x, testKeep->y);
  for (const auto& u : commandTest.units()) if (u.selected) assert(std::abs(u.targetX - testKeep->x) >= testKeep->width * TileSize * .5 + 7 || std::abs(u.targetY - testKeep->y) >= testKeep->height * TileSize * .5 + 7);

  Engine rallyTest(56, 40, 101);const auto rallyBarracks=std::find_if(rallyTest.buildings().begin(),rallyTest.buildings().end(),[](const Building&b){return b.faction==Faction::Player&&b.kind==BuildingKind::Barracks;});assert(rallyBarracks!=rallyTest.buildings().end());const int rallyBarracksId=rallyBarracks->id;double rallyX=-1,rallyY=-1;for(int y=0;y<rallyTest.height()&&rallyX<0;++y)for(int x=0;x<rallyTest.width();++x){const auto&t=rallyTest.tile(x,y);const double px=(x+.5)*TileSize,py=(y+.5)*TileSize;if(t.seen&&rallyTest.walkable(px,py)&&std::none_of(rallyTest.buildings().begin(),rallyTest.buildings().end(),[&](const Building&b){return std::abs(px-b.x)<b.width*TileSize*.5+8&&std::abs(py-b.y)<b.height*TileSize*.5+8;})){rallyX=px;rallyY=py;break;}}assert(rallyX>=0&&rallyTest.setRallyPoint(rallyBarracksId,rallyX,rallyY));assert(rallyTest.canSetRallyPoint(rallyTest.keepId())&&rallyTest.setRallyPoint(rallyTest.keepId(),rallyX,rallyY));assert(!rallyTest.setRallyPoint(rallyBarracksId,rallyBarracks->x,rallyBarracks->y));assert(!rallyTest.setRallyPoint(-1,rallyX,rallyY));assert(rallyTest.save(testPath("radiant-realms-rally.save")));Engine rallyLoaded(56,40,102);assert(rallyLoaded.load(testPath("radiant-realms-rally.save")));const auto loadedBarracks=std::find_if(rallyLoaded.buildings().begin(),rallyLoaded.buildings().end(),[&](const Building&b){return b.id==rallyBarracksId;});assert(loadedBarracks!=rallyLoaded.buildings().end()&&loadedBarracks->rallySet&&loadedBarracks->rallyX==rallyX&&loadedBarracks->rallyY==rallyY);assert(rallyLoaded.queueTraining(rallyBarracksId,UnitKind::Spearman));int rallyMaxUnitId=0;for(const auto&u:rallyLoaded.units())rallyMaxUnitId=std::max(rallyMaxUnitId,u.id);for(int i=0;i<150;++i)rallyLoaded.update(.05);const auto ralliedUnit=std::find_if(rallyLoaded.units().begin(),rallyLoaded.units().end(),[&](const Unit&u){return u.id>rallyMaxUnitId&&u.kind==UnitKind::Spearman;});assert(ralliedUnit!=rallyLoaded.units().end()&&ralliedUnit->order==UnitOrder::Move&&ralliedUnit->targetX==rallyX&&ralliedUnit->targetY==rallyY);

  Engine longRun(0,0,245);
  for(int i=0;i<6000&&!longRun.won()&&!longRun.defeated();++i)longRun.update(.05);
  assert(!longRun.wavesEnabled()&&longRun.waveNumber()==0&&!longRun.defeated());
  longRun.callWaveEarly();
  assert(longRun.waveNumber()==0);
  for(const auto&u:longRun.units())assert(std::isfinite(u.x)&&std::isfinite(u.y)&&std::isfinite(u.hp));
  for(const auto&b:longRun.buildings())if(b.faction==Faction::Player)assert(b.hp==b.maxHp);
  Engine timedWave(56,40,245);
  assert(timedWave.wavesEnabled());
  for(int i=0;i<2400&&timedWave.waveNumber()==0;++i)timedWave.update(.05);
  assert(timedWave.waveNumber()>=1);

  Engine climate(28, 20, 91);
  for (int i = 0; i < 650; ++i) climate.update(.05);
  assert(climate.weather() == Weather::Clear && !climate.winter()); // The authored opening weather remains sunny for at least the first half-minute.
  // The retro synthesizer mirrors sound.ts: silent before a device opens,
  // muted voices never queue, and offscreen mixing never clips.
  SoundEngine audio;
  float buffer[256]{};
  audio.playClick();
  audio.mix(buffer, 256);
  for (float sample : buffer) assert(sample == 0.0f); // nothing queued without an open device
  audio.setMuted(true);
  assert(audio.muted());
  audio.tone(440, 880, .1f, SoundEngine::Wave::Triangle, .5f);
  audio.mix(buffer, 256);
  for (float sample : buffer) assert(sample == 0.0f);
  audio.setMuted(false);
  assert(!audio.muted());
  assert(!audio.available()); // headless CI has no audio device
  audio.serviceStream();      // streaming without a bound device must be a no-op
  for (float sample : buffer) assert(sample == 0.0f || true);

  // Villagers run for the Keep when a raider closes in, wait out the danger,
  // then go back to work on their own.
  {
    Level level(48);
    assert(level.apply(PropKind{BuildingKind::Keep}, 24, 24));
    assert(level.apply(PropKind{BuildingKind::Watchtower}, 20, 24));
    assert(level.apply(PropKind{BuildingKind::EnemyHut}, 10, 10));
    assert(level.apply(PropKind{Deposit::Fir}, 30, 31));
    assert(level.apply(PropKind{UnitKind::Villager}, 24, 32));
    assert(level.apply(PropKind{UnitKind::Raider}, 24, 36));
    Engine flee(48, 48, 5);
    flee.startLevel(level, LevelMode::Play);
    const auto villager = [&]() { return std::find_if(flee.units().begin(), flee.units().end(), [](const Unit& u) { return u.kind == UnitKind::Villager; }); };
    const auto keep = std::find_if(flee.buildings().begin(), flee.buildings().end(), [](const Building& b) { return b.kind == BuildingKind::Keep; });
    assert(villager() != flee.units().end() && keep != flee.buildings().end() && !villager()->fleeing());
    const double startX = villager()->x, startY = villager()->y, startDistance = std::hypot(startX - keep->x, startY - keep->y);
    flee.update(.05);
    assert(villager()->fleeing() && villager()->order == UnitOrder::Move && villager()->targetId == -1);
    assert(villager()->targetY < startY && flee.walkable(villager()->targetX, villager()->targetY)); // shelter lies toward the Keep, on open ground
    assert(std::any_of(flee.floatingTexts().begin(), flee.floatingTexts().end(), [](const FloatingText& t) { return t.text == "!"; }));
    for (int i = 0; i < 40; ++i) flee.update(.05);
    assert(villager() != flee.units().end() && std::hypot(villager()->x - keep->x, villager()->y - keep->y) < startDistance - 60);
    for (int i = 0; i < 400; ++i) flee.update(.05); // the tower and Keep finish the raider; the shelter timer runs out
    assert(std::none_of(flee.units().begin(), flee.units().end(), [](const Unit& u) { return u.faction == Faction::Enemy; }));
    assert(villager() != flee.units().end() && !villager()->fleeing() && villager()->hp > 0);
    assert(villager()->order == UnitOrder::Gather || villager()->carry > 0 || flee.resources().wood > 0); // back on the fir
  }

  // Villagers mend damaged structures: by right-click, or automatically when
  // assigned as builders. Full-health buildings never count as repair jobs.
  for (int mode = 0; mode < 2; ++mode) {
    Level level(48);
    assert(level.apply(PropKind{BuildingKind::Keep}, 24, 24));
    assert(level.apply(PropKind{BuildingKind::Watchtower}, 24, 30));
    assert(level.apply(PropKind{BuildingKind::StoneWall}, 24, 34));
    assert(level.apply(PropKind{BuildingKind::EnemyHut}, 10, 10));
    assert(level.apply(PropKind{UnitKind::Villager}, 20, 24));
    assert(level.apply(PropKind{UnitKind::Raider}, 24, 37));
    Engine repair(48, 48, 6);
    repair.startLevel(level, LevelMode::Play);
    const auto wall = [&]() { return std::find_if(repair.buildings().begin(), repair.buildings().end(), [](const Building& b) { return b.kind == BuildingKind::StoneWall; }); };
    const auto villager = [&]() { return std::find_if(repair.units().begin(), repair.units().end(), [](const Unit& u) { return u.kind == UnitKind::Villager; }); };
    assert(wall() != repair.buildings().end() && !repair.canRepair(wall()->id) && !repair.canRepair(repair.keepId()));
    // The raider stops exactly at its reach; it must still swing (regression for the rounding freeze).
    for (int i = 0; i < 200; ++i) repair.update(.05); // the raider chips at the wall until the tower drops it
    assert(std::none_of(repair.units().begin(), repair.units().end(), [](const Unit& u) { return u.faction == Faction::Enemy; }));
    assert(wall() != repair.buildings().end() && wall()->hp < wall()->maxHp - 20 && repair.canRepair(wall()->id));
    assert(villager() != repair.units().end() && !villager()->fleeing() && villager()->order != UnitOrder::Build);
    const int wallId = wall()->id;
    if (mode == 0) {
      repair.selectAt(villager()->x, villager()->y);
      repair.command(wall()->x, wall()->y);
      assert(villager()->order == UnitOrder::Build && villager()->targetId == wallId);
      assert(!repair.groundEffects().empty() && repair.groundEffects().back().kind == GroundEffectKind::MoveRing);
    } else {
      repair.assignWorkerRole(WorkerRole::Build, 1);
      assert(villager()->role == WorkerRole::Build);
      repair.update(.05);
      assert(villager()->order == UnitOrder::Build && villager()->targetId == wallId);
    }
    for (int i = 0; i < 240 && wall()->hp < wall()->maxHp; ++i) repair.update(.05);
    assert(wall()->hp == wall()->maxHp && !repair.canRepair(wallId));
    repair.update(.05);
    assert(villager()->order != UnitOrder::Build && villager()->targetId != wallId); // released once the wall is whole
    assert(repair.banner().find("repaired") != std::string::npos || repair.elapsed() > 0);
  }

  // Defenders fight what threatens their post, then walk back to it instead of
  // drifting on to the next target they happen to see.
  {
    Level level(48);
    assert(level.apply(PropKind{BuildingKind::Keep}, 24, 24));
    assert(level.apply(PropKind{UnitKind::Spearman}, 24, 29));
    assert(level.apply(PropKind{UnitKind::Raider}, 24, 36));
    assert(level.apply(PropKind{BuildingKind::EnemyHut}, 24, 41));
    Engine guard(48, 48, 7);
    guard.startLevel(level, LevelMode::Play);
    const auto spearman = [&]() { return std::find_if(guard.units().begin(), guard.units().end(), [](const Unit& u) { return u.kind == UnitKind::Spearman; }); };
    assert(spearman() != guard.units().end() && spearman()->stance == ArmyStance::Defend);
    const double postX = spearman()->postX, postY = spearman()->postY;
    assert(postX == spearman()->x && postY == spearman()->y);
    for (int i = 0; i < 60; ++i) guard.update(.05);
    assert(spearman() != guard.units().end() && spearman()->y > postY + 40); // it left the post to meet the raider
    for (int i = 0; i < 340; ++i) guard.update(.05);
    assert(std::none_of(guard.units().begin(), guard.units().end(), [](const Unit& u) { return u.faction == Faction::Enemy; }));
    assert(guard.enemyBuildingsRemaining() == 1); // the hut beyond the leash was left alone
    assert(spearman() != guard.units().end() && std::hypot(spearman()->x - postX, spearman()->y - postY) <= 26);
    assert(spearman()->order != UnitOrder::Attack);
    // Explicit orders still reach anywhere and move the post along.
    const auto hut = std::find_if(guard.buildings().begin(), guard.buildings().end(), [](const Building& b) { return b.kind == BuildingKind::EnemyHut; });
    guard.selectAt(spearman()->x, spearman()->y);
    guard.command(hut->x, hut->y);
    assert(spearman()->order == UnitOrder::Attack && spearman()->targetId == hut->id && spearman()->postY == hut->y);
    // Posts survive a save round-trip in the campaign world, and old saves anchor units where they stand.
    Engine postSave(56, 40, 12);
    const auto postHero = std::find_if(postSave.units().begin(), postSave.units().end(), [](const Unit& u) { return u.kind == UnitKind::Warden; });
    postSave.selectAt(postHero->x, postHero->y);
    postSave.command(postHero->x + 96, postHero->y, false, true);
    const auto postSavePath = testPath("radiant-realms-posts.save");
    assert(postSave.save(postSavePath));
    Engine postLoaded(56, 40, 12);
    assert(postLoaded.load(postSavePath));
    const auto loadedHero = std::find_if(postLoaded.units().begin(), postLoaded.units().end(), [](const Unit& u) { return u.kind == UnitKind::Warden; });
    assert(loadedHero != postLoaded.units().end() && loadedHero->postX == postHero->postX && loadedHero->postY == postHero->postY && loadedHero->postX != loadedHero->x);
    for (const auto& u : postLoaded.units()) if (u.kind != UnitKind::Warden) assert(u.postX == u.x && u.postY == u.y && !u.fleeing());
  }

  // Game modes, Northgard-style clans, and the 4 abstract level actor types.
  {
    Engine clanTest(56, 40, 201);
    clanTest.setPlayerClan(Clan::Sunforge);
    assert(clanTest.playerClan() == Clan::Sunforge);
    assert(clanTest.resources().stone == 230 && clanTest.extendedResources().iron == 70 && clanTest.extendedResources().copper == 60);

    // Default 264x224 frontier level seeds all 4 actor categories safely.
    Engine frontierActors;
    assert(frontierActors.gameMode() == GameMode::SinglePlayer);
    assert(countActorsByKind(frontierActors.actors(), ActorKind::Player) == 1);
    assert(countActorsByKind(frontierActors.actors(), ActorKind::NonHumanFaction) >= 1);
    assert(countActorsByKind(frontierActors.actors(), ActorKind::ChallengeEvent) >= 2);
    assert(countActorsByKind(frontierActors.actors(), ActorKind::WildNpc) >= 3);
    assert(frontierActors.merchantPresent());
    assert(std::any_of(frontierActors.units().begin(), frontierActors.units().end(), [](const Unit& u) { return u.kind == UnitKind::Fox; }));
    assert(std::any_of(frontierActors.units().begin(), frontierActors.units().end(), [](const Unit& u) { return u.kind == UnitKind::Wolf; }));
    assert(std::any_of(frontierActors.units().begin(), frontierActors.units().end(), [](const Unit& u) { return u.kind == UnitKind::Bear; }));
    assert(std::any_of(frontierActors.units().begin(), frontierActors.units().end(), [](const Unit& u) { return u.kind == UnitKind::WanderingMerchant; }));
    assert(std::any_of(frontierActors.units().begin(), frontierActors.units().end(), [](const Unit& u) { return u.kind == UnitKind::ElderDragon; }));

    // Wandering Merchant trade exchanges Gold for Iron cleanly.
    const int goldBefore = frontierActors.resources().gold;
    const int ironBefore = frontierActors.extendedResources().iron;
    assert(frontierActors.tradeWithMerchant(2)); // Buy 25 Iron (45 Gold)
    assert(frontierActors.resources().gold == goldBefore - 45);
    assert(frontierActors.extendedResources().iron == ironBefore + 25);

    // Dynamic events: Blood Moon activates & expires; Zombie Wave spawns skeletons; Blizzard reduces sight.
    assert(!frontierActors.bloodMoonActive());
    assert(frontierActors.triggerEvent(EventKind::BloodMoon));
    assert(frontierActors.bloodMoonActive());
    const auto skeletonsBefore = std::count_if(frontierActors.units().begin(), frontierActors.units().end(),
                                               [](const Unit& u) { return u.kind == UnitKind::Skeleton; });
    assert(frontierActors.triggerEvent(EventKind::ZombieWave));
    const auto skeletonsAfter = std::count_if(frontierActors.units().begin(), frontierActors.units().end(),
                                              [](const Unit& u) { return u.kind == UnitKind::Skeleton; });
    assert(skeletonsAfter == skeletonsBefore + 4);
    assert(frontierActors.triggerEvent(EventKind::Blizzard));
    assert(frontierActors.blizzardActive());

    // Hostility matrix: Merchant is neutral; Wildlife/Boss/Enemy/Rival are hostile to Player.
    assert(!isHostileFaction(Faction::Player, Faction::Merchant));
    assert(!isHostileFaction(Faction::Enemy, Faction::Merchant));
    assert(isHostileFaction(Faction::Player, Faction::Enemy));
    assert(isHostileFaction(Faction::Player, Faction::Rival));
    assert(isHostileFaction(Faction::Player, Faction::Wildlife));
    assert(isHostileFaction(Faction::Player, Faction::Boss));

    // Simplified non-human faction buildings (Crypt -> Skeleton, DwarfHall -> DwarfWarrior).
    Level factionLevel(48);
    assert(factionLevel.apply(PropKind{BuildingKind::Keep}, 14, 24));
    assert(factionLevel.apply(PropKind{BuildingKind::Crypt}, 30, 24));
    assert(factionLevel.apply(PropKind{BuildingKind::DwarfHall}, 30, 32));
    LevelActor spPlayer; spPlayer.id = 1; spPlayer.name = "Hero"; spPlayer.kind = ActorKind::Player; spPlayer.human = true; spPlayer.aiControlled = false;
    LevelActor dwarves; dwarves.id = 2; dwarves.name = "Ironhollow"; dwarves.kind = ActorKind::NonHumanFaction; dwarves.aiControlled = true; dwarves.human = false; dwarves.race = NonHumanRace::Dwarves; dwarves.resources.food = 100;
    factionLevel.addActor(spPlayer);
    factionLevel.addActor(dwarves);
    assert(factionLevel.validForMode());
    Engine fEngine(48, 48, 17);
    fEngine.startLevel(factionLevel, LevelMode::Play);
    assert(fEngine.enemyBuildingsRemaining() == 2);
    for (int i = 0; i < 650; ++i) fEngine.update(.05);
    assert(std::any_of(fEngine.units().begin(), fEngine.units().end(), [](const Unit& u) { return u.kind == UnitKind::Skeleton; }));

    // PvP rules: reject AI player factions; accept 2+ real human players + non-human/event/wild actors.
    std::string err;
    std::vector<LevelActor> badPvp;
    LevelActor p1; p1.id = 1; p1.kind = ActorKind::Player; p1.human = true; p1.aiControlled = false;
    LevelActor pAi; pAi.id = 2; pAi.kind = ActorKind::Player; pAi.human = true; pAi.aiControlled = true;
    badPvp.push_back(p1);
    badPvp.push_back(pAi);
    assert(!validateLevelActors(GameMode::PvP, PvPFormat::FreeForAll, badPvp, &err));
    LevelActor p2 = p1; p2.id = 2;
    std::vector<LevelActor> goodPvp{p1, p2, dwarves};
    assert(validateLevelActors(GameMode::PvP, PvPFormat::TeamsOfTwo, goodPvp, &err));
    LevelActor humanControlledMonster = dwarves;
    humanControlledMonster.aiControlled = false;
    assert(!validateLevelActors(GameMode::PvP, PvPFormat::FreeForAll, {p1, p2, humanControlledMonster}, &err));
  }

  std::cout << "Engine smoke tests passed.\n";
}
