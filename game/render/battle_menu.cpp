#include "render/battle_menu.h"

#include "render/guest_ram.h"

#include "core.h"

#include <cstdint>

namespace vagrant::battle_menu {

namespace {

// rood-reverse BATTLE.PRG `vs_battle_menuState.currentMenu` (battleUi.h vs_MenuState, first byte): bits 0-5 the menu,
// 0 the command list, 0x1F closing, 0x3F none; bit 6 marks a menu opened from the main menu.
inline constexpr std::uint32_t kCurrentMenu = 0x800F51C0u;
inline constexpr std::uint32_t kMenuMask = 0x3Fu;
inline constexpr std::uint32_t kMenuClosing = 0x1Fu;

} // namespace

bool screenShown(const Core &core) {
  const std::uint32_t menu = render::readGuest<1>(core, kCurrentMenu) & kMenuMask;
  return menu != 0u && menu < kMenuClosing;
}

} // namespace vagrant::battle_menu
