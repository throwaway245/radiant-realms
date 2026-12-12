#include "radiant/level.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <filesystem>
#include <fstream>

namespace radiant {

namespace {
constexpr int MinDiameter = 16, MaxDiameter = 256;
constexpr std::size_t MaxUndo = 64, MaxProps = 20000, MaxEntities = 4000;

bool isFace(Terrain t) { return t == Terrain::Cliff || t == Terrain::Ramp; }
bool isPlainLand(Terrain t) {
  switch (t) {
    case Terrain::Grass: case Terrain::Meadow: case Terrain::Dirt: case Terrain::Sand: case Terrain::Cobble: return true;
    default: return false;
  }
}
// Mirrors Engine::canPlace: buildings need open land or a hilltop, never corrupted soil.
bool isBuildable(Terrain t) { return isPlainLand(t) || t == Terrain::Hill; }
// Ground the terrain brush may lay down; hills and their faces are built by raiseHill().
bool isPaintable(Terrain t) { return t != Terrain::Hill && !isFace(t) && t != Terrain::Void; }
bool standsOnLand(Terrain t) { return isBuildable(t) || t == Terrain::Corrupted; }

char terrainCode(Terrain t) {
  switch (t) {
    case Terrain::Grass: return 'g'; case Terrain::Meadow: return 'm'; case Terrain::Dirt: return 'd'; case Terrain::Cobble: return 'c';
    case Terrain::Water: return 'w'; case Terrain::Hill: return 'h'; case Terrain::Cliff: return 'x'; case Terrain::Ramp: return 'r';
    case Terrain::Sand: return 's'; case Terrain::Corrupted: return 't'; default: return '.';
  }
}
Terrain terrainFromCode(char code) {
  switch (code) {
    case 'g': return Terrain::Grass; case 'm': return Terrain::Meadow; case 'd': return Terrain::Dirt; case 'c': return Terrain::Cobble;
    case 'w': return Terrain::Water; case 'h': return Terrain::Hill; case 'x': return Terrain::Cliff; case 'r': return Terrain::Ramp;
    case 's': return Terrain::Sand; case 't': return Terrain::Corrupted; default: return Terrain::Void;
  }
}
std::string strip(std::string s) {
  while (!s.empty() && (s.back() == '\r' || s.back() == '\n' || s.back() == ' ')) s.pop_back();
  return s;
}
int tileOf(double world) { return static_cast<int>(std::floor(world / TileSize)); }
}  // namespace

// ---------------------------------------------------------------------------
// Level
// ---------------------------------------------------------------------------
void footprint(BuildingKind kind, int& width, int& height) {
  switch (kind) {
    case BuildingKind::Keep: case BuildingKind::Stronghold: width = 3; height = 3; break;
    case BuildingKind::Barracks: case BuildingKind::ArcheryRange: case BuildingKind::SunSanctum: width = 3; height = 2; break;
    case BuildingKind::StoneWall: width = 1; height = 1; break;
    default: width = 2; height = 2; break;
  }
}
Faction naturalFaction(BuildingKind kind) {
  return kind == BuildingKind::Stronghold || kind == BuildingKind::EnemyHut || kind == BuildingKind::EnemyTower ? Faction::Enemy : Faction::Player;
}
Faction naturalFaction(UnitKind kind) {
  switch (kind) {
    case UnitKind::Raider: case UnitKind::OrcBrute: case UnitKind::ShadowArcher: case UnitKind::DreadWarlord: return Faction::Enemy;
    default: return Faction::Player;
  }
}
const char* name(PropKind kind) {
  switch (kind) {
    case PropKind::Fir: return "Fir Tree"; case PropKind::Oak: return "Oak Tree"; case PropKind::Sapling: return "Sapling";
    case PropKind::Mushroom: return "Mushroom"; case PropKind::Berry: return "Berry Bush"; case PropKind::Stone: return "Stone Outcrop";
    case PropKind::Gold: return "Gold Vein"; case PropKind::Flowers: return "Wildflowers"; case PropKind::Crate: return "Crate";
    case PropKind::Jar: return "Jar"; case PropKind::Wagon: return "Wagon"; case PropKind::Fence: return "Fence";
    case PropKind::Lamp: return "Lamp Post"; case PropKind::Hay: return "Hay Bale"; case PropKind::Boulder: return "Boulder";
  }
  return "Prop";
}
bool isResource(PropKind kind) {
  switch (kind) {
    case PropKind::Fir: case PropKind::Oak: case PropKind::Berry: case PropKind::Stone: case PropKind::Gold: return true;
    default: return false;
  }
}
std::string levelSlug(const std::string& name) {
  std::string slug;
  for (unsigned char c : name) {
    if (std::isalnum(c)) slug.push_back(static_cast<char>(std::tolower(c)));
    else if (!slug.empty() && slug.back() != '-') slug.push_back('-');
  }
  while (!slug.empty() && slug.back() == '-') slug.pop_back();
  return slug.empty() ? "level" : slug;
}

void Level::reset(int newDiameter) {
  diameter = std::clamp(newDiameter, MinDiameter, MaxDiameter);
  name = "Untitled Realm";
  start = {240, 150, 220, 110};
  terrain.assign(static_cast<std::size_t>(diameter) * diameter, Terrain::Void);
  for (int y = 0; y < diameter; ++y) for (int x = 0; x < diameter; ++x)
    if (inside(x, y)) terrain[static_cast<std::size_t>(y) * diameter + x] = (x * 31 + y * 17) % 29 == 0 ? Terrain::Meadow : Terrain::Grass;
  props.clear(); buildings.clear(); troops.clear();
}
Level Level::fromEngine(const Engine& engine) {
  Level level;
  const int w = engine.width(), h = engine.height();
  level.diameter = std::clamp(std::max(w, h), MinDiameter, MaxDiameter);
  level.name = "Arc Lands";
  level.terrain.assign(static_cast<std::size_t>(level.diameter) * level.diameter, Terrain::Void);
  const int ox = (level.diameter - w) / 2, oy = (level.diameter - h) / 2;
  for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) {
    if (!level.inside(x + ox, y + oy)) continue;
    Terrain t = engine.tile(x, y).terrain;
    // The generated realms are framed by a sheer border that is not a hill;
    // inside a circle it would read as invisible walls, so it becomes meadow.
    if (isFace(t)) {
      bool crowned = false;
      for (int k = 1; k <= 4 && !crowned; ++k) crowned = engine.tile(x, y - k).terrain == Terrain::Hill;
      if (!crowned) t = Terrain::Grass;
    }
    level.terrain[static_cast<std::size_t>(y + oy) * level.diameter + (x + ox)] = t;
  }
  for (const auto& n : engine.nodes()) {
    if (n.amount <= 0) continue;
    PropKind kind = n.kind == NodeKind::Berry ? PropKind::Berry : n.kind == NodeKind::Stone ? PropKind::Stone : n.kind == NodeKind::Gold ? PropKind::Gold : n.oak ? PropKind::Oak : PropKind::Fir;
    level.props.push_back({kind, n.x + ox * TileSize, n.y + oy * TileSize});
  }
  for (const auto& b : engine.buildings())
    if (level.inside(tileOf(b.x) + ox, tileOf(b.y) + oy)) level.buildings.push_back({b.kind, b.faction, b.x + ox * TileSize, b.y + oy * TileSize});
  for (const auto& u : engine.units())
    if (level.inside(tileOf(u.x) + ox, tileOf(u.y) + oy)) level.troops.push_back({u.kind, u.faction, u.x + ox * TileSize, u.y + oy * TileSize});
  return level;
}
bool Level::inside(int tx, int ty) const {
  const double half = diameter * .5;
  return std::hypot(tx + .5 - half, ty + .5 - half) <= half;
}
Terrain Level::terrainAt(int tx, int ty) const {
  if (tx < 0 || ty < 0 || tx >= diameter || ty >= diameter || terrain.size() != static_cast<std::size_t>(diameter) * diameter) return Terrain::Void;
  return terrain[static_cast<std::size_t>(ty) * diameter + tx];
}
void Level::setTerrain(int tx, int ty, Terrain t) {
  if (tx < 0 || ty < 0 || tx >= diameter || ty >= diameter) return;
  terrain[static_cast<std::size_t>(ty) * diameter + tx] = t;
}

