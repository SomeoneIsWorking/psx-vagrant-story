// BATTLE's HUD at the sides of the drawn picture.
#pragma once

class Core;

namespace vagrant::battle_hud {

// Under a widening each HUD element at a side of the 320-column picture stands at that side of the drawn one: the HP,
// MP and RISK gauges, the body figure, the mode mark, the minimap, the chain and timing words, the change marks, the
// body part names while aiming and the arrow to a target off screen. The status icons, the quick menu, the battle timer
// and the message boxes are at the centre and stay. False when one refuses the BATTLE generation.
bool installBattleHud(Core &core);

} // namespace vagrant::battle_hud
