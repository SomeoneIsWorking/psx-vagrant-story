// Start skips a room transition's fade through BATTLE's own fade step.
#pragma once

class Core;

namespace vagrant::room_fade_skip {

// Wraps drawScreenTransition on the BATTLE generation; false when that image is not resident.
bool installRoomFadeSkip(Core &core);

} // namespace vagrant::room_fade_skip
