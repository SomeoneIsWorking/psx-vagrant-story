#include "input/stick_walk.h"

#include "core.h"
#include "execution/dynarec_dispatch.h"
#include "game.h"
#include "input/pad_facts.h"
#include "runtime/session.h"

#include <cmath>
#include <cstdint>

namespace vagrant::stick_walk {
namespace {

// Of 127. A resting stick stays inside the first; the walk goes over to a run and back at the other two.
constexpr double kResting = 31.0;
constexpr double kRuns = 84.0;
constexpr double kWalks = 74.0;

// The byte that leaves `part` (-1..1) of the way once the game has taken its dead zone off the axis.
std::uint8_t pastDeadZone(double part) {
  const long steps = std::lround(part * pad::kStickTravel);
  const long edge = steps > 0 ? pad::kStickDeadZone : steps < 0 ? -pad::kStickDeadZone : 0;
  return static_cast<std::uint8_t>(pad::kStickCentre + edge + steps);
}

// The game drops half of each axis before it takes the angle, so a stick up to 30 degrees off an axis walked straight
// along it, and a light push did nothing. It gets a full push at the stick's own angle instead, with its walk button
// held while the push is light. A digital pad's stick, which steers through the d-pad, walks the same way.
void moveOverride(Core *host) {
  Core &core = *host;
  constexpr const char *kOwner = "Vagrant field movement";
  const psx::input::AnalogSticks &held = core.game->pad.sticks;
  const double x = held.leftX - pad::kStickCentre;
  const double y = held.leftY - pad::kStickCentre;
  const double push = std::hypot(x, y);
  bool &walking = session(core).stickWalks;
  if (push <= kResting) {
    walking = true;
    dynarec::callOriginalToReturn(core, pad::kFieldMovement, kOwner);
    return;
  }
  walking = push < (walking ? kRuns : kWalks);

  const std::uint8_t mode = core.mem_r8(pad::kPortMode);
  const std::uint8_t stickX = core.mem_r8(pad::kPortLeftX);
  const std::uint8_t stickY = core.mem_r8(pad::kPortLeftY);
  const std::uint32_t buttons = core.mem_r32(pad::kHeldButtons);
  core.mem_w8(pad::kPortMode, pad::kModeAnalog);
  core.mem_w8(pad::kPortLeftX, pastDeadZone(x / push));
  core.mem_w8(pad::kPortLeftY, pastDeadZone(y / push));
  if (walking) {
    core.mem_w32(pad::kHeldButtons, buttons | pad::kHeldWalk);
  }
  dynarec::callOriginalToReturn(core, pad::kFieldMovement, kOwner);
  core.mem_w8(pad::kPortMode, mode);
  core.mem_w8(pad::kPortLeftX, stickX);
  core.mem_w8(pad::kPortLeftY, stickY);
  core.mem_w32(pad::kHeldButtons, buttons);
}

} // namespace

bool install(Core &core) {
  return dynarec::installNativeOverride(core, pad::kFieldMovement, "Vagrant field movement", moveOverride);
}

} // namespace vagrant::stick_walk