// ---------------------------------------------------------------------------
// LevelEditor
// ---------------------------------------------------------------------------
LevelEditor::LevelEditor(Level level) : level_(std::move(level)) {}
void LevelEditor::load(Level level) { level_ = std::move(level); undo_.clear(); redo_.clear(); dirty_ = false; strokeSaved_ = false; }
void LevelEditor::setName(const std::string& name) { level_.name = name.empty() ? "Untitled Realm" : name; dirty_ = true; }

void LevelEditor::checkpoint() {
  if (stroke_ && strokeSaved_) return;
  undo_.push_back(level_);
  if (undo_.size() > MaxUndo) undo_.erase(undo_.begin());
  redo_.clear();
  if (stroke_) strokeSaved_ = true;
  dirty_ = true;
}
bool LevelEditor::undo() {
  if (undo_.empty()) return false;
  redo_.push_back(level_); level_ = std::move(undo_.back()); undo_.pop_back();
  if (stroke_) strokeSaved_ = true;
  dirty_ = true;
  return true;
}
bool LevelEditor::redo() {
  if (redo_.empty()) return false;
  undo_.push_back(level_); level_ = std::move(redo_.back()); redo_.pop_back();
  if (stroke_) strokeSaved_ = true;
  dirty_ = true;
  return true;
}
bool LevelEditor::beginOperation() {
  if (stroke_) return false;
  stroke_ = true; strokeSaved_ = false;
  return true;
}
void LevelEditor::endOperation(bool outer) {
  if (!outer) return;
  stroke_ = false; strokeSaved_ = false;
}
bool LevelEditor::hasKeep() const {
  return std::any_of(level_.buildings.begin(), level_.buildings.end(), [](const Level::Structure& b) { return b.kind == BuildingKind::Keep && b.faction == Faction::Player; });
}
bool LevelEditor::coveredByBuilding(int tx, int ty) const {
  const double x = (tx + .5) * TileSize, y = (ty + .5) * TileSize;
  for (const auto& b : level_.buildings) {
    int w, h; footprint(b.kind, w, h);
    if (std::abs(x - b.x) < w * TileSize * .5 && std::abs(y - b.y) < h * TileSize * .5) return true;
  }
  return false;
}
// Props and troops standing on a tile vanish with the ground under them.
void LevelEditor::removeAt(int tx, int ty) {
  const auto onTile = [&](double x, double y) { return tileOf(x) == tx && tileOf(y) == ty; };
  level_.props.erase(std::remove_if(level_.props.begin(), level_.props.end(), [&](const Level::Prop& p) { return onTile(p.x, p.y); }), level_.props.end());
  level_.troops.erase(std::remove_if(level_.troops.begin(), level_.troops.end(), [&](const Level::Troop& t) { return onTile(t.x, t.y); }), level_.troops.end());
}
void LevelEditor::removeFace(int tx, int ty) {
  // Only the face directly below a hilltop belongs to it.
  if (!isFace(level_.terrainAt(tx, ty + 1))) return;
  for (int k = 1; k <= 4; ++k) if (isFace(level_.terrainAt(tx, ty + k))) level_.setTerrain(tx, ty + k, Terrain::Grass);
}

