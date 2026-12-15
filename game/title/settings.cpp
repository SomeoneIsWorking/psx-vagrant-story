#include "title/settings.h"

#include "enhancement_gate.h"

#include <array>

namespace vagrant {
namespace {

psx::config::Var<long> cvRightStickCamera("PSXPORT_VAGRANT_RIGHT_STICK_CAMERA", 1, psx::config::kSaved);
const psx::config::Registration kRegistration{cvRightStickCamera};

const std::array<const char *, 2> kOffOn{"Off", "On"};

const std::array<psx::game::TitleIntSetting, 1> kTitleIntSettings{{
    {.id = "right_stick_camera",
     .label = "Right-stick camera",
     .unit = "",
     .var = &cvRightStickCamera,
     .range = {.min = 0, .max = 1, .step = 1},
     .labels = kOffOn},
}};

} // namespace

bool rightStickCameraOn() {
  return psx::config::enh_int(cvRightStickCamera) != 0;
}

std::span<const psx::game::TitleIntSetting> titleIntSettings() {
  return kTitleIntSettings;
}

} // namespace vagrant
