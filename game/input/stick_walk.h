// Ashley walks where the left stick points, and slowly while it is pushed lightly (psxport plan 0303).
#pragma once

class Core;

namespace vagrant::stick_walk {

// Wraps the field movement on the BATTLE generation; false when that image is not resident.
bool install(Core &core);

} // namespace vagrant::stick_walk