bool LevelEditor::paintTerrain(int tx, int ty, Terrain t) {
  const bool outer = beginOperation();
  bool changed = false;
  for (int y = ty - brush_ + 1; y <= ty + brush_ - 1; ++y) for (int x = tx - brush_ + 1; x <= tx + brush_ - 1; ++x) {
    if (!level_.inside(x, y) || coveredByBuilding(x, y)) continue;
    const Terrain current = level_.terrainAt(x, y);
    if (isFace(current)) continue;
    if (t == Terrain::Void) {
      if (current == Terrain::Void) continue;
      checkpoint(); removeAt(x, y); removeFace(x, y); level_.setTerrain(x, y, Terrain::Void); changed = true;
      continue;
    }
    if (!isPaintable(t) || current == t) continue;
    checkpoint();
    if (current == Terrain::Hill) removeFace(x, y);
    level_.setTerrain(x, y, t);
    changed = true;
  }
  endOperation(outer);
  return changed;
}

bool LevelEditor::raiseHill(int tx, int ty) {
  std::vector<std::pair<int, int>> crown;
  std::vector<Terrain> was;
  for (int y = ty - brush_ + 1; y <= ty + brush_ - 1; ++y) for (int x = tx - brush_ + 1; x <= tx + brush_ - 1; ++x) {
    if (!level_.inside(x, y) || coveredByBuilding(x, y) || !isPlainLand(level_.terrainAt(x, y))) continue;
    crown.emplace_back(x, y); was.push_back(level_.terrainAt(x, y));
  }
  if (crown.empty()) return false;
  checkpoint();
  for (std::size_t i = 0; i < crown.size(); ++i) level_.setTerrain(crown[i].first, crown[i].second, Terrain::Hill);
  // Every plateau edge that faces south needs the engine's four rock rows below
  // it; where they do not fit the hilltop stays on the plain instead.
  bool ramp = false;
  for (std::size_t i = 0; i < crown.size(); ++i) {
    const int x = crown[i].first, y = crown[i].second;
    if (level_.terrainAt(x, y + 1) == Terrain::Hill) continue;
    bool room = true;
    for (int k = 1; k <= 4 && room; ++k) {
      const Terrain q = level_.terrainAt(x, y + k);
      room = (isPlainLand(q) || isFace(q)) && !coveredByBuilding(x, y + k);
    }
    if (!room) { level_.setTerrain(x, y, was[i]); continue; }
    for (int k = 1; k <= 4; ++k) {
      const Terrain q = level_.terrainAt(x, y + k);
      if (q == Terrain::Ramp) { ramp = true; continue; }
      const bool stair = x == tx;
      level_.setTerrain(x, y + k, stair ? Terrain::Ramp : Terrain::Cliff);
      removeAt(x, y + k);
      ramp = ramp || stair;
    }
  }
  return true;
}

