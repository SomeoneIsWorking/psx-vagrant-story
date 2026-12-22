// The save and load menus' memory card slot question, answered for the player: the port has one card, which both of the
// game's slots read (docs/plans/0068-saves-without-memory-cards.md).
#pragma once

#include <cstdint>

class Core;

namespace vagrant::card_slot {

// The overlays that hold the two menus.
inline constexpr std::uint32_t kTitleBase = 0x80068800u;
inline constexpr std::uint32_t kMenuBase = 0x80102800u; // MENU7.PRG, the pause menu's Data page and the container

// Overrides the two menus of the overlay just published at `base`; nothing when another overlay is there.
void install(Core &core, std::uint32_t base);

} // namespace vagrant::card_slot
