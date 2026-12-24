// controls.h — Vagrant Story's controls: keyboard and mouse, controller, and touch screen. docs/controls.md gives the
// reasons.
#pragma once

#include "key_layout.h"
#include "touch_layout.h"

namespace vagrant::controls {

psx::input::KeyLayout keyLayout();
psx::input::TouchLayout touchLayout();

} // namespace vagrant::controls