bool LevelEditor::toggleRamp(int tx, int ty) {
  const Terrain t = level_.terrainAt(tx, ty);
  if (!isFace(t)) return false;
  int top = ty;
  while (top > 0 && isFace(level_.terrainAt(tx, top - 1))) --top;
  const Terrain target = t == Terrain::Cliff ? Terrain::Ramp : Terrain::Cliff;
  checkpoint();
  for (int k = 0; k < 4; ++k) if (isFace(level_.terrainAt(tx, top + k))) level_.setTerrain(tx, top + k, target);
  return true;
}

bool LevelEditor::lowerTile(int tx, int ty) {
  Terrain t = level_.terrainAt(tx, ty);
  if (isFace(t)) {
    int top = ty;
    while (top > 0 && isFace(level_.terrainAt(tx, top - 1))) --top;
    if (level_.terrainAt(tx, top - 1) == Terrain::Hill) ty = top - 1;
    else {
      // A face without a hilltop above it is an orphan; clear the whole column.
      checkpoint();
      for (int k = 0; k < 4; ++k) if (isFace(level_.terrainAt(tx, top + k))) level_.setTerrain(tx, top + k, Terrain::Grass);
      return true;
    }
    t = level_.terrainAt(tx, ty);
  }
  if (t != Terrain::Hill) return false;
  checkpoint(); level_.setTerrain(tx, ty, Terrain::Grass); removeFace(tx, ty);
  return true;
}
bool LevelEditor::lower(int tx, int ty) {
  const bool outer = beginOperation();
  bool changed = false;
  for (int y = ty - brush_ + 1; y <= ty + brush_ - 1; ++y) for (int x = tx - brush_ + 1; x <= tx + brush_ - 1; ++x) changed = lowerTile(x, y) || changed;
  endOperation(outer);
  return changed;
}

bool LevelEditor::placeProp(PropKind kind, int tx, int ty) {
  if (kind > PropKind::Boulder || !level_.inside(tx, ty) || !standsOnLand(level_.terrainAt(tx, ty)) || coveredByBuilding(tx, ty)) return false;
  for (const auto& p : level_.props) if (tileOf(p.x) == tx && tileOf(p.y) == ty) return false;
  checkpoint();
  level_.props.push_back({kind, (tx + .5) * TileSize, (ty + .5) * TileSize});
  return true;
}

