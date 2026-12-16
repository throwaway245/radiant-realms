#include "radiant/editor_ui.hpp"

#include <fstream>

namespace radiant {
namespace {
using A = EditorAction;
using B = BuildingKind;
using U = UnitKind;
using D = DecorationKind;
struct Tab { const char* label; std::vector<Swatch> tools; };
const Tab Palette[] = {
    {"Terrain", {{"Grass", Terrain::Grass}, {"Meadow", Terrain::Meadow}, {"Dirt", Terrain::Dirt},
                 {"Cobble", Terrain::Cobble}, {"Sand", Terrain::Sand}, {"Water", Terrain::Water},
                 {"Corrupted", Terrain::Corrupted}}},
    {"Hills", {{"Raise", Tool::Raise}, {"Slope", Tool::Slope}, {"Lower", Tool::Lower}}},
    {"Nature", {{"Fir", PropKind{Deposit::Fir}}, {"Oak", PropKind{Deposit::Oak}},
                {"Sapling", PropKind{D::Sapling}}, {"Mushroom", PropKind{D::Mushroom}},
                {"Berries", PropKind{Deposit::Berries}}, {"Stone", PropKind{Deposit::Stone}},
                {"Gold", PropKind{Deposit::Gold}}}},
    {"Props", {{"Rock", PropKind{D::Rock}}, {"Crate", PropKind{D::Crate}},
               {"Jar", PropKind{D::Jar}}, {"Wagon", PropKind{D::Wagon}}}},
    {"Town", {{"Keep", PropKind{B::Keep}}, {"Cottage", PropKind{B::Cottage}},
              {"Lumber camp", PropKind{B::LumberCamp}}, {"Mason", PropKind{B::Quarry}},
              {"Windmill", PropKind{B::Windmill}}, {"Wall", PropKind{B::StoneWall}}}},
    {"Forts", {{"Barracks", PropKind{B::Barracks}}, {"Range", PropKind{B::ArcheryRange}},
               {"Watchtower", PropKind{B::Watchtower}}, {"Blacksmith", PropKind{B::Blacksmith}},
               {"Sanctum", PropKind{B::SunSanctum}}}},
    {"Troops", {{"Villager", PropKind{U::Villager}}, {"Warden", PropKind{U::Warden}},
                {"Spearman", PropKind{U::Spearman}}, {"Knight", PropKind{U::Swordsman}},
                {"Archer", PropKind{U::Archer}}, {"Mage", PropKind{U::Sunweaver}},
                {"Paladin", PropKind{U::PrismPaladin}}}},
    {"Enemies", {{"Stronghold", PropKind{B::Stronghold}}, {"War-hut", PropKind{B::EnemyHut}},
                 {"Watchspire", PropKind{B::EnemyTower}}, {"DwarfHall", PropKind{B::DwarfHall}},
                 {"Crypt", PropKind{B::Crypt}}, {"Skeleton", PropKind{U::Skeleton}},
                 {"Dwarf", PropKind{U::DwarfWarrior}}, {"Raider", PropKind{U::Raider}},
                 {"Brute", PropKind{U::OrcBrute}}, {"Cultist", PropKind{U::ShadowArcher}},
                 {"Warlord", PropKind{U::DreadWarlord}}}},
    {"Wild/NPC", {{"Wild Den", PropKind{B::WildDen}}, {"Wolf", PropKind{U::Wolf}},
                  {"Bear", PropKind{U::Bear}}, {"Fox", PropKind{U::Fox}},
                  {"Merchant", PropKind{U::WanderingMerchant}},
                  {"Dragon", PropKind{U::ElderDragon}}}},
};
constexpr int Diameters[] = {48, 72, 96, 120};
}  // namespace

bool EditorUI::hit(SDL_Rect rect, int x, int y) {
  const SDL_Point point{x, y};
  return SDL_PointInRect(&point, &rect);
}

bool EditorUI::overWorld(int x, int y) const {
  return dialog == Dialog::None && x >= 0 && x < 960 && y >= 0 && y < 540 &&
         !hit(Title, x, y) && !hit(Toolbar, x, y) && !hit(Dock, x, y) && !hit(MapFrame, x, y);
}

const Swatch& EditorUI::swatch(int index) const { return Palette[tab].tools[index]; }

Brush EditorUI::brush(bool right) const {
  if (!right && !erasing) return selected().brush;
  if (tab == 0) return Terrain::Grass;
  return tab == 1 ? Tool::Lower : Tool::Erase;
}

int EditorUI::brushRadius() const { return tab <= 1 ? radius : 0; }

std::vector<EditorButton> EditorUI::buttons() const {
  std::vector<EditorButton> result;
  if (dialog != Dialog::None) {
    if (dialog == Dialog::New) {
      int y = 192;
      for (int size : Diameters) {
        result.push_back({{352, y, 256, 30}, A::Create, std::to_string(size) + " tiles across", size});
        y += 40;
      }
    } else if (dialog == Dialog::Open || dialog == Dialog::Save) {
      const bool open = dialog == Dialog::Open;
      for (int i = 0; i < static_cast<int>(slots_.size()); ++i) {
        auto label = "Level " + std::to_string(i + 1) + "   /   " + (slots_[i].empty() ? "Empty" : slots_[i]);
        result.push_back({{332, 188 + 29 * i, 296, 25}, open ? A::Read : A::Write, label,
                          i + 1, i + 1 == slot, !open || !slots_[i].empty()});
      }
    } else if (dialog == Dialog::Confirm) {
      result.push_back({{400, 267, 160, 33}, A::Confirm, pending_ == A::Write ? "Overwrite" : "Discard"});
    }
    result.push_back({{420, 374, 120, 26}, A::Cancel, dialog == Dialog::Guide ? "Close" : "Cancel"});
    return result;
  }
  const char* labels[] = {"New", "Open", "Save", "Undo", "Redo", "Grid", "Playtest", "Guide", "Menu"};
  const A actions[] = {A::New, A::Open, A::Save, A::Undo, A::Redo, A::Grid, A::Test, A::Guide, A::Menu};
  for (int i = 0; i < static_cast<int>(std::size(actions)); ++i) {
    auto a = actions[i];
    bool enabled = (a != A::Undo || document.canUndo()) && (a != A::Redo || document.canRedo());
    result.push_back({{196 + 56 * i, 12, 52, 24}, a, labels[i], 0, a == A::Grid && grid, enabled});
  }
  for (int i = 0; i < static_cast<int>(std::size(Palette)); ++i)
    result.push_back({{14 + i * 79, 454, 76, 20}, A::Tab, Palette[i].label, i, tab == i});
  result.push_back({{734, 454, 88, 20}, A::Erase, "Erase [E]", 0, erasing});
  const auto& tools = Palette[tab].tools;
  const int slotStep = tools.size() > 9 ? 73 : 80;
  const int slotW = slotStep - 4;
  for (int i = 0; i < static_cast<int>(tools.size()); ++i)
    result.push_back({{14 + slotStep * i, 478, slotW, 48}, A::Pick, tools[i].label, i, pick == i && !erasing});
  if (tab <= 1) {
    result.push_back({{663, 493, 24, 18}, A::Smaller, "-", 0, false, radius > 0});
    result.push_back({{738, 493, 24, 18}, A::Larger, "+", 0, false, radius < 3});
  }
  return result;
}

std::filesystem::path EditorUI::path(int number) const {
  return directory_ / ("level-" + std::to_string(number) + ".rrlevel");
}

void EditorUI::listSlots() {
  for (int i = 0; i < static_cast<int>(slots_.size()); ++i) {
    std::error_code error;
    auto file = path(i + 1);
    slots_[i].clear();
    if (!std::filesystem::exists(file, error) && !error) continue;
    std::ifstream in(file);
    std::string magic;
    int version, size;
    slots_[i] = (in >> magic >> version >> size) && magic == "RADIANT_LEVEL" && version >= 1 && version <= Level::FileVersion
                    ? std::to_string(size) + " tiles across" : "Unreadable";
  }
}

void EditorUI::finishStroke() {
  document.finish();
  strokeButton = 0;
}

EditorUI::Result EditorUI::act(A action, int index, bool confirmed) {
  if ((action == A::Read || action == A::Write) && (index < 1 || index > static_cast<int>(slots_.size())))
    return Result::Stay;
  if (action == A::Tab && (index < 0 || index >= static_cast<int>(std::size(Palette)))) return Result::Stay;
  if (action == A::Pick && (index < 0 || index >= static_cast<int>(Palette[tab].tools.size()))) return Result::Stay;
  finishStroke();
  message.clear();
  dialog = Dialog::None;
  const bool discard = document.dirty() && (action == A::Read || action == A::Create || action == A::Menu || action == A::Quit);
  const bool overwrite = action == A::Write && index != slot && !slots_[index - 1].empty();
  if (!confirmed && (discard || overwrite)) {
    pending_ = action;
    pendingIndex_ = index;
    dialog = Dialog::Confirm;
    title = overwrite ? "Replace level " + std::to_string(index) + "?" : "Discard unsaved changes?";
    return Result::Stay;
  }
  switch (action) {
    case A::New: dialog = Dialog::New; title = "New circular level"; break;
    case A::Open: case A::Save:
      listSlots();
      dialog = action == A::Open ? Dialog::Open : Dialog::Save;
      title = action == A::Open ? "Open level" : "Save level";
      break;
    case A::Guide: dialog = Dialog::Guide; title = "Editor's guide"; break;
    case A::Cancel: break;
    case A::Confirm: return act(pending_, pendingIndex_, true);
    case A::Create: case A::Read:
      if (action == A::Create) document = LevelEditor(Level(index));
      else if (!document.open(path(index))) { message = "Could not read level. Map unchanged."; break; }
      slot = action == A::Create ? 0 : index;
      tab = 0;
      pick = 1;
      erasing = false;
      refresh = true;
      return Result::Center;
    case A::Write: {
      auto file = path(index);
      std::error_code error;
      std::filesystem::create_directories(directory_, error);
      if (error || !document.save(file)) { message = "Could not write level file."; break; }
      slot = index;
      message = "Saved " + file.filename().string();
      break;
    }
    case A::Undo: refresh |= document.undo(); break;
    case A::Redo: refresh |= document.redo(); break;
    case A::Grid: grid = !grid; break;
    case A::Tab: tab = index; pick = 0; erasing = false; break;
    case A::Pick: pick = index; erasing = false; break;
    case A::Erase: erasing = !erasing; break;
    case A::Smaller: radius = std::max(0, radius - 1); break;
    case A::Larger: radius = std::min(3, radius + 1); break;
    case A::Menu: return Result::Menu;
    case A::Quit: return Result::Quit;
    case A::Test: {
      bool player = false, enemy = false;
      for (const auto& p : document.level().props()) {
        if (const auto* b = std::get_if<B>(&p.kind)) {
          player |= *b == B::Keep;
          enemy |= isHostileBuildingKind(*b);
        } else if (const auto* u = std::get_if<U>(&p.kind)) {
          enemy |= *u == U::ElderDragon;
        }
      }
      if (player && enemy) return Result::Play;
      message = "Need a Keep and a hostile camp or Dragon.";
      break;
    }
  }
  return Result::Stay;
}

EditorUI::Result EditorUI::key(const RRKeyEvent& e) {
  const auto k = e.keycode;
  if (dialog != Dialog::None) {
    if (k == RRKey_Escape) return act(A::Cancel);
    if (k >= '1' && k <= '6') {
      const int i = static_cast<int>(k - '1');
      if (dialog == Dialog::Open && !slots_[i].empty()) return act(A::Read, i + 1);
      if (dialog == Dialog::Save) return act(A::Write, i + 1);
      if (dialog == Dialog::New && i < static_cast<int>(std::size(Diameters))) return act(A::Create, Diameters[i]);
    }
    return Result::Stay;
  }
  if (e.state & ControlMask) {
    if (k == 'Z') return act(e.state & ShiftMask ? A::Redo : A::Undo);
    if (k == 'Y') return act(A::Redo);
    if (k == 'S') return slot && !(e.state & ShiftMask) ? act(A::Write, slot) : act(A::Save);
    if (k == 'O') return act(A::Open);
    if (k == 'N') return act(A::New);
  } else {
    if (k == RRKey_Escape) return act(erasing ? A::Erase : A::Menu);
    constexpr int count = static_cast<int>(std::size(Palette));
    if (k == RRKey_Tab) return act(A::Tab, (tab + (e.state & ShiftMask ? count - 1 : 1)) % count);
    if (k >= '1' && k - '1' < Palette[tab].tools.size()) return act(A::Pick, static_cast<int>(k - '1'));
    if (k == 'E') return act(A::Erase);
    if (k == 'G') return act(A::Grid);
    if (k == 'J' || k == '?') return act(A::Guide);
    if (k == '[') return act(A::Smaller);
    if (k == ']') return act(A::Larger);
  }
  return Result::Stay;
}

}  // namespace radiant