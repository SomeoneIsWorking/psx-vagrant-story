#include "render/battle_menu.h"

#include "render/battle_cards.h"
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
// D_800F4EA0: 0x200 the game itself opened the menu, 0x400 it is the container's save. MENU7 opened so is Game Over.
inline constexpr std::uint32_t kMenuOrigin = 0x800F4EA0u;
inline constexpr std::uint32_t kOriginMask = 0x600u;
inline constexpr std::uint32_t kOpenedByGame = 0x200u;
inline constexpr std::uint32_t kGameOverMenu = 7u;
// D_800F190C: vs_battle_exec draws the room; func_8008A4DC clears it once a screen stands in front.
inline constexpr std::uint32_t kRoomDrawn = 0x800F190Cu;

// vs_battle_submenuStates[7]: vs_menu7_gameOver shows its choices from state 2 on.
inline constexpr std::uint32_t kGameOverState = 0x800F4E77u;
inline constexpr std::uint32_t kGameOverChoices = 2u;

// The room Ashley died in still stands, or fades under the Game Over card.
bool roomBeforeGameOver(const Core &core, std::uint32_t menu) {
  return menu == kGameOverMenu && (render::readGuest<4>(core, kMenuOrigin) & kOriginMask) == kOpenedByGame &&
         (render::readGuest<4>(core, kRoomDrawn) != 0u ||
          render::readGuest<1>(core, kGameOverState) < kGameOverChoices || battle_cards::crossfading(core));
}

} // namespace

bool screenShown(const Core &core) {
  const std::uint32_t menu = render::readGuest<1>(core, kCurrentMenu) & kMenuMask;
  return menu != 0u && menu < kMenuClosing && !roomBeforeGameOver(core, menu);
}

} // namespace vagrant::battle_menu
