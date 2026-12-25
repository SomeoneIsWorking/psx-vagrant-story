// BATTLE's motion blur (func_8007D734), which draws the last picture back over the new one, in the canvas margins.
#pragma once

class Core;

namespace vagrant::motion_blur {

// Replaces the blur on the BATTLE generation that owns it; false when that image is not resident.
bool installMotionBlur(Core &core);

} // namespace vagrant::motion_blur
