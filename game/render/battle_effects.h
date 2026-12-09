// BATTLE's screen-space effects (scanlines, rain) drawn across the record canvas's margins.
#pragma once

class Core;

namespace vagrant::battle_effects {

// Wraps the scanline pass and the rain pass on the BATTLE generation; false when either refuses.
bool installBattleEffects(Core &core);

} // namespace vagrant::battle_effects
