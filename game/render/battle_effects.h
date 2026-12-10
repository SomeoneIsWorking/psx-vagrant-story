// BATTLE's screen-space effects (scanlines, rain, snow, embers, dust) drawn across the record canvas's margins.
#pragma once

class Core;

namespace vagrant::battle_effects {

// Owns the scanline pass and the four room particle passes on the BATTLE generation; false when one refuses.
bool installBattleEffects(Core &core);

} // namespace vagrant::battle_effects