bool LevelEditor::buildingSite(BuildingKind kind, int tx, int ty, double& x, double& y) const {
  int w, h; footprint(kind, w, h);
  const int left = tx - (w - 1) / 2, top = ty - (h - 1) / 2;
  x = (left + w * .5) * TileSize; y = (top + h * .5) * TileSize;
  if (kind == BuildingKind::Keep && hasKeep()) return false;
  bool hill = false, hillSet = false;
  for (int gy = top; gy < top + h; ++gy) for (int gx = left; gx < left + w; ++gx) {
    const Terrain t = level_.terrainAt(gx, gy);
    if (!level_.inside(gx, gy) || !isBuildable(t)) return false;
    if (!hillSet) { hill = t == Terrain::Hill; hillSet = true; } else if (hill != (t == Terrain::Hill)) return false;
  }
  for (const auto& b : level_.buildings) {
    int bw, bh; footprint(b.kind, bw, bh);
    if (std::abs(x - b.x) < (w + bw) * TileSize * .5 && std::abs(y - b.y) < (h + bh) * TileSize * .5) return false;
  }
  for (const auto& p : level_.props) {
    if (!isResource(p.kind)) continue;
    const double dx = std::max({left * TileSize - p.x, 0.0, p.x - (left + w) * TileSize});
    const double dy = std::max({top * TileSize - p.y, 0.0, p.y - (top + h) * TileSize});
    if (std::hypot(dx, dy) < 17) return false;
  }
  return true;
}
bool LevelEditor::placeBuilding(BuildingKind kind, int tx, int ty) {
  double x, y;
  if (kind > BuildingKind::EnemyTower || !buildingSite(kind, tx, ty, x, y)) return false;
  checkpoint(); level_.buildings.push_back({kind, naturalFaction(kind), x, y});
  return true;
}

bool LevelEditor::placeTroop(UnitKind kind, double x, double y) {
  if (kind > UnitKind::DreadWarlord) return false;
  const Terrain t = level_.terrainAt(tileOf(x), tileOf(y));
  if (t == Terrain::Water || t == Terrain::Cliff || t == Terrain::Void) return false;
  for (const auto& b : level_.buildings) {
    int w, h; footprint(b.kind, w, h);
    if (std::abs(x - b.x) < w * TileSize * .5 + 7 && std::abs(y - b.y) < h * TileSize * .5 + 7) return false;
  }
  checkpoint(); level_.troops.push_back({kind, naturalFaction(kind), x, y});
  return true;
}

bool LevelEditor::erase(double x, double y) {
  for (std::size_t i = level_.troops.size(); i-- > 0;)
    if (std::hypot(x - level_.troops[i].x, y - level_.troops[i].y) < 18) { checkpoint(); level_.troops.erase(level_.troops.begin() + static_cast<std::ptrdiff_t>(i)); return true; }
  for (std::size_t i = level_.buildings.size(); i-- > 0;) {
    const auto& b = level_.buildings[i]; int w, h; footprint(b.kind, w, h);
    if (std::abs(x - b.x) < w * TileSize * .5 && std::abs(y - b.y) < h * TileSize * .5) { checkpoint(); level_.buildings.erase(level_.buildings.begin() + static_cast<std::ptrdiff_t>(i)); return true; }
  }
  for (std::size_t i = level_.props.size(); i-- > 0;) {
    const auto& p = level_.props[i];
    if ((tileOf(p.x) == tileOf(x) && tileOf(p.y) == tileOf(y)) || std::hypot(x - p.x, y - p.y) < 16) { checkpoint(); level_.props.erase(level_.props.begin() + static_cast<std::ptrdiff_t>(i)); return true; }
  }
  return lowerTile(tileOf(x), tileOf(y));
}

std::vector<std::string> LevelEditor::problems() const {
  std::vector<std::string> out;
  const bool keep = hasKeep();
  if (!keep) out.push_back("Add a Radiant Keep (BUILDINGS 1) to play.");
  int villagers = 0, hills = 0, ramps = 0, bare = 0, trees = 0, enemy = 0;
  for (const auto& t : level_.troops) villagers += t.kind == UnitKind::Villager && t.faction == Faction::Player;
  for (const auto& b : level_.buildings) enemy += b.faction == Faction::Enemy;
  for (const auto& p : level_.props) trees += isResource(p.kind) && (p.kind == PropKind::Fir || p.kind == PropKind::Oak);
  for (int y = 0; y < level_.diameter; ++y) for (int x = 0; x < level_.diameter; ++x) {
    const Terrain t = level_.terrainAt(x, y);
    if (t == Terrain::Ramp) ++ramps;
    if (t != Terrain::Hill) continue;
    ++hills;
    const Terrain south = level_.terrainAt(x, y + 1);
    if (south != Terrain::Hill && !isFace(south)) ++bare;
  }
  if (keep && villagers == 0) out.push_back("No villagers: nobody gathers resources or builds.");
  if (trees == 0) out.push_back("No trees: wood cannot be gathered.");
  if (hills > 0 && ramps == 0) out.push_back("Hills have no ramp: nobody can climb them.");
  if (bare > 0) out.push_back(std::to_string(bare) + " hill edge tile(s) lack a cliff face.");
  if (enemy == 0) out.push_back("No enemy buildings: the realm is won at once.");
  return out;
}

