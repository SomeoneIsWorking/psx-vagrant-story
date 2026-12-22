#include "camera/stick_camera.h"

#include "camera/camera_facts.h"
#include "core.h"
#include "execution/dynarec_dispatch.h"
#include "frame/location_warp.h"
#include "game.h"
#include "host_input.h"
#include "runtime/session.h"
#include "title/settings.h"

#include <algorithm>

namespace vagrant::stick_camera {
namespace {

// The right stick, -1..1 an axis past its dead zone; +x right, +y down.
struct StickTurn {
  double x = 0.0;
  double y = 0.0;
};

StickTurn stickTurn(const Core &core) {
  if (!rightStickCameraOn()) {
    return {};
  }
  const psx::input::StickAxes stick = core.game->pad.rightStick();
  return {psx::input::stickDeflection(stick.x), psx::input::stickDeflection(stick.y)};
}

// The mouse's angle steps this pad frame; taken where the camera reads its input, so a locked camera drops them.
psx::input::MouseSteps mouseTurn(Core &core) {
  return session(core).mouseTurn.take(core.game->pad.mouseLook(), camera::kMouseStepsPerCount);
}

std::int32_t scaled(double deflection, std::int32_t topSpeed) {
  return static_cast<std::int32_t>(deflection * topSpeed);
}

bool orbitInputLocked(Core &core) {
  const std::uint32_t loopState = core.mem_r32(LocationWarp::kBattleLoopState);
  const std::uint32_t mode = core.mem_r32(camera::kCameraMode);
  return loopState == camera::kLoopStateEvent ||
         (loopState == camera::kLoopStateCamera &&
          (mode == camera::kLockedCameraModeA || mode == camera::kLockedCameraModeB));
}

std::int32_t readAngle(Core &core, std::uint32_t address) {
  return static_cast<std::int32_t>(core.mem_r32(address));
}

void writeAngle(Core &core, std::uint32_t address, std::int32_t angle) {
  core.mem_w32(address, static_cast<std::uint32_t>(angle));
}

// Turns at L1/R1's top speed at full deflection; tilts as free look does, between the room script's pitches. A turn
// L1/R1 started finishes first, and the angles stay where the stick or the mouse leaves them.
void orbitInputOverride(Core *host) {
  Core &core = *host;
  dynarec::callOriginalToReturn(core, camera::kOrbitInput, "Vagrant camera orbit input");
  const psx::input::MouseSteps mouse = mouseTurn(core);
  if (core.mem_r32(camera::kTurnInFlight) != 0u || orbitInputLocked(core)) {
    return;
  }
  const StickTurn turn = stickTurn(core);
  const std::int32_t yawStep = scaled(turn.x, camera::kOrbitTopSpeed) + mouse.x;
  if (yawStep != 0) {
    writeAngle(core, camera::kYaw, (readAngle(core, camera::kYaw) + yawStep) & camera::kAngleMask);
  }
  const std::int32_t pitchStep = scaled(turn.y, camera::kLookTopSpeed) + mouse.y;
  if (pitchStep != 0) {
    // Stick or mouse up lowers the camera toward the horizon, which looks up.
    const std::int32_t pitch = readAngle(core, camera::kPitch);
    const std::int32_t highest = std::min(camera::kRoomPitchHighest, pitch);
    const std::int32_t lowest = std::max(camera::kRoomPitchLowest, pitch);
    writeAngle(core, camera::kPitch, std::clamp(pitch - pitchStep, highest, lowest));
  }
}

// Adds the right stick and the mouse to free look's own turn at the D-pad's speed at full deflection, so it turns as
// fast as the left stick; stick up looks up. The original clamps the pitch and aims.
void firstPersonLookOverride(Core *host) {
  Core &core = *host;
  const StickTurn turn = stickTurn(core);
  const psx::input::MouseSteps mouse = mouseTurn(core);
  const std::int32_t yawStep = scaled(turn.x, camera::kLookPadSpeed) + mouse.x;
  const std::int32_t pitchStep = scaled(turn.y, camera::kLookPadSpeed) + mouse.y;
  if (yawStep != 0 || pitchStep != 0) {
    writeAngle(core, camera::kYaw, (readAngle(core, camera::kYaw) + yawStep) % camera::kFullTurn);
    writeAngle(core, camera::kPitch, (readAngle(core, camera::kPitch) - pitchStep) % camera::kFullTurn);
  }
  dynarec::callOriginalToReturn(core, camera::kFirstPersonLook, "Vagrant free look");
}

} // namespace

bool installStickCamera(Core &core) {
  return dynarec::installNativeOverride(core, camera::kOrbitInput, "Vagrant camera orbit input", orbitInputOverride) &&
         dynarec::installNativeOverride(core, camera::kFirstPersonLook, "Vagrant free look", firstPersonLookOverride);
}

} // namespace vagrant::stick_camera
