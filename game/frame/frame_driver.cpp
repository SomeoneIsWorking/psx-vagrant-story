#include "frame/frame_driver.h"

#include "core.h"
#include "execution/dynarec_dispatch.h"
#include "game.h"
#include "logic_frame.h"
#include "runtime/session.h"
#include "title/game_options.h"
#include "ui/options_menu.h"

#include <cstdlib>
#include <lucent/log.h>
#include <utility>

namespace vagrant {
namespace {

void serviceAudio(Core &core) {
  core.game->spu_audio.frame();
}

void present(Core &core, std::uint32_t fields) {
  core.game->presentation.commit(&core, static_cast<int>(fields));
}

void serviceLibDs(Core &core) {
  session(core).libDsField.serviceField(core);
}

void resumePhases(Core &core) {
  Session &owners = session(core);
  owners.titleSplash.advanceAfterField(core);
  owners.residentPhase.advanceAfterField(core);
}

} // namespace

FrameDriver::Services FrameDriver::productionServices() {
  return {
      .audio = serviceAudio,
      .present = present,
      .libDs = serviceLibDs,
      .resumeResident = resumePhases,
      .call4 = dynarec::callReturning4,
  };
}

FrameDriver::FrameDriver(Game &game) : FrameDriver(game, productionServices()) {
}

FrameDriver::FrameDriver(Game &game, Services services) : game_(game), services_(services), warp_(services.call4) {
  requireServices(services_);
}

void FrameDriver::requireServices(const Services &services) {
  if (services.audio && services.present && services.libDs && services.resumeResident && services.call4) {
    return;
  }
  lucent::error("vagrant-frame", "the frame driver requires every field service");
  std::abort();
}

std::string FrameDriver::armWarp(const LocationWarp::Target &target, std::string name) {
  return warp_.arm(target, std::move(name));
}

void FrameDriver::stepFrame(Core &core, std::uint32_t frame) {
  // Host frame index for diagnostics and audio; never touches the guest VBlank counter at 0x80032114.
  psx::frame::LogicFrame::begin(game_, frame);
  game_.timing.frameTick();

  // The fields of the last step's guest VSync(n) (vs_main_gametimeUpdate passes BATTLE's tick speed), or of a turn
  // that ran out without one.
  const std::uint32_t fields = game_.timing.takeStepFields();
  // The sound driver (Sound_MainLoop) runs from root counter 2's event at 240 Hz; each field delivers its share of
  // the step's counter interrupts before that field's audio.
  const std::uint32_t ticks = game_.timing.takeRootCounter2Interrupts();
  for (std::uint32_t field = 0; field < fields; ++field) {
    for (std::uint32_t tick = ticks * field / fields; tick < ticks * (field + 1u) / fields; ++tick) {
      game_.hle.deliverEvent(EV_CLASS_RCNT2, EV_SPEC_INT);
    }
    services_.audio(core);
  }
  // The guest drew the last step's pass on the device; this is its one presentation.
  services_.present(core, fields);

  // Service the CD IRQ guest callback at this boundary; not a VBlank delivery.
  if ((core.pending_work & Core::PW_IRQ) != 0) {
    game_.hle.irqPoll(&core);
  }
  // The libds status tick ran from the guest VBlank callback, once per field.
  for (std::uint32_t field = 0; field < fields; ++field) {
    services_.libDs(core);
  }

  if (warp_.armed()) {
    const Session &owners = session(core);
    const bool battleAtField =
        owners.overlayImages.resident(OverlayKind::Battle).has_value() && owners.execTitleTail.suspendedAtField();
    (void)warp_.apply(core, battleAtField);
  }

  followGameOptions(core);
  options_menu::frameStart(core);

  // Resume the resident/TITLE/BATTLE phases after the field; their GPU work commits on the next field.
  services_.resumeResident(core);
}

} // namespace vagrant