// ---------------------------------------------------------------------------
// Level files: a readable text format next to the campaign save.
// ---------------------------------------------------------------------------
bool LevelEditor::save(const std::string& path) const {
  std::ofstream out(path, std::ios::trunc);
  if (!out) return false;
  const int d = level_.diameter;
  out << "RADIANT_LEVEL 1\nname " << level_.name << "\ndiameter " << d << "\nstart " << level_.start.wood << ' ' << level_.start.stone << ' ' << level_.start.food << ' ' << level_.start.gold << "\nterrain\n";
  for (int y = 0; y < d; ++y) {
    for (int x = 0; x < d; ++x) out << terrainCode(level_.terrainAt(x, y));
    out << '\n';
  }
  out << "props " << level_.props.size() << '\n';
  for (const auto& p : level_.props) out << static_cast<int>(p.kind) << ' ' << p.x << ' ' << p.y << '\n';
  out << "buildings " << level_.buildings.size() << '\n';
  for (const auto& b : level_.buildings) out << static_cast<int>(b.kind) << ' ' << static_cast<int>(b.faction) << ' ' << b.x << ' ' << b.y << '\n';
  out << "troops " << level_.troops.size() << '\n';
  for (const auto& t : level_.troops) out << static_cast<int>(t.kind) << ' ' << static_cast<int>(t.faction) << ' ' << t.x << ' ' << t.y << '\n';
  return static_cast<bool>(out);
}

bool LevelEditor::load(const std::string& path) {
  std::ifstream in(path);
  std::string magic, line;
  int version = 0;
  if (!(in >> magic >> version) || magic != "RADIANT_LEVEL" || version != 1) return false;
  std::getline(in, line);
  if (!std::getline(in, line) || line.rfind("name ", 0) != 0) return false;
  Level level;
  level.name = strip(line.substr(5));
  if (!(in >> line >> level.diameter) || line != "diameter" || level.diameter < MinDiameter || level.diameter > MaxDiameter) return false;
  if (!(in >> line >> level.start.wood >> level.start.stone >> level.start.food >> level.start.gold) || line != "start") return false;
  if (!(in >> line) || line != "terrain") return false;
  std::getline(in, line);
  const int d = level.diameter;
  level.terrain.assign(static_cast<std::size_t>(d) * d, Terrain::Void);
  for (int y = 0; y < d; ++y) {
    if (!std::getline(in, line)) return false;
    line = strip(line);
    if (static_cast<int>(line.size()) < d) return false;
    for (int x = 0; x < d; ++x) level.terrain[static_cast<std::size_t>(y) * d + x] = terrainFromCode(line[static_cast<std::size_t>(x)]);
  }
  std::size_t count = 0;
  auto readHeader = [&](const char* label, std::size_t limit) { return static_cast<bool>(in >> line >> count) && line == label && count <= limit; };
  if (!readHeader("props", MaxProps)) return false;
  for (std::size_t i = 0; i < count; ++i) {
    int kind = 0; double x = 0, y = 0;
    if (!(in >> kind >> x >> y)) return false;
    kind = std::clamp(kind, 0, static_cast<int>(PropKind::Boulder));
    level.props.push_back({static_cast<PropKind>(kind), x, y});
  }
  if (!readHeader("buildings", MaxEntities)) return false;
  for (std::size_t i = 0; i < count; ++i) {
    int kind = 0, faction = 0; double x = 0, y = 0;
    if (!(in >> kind >> faction >> x >> y)) return false;
    const auto buildingKind = static_cast<BuildingKind>(std::clamp(kind, 0, static_cast<int>(BuildingKind::EnemyTower)));
    const auto owner = static_cast<Faction>(std::clamp(faction, 0, 1));
    level.buildings.push_back({buildingKind, owner, x, y});
  }
  if (!readHeader("troops", MaxEntities)) return false;
  for (std::size_t i = 0; i < count; ++i) {
    int kind = 0, faction = 0; double x = 0, y = 0;
    if (!(in >> kind >> faction >> x >> y)) return false;
    const auto unitKind = static_cast<UnitKind>(std::clamp(kind, 0, static_cast<int>(UnitKind::DreadWarlord)));
    const auto owner = static_cast<Faction>(std::clamp(faction, 0, 1));
    level.troops.push_back({unitKind, owner, x, y});
  }
  load(std::move(level));
  return true;
}

