// BATTLE's full-screen GIM cards (staff credits, game over): 320-wide pictures with VRAM beside them.
#pragma once

class Core;

namespace vagrant::battle_cards {

// A visible, loaded GIM that fills the 4:3 screen, with its picture or with its background colour around it; nothing of
// it is drawn beside that, so the margins would show the room's sky.
// Only meaningful while BATTLE is the published overlay.
// A card that still mixes with the picture before it does not count: the room beside it fades with it.
bool opaqueCardShown(const Core &core);

// A visible card mixes with the last displayed picture on its way in or out.
bool crossfading(const Core &core);

// Gives the crossfade func_800CC600 the columns beside the 4:3 screen; false when BATTLE is not resident.
bool installBattleCards(Core &core);

} // namespace vagrant::battle_cards
