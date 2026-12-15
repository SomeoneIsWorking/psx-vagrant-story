#include "render/room_fade_skip.h"

#include "core.h"
#include "execution/dynarec_dispatch.h"

#include <cstdint>

namespace vagrant::room_fade_skip {
namespace {

// drawScreenTransition (146C.c) draws the fade at its alpha, then steps the alpha by the speed: a warp out (steps 1
// and 2) ends at 255, which ends vs_battle_exec's room loop; the warp in (step 4) ends at 0 and returns to step 0.
constexpr std::uint32_t kDrawScreenTransition = 0x8006D0A4u;
constexpr std::uint32_t kTransitionStep = 0x800F1A48u;  // vs_battle_screenTransitionStep
constexpr std::uint32_t kTransitionSpeed = 0x800F1AA8u; // vs_battle_screenTransitionSpeed
constexpr std::uint32_t kButtonsPressed = 0x8005E1D0u;  // vs_main_buttonsPressed
constexpr std::uint32_t kStart = 1u << 11u;              // PADstart
constexpr std::uint32_t kWarpOutToMap = 1u;
constexpr std::uint32_t kWarpOutToZone = 2u;
constexpr std::uint32_t kWarpIn = 4u;
// The speed the script skip's own fade out takes (startScreenTransitionOut(0, 0xFF, 0)): the fade ends on this step.
constexpr std::uint32_t kSkipSpeed = 0xFFu;

// Only a warp's fades: vs_battle_exec reads no field input during steps 1, 2 and 4, so Start is free there. A script's
// fades (steps 5 and 7) run under the field's input, where Start is free look or the scene's own skip. Start sets the
// warp's speed, which the warp in keeps, so a skipped warp out also takes its warp in at once.
void drawScreenTransitionOverride(Core *core) {
  Core &c = *core;
  const std::uint32_t step = c.mem_r32(kTransitionStep);
  const bool warping = step == kWarpOutToMap || step == kWarpOutToZone || step == kWarpIn;
  if (warping && (c.mem_r32(kButtonsPressed) & kStart) != 0u) {
    c.mem_w32(kTransitionSpeed, kSkipSpeed);
  }
  dynarec::callOriginalToReturn(c, kDrawScreenTransition, "Vagrant BATTLE room fade");
}

} // namespace

bool installRoomFadeSkip(Core &core) {
  return dynarec::installNativeOverride(core, kDrawScreenTransition, "Vagrant BATTLE room fade skip",
                                        drawScreenTransitionOverride);
}

} // namespace vagrant::room_fade_skip