std::vector<std::string> LevelEditor::listLevels(const std::string& directory) {
  std::vector<std::string> names;
  std::error_code error;
  for (std::filesystem::directory_iterator it(directory, error), end; !error && it != end; it.increment(error)) {
    if (!it->is_regular_file(error) || it->path().extension() != ".level") continue;
    names.push_back(it->path().stem().string());
  }
  std::sort(names.begin(), names.end());
  return names;
}

// ---------------------------------------------------------------------------
// Engine: playing an authored level
// ---------------------------------------------------------------------------
bool Engine::loadLevel(const Level& level, bool revealEverything) {
  const int d = level.diameter;
  if (d < 8 || d > MaxDiameter || static_cast<int>(level.terrain.size()) != d * d) return false;
  if (generatedWidth_ == 0) { generatedWidth_ = width_; generatedHeight_ = height_; }
  authored_ = std::make_shared<const Level>(level);
  // Same clean slate as restart(), minus the generated world.
  weatherSeed_ = seed_ ^ 0xa53c9e17u; if (weatherSeed_ == 0) weatherSeed_ = 1;
  resources_ = level.start; nextId_ = 1; keepId_ = -1; selectedBuildingId_ = -1; selectedNodeIndex_ = -1; keepTier_ = 1;
  elapsed_ = 0; seasonTimer_ = 180; weatherTimer_ = 55; raidTimer_ = 105; fogTimer_ = 0; passiveTimer_ = 0; wave_ = 0; kills_ = 0;
  campsRazed_ = 0; trainedSoldiers_ = 0; builtLumberCamp_ = false; heroReviveTimer_ = 0; stance_ = ArmyStance::Defend;
  weather_ = Weather::Clear; speed_ = 1; winter_ = paused_ = defeated_ = won_ = false; techs_.clear(); relics_.clear();
  relicChoices_.clear(); relicChoicePending_ = false; workerRoles_.fill(0); banner_.clear(); bannerTimer_ = 0;
  buildings_.clear(); units_.clear(); nodes_.clear(); props_.clear(); projectiles_.clear(); particles_.clear(); floatingTexts_.clear();
  groundEffects_.clear(); effectSequence_ = 0; navTerrain_.clear(); navTerrainDirty_ = true;
  width_ = height_ = d; defaultWorld_ = false;
  tiles_.assign(static_cast<std::size_t>(d) * d, {});
  for (std::size_t i = 0; i < tiles_.size(); ++i) tiles_[i].terrain = level.terrain[i];
  for (const auto& p : level.props) {
    NodeKind kind = NodeKind::Tree; int amount = 180;
    switch (p.kind) {
      case PropKind::Oak: kind = NodeKind::Tree; break;
      case PropKind::Berry: kind = NodeKind::Berry; break;
      case PropKind::Stone: kind = NodeKind::Stone; amount = 250; break;
      case PropKind::Gold: kind = NodeKind::Gold; amount = 260; break;
      case PropKind::Fir: break;
      default: props_.push_back({p.kind, p.x, p.y}); continue;
    }
    nodes_.push_back({nextId_++, kind, p.x, p.y, amount, p.kind == PropKind::Oak});
  }
  for (const auto& s : level.buildings) {
    addBuilding(s.kind, s.faction, s.x, s.y);
    if (s.kind == BuildingKind::Keep && s.faction == Faction::Player && keepId_ < 0) keepId_ = buildings_.back().id;
  }
  for (const auto& t : level.troops) {
    addUnit(t.kind, t.faction, t.x, t.y);
    const Unit& u = units_.back();
    if (u.kind == UnitKind::Villager && u.faction == Faction::Player) ++workerRoles_[static_cast<std::size_t>(u.role)];
  }
  homeX_ = width_ * TileSize / 2.0; homeY_ = height_ * TileSize / 2.0;
  for (const auto& b : buildings_) if (b.id == keepId_) { homeX_ = b.x; homeY_ = b.y; }
  selectedBuildingId_ = keepId_;
  if (revealEverything) revealAll(); else updateFog();
  return true;
}
void Engine::resetRealm() {
  authored_.reset();
  if (generatedWidth_ > 0) { width_ = generatedWidth_; height_ = generatedHeight_; }
  restart();
}
void Engine::revealAll() {
  for (auto& t : tiles_) { t.seen = true; t.visible = true; }
}

}  // namespace radiant
