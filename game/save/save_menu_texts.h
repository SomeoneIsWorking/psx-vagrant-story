// The save and load menus' texts in words about saved games instead of memory cards
// (docs/plans/0068-saves-without-memory-cards.md, step 3).
#pragma once

#include <cstdint>

class Core;

namespace vagrant::save_menu {

// Rewords the text table the overlay loaded from MENU/MCMAN.BIN, which `tablePointer` holds the address of.
void rewordTexts(Core &core, std::uint32_t tablePointer);

} // namespace vagrant::save_menu
