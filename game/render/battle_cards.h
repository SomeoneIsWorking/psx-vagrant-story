// BATTLE's full-screen GIM cards (staff credits, game over): 320-wide pictures with VRAM beside them.
#pragma once

class Core;

namespace vagrant::battle_cards {

// A visible, loaded GIM that fills the 4:3 screen, with its picture or with its background colour around it; nothing of
// it is drawn beside that, so the margins would show the room's sky.
// Only meaningful while BATTLE is the published overlay.
bool opaqueCardShown(const Core &core);

} // namespace vagrant::battle_cards
