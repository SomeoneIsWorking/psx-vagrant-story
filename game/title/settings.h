// The settings Vagrant Story adds to the settings menu, read through the config owner.
#pragma once

#include "title_settings.h"

#include <span>

namespace vagrant {

// PSXPORT_VAGRANT_RIGHT_STICK_CAMERA: the right stick turns the camera instead of reaching the guest; 0 in a
// comparison run.
bool rightStickCameraOn();

std::span<const psx::game::TitleIntSetting> titleIntSettings();

} // namespace vagrant
