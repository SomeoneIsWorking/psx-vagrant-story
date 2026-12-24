// The game's own options as settings of the port's menu (docs/plans/0072). The player's settings file owns them, and
// the game's values follow it whatever a loaded save put there.
#pragma once

#include "title_settings.h"

#include <array>

class Core;

namespace vagrant {

std::array<psx::game::TitleIntSetting, 8> gameOptionSettings();

// At a frame start, before the guest turn: gives the game each option where its own differs.
void followGameOptions(Core &core);

} // namespace vagrant
