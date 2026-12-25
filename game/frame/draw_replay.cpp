#include "frame/draw_replay.h"

#include "core.h"
#include "execution/dynarec_dispatch.h"
#include "frame/battle_draw_facts.h"
#include "game.h"
#include "gte_registers.h"
#include "render/battle_packets.h"
#include "runtime/session.h"

#include <cmath>
#include <lucent/log.h>
#include <optional>

namespace vagrant {
namespace {

using psx::present::Motion;
using psx::present::MotionField;

// vs_camera_t (rood-reverse src/include/scratch.h): position and lookAt x, y, z, then angles.vz, the roll.
constexpr std::array<MotionField, 7> kCameraFields{{
    {.offset = 0x00u, .motion = Motion::Linear},
    {.offset = 0x04u, .motion = Motion::Linear},
    {.offset = 0x08u, .motion = Motion::Linear},
    {.offset = 0x10u, .motion = Motion::Linear},
    {.offset = 0x14u, .motion = Motion::Linear},
    {.offset = 0x18u, .motion = Motion::Linear},
    {.offset = 0x28u, .motion = Motion::Angle12Low},
}};

void drawTailOverride(Core *core) {
  DrawReplay &owner = session(*core).drawReplay;
  // The replay itself enters here.
  if (const std::optional<float> t = owner.frame().replaying()) {
    owner.blendZoom(*core, *t);
  } else {
    owner.cuts().atDrawTail();
    owner.frame().beforeDraw(*core);
    owner.keepZoom(*core);
  }
  dynarec::callOriginalToReturn(*core, battle_draw::kDrawTail, "Vagrant battle draw tail");
}

void modelPassOverride(Core *core) {
  DrawReplay &owner = session(*core).drawReplay;
  battle_packets::makeRoom(*core);
  owner.actors().openPass(owner.frame().replaying());
  dynarec::callOriginalToReturn(*core, battle_draw::kModelPass, "Vagrant battle model pass");
  owner.actors().closePass();
}

void rootTransformOverride(Core *core) {
  ActorMotion &actors = session(*core).drawReplay.actors();
  if (actors.passOpen()) {
    battle_packets::makeRoom(*core);
  }
  actors.atRootTransform(*core, core->r[psx::cpu::kA0]);
  dynarec::callOriginalToReturn(*core, battle_draw::kRootTransform, "Vagrant model root transform");
}

// A replay declares nothing: it redraws a frame the logic already ran.
void declareCut(Core &core, const char *site) {
  DrawReplay &owner = session(core).drawReplay;
  if (!owner.frame().replaying()) {
    lucent::debug("vagrant-cut", "{} placed the camera at field {}", site, core.game->timing.displayField());
    owner.cuts().declare();
  }
}

void cameraCommandOverride(Core *core) {
  const std::uint32_t kind = core->mem_r8(core->r[psx::cpu::kA0]) & battle_draw::kCameraCommandKind;
  if (kind == battle_draw::kCameraCommandPlace) {
    declareCut(*core, "the event camera command");
  }
  dynarec::callOriginalToReturn(*core, battle_draw::kCameraCommand, "Vagrant event camera command");
}

void followCameraSwitchOverride(Core *core) {
  if (core->mem_r8(battle_draw::kFollowCamera) != (core->r[psx::cpu::kA0] & 0xFFu)) {
    declareCut(*core, "the follow camera switch");
  }
  dynarec::callOriginalToReturn(*core, battle_draw::kFollowCameraSwitch, "Vagrant follow camera switch");
}

// The original; an owner only so that a replay can leave the call to the real frame (DrawSection).
template <std::uint32_t Address> void realFrameOverride(Core *core) {
  dynarec::callOriginalToReturn(*core, Address, "Vagrant step of the real frame");
}

} // namespace

DrawReplay::DrawReplay() : frame_(section_, tracks_) {
  tracks_[0] = {.name = "camera", .address = battle_draw::kCamera, .fields = kCameraFields};
}

void DrawReplay::keepZoom(Core &core) {
  zoom_ = core.gte().readControl(psx::gte::kH);
}

void DrawReplay::blendZoom(Core &core, float t) const {
  const auto from = static_cast<float>(zoom_);
  const auto to = static_cast<float>(core.gte().readControl(psx::gte::kH));
  core.gte().writeControl(psx::gte::kH, static_cast<std::uint32_t>(std::lround(from + (to - from) * t)));
}

bool DrawReplay::install(Core &core) {
  return dynarec::installNativeOverride(core, battle_draw::kDrawTail, "Vagrant battle draw tail", drawTailOverride) &&
         dynarec::installNativeOverride(core,
                                        battle_draw::kTextureAnimation,
                                        "Vagrant battle texture animation",
                                        realFrameOverride<battle_draw::kTextureAnimation>) &&
         dynarec::installNativeOverride(
             core, battle_draw::kCameraCommand, "Vagrant event camera command", cameraCommandOverride) &&
         dynarec::installNativeOverride(
             core, battle_draw::kFollowCameraSwitch, "Vagrant follow camera switch", followCameraSwitchOverride) &&
         dynarec::installNativeOverride(
             core, battle_draw::kRootTransform, "Vagrant model root transform", rootTransformOverride) &&
         dynarec::installNativeOverride(core, battle_draw::kModelPass, "Vagrant battle model pass", modelPassOverride);
}

bool DrawReplay::installResident(Core &core, psx::cpu::ImageIdentity residentImage) {
  const auto install = [&core, residentImage](std::uint32_t address, const char *name, dynarec::Override function) {
    return dynarec::installNativeOverride(core, address, name, function, residentImage);
  };
  using namespace battle_draw;
  return install(kPlayTableEffect, "Vagrant sound effect of the table", realFrameOverride<kPlayTableEffect>) &&
         install(kPlayBankEffect, "Vagrant sound effect of a bank", realFrameOverride<kPlayBankEffect>) &&
         install(kStopEffects, "Vagrant stop of sound effects", realFrameOverride<kStopEffects>) &&
         install(kEffectVolume, "Vagrant sound effect volume", realFrameOverride<kEffectVolume>) &&
         install(kLoadImage, "Vagrant libgpu LoadImage", realFrameOverride<kLoadImage>);
}

} // namespace vagrant
