// BATTLE's in-game menu screens (Status, Equip, Data, Options, Quick Manual): 2D screens authored for 320x224.
#pragma once

class Core;

namespace vagrant::battle_menu {

// A menu screen of MENU?.PRG is up: the command list (menu 0) and the closed or closing states are not.
// Only meaningful while BATTLE is the published overlay.
bool screenShown(const Core &core);

} // namespace vagrant::battle_menu
