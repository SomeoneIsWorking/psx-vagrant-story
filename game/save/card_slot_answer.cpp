#include "save/card_slot_answer.h"

#include "core.h"
#include "execution/dynarec_dispatch.h"
#include "resumable_guest_call.h"
#include "runtime/session.h"
#include "save/save_menu_texts.h"

#include <cstdlib>
#include <lucent/log.h>
#include <string_view>

namespace vagrant::card_slot {
namespace {

// `vs_main_buttonsPressed`, after the game's own button mapping.
constexpr std::uint32_t kButtonsPressed = 0x8005E1D0u;
constexpr std::uint32_t kConfirm = 0x20u; // PADRright
constexpr std::uint32_t kCancel = 0x40u;  // PADRdown

// A row of the menus (`vs_FileMenuElements`): row 1 is slot 1, the heading over the saves, and row 2 is slot 2.
constexpr std::uint32_t kRowBytes = 52u;
constexpr std::uint32_t kRowTarget = 8u;   // `targetPosition`, where the row slides to
constexpr std::uint16_t kOffScreen = 320u; // where a row starts and leaves

// A menu's guest entry, its static `state`, and the values of it that matter here (rood-reverse
// src/MENU/showSaveMenu.h, loadFileMenu.h).
struct SlotMenu {
  std::string_view image;
  std::uint32_t base;
  std::uint32_t entry;
  std::uint32_t state;
  std::uint32_t texts;     // `textTable`
  std::uint32_t rows;      // `fileMenuElements`
  std::uint8_t secondSlot; // puts slot 2's row beside the screen
  std::uint8_t askSlot;    // waits for a button on slot 1 or 2
  std::uint8_t fileList;   // the chosen slot's saves
  std::uint8_t slotsAgain; // where backing out of the saves leads
};

constexpr SlotMenu kTitleSave{
    "TITLE.PRG", kTitleBase, 0x8006E00Cu, 0x800DC923u, 0x800DEAC0u, 0x800DEB18u, 4u, 6u, 7u, 3u};
constexpr SlotMenu kTitleLoad{
    "TITLE.PRG", kTitleBase, 0x8006CABCu, 0x800DC8E0u, 0x800DEAC0u, 0x800DEB18u, 2u, 4u, 5u, 1u};
constexpr SlotMenu kMenuSave{
    "MENU7.PRG", kMenuBase, 0x80107268u, 0x8010AAEBu, 0x8010ADF8u, 0x8010AE50u, 4u, 6u, 7u, 3u};
constexpr SlotMenu kMenuLoad{
    "MENU7.PRG", kMenuBase, 0x801081DCu, 0x8010AB00u, 0x8010ADF8u, 0x8010AE50u, 2u, 4u, 5u, 1u};

// Over as many turns as it takes: packing a save runs longer than one field.
void callMenu(Core &core, const SlotMenu &menu) {
  psx::cpu::callOriginalResumingToReturn(core, "Vagrant card slot menu", menu.entry, core.r[31]);
}

// Presses the menu's own button at the slot question: confirm on the way in, cancel once the player backed out of the
// saves, so backing out leaves the menu instead of opening the saves again.
template <const SlotMenu &menu> void answerSlot(Core *host) {
  Core &core = *host;
  bool &backingOut = session(core).cardSlotBackingOut;
  if (core.r[4] != 0u) { // the menu opens
    backingOut = false;
    save_menu::rewordTexts(core, menu.texts);
    callMenu(core, menu);
    return;
  }
  const std::uint8_t before = core.mem_r8(menu.state);
  if (before == menu.askSlot) {
    const std::uint32_t pressed = core.mem_r32(kButtonsPressed);
    core.mem_w32(kButtonsPressed, backingOut ? kCancel : kConfirm);
    callMenu(core, menu);
    core.mem_w32(kButtonsPressed, pressed);
    return;
  }
  callMenu(core, menu);
  if (before == menu.secondSlot) {
    core.mem_w16(menu.rows + kRowBytes * 2u + kRowTarget, kOffScreen);
  }
  if (before == menu.fileList && core.mem_r8(menu.state) == menu.slotsAgain) {
    backingOut = true;
    core.mem_w8(menu.state, menu.askSlot); // the slot rows are off the screen already; they do not come back
  }
}

struct Binding {
  const SlotMenu &menu;
  void (*answer)(Core *);
};
constexpr Binding kBindings[]{{kTitleSave, answerSlot<kTitleSave>},
                              {kTitleLoad, answerSlot<kTitleLoad>},
                              {kMenuSave, answerSlot<kMenuSave>},
                              {kMenuLoad, answerSlot<kMenuLoad>}};

} // namespace

void install(Core &core, std::uint32_t base) {
  for (const Binding &binding : kBindings) {
    if (binding.menu.base != base) {
      continue;
    }
    const auto identity = core.imageCatalog().resolve(binding.menu.entry);
    const auto image = identity ? core.imageCatalog().describe(*identity) : std::nullopt;
    if (!image || image->name != binding.menu.image) {
      continue;
    }
    if (!dynarec::installNativeOverride(core, binding.menu.entry, "Vagrant card slot menu", binding.answer)) {
      lucent::error("vagrant-owners", "{} card slot menu 0x{:08X} was not installed", image->name, binding.menu.entry);
      std::abort();
    }
  }
}

} // namespace vagrant::card_slot
