// BATTLE's full-screen GIM cards (staff credits, game over): 320-wide pictures with VRAM beside them.
#pragma once

class Core;

namespace vagrant::battle_cards {

// A visible, loaded GIM whose picture fills the 4:3 screen; nothing of it is drawn beside that, so the margins would
// show the room's sky. One with a background colour around its picture goes on over the margins (drawCardOverride).
// Only meaningful while BATTLE is the published overlay.
// A card that still mixes with the picture before it does not count: the room beside it fades with it.
bool opaqueCardShown(const Core &core);

// A visible card mixes with the last displayed picture on its way in or out.
bool crossfading(const Core &core);

// Gives the crossfade func_800CC600 the columns beside the 4:3 screen; false when BATTLE is not resident.
bool installBattleCards(Core &core);

} // namespace vagrant::battle_cards
