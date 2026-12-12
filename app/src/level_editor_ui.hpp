#pragma once
// Level editor front end. The editor is a thin layer over the game's own
// Frontend: the authored realm is installed into the Engine with the fog lifted
// so the regular world renderer draws it, and the HUD reuses the Arc Lands
// chrome, bitmap font and sprite atlas. Nothing here runs a simulation.

#include "radiant/level.hpp"
#include "radiant/user_paths.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <string>
#include <vector>

namespace radiant {

// One palette entry. `value` is the Terrain, PropKind, BuildingKind or UnitKind
// it places, or the hill operation (0 raise, 1 ramp, 2 lower).
struct EditorItem { const char* label; const char* note; int value; };

template <class Ui> struct LevelEditorUi {
  using Tool = LevelEditor::Tool;
  static constexpr int SlotsPerPage = 9, DockHeight = 144, MapW = 196, MapH = 104;

  Ui& ui;
  LevelEditor editor;
  Tool tool{Tool::Terrain};
  int page{0}, selected{0};
  bool grid{true}, naming{false}, entered{false};
  int dialog{0};  // 0 none, 1 new level, 2 open level
  int newDiameter{72};
  bool newTemplate{false};
  std::vector<std::string> openList;
  int openIndex{0};
  std::string status;
  unsigned long statusUntil{0};
  bool dragging{false}, eraseDrag{false}, panning{false};

  explicit LevelEditorUi(Ui& ui) : ui(ui) { editor.load(blankLevel()); }
  static Level blankLevel() { Level level; level.reset(72); return level; }

  // ------------------------------------------------------------------ palette
  static const std::vector<EditorItem>& items(Tool t) {
    static const std::vector<EditorItem> terrain = {
      {"Grass", "open ground", 0}, {"Meadow", "light clearings", 1}, {"Dirt", "roads and plots", 2}, {"Cobble", "paved plaza", 3},
      {"Water", "blocks movement; freezes in winter", 4}, {"Sand", "shores", 8}, {"Corrupted", "Dread soil; nothing is built here", 9}, {"Void", "erase terrain", 10}};
    static const std::vector<EditorItem> hills = {
      {"Raise", "lift a plateau; its cliff face and stair are added", 0}, {"Ramp", "carve or close a walkable stair in a cliff", 1}, {"Lower", "flatten a hill", 2}};
    static const std::vector<EditorItem> nature = {
      {"Fir", "tree; 180 wood", 0}, {"Oak", "tree; 180 wood", 1}, {"Sapling", "decoration", 2}, {"Mushroom", "decoration", 3}, {"Berries", "180 food", 4},
      {"Stone", "250 stone", 5}, {"Gold", "260 gold", 6}, {"Flowers", "decoration", 7}, {"Crate", "decoration", 8}, {"Jar", "decoration", 9},
      {"Wagon", "decoration", 10}, {"Fence", "decoration", 11}, {"Lamp", "decoration", 12}, {"Hay", "decoration", 13}, {"Boulder", "decoration", 14}};
    static const std::vector<EditorItem> buildings = {
      {"Keep", "town centre; required to play", 0}, {"Cottage", "+6 population", 1}, {"Lumber Camp", "wood depot", 2}, {"Quarry", "stone and gold depot", 3},
      {"Windmill", "food depot", 4}, {"Barracks", "trains spearmen and knights", 5}, {"Archery Range", "trains archers", 6}, {"Watchtower", "vision and arrows", 7},
      {"Blacksmith", "gold", 8}, {"Sun Sanctum", "heals and trains mages", 9}, {"Stone Wall", "1x1 barrier", 10}, {"Stronghold", "Dread seat", 11},
      {"War-Hut", "raiders", 12}, {"Dark Tower", "shadow archers", 13}};
    static const std::vector<EditorItem> troops = {
      {"Villager", "gathers and builds", 0}, {"Warden", "hero; Solar Flare", 1}, {"Spearman", "front line", 2}, {"Knight", "heavy melee", 3}, {"Archer", "ranged", 4},
      {"Sunweaver", "ranged healer", 5}, {"Prism Paladin", "elite", 6}, {"Raider", "Dread melee", 7}, {"Orc Brute", "Dread heavy", 8},
      {"Shadow Archer", "Dread ranged", 9}, {"Dread Warlord", "boss", 10}};
    static const std::vector<EditorItem> erase = {{"Erase", "troops, buildings, props or hills", 0}};
    switch (t) {
      case Tool::Terrain: return terrain; case Tool::Hills: return hills; case Tool::Nature: return nature;
      case Tool::Buildings: return buildings; case Tool::Troops: return troops; default: return erase;
    }
  }
  static const char* toolName(int t) {
    static const char* names[] = {"TERRAIN", "HILLS", "NATURE", "BUILDINGS", "TROOPS", "ERASE"};
    return names[std::clamp(t, 0, 5)];
  }
  static int pages(Tool t) { return (static_cast<int>(items(t).size()) + SlotsPerPage - 1) / SlotsPerPage; }

  // ------------------------------------------------------------------ geometry
  static bool in(int x, int y, int rx, int ry, int rw, int rh) { return x >= rx && y >= ry && x < rx + rw && y < ry + rh; }
  // Width of a string in layout units. The bitmap font draws whole canvas
  // pixels per dot, so at small canvas scales glyphs are wider than textWidth() assumes.
  int textW(const std::string& s) const { return static_cast<int>(std::ceil(ui.measureText(s) * ui.tw(1) / std::max(.001, ui.u))); }
  int logicalX(int windowX) const { return static_cast<int>((ui.canvasX(windowX) - ui.uiOffX) / std::max(.001, ui.u)); }
  int logicalY(int windowY) const { return static_cast<int>((ui.canvasY(windowY) - ui.uiOffY) / std::max(.001, ui.u)); }
  int mouseLX() const { return static_cast<int>((ui.uiMouseX() - ui.uiOffX) / std::max(.001, ui.u)); }
  int mouseLY() const { return static_cast<int>((ui.uiMouseY() - ui.uiOffY) / std::max(.001, ui.u)); }
  int dockTop() const { return ui.uiH - DockHeight - 6; }
  int pageLeft() const { return ui.uiW - 104; }
  std::string pageLabel() const { return std::to_string(page + 1) + " / " + std::to_string(pages(tool)); }
  int pageRight() const { return pageLeft() + 28 + textW(pageLabel()) + 8; }
  int tileX() const { return static_cast<int>(std::floor(ui.mouseWX / TileSize)); }
  int tileY() const { return static_cast<int>(std::floor(ui.mouseWY / TileSize)); }
  // Everything the HUD covers; the rest of the window is the world.
  bool overPanel(int x, int y) const {
    if (y < 54) return true;
    if (x >= ui.uiW - 220 && y >= 62 && y < 230) return true;
    return y >= dockTop();
  }

  // ------------------------------------------------------------------ realm sync
  // Every edit re-installs the level into the engine, so the game's renderer
  // draws exactly what play will see.
  void install() { ui.game.loadLevel(editor.level(), true); ui.minimapCache.clear(); }
  void center() {
    const double z = ui.viewZoom();
    double x = ui.game.width() * TileSize * .5, y = ui.game.height() * TileSize * .5;
    for (const auto& b : ui.game.buildings()) if (b.id == ui.game.keepId()) { x = b.x; y = b.y; }
    ui.camX = x - ui.canvasW * .5 / z; ui.camY = y - ui.canvasH * .5 / z; ui.clampCamera();
  }
  void enter() {
    ui.editing = true; ui.playtest = false; ui.menu.editor = false;
    if (!entered) {
      entered = true;
      if (const char* path = std::getenv("RR_EDITOR_LEVEL"); path && *path && editor.load(path)) toast(std::string("LOADED ") + path);
    }
    // Offline captures may start on a given category.
    if (const char* t = std::getenv("RR_EDITOR_TOOL"); t && *t) tool = static_cast<Tool>(std::clamp(std::atoi(t), 0, 5));
    install(); center();
  }
  void back() { ui.playtest = false; ui.editing = true; install(); center(); }
  void playtest() {
    if (!editor.hasKeep()) { toast("ADD A RADIANT KEEP (BUILDINGS 1) BEFORE PLAYTESTING"); return; }
    ui.playtest = true; ui.editing = false;
    ui.game.loadLevel(editor.level());
    ui.centerOnKeep();
    ui.editorClick();
  }
  void closeToMenu() {
    autosave();
    ui.editing = false; ui.playtest = false; ui.menu.active = true; ui.menu.editor = false;
    ui.game.resetRealm();
    if (!ui.game.load(ui.savePath)) ui.game.restart();
    ui.centerOnKeep();
    entered = false;
  }
  void saveLevel() {
    const std::filesystem::path dir = levelDirectory();
    std::error_code error;
    std::filesystem::create_directories(dir, error);
    const std::string file = levelSlug(editor.level().name) + ".level";
    if (editor.save((dir / file).string())) { editor.markSaved(); toast("SAVED " + file); }
    else toast("COULD NOT WRITE " + file);
  }
  void autosave() { if (editor.dirty()) saveLevel(); }
  void toast(const std::string& text) { status = text; statusUntil = SDL_GetTicks() + 2600; }
  void undo() { if (editor.undo()) { install(); ui.editorClick(); } }
  void redo() { if (editor.redo()) { install(); ui.editorClick(); } }
  void setPage(int next) { page = std::clamp(next, 0, pages(tool) - 1); selected = page * SlotsPerPage; }
  void select(int index) { if (index >= 0 && index < static_cast<int>(items(tool).size())) { selected = index; page = index / SlotsPerPage; } }

  // ------------------------------------------------------------------ input
  void press(const RRButtonEvent& e) {
    if (e.button == Button4 || e.button == Button5) { ui.zoomAt(e.x, e.y, e.button == Button4 ? 1.15 : 1 / 1.15); return; }
    if (e.button == Button2 || (e.button == Button1 && (e.state & Mod1Mask))) { ui.dragging = true; ui.lastX = e.x; ui.lastY = e.y; return; }
    const int x = logicalX(e.x), y = logicalY(e.y);
    if (e.button == Button1) {
      if (dialog) { dialogClick(x, y); return; }
      if (y < 54) { topClick(x, y); return; }
      if (x >= ui.uiW - 220 && y >= 62 && y < 230) { panning = true; panToMap(x, y); return; }
      if (y >= dockTop()) { dockClick(x, y); return; }
      naming = false;
      ui.worldAt(e.x, e.y);
      editor.beginStroke(); dragging = true; eraseDrag = false;
      applyAt(ui.mouseWX, ui.mouseWY, true, false);
      return;
    }
    if (e.button == Button3) {
      if (dialog || naming) { dialog = 0; naming = false; return; }
      if (overPanel(x, y)) return;
      ui.worldAt(e.x, e.y);
      editor.beginStroke(); dragging = true; eraseDrag = true;
      applyAt(ui.mouseWX, ui.mouseWY, true, true);
    }
  }
  void release(const RRButtonEvent& e) {
    if (e.button == Button2) ui.dragging = false;
    if (e.button == Button1 || e.button == Button3) { dragging = false; panning = false; editor.endStroke(); }
  }
  void motion(const RRMotionEvent&) {
    if (panning) panToMap(mouseLX(), mouseLY());
    if (dragging) applyAt(ui.mouseWX, ui.mouseWY, false, eraseDrag);
  }
  void applyAt(double wx, double wy, bool press, bool erase) {
    const int tx = static_cast<int>(std::floor(wx / TileSize)), ty = static_cast<int>(std::floor(wy / TileSize));
    const auto& list = items(tool);
    const int value = list[std::clamp(selected, 0, static_cast<int>(list.size()) - 1)].value;
    bool changed = false;
    if (erase || tool == Tool::Erase) {
      changed = editor.erase(wx, wy);
      if (!changed && press) changed = editor.lower(tx, ty);
    } else if (tool == Tool::Terrain) changed = editor.paintTerrain(tx, ty, static_cast<Terrain>(value));
    else if (tool == Tool::Hills) {
      if (value == 0) changed = editor.raiseHill(tx, ty);
      else if (value == 1) { if (press) changed = editor.toggleRamp(tx, ty); }
      else changed = editor.lower(tx, ty);
    } else if (tool == Tool::Nature) changed = editor.placeProp(static_cast<PropKind>(value), tx, ty);
    else if (tool == Tool::Buildings) { if (press) changed = editor.placeBuilding(static_cast<BuildingKind>(value), tx, ty); }
    else if (tool == Tool::Troops) { if (press) changed = editor.placeTroop(static_cast<UnitKind>(value), wx, wy); }
    if (changed) { install(); if (press) ui.editorPlace(); }
  }
  void topClick(int x, int y) {
    if (in(x, y, 412, 14, 28, 30)) { editor.setBrush(editor.brush() - 1); ui.editorClick(); return; }
    if (in(x, y, 472, 14, 28, 30)) { editor.setBrush(editor.brush() + 1); ui.editorClick(); return; }
    if (in(x, y, 508, 14, 50, 30)) { grid = !grid; ui.editorClick(); return; }
    if (in(x, y, 566, 14, 40, 30)) { undo(); return; }
    if (in(x, y, 614, 14, 40, 30)) { redo(); return; }
    const int ax = ui.uiW - 330 + 8;
    if (in(x, y, ax, 14, 54, 30)) { dialog = 1; newDiameter = editor.level().diameter; newTemplate = false; ui.editorClick(); return; }
    if (in(x, y, ax + 58, 14, 54, 30)) { dialog = 2; openList = LevelEditor::listLevels(levelDirectory().string()); openIndex = 0; ui.editorClick(); return; }
    if (in(x, y, ax + 116, 14, 54, 30)) { naming = false; saveLevel(); ui.editorClick(); return; }
    if (in(x, y, ax + 174, 14, 70, 30)) { playtest(); return; }
    if (in(x, y, ax + 248, 14, 58, 30)) { closeToMenu(); return; }
  }
  void dockClick(int x, int y) {
    const int top = dockTop();
    if (x < 324) { if (in(x, y, 16, ui.uiH - 46, 196, 30)) { naming = !naming; ui.editorClick(); } return; }
    if (y < top + 36) {
      for (int i = 0; i < 6; ++i) if (in(x, y, 332 + i * 114, top + 8, 108, 24)) { tool = static_cast<Tool>(i); page = 0; selected = 0; ui.editorClick(); return; }
      const int px = pageLeft(), rx = pageRight();
      if (in(x, y, px, top + 8, 24, 24)) { setPage(page - 1); ui.editorClick(); return; }
      if (in(x, y, rx, top + 8, 24, 24)) { setPage(page + 1); ui.editorClick(); return; }
      return;
    }
    if (y < top + 120) {
      for (int i = 0; i < SlotsPerPage; ++i) {
        if (!in(x, y, 332 + i * 104, top + 40, 98, 76)) continue;
        select(page * SlotsPerPage + i);
        ui.editorClick();
        return;
      }
    }
  }
  void panToMap(int x, int y) {
    const int px = ui.uiW - 212, py = 90;
    const double z = ui.viewZoom();
    const double wx = std::clamp((x - px) / static_cast<double>(MapW), 0.0, 1.0) * ui.game.width() * TileSize;
    const double wy = std::clamp((y - py) / static_cast<double>(MapH), 0.0, 1.0) * ui.game.height() * TileSize;
    ui.camX = wx - ui.canvasW * .5 / z; ui.camY = wy - ui.canvasH * .5 / z; ui.clampCamera();
  }
  void dialogClick(int x, int y) {
    const int cx = ui.uiW / 2, top = ui.uiH / 2 - 150;
    const bool outside = !in(x, y, cx - 280, top, 560, 300);
    if (dialog == 1) {
      static const int diameters[6] = {48, 64, 72, 88, 104, 128};
      for (int i = 0; i < 6; ++i) if (in(x, y, cx - 270 + i * 90, top + 74, 84, 30)) { newDiameter = diameters[i]; ui.editorClick(); return; }
      if (in(x, y, cx - 270, top + 146, 268, 30)) { newTemplate = false; ui.editorClick(); return; }
      if (in(x, y, cx + 2, top + 146, 268, 30)) { newTemplate = true; ui.editorClick(); return; }
      if (in(x, y, cx - 150, top + 254, 110, 30) || outside) { dialog = 0; return; }
      if (in(x, y, cx + 40, top + 254, 110, 30)) { createLevel(); return; }
      return;
    }
    for (std::size_t i = 0; i < openList.size() && i < 6; ++i)
      if (in(x, y, cx - 270, top + 62 + static_cast<int>(i) * 28, 540, 26)) { openIndex = static_cast<int>(i); ui.editorClick(); return; }
    if (in(x, y, cx - 150, top + 254, 110, 30) || outside) { dialog = 0; return; }
    if (in(x, y, cx + 40, top + 254, 110, 30)) { if (!openList.empty()) openLevel(openList[static_cast<std::size_t>(openIndex)]); return; }
  }
  void dialogEnter() {
    if (dialog == 1) createLevel();
    else if (dialog == 2 && !openList.empty()) openLevel(openList[static_cast<std::size_t>(openIndex)]);
  }
  void createLevel() {
    Level fresh;
    if (newTemplate) fresh = Level::fromEngine(Engine()); else fresh.reset(newDiameter);
    editor.load(std::move(fresh));
    dialog = 0;
    install(); center();
    toast("NEW LEVEL");
    ui.editorClick();
  }
  void openLevel(const std::string& name) {
    const std::string path = (levelDirectory() / (name + ".level")).string();
    if (!editor.load(path)) { toast("COULD NOT LOAD " + name); return; }
    dialog = 0;
    install(); center();
    toast("LOADED " + name);
    ui.editorClick();
  }
  void key(const RRKeyEvent& event) {
    RRKeyEvent copy = event;
    const RRKeySym k = rrKeySymbol(&copy, 0);
    const bool ctrl = (event.state & ControlMask) != 0, shift = (event.state & ShiftMask) != 0;
    if (naming) { namingKey(k); return; }
    if (dialog) {
      if (k == RRKey_Escape) dialog = 0; else if (k == RRKey_Return || k == RRKey_KP_Enter) dialogEnter();
      return;
    }
    if (ctrl && (k == RRKey_z || k == RRKey_Z)) { if (shift) redo(); else undo(); return; }
    if (ctrl && (k == RRKey_y || k == RRKey_Y)) { redo(); return; }
    if (ctrl && (k == 'S')) { saveLevel(); return; }
    if (k == RRKey_Tab) { tool = static_cast<Tool>((static_cast<int>(tool) + (shift ? 5 : 1)) % 6); page = 0; selected = 0; return; }
    if (k == RRKey_bracketleft) { editor.setBrush(editor.brush() - 1); toast("BRUSH " + std::to_string(editor.brush()) + " TILE(S)"); return; }
    if (k == RRKey_bracketright) { editor.setBrush(editor.brush() + 1); toast("BRUSH " + std::to_string(editor.brush()) + " TILES"); return; }
    if (k == RRKey_g || k == RRKey_G) { grid = !grid; return; }
    if (k == RRKey_n || k == RRKey_N) { dialog = 1; newDiameter = editor.level().diameter; newTemplate = false; return; }
    if (k == 'O') { dialog = 2; openList = LevelEditor::listLevels(levelDirectory().string()); openIndex = 0; return; }
    if (k == RRKey_p || k == RRKey_P) { playtest(); return; }
    if (k == RRKey_h || k == RRKey_H) { center(); return; }
    if (k == ',') { setPage(page - 1); return; }
    if (k == '.') { setPage(page + 1); return; }
    if (k >= RRKey_1 && k <= RRKey_9) { select(page * SlotsPerPage + static_cast<int>(k - RRKey_1)); return; }
    if (k == RRKey_0) select(page * SlotsPerPage + 9);
  }
  void namingKey(RRKeySym k) {
    std::string name = editor.level().name;
    if (k == RRKey_Return || k == RRKey_KP_Enter || k == RRKey_Escape) { naming = false; return; }
    if (k == 8) { if (!name.empty()) name.pop_back(); }
    else if (name.size() < 24 && k >= 32 && k < 127) {
      const char c = static_cast<char>(k);
      if (std::isalnum(static_cast<unsigned char>(c)) || c == ' ' || c == '-' || c == '_') name.push_back(c);
    }
    editor.setName(name);
  }

  // ------------------------------------------------------------------ drawing: chrome
  void button(int x, int y, int w, int h, const std::string& label, bool hot, bool active, bool enabled = true) {
    ui.rect(x, y, w, h, active ? "#aab8ca" : hot && enabled ? "#465d83" : "#344970", active ? "#172544" : "#152544");
    ui.rect(x + 2, y + 2, w - 4, h - 4, active ? "#eee7cc" : "#26395f");
    const int tw = textW(label);
    ui.text(x + (w - tw) / 2, y + h / 2 + 4, label, active ? "#172544" : enabled ? "#f0e7ce" : "#6f7f9c");
  }
  void drawPanels() {
    drawStats(); drawTools(); drawActions(); drawMinimap(); drawNameTray(); drawDock(); drawToast();
    if (dialog) drawDialog();
  }
  void drawStats() {
    ui.arcFrame(8, 6, 350, 48);
    ui.arcTab(16, 14, 28, 30, false, 4);
    ui.pixelText(52, 30, "LEVEL EDITOR", "#f0e7ce");
    ui.line(156, 13, 156, 47, "#a9b5c3");
    const auto& level = editor.level();
    int tiles = 0;
    for (Terrain t : level.terrain) tiles += t != Terrain::Void;
    const int values[4] = {tiles, static_cast<int>(level.props.size()), static_cast<int>(level.buildings.size()), static_cast<int>(level.troops.size())};
    static const char* labels[4] = {"TILES", "PROPS", "BLDG", "TROOP"};
    for (int i = 0; i < 4; ++i) {
      const int bx = 164 + i * 46;
      ui.rect(bx, 14, 46, 30, "#1b2b4d", "#172440");
      ui.pixelText(bx + 4, 28, std::to_string(values[i]), "#f0e7ce");
      ui.text(bx + 3, 41, labels[i], "#c0c9d6");
    }
  }
  void drawTools() {
    ui.arcFrame(366, 6, 298, 48);
    ui.text(374, 22, "BRUSH", "#d8dfeb");
    ui.text(374, 44, "[  ]", "#c0c9d6");
    const int mx = mouseLX(), my = mouseLY();
    button(412, 14, 28, 30, "-", in(mx, my, 412, 14, 28, 30), false);
    button(472, 14, 28, 30, "+", in(mx, my, 472, 14, 28, 30), false);
    ui.rect(442, 14, 28, 30, "#1b2b4d", "#172440");
    const std::string size = std::to_string(editor.brush());
    ui.pixelText(442 + (28 - textW(size)) / 2, 34, size, "#f0e7ce");
    const bool gridHot = in(mx, my, 508, 14, 50, 30);
    ui.rect(508, 14, 50, 30, grid ? "#3f5a8a" : "#344970", gridHot ? "#a9b5c3" : "#152544");
    ui.text(508 + 25 - textW("GRID") / 2, 26, "GRID", "#d8dfeb");
    const std::string state = grid ? "ON" : "OFF";
    ui.pixelText(508 + 25 - textW(state) / 2, 41, state, grid ? "#ffe9a8" : "#9fb3d1");
    button(566, 14, 40, 30, "UNDO", in(mx, my, 566, 14, 40, 30), false, editor.canUndo());
    button(614, 14, 40, 30, "REDO", in(mx, my, 614, 14, 40, 30), false, editor.canRedo());
  }
  void drawActions() {
    const int ax = ui.uiW - 330;
    ui.arcFrame(ax, 6, 322, 48);
    const int mx = mouseLX(), my = mouseLY();
    button(ax + 8, 14, 54, 30, "NEW", in(mx, my, ax + 8, 14, 54, 30), false);
    button(ax + 58, 14, 54, 30, "OPEN", in(mx, my, ax + 58, 14, 54, 30), false);
    button(ax + 116, 14, 54, 30, "SAVE", in(mx, my, ax + 116, 14, 54, 30), false);
    button(ax + 174, 14, 70, 30, "PLAY", in(mx, my, ax + 174, 14, 70, 30), false, editor.hasKeep());
    button(ax + 248, 14, 58, 30, "MENU", in(mx, my, ax + 248, 14, 58, 30), false);
  }
  void drawMinimap() {
    const int px = ui.uiW - 212, py = 90;
    ui.arcFrame(ui.uiW - 220, 62, 212, 166);
    ui.text(ui.uiW - 212, 80, "REALM MAP", "#c8a978");
    ui.rect(px - 4, py - 4, MapW + 8, MapH + 8, "#141821", "#8d7755");
    ui.drawMinimapTerrain(px, py, MapW, MapH);
    const auto& level = editor.level();
    const double world = level.diameter * TileSize;
    for (const auto& b : level.buildings) {
      int w, h; footprint(b.kind, w, h);
      const int x = px + static_cast<int>(b.x / world * MapW), y = py + static_cast<int>(b.y / world * MapH);
      const int bw = std::max(3, w * MapW / level.diameter), bh = std::max(3, h * MapH / level.diameter);
      ui.rect(x - bw / 2, y - bh / 2, bw, bh, b.faction == Faction::Player ? "#edd192" : "#d67b70");
    }
    for (const auto& t : level.troops) {
      const int x = px + static_cast<int>(t.x / world * MapW), y = py + static_cast<int>(t.y / world * MapH);
      ui.rect(x, y, 2, 2, t.faction == Faction::Player ? "#f2d16f" : "#ff4655");
    }
    const double z = ui.viewZoom();
    const int vx = std::max(0, static_cast<int>(ui.camX / world * MapW)), vy = std::max(0, static_cast<int>(ui.camY / world * MapH));
    const int vr = std::min(MapW, static_cast<int>((ui.camX + ui.canvasW / z) / world * MapW)), vb = std::min(MapH, static_cast<int>((ui.camY + ui.canvasH / z) / world * MapH));
    if (vr > vx && vb > vy) ui.frameRect(px + vx, py + vy, vr - vx, vb - vy, "#e0cf9a", 1);
    ui.text(ui.uiW - 212, py + MapH + 16, "CLICK OR DRAG TO PAN", "#c0c9d6");
    const std::string where = "TILE " + std::to_string(tileX()) + " , " + std::to_string(tileY()) + "    ZOOM x" + std::to_string(static_cast<int>(ui.zoom));
    ui.pixelText(ui.uiW - 212, py + MapH + 30, where, "#f0e7ce");
  }
  void drawNameTray() {
    ui.arcFrame(8, ui.uiH - 54, 310, 48);
    ui.rect(16, ui.uiH - 46, 196, 30, "#1b2b4d", naming ? "#eee7cc" : "#172440");
    std::string shown = editor.level().name;
    if (naming) shown += "_";
    if (shown.size() > 24) shown = shown.substr(0, 24);
    ui.pixelText(22, ui.uiH - 28, shown, naming ? "#ffe9a8" : "#f0e7ce");
    const std::string size = std::to_string(editor.level().diameter) + " X " + std::to_string(editor.level().diameter);
    ui.pixelText(220, ui.uiH - 34, size, "#f0e7ce");
    ui.text(220, ui.uiH - 20, editor.dirty() ? "MODIFIED" : "SAVED", editor.dirty() ? "#e8bf79" : "#9fd39a");
  }
  std::string hint() const {
    const auto& list = items(tool);
    const std::string item = list[std::clamp(selected, 0, static_cast<int>(list.size()) - 1)].label;
    switch (tool) {
      case Tool::Terrain: return item == "Void" ? "ERASE TERRAIN  -  DRAG OVER THE MAP TO REMOVE GROUND  |  [ ] BRUSH SIZE"
                                                : "PAINT " + item + "  -  DRAG TO PAINT  |  RIGHT-DRAG ERASES  |  [ ] BRUSH SIZE";
      case Tool::Hills: return item == "Raise" ? "RAISE  -  DRAG OVER OPEN GROUND TO LIFT A PLATEAU; ITS CLIFF FACE AND STAIR ARE ADDED"
                                  : item == "Ramp" ? "RAMP  -  CLICK A CLIFF COLUMN TO CARVE A WALKABLE STAIR; CLICK AGAIN TO CLOSE IT"
                                                   : "LOWER  -  CLICK OR DRAG OVER A HILL OR CLIFF TO FLATTEN IT";
      case Tool::Nature: return "PLACE " + item + "  -  CLICK OR DRAG OVER OPEN GROUND, ONE PROP PER TILE";
      case Tool::Buildings: return "PLACE " + item + "  -  CLICK OPEN GROUND; THE FOOTPRINT SNAPS TO TILES";
      case Tool::Troops: return "DEPLOY " + item + "  -  CLICK WALKABLE GROUND";
      default: return "ERASE  -  CLICK OR DRAG OVER TROOPS, BUILDINGS, PROPS OR HILLS TO REMOVE THEM";
    }
  }
  void drawDock() {
    const int top = dockTop();
    ui.arcFrame(324, top, ui.uiW - 332, DockHeight);
    const int mx = mouseLX(), my = mouseLY();
    for (int i = 0; i < 6; ++i) {
      const int tx = 332 + i * 114;
      const bool active = static_cast<int>(tool) == i, hot = in(mx, my, tx, top + 8, 108, 24);
      ui.rect(tx, top + 8, 108, 24, active ? "#aab8ca" : hot ? "#465d83" : "#344970", active ? "#172544" : "#152544");
      ui.rect(tx + 2, top + 10, 104, 20, active ? "#eee7cc" : "#26395f");
      const std::string label = toolName(i);
      ui.text(tx + (108 - textW(label)) / 2, top + 24, label, active ? "#172544" : "#d8dfeb");
    }
    const int count = pages(tool), px = pageLeft(), rx = pageRight();
    button(px, top + 8, 24, 24, "<", in(mx, my, px, top + 8, 24, 24), false, page > 0);
    ui.pixelText(px + 28, top + 25, pageLabel(), "#c0c9d6");
    button(rx, top + 8, 24, 24, ">", in(mx, my, rx, top + 8, 24, 24), false, page < count - 1);
    const auto& list = items(tool);
    for (int i = 0; i < SlotsPerPage; ++i) {
      const int index = page * SlotsPerPage + i;
      if (index >= static_cast<int>(list.size())) break;
      const int sx = 332 + i * 104, sy = top + 40;
      const bool sel = index == selected, hot = in(mx, my, sx, sy, 98, 76);
      ui.rect(sx, sy, 98, 76, sel ? "#3d5a8f" : hot ? "#344970" : "#21365d", sel ? "#eee7cc" : hot ? "#aab8ca" : "#172440");
      ui.pixelText(sx + 5, sy + 11, std::string(1, static_cast<char>('1' + i)), "#9fb3d1");
      const std::string label = list[static_cast<std::size_t>(index)].label;
      const auto split = label.rfind(' ');
      const bool twoLines = split != std::string::npos && label.size() - split - 1 <= 8 && label.size() > 11;
      drawItemIcon(tool, list[static_cast<std::size_t>(index)].value, sx + 49, sy + (twoLines ? 24 : 30));
      const char* shade = sel ? "#ffe9a8" : "#f0e7ce";
      if (twoLines) {
        const std::string first = label.substr(0, split), second = label.substr(split + 1);
        ui.pixelText(sx + (98 - textW(first)) / 2, sy + 58, first, shade);
        ui.pixelText(sx + (98 - textW(second)) / 2, sy + 68, second, shade);
      } else ui.pixelText(sx + (98 - textW(label)) / 2, sy + 66, label, shade);
    }
    const std::string text = hint();
    ui.text(332, top + 134, text, "#d8dfeb");
    const auto problems = editor.problems();
    if (!problems.empty()) {
      std::string first = problems.front();
      const int room = ui.uiW - 16 - (332 + textW(text) + 24);
      while (first.size() > 8 && textW(first) > room) first.pop_back();
      if (textW(first) <= room) ui.text(ui.uiW - 16 - textW(first), top + 134, first, "#e8bf79");
    }
  }
  void drawToast() {
    if (status.empty() || SDL_GetTicks() > statusUntil) return;
    const int w = textW(status) + 30, x = ui.uiW / 2 - w / 2;
    ui.rect(x, 62, w, 22, "#24262f", "#e8bf79");
    ui.text(x + 15, 77, status, "#ffe9a8");
  }
  void drawDialog() {
    const int cx = ui.uiW / 2, top = ui.uiH / 2 - 150, x = cx - 280;
    ui.rect(x, top, 560, 300, "#1f2a44", "#a9b5c3");
    ui.frameRect(x + 2, top + 2, 556, 296, "#101a32", 1);
    ui.rect(x, top, 560, 36, "#26395f", "#a9b5c3");
    ui.pixelText(x + 16, top + 24, dialog == 1 ? "NEW LEVEL" : "OPEN LEVEL", "#f0e7ce");
    const int mx = mouseLX(), my = mouseLY();
    if (dialog == 1) {
      ui.text(x + 16, top + 58, "DIAMETER IN TILES", "#d8dfeb");
      static const int diameters[6] = {48, 64, 72, 88, 104, 128};
      for (int i = 0; i < 6; ++i) {
        const int bx = x + 10 + i * 90;
        button(bx, top + 74, 84, 30, std::to_string(diameters[i]), in(mx, my, bx, top + 74, 84, 30), newDiameter == diameters[i]);
      }
      ui.text(x + 16, top + 134, "STARTING POINT", "#d8dfeb");
      button(x + 10, top + 146, 268, 30, "BLANK GRASS CIRCLE", in(mx, my, x + 10, top + 146, 268, 30), !newTemplate);
      button(x + 282, top + 146, 268, 30, "ARC LANDS TEMPLATE", in(mx, my, x + 282, top + 146, 268, 30), newTemplate);
      ui.text(x + 16, top + 200, "The template captures the Arc Lands realm: terrain, hills, woods,", "#c0c9d6");
      ui.text(x + 16, top + 216, "town and enemy camps. Everything can be changed afterwards.", "#c0c9d6");
      button(x + 130, top + 254, 110, 30, "CREATE", in(mx, my, x + 130, top + 254, 110, 30), true);
      button(x + 320, top + 254, 110, 30, "CANCEL", in(mx, my, x + 320, top + 254, 110, 30), false);
      return;
    }
    if (openList.empty()) {
      ui.text(x + 16, top + 70, "No saved levels yet. SAVE writes them to", "#d8dfeb");
      ui.text(x + 16, top + 86, levelDirectory().string(), "#f0e7ce");
    }
    for (std::size_t i = 0; i < openList.size() && i < 6; ++i) {
      const int ry = top + 62 + static_cast<int>(i) * 28;
      ui.rect(x + 10, ry, 540, 24, static_cast<int>(i) == openIndex ? "#3d5a8f" : "#21365d", static_cast<int>(i) == openIndex ? "#eee7cc" : "#172440");
      ui.pixelText(x + 18, ry + 16, openList[i], "#f0e7ce");
    }
    if (openList.size() > 6) ui.text(x + 16, top + 234, "Only the first six levels are listed.", "#c0c9d6");
    button(x + 130, top + 254, 110, 30, "LOAD", in(mx, my, x + 130, top + 254, 110, 30), true, !openList.empty());
    button(x + 320, top + 254, 110, 30, "CANCEL", in(mx, my, x + 320, top + 254, 110, 30), false);
  }
  void drawPlaytestBar() {
    const std::string label = "PLAYTEST  -  F9 OR CLICK HERE TO RETURN TO THE EDITOR";
    const int w = textW(label) + 30;
    ui.rect(ui.uiW / 2 - w / 2, 8, w, 22, "#24262f", "#e8bf79");
    ui.text(ui.uiW / 2 - w / 2 + 15, 23, label, "#ffe9a8");
  }
  bool overBar(int windowX, int windowY) const {
    const std::string label = "PLAYTEST  -  F9 OR CLICK HERE TO RETURN TO THE EDITOR";
    const int w = textW(label) + 30;
    return in(logicalX(windowX), logicalY(windowY), ui.uiW / 2 - w / 2, 8, w, 22);
  }

  // ------------------------------------------------------------------ drawing: icons
  void iconArt(const char* key, int cx, int cy, int maxW, int maxH) {
    const auto it = ui.artImages.find(key);
    if (it == ui.artImages.end()) return;
    const double s = std::min(static_cast<double>(maxW) / it->second.width, static_cast<double>(maxH) / it->second.height);
    const int w = std::max(1, static_cast<int>(it->second.width * s)), h = std::max(1, static_cast<int>(it->second.height * s));
    ui.hudArt(key, cx - w / 2, cy - h / 2, w, h);
  }
  void bowIcon(int cx, int cy) {
    ui.line(cx - 5, cy - 11, cx - 5, cy + 11, "#8a6548", 2);
    ui.line(cx - 5, cy - 11, cx + 6, cy, "#e9ddb8");
    ui.line(cx + 6, cy, cx - 5, cy + 11, "#e9ddb8");
    ui.line(cx - 10, cy, cx + 10, cy, "#d9d4c8");
    ui.rect(cx + 7, cy - 3, 4, 6, "#b2b9b8");
  }
  void towerIcon(int cx, int cy, bool hostile) {
    ui.rect(cx - 6, cy - 8, 12, 20, hostile ? "#8c5261" : "#b8b3a4", "#28272b");
    ui.rect(cx - 8, cy - 11, 16, 4, hostile ? "#503a49" : "#d5c99f", "#28272b");
    for (int slot = 0; slot < 3; ++slot) ui.rect(cx - 5 + slot * 4, cy - 5, 2, 6, "#383239");
  }
  void decorIcon(PropKind kind, int cx, int cy) {
    switch (kind) {
      case PropKind::Fence:
        ui.rect(cx - 10, cy - 8, 3, 16, "#77523e", "#382f32"); ui.rect(cx + 7, cy - 8, 3, 16, "#77523e", "#382f32");
        ui.rect(cx - 8, cy - 6, 16, 3, "#b18252", "#443337"); ui.rect(cx - 8, cy + 1, 16, 3, "#946747", "#443337");
        break;
      case PropKind::Lamp:
        ui.rect(cx - 2, cy - 6, 4, 16, "#80563f", "#342c32"); ui.rect(cx - 5, cy - 10, 10, 5, "#d66b47", "#49343a"); ui.rect(cx - 2, cy - 15, 4, 6, "#ffe182");
        break;
      case PropKind::Hay:
        ui.rect(cx - 14, cy - 9, 28, 19, "#754d43", "#3e3337");
        for (int row = 0; row < 3; ++row) { const int ry = cy - 6 + row * 6; ui.line(cx - 11, ry, cx + 11, ry, "#d0ae60"); for (int col = -2; col <= 2; ++col) ui.rect(cx + col * 4, ry - 2, 2, 2, "#eed58a"); }
        break;
      case PropKind::Boulder: {
        RRPoint rock[] = {{static_cast<short>(cx - 10), static_cast<short>(cy + 6)}, {static_cast<short>(cx - 7), static_cast<short>(cy - 4)}, {static_cast<short>(cx + 1), static_cast<short>(cy - 9)},
                          {static_cast<short>(cx + 9), static_cast<short>(cy - 3)}, {static_cast<short>(cx + 10), static_cast<short>(cy + 6)}};
        ui.polygon(rock, 5, "#85898a", "#3b4142"); ui.rect(cx - 3, cy - 5, 4, 2, "#b7b7ad");
        break;
      }
      case PropKind::Flowers:
        for (int i = 0; i < 3; ++i) {
          const int fx = cx - 8 + i * 8, fy = cy + 2 - (i % 2) * 5;
          ui.circle(fx, fy + 3, 3, "#405c4d", "#2d3b38"); ui.circle(fx + 1, fy - 2, 2, i == 1 ? "#d98c9a" : i == 0 ? "#e6d58b" : "#dfe7ec", nullptr);
        }
        break;
      default: break;
    }
  }
  void drawItemIcon(Tool t, int value, int cx, int cy) {
    if (t == Tool::Terrain) {
      const auto terrain = static_cast<Terrain>(value);
      const int px = ui.tx(cx - 14), py = ui.ty(cy - 14), s = ui.tw(28);
      if (terrain == Terrain::Water || terrain == Terrain::Void || terrain == Terrain::Corrupted && false) {
        const char* shade = terrain == Terrain::Water ? "#3f6377" : "#080a10";
        ui.cFill(px, py, s, s, Ui::argb(shade));
        if (terrain == Terrain::Water) { ui.cFill(px + s / 4, py + s / 3, s / 2, 1, Ui::argb("#6f9cac")); ui.cFill(px + s / 3, py + 2 * s / 3, s / 2, 1, Ui::argb("#6f9cac")); }
        else ui.cLine(px + s / 4, py + s / 4, px + 3 * s / 4, py + 3 * s / 4, Ui::argb("#d86b6a"));
      } else ui.atlasTile(ui.groundFill(terrain, 0, 0), px, py, s, s);
      ui.frameRect(cx - 15, cy - 15, 30, 30, "#101a32", 1);
      return;
    }
    if (t == Tool::Hills) {
      const int px = ui.tx(cx - 14), py = ui.ty(cy - 14), s = ui.tw(28);
      if (value == 1) {
        ui.rectPx(px + s / 7, py, s - 2 * s / 7, s, "#897e66"); ui.rectPx(px + s / 7, py + s / 3, s - 2 * s / 7, std::max(1, s / 12), "#bdb197"); ui.rectPx(px + s / 7, py + 2 * s / 3, s - 2 * s / 7, std::max(1, s / 12), "#655c58");
      } else ui.atlasTile("escarpment_1_1", px, py, s, s);
      ui.frameRect(cx - 15, cy - 15, 30, 30, "#101a32", 1);
      const char* shade = value == 2 ? "#e36f63" : "#ffe9a8";
      ui.line(cx, cy - 21, cx, cy - 11, shade, 2);
      if (value == 2) { ui.line(cx - 5, cy - 16, cx, cy - 11, shade, 2); ui.line(cx + 5, cy - 16, cx, cy - 11, shade, 2); }
      else { ui.line(cx - 5, cy - 16, cx, cy - 21, shade, 2); ui.line(cx + 5, cy - 16, cx, cy - 21, shade, 2); }
      return;
    }
    if (t == Tool::Erase) {
      ui.line(cx - 10, cy - 10, cx + 10, cy + 10, "#d86b6a", 2); ui.line(cx + 10, cy - 10, cx - 10, cy + 10, "#d86b6a", 2);
      return;
    }
    if (t == Tool::Nature) {
      switch (static_cast<PropKind>(value)) {
        case PropKind::Fir: iconArt("fir_tree", cx, cy, 30, 36); break;
        case PropKind::Oak: iconArt("oak_tree", cx, cy, 34, 36); break;
        case PropKind::Sapling: iconArt("sapling", cx, cy + 2, 34, 28); break;
        case PropKind::Mushroom: iconArt("mushroom", cx, cy + 3, 32, 26); break;
        case PropKind::Berry: ui.iconFood(cx, cy, 2); break;
        case PropKind::Stone: iconArt("stone_big", cx, cy, 36, 30); break;
        case PropKind::Gold: iconArt("stone_big", cx, cy - 2, 36, 28); ui.iconCoin(cx + 9, cy + 9, 1); break;
        case PropKind::Crate: iconArt("crate", cx, cy, 26, 36); break;
        case PropKind::Jar: iconArt("jar", cx, cy, 26, 36); break;
        case PropKind::Wagon: iconArt("wagon", cx, cy, 36, 36); break;
        default: decorIcon(static_cast<PropKind>(value), cx, cy); break;
      }
      return;
    }
    if (t == Tool::Buildings) {
      switch (static_cast<BuildingKind>(value)) {
        case BuildingKind::Keep: ui.iconShield(cx, cy, 2); break;
        case BuildingKind::Cottage: iconArt("cottage", cx, cy, 36, 36); break;
        case BuildingKind::LumberCamp: ui.iconWood(cx, cy, 2); break;
        case BuildingKind::Quarry: ui.iconStone(cx, cy, 2); break;
        case BuildingKind::Windmill: ui.iconWheat(cx, cy, 2); break;
        case BuildingKind::Barracks: iconArt("barracks", cx, cy, 38, 36); break;
        case BuildingKind::ArcheryRange: bowIcon(cx, cy); break;
        case BuildingKind::Watchtower: towerIcon(cx, cy, false); break;
        case BuildingKind::Blacksmith: ui.rect(cx - 9, cy - 2, 18, 6, "#49383b", "#28272b"); ui.rect(cx - 3, cy - 7, 10, 5, "#7d8fa8", "#28272b"); ui.rect(cx - 2, cy + 4, 4, 5, "#49383b", "#28272b"); break;
        case BuildingKind::SunSanctum: iconArt("sunsanctum", cx, cy, 28, 38); break;
        case BuildingKind::StoneWall: iconArt("wooden_wall", cx, cy, 22, 38); break;
        case BuildingKind::Stronghold: ui.iconShield(cx, cy + 3, 2); ui.line(cx, cy - 12, cx, cy - 2, "#342938"); ui.rect(cx, cy - 13, 8, 5, "#d86b6a"); break;
        case BuildingKind::EnemyHut: {
          RRPoint tent[] = {{static_cast<short>(cx - 12), static_cast<short>(cy + 10)}, {static_cast<short>(cx), static_cast<short>(cy - 12)}, {static_cast<short>(cx + 12), static_cast<short>(cy + 10)}};
          ui.polygon(tent, 3, "#8c5261", "#28272b"); break;
        }
        case BuildingKind::EnemyTower: towerIcon(cx, cy, true); break;
        default: break;
      }
      return;
    }
    switch (static_cast<UnitKind>(value)) {
      case UnitKind::Villager: iconArt("worker_idle_0", cx, cy, 24, 36); break;
      case UnitKind::Warden: iconArt("warden_portrait", cx, cy, 30, 36); break;
      case UnitKind::Spearman: iconArt("knight_idle_0", cx, cy, 38, 34); break;
      case UnitKind::Swordsman: ui.iconShield(cx, cy, 2); break;
      case UnitKind::Archer: bowIcon(cx, cy); break;
      case UnitKind::Sunweaver: ui.iconSun(cx, cy, 2); break;
      case UnitKind::PrismPaladin: ui.iconShield(cx, cy, 2); ui.iconSun(cx, cy, 1); break;
      case UnitKind::DreadWarlord: iconArt("slime_idle_0", cx, cy, 38, 30); ui.frameRect(cx - 19, cy - 17, 38, 34, "#d86b6a", 1); break;
      default: iconArt("slime_idle_0", cx, cy, 34, 24); break;
    }
  }

  // ------------------------------------------------------------------ drawing: world
  // Decorative prop at a world position; the game scene uses it for authored
  // realms and the editor uses it for placement ghosts.
  void drawDecor(PropKind kind, double wx, double wy, double z, double opacity) const {
    const int x = ui.worldX(wx), y = ui.worldY(wy);
    const int s = std::max(1, static_cast<int>(std::round(2 * z)));
    auto sprite = [&](const char* key, double scale) {
      const auto it = ui.artImages.find(key);
      if (it == ui.artImages.end()) return;
      const int w = std::max(1, static_cast<int>(it->second.width * scale * z)), h = std::max(1, static_cast<int>(it->second.height * scale * z));
      ui.drawArt(key, x - w / 2, y - h + static_cast<int>(2 * z), w, h, false, opacity);
    };
    switch (kind) {
      case PropKind::Fir: case PropKind::Oak: sprite(kind == PropKind::Oak ? "oak_tree" : "fir_tree", 1.5); break;
      case PropKind::Sapling: sprite("sapling", 1); break;
      case PropKind::Mushroom: sprite("mushroom", 1.1); break;
      case PropKind::Berry: {
        ui.circle(x - 5 * s, y - 6 * s, 7 * s, "#476951", "#28352c"); ui.circle(x + 5 * s, y - 7 * s, 7 * s, "#7e9d56", "#28352c"); ui.circle(x, y - 9 * s, 7 * s, "#60814e", "#28352c");
        ui.circle(x - 5 * s, y - 6 * s, 2 * s, "#bc635c", "#533947"); ui.circle(x + 5 * s, y - 7 * s, 2 * s, "#bc635c", "#533947"); ui.circle(x + 2 * s, y - 10 * s, 2 * s, "#bc635c", "#533947");
        break;
      }
      case PropKind::Stone: case PropKind::Gold: {
        sprite("stone_big", 2.4);
        if (kind == PropKind::Gold) { ui.rect(x - 6 * s, y - 11 * s, 3 * s, 2 * s, "#efc56d"); ui.rect(x + 3 * s, y - 15 * s, 3 * s, 2 * s, "#c18a48"); ui.rect(x + 5 * s, y - 7 * s, 3 * s, 2 * s, "#efc56d"); }
        break;
      }
      case PropKind::Crate: sprite("crate", 1.5); break;
      case PropKind::Jar: sprite("jar", 1.12); break;
      case PropKind::Wagon: sprite("wagon", .87); break;
      case PropKind::Flowers:
        for (int i = 0; i < 3; ++i) { const int fx = x - 8 * s + i * 8 * s, fy = y - (i % 2) * 4 * s; ui.circle(fx, fy, 4 * s, "#405c4d", "#2d3b38"); ui.circle(fx + 2 * s, fy - 1 * s, 2 * s, i == 1 ? "#d98c9a" : i == 0 ? "#e6d58b" : "#dfe7ec", nullptr); }
        break;
      case PropKind::Fence:
        ui.rect(x - 9 * s, y - 7 * s, 3 * s, 13 * s, "#77523e", "#382f32"); ui.rect(x + 6 * s, y - 7 * s, 3 * s, 13 * s, "#77523e", "#382f32");
        ui.rect(x - 7 * s, y - 5 * s, 14 * s, 3 * s, "#b18252", "#443337"); ui.rect(x - 7 * s, y + 1 * s, 14 * s, 3 * s, "#946747", "#443337");
        break;
      case PropKind::Lamp:
        ui.rect(x - 2 * s, y - 13 * s, 4 * s, 13 * s, "#80563f", "#342c32"); ui.rect(x - 4 * s, y - 16 * s, 8 * s, 4 * s, "#d66b47", "#49343a"); ui.rect(x - 2 * s, y - 20 * s, 4 * s, 5 * s, "#ffe182");
        break;
      case PropKind::Hay:
        ui.rect(x - 14 * s, y - 10 * s, 28 * s, 19 * s, "#754d43", "#3e3337");
        for (int row = 0; row < 3; ++row) {
          const int ry = y - 7 * s + row * 6 * s;
          ui.line(x - 11 * s, ry, x + 11 * s, ry, "#d0ae60");
          for (int col = -2; col <= 2; ++col) ui.rect(x + col * 4 * s, ry - 3 * s, 2 * s, 3 * s, "#eed58a");
        }
        break;
      case PropKind::Boulder: {
        RRPoint rock[] = {{static_cast<short>(x - 6 * s), static_cast<short>(y)}, {static_cast<short>(x - 4 * s), static_cast<short>(y - 5 * s)}, {static_cast<short>(x + 2 * s), static_cast<short>(y - 7 * s)},
                          {static_cast<short>(x + 7 * s), static_cast<short>(y - 3 * s)}, {static_cast<short>(x + 6 * s), static_cast<short>(y + 2 * s)}, {static_cast<short>(x - 5 * s), static_cast<short>(y + 2 * s)}};
        ui.polygon(rock, 6, "#85898a", "#3b4142"); ui.rect(x - 3 * s, y - 4 * s, 3 * s, 2 * s, "#b7b7ad");
        break;
      }
      default: break;
    }
  }
  void drawProp(const Prop& prop) const { drawDecor(prop.kind, prop.x, prop.y, ui.viewZoom(), 1.0); }
  void drawOverlay() {
    const double z = ui.viewZoom();
    const auto& level = editor.level();
    const int d = level.diameter;
    if (grid) {
      const int left = std::max(0, static_cast<int>(ui.camX / TileSize)), top = std::max(0, static_cast<int>(ui.camY / TileSize));
      const int right = std::min(d, static_cast<int>((ui.camX + ui.canvasW / z) / TileSize) + 1), bottom = std::min(d, static_cast<int>((ui.camY + ui.canvasH / z) / TileSize) + 1);
      const int y0 = ui.worldY(top * TileSize), y1 = ui.worldY(bottom * TileSize), x0 = ui.worldX(left * TileSize), x1 = ui.worldX(right * TileSize);
      for (int x = left; x <= right; ++x) ui.cBlend(ui.worldX(x * TileSize), y0, 1, y1 - y0, Ui::argb("#0a0f18"), 64);
      for (int y = top; y <= bottom; ++y) ui.cBlend(x0, ui.worldY(y * TileSize), x1 - x0, 1, Ui::argb("#0a0f18"), 64);
    }
    const int lx = mouseLX(), ly = mouseLY();
    if (overPanel(lx, ly)) return;
    const int tx = tileX(), ty = tileY();
    const auto& list = items(tool);
    const int value = list[std::clamp(selected, 0, static_cast<int>(list.size()) - 1)].value;
    auto outline = [&](int x, int y, int w, int h, const char* shade, bool fill) {
      const int px = ui.worldX(x * TileSize), py = ui.worldY(y * TileSize), pw = ui.worldX((x + w) * TileSize) - px, ph = ui.worldY((y + h) * TileSize) - py;
      if (fill) ui.cBlend(px, py, pw, ph, Ui::argb(shade), 40);
      const int t = std::max(1, static_cast<int>(std::round(z)));
      ui.cFill(px, py, pw, t, Ui::argb(shade)); ui.cFill(px, py + ph - t, pw, t, Ui::argb(shade)); ui.cFill(px, py, t, ph, Ui::argb(shade)); ui.cFill(px + pw - t, py, t, ph, Ui::argb(shade));
    };
    if (tool == Tool::Terrain || tool == Tool::Hills) {
      if (tool == Tool::Hills && value == 1) {
        if (level.terrainAt(tx, ty) != Terrain::Cliff && level.terrainAt(tx, ty) != Terrain::Ramp) return;
        int top = ty;
        while (top > 0 && (level.terrainAt(tx, top - 1) == Terrain::Cliff || level.terrainAt(tx, top - 1) == Terrain::Ramp)) --top;
        outline(tx, top, 1, 4, "#ffe17a", true);
        return;
      }
      const bool single = tool == Tool::Hills && value == 2;
      const int b = single ? 0 : editor.brush() - 1;
      const bool erase = (tool == Tool::Terrain && value == 10) || single;
      outline(tx - b, ty - b, 2 * b + 1, 2 * b + 1, erase ? "#e36f63" : "#ffe17a", true);
      return;
    }
    if (tool == Tool::Nature) {
      if (level.inside(tx, ty)) drawDecor(static_cast<PropKind>(value), (tx + .5) * TileSize, (ty + .5) * TileSize, z, .6);
      return;
    }
    if (tool == Tool::Buildings) {
      const auto kind = static_cast<BuildingKind>(value);
      double bx = 0, by = 0;
      const bool ok = editor.buildingSite(kind, tx, ty, bx, by);
      int w, h; footprint(kind, w, h);
      const int px = ui.worldX(bx - w * TileSize * .5), py = ui.worldY(by - h * TileSize * .5), pw = ui.worldX(bx + w * TileSize * .5) - px, ph = ui.worldY(by + h * TileSize * .5) - py;
      ui.cBlend(px, py, pw, ph, Ui::argb(ok ? "#607d48" : "#8f4d4d"), 70);
      const int t = std::max(1, static_cast<int>(std::round(z)));
      const std::uint32_t edge = Ui::argb(ok ? "#d0df8e" : "#e7a09a");
      ui.cFill(px, py, pw, t, edge); ui.cFill(px, py + ph - t, pw, t, edge); ui.cFill(px, py, t, ph, edge); ui.cFill(px + pw - t, py, t, ph, edge);
      const char* key = kind == BuildingKind::Cottage ? "cottage" : kind == BuildingKind::Barracks ? "barracks" : kind == BuildingKind::SunSanctum ? "sunsanctum" : kind == BuildingKind::StoneWall ? "wooden_wall" : nullptr;
      if (key) {
        const auto it = ui.artImages.find(key);
        if (it != ui.artImages.end()) {
          const double sc = static_cast<double>(pw) / it->second.width;
          const int sw = std::max(1, static_cast<int>(it->second.width * sc)), sh = std::max(1, static_cast<int>(it->second.height * sc));
          ui.drawArt(key, px + (pw - sw) / 2, py + ph - sh, sw, sh, false, .55);
        }
      }
      return;
    }
    if (tool == Tool::Troops) {
      const auto kind = static_cast<UnitKind>(value);
      const char* key = kind == UnitKind::Villager ? "worker_idle_0" : kind == UnitKind::Spearman ? "knight_idle_0" : kind == UnitKind::Warden ? "warden_portrait" : nullptr;
      const bool slime = kind == UnitKind::Raider || kind == UnitKind::OrcBrute || kind == UnitKind::ShadowArcher || kind == UnitKind::DreadWarlord;
      if (slime) key = "slime_idle_0";
      const auto it = ui.artImages.find(key ? key : "");
      if (it != ui.artImages.end()) {
        const double scale = kind == UnitKind::DreadWarlord ? 1.25 : 1;
        const int w = std::max(1, static_cast<int>(it->second.width * z * scale)), h = std::max(1, static_cast<int>(it->second.height * z * scale));
        ui.drawArt(key, ui.worldX(ui.mouseWX) - w / 2, ui.worldY(ui.mouseWY) + static_cast<int>(6 * z) - h, w, h, false, .6);
      } else if (!slime) ui.circle(ui.worldX(ui.mouseWX), ui.worldY(ui.mouseWY) - static_cast<int>(8 * z), std::max(2, static_cast<int>(8 * z)), "#d9ad45", "#28262d");
      return;
    }
    ui.cEllipse(ui.worldX(ui.mouseWX), ui.worldY(ui.mouseWY), std::max(3, static_cast<int>(14 * z)), std::max(2, static_cast<int>(8 * z)), Ui::argb("#e36f63"), false, std::max(1, static_cast<int>(z)));
  }

  // ------------------------------------------------------------------ menu art
  // The bundled Level Editor button carries a lock icon for its placeholder
  // days. Paint the lock over with the button's own background column and keep
  // a brightened copy for hover.
  void prepareArt() {
    const auto source = ui.artImages.find("menu_editor");
    if (source == ui.artImages.end()) return;
    typename Ui::ArtImage unlocked = source->second;
    const int w = unlocked.width;
    for (int y = 10; y < 38 && y < unlocked.height; ++y) for (int x = 56; x < 78 && x < w; ++x) unlocked.pixels[static_cast<std::size_t>(y) * w + x] = source->second.pixels[static_cast<std::size_t>(y) * w + 80];
    typename Ui::ArtImage hot = unlocked;
    for (auto& p : hot.pixels) {
      if ((p >> 24) == 0) continue;
      const unsigned r = std::min(255u, ((p >> 16) & 255u) + 34u), g = std::min(255u, ((p >> 8) & 255u) + 34u), b = std::min(255u, (p & 255u) + 40u);
      p = (p & 0xff000000u) | (r << 16) | (g << 8) | b;
    }
    ui.artImages["menu_editor"] = unlocked;
    ui.artImages["menu_editor_hot"] = hot;
  }
};

}  // namespace radiant
