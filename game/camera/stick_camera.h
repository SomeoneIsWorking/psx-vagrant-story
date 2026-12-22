// The right stick and the mouse turn and tilt BATTLE's follow camera and free look through the game's own camera
// angles.
#pragma once

class Core;

namespace vagrant::stick_camera {

// Wraps the orbit input and free look on the BATTLE generation; false when that image is not resident.
bool installStickCamera(Core &core);

} // namespace vagrant::stick_camera
