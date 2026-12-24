// options_menu.h - the game's Options entries open the port's menu (assets/menu, docs/plans/0072): Options in the pause
// menu's command list, and in the title menu Options, where Vibration stood, and Sound, which opens it on its Sound
// page.
#pragma once

class Core;

namespace vagrant::options_menu {

// On the published TITLE and BATTLE; false names an entry that took no override.
bool installTitle(Core &core);
bool installBattle(Core &core);

// At a frame start, before the guest turn: the title does not leave for its demo behind the open menu.
void frameStart(Core &core);

} // namespace vagrant::options_menu
