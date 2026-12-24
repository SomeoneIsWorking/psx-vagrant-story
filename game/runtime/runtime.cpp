#include "runtime/runtime.h"

#include "boot/resident_facts.h"
#include "boot/resident_image.h"
#include "cd/cd_command.h"
#include "cd/cd_facts.h"
#include "core.h"
#include "execution/native_owners.h"
#include "frame/frame_driver.h"
#include "frame/vsync_facts.h"
#include "game.h"
#include "input/controls.h"
#include "platform_hle.h"
#include "render/battle_cards.h"
#include "render/battle_menu.h"
#include "runtime/session.h"
#include "title/settings.h"
#include "vagrant_menu_skin.h"

#include <lucent/log.h>

#include <cstdlib>
#include <iomanip>
#include <sstream>

namespace vagrant {
namespace {

bool matchesResidentHeader(const psx::cpu::PsxExeImage &image) {
  return image.entry == kResidentHeader.entry && image.globalPointer == kResidentHeader.globalPointer &&
         image.textAddress == kResidentHeader.textAddress && image.textBytes == kResidentHeader.textBytes &&
         image.stackBase == kResidentHeader.stackBase && image.stackOffset == kResidentHeader.stackOffset;
}

std::string headerMismatch(const psx::cpu::PsxExeImage &image) {
  std::ostringstream detail;
  detail << "SLUS_010.40 PS-X EXE header mismatch: entry=0x" << std::hex << std::uppercase << image.entry << ", text=0x"
         << image.textAddress << "+0x" << image.textBytes;
  return detail.str();
}

// CdSync is the stock body; CD_cw is the title's wrapper below, so the stock command entry stays unbound.
constexpr psx::cd::StockLibcd::Entries kLibcdEntries{.sync = cd::kCdSync};
// Passed because psxport reads it only out of a stock command entry.
constexpr psx::cd::StockCommandWorkArea kLibcdWorkArea{.lastPositionAddress = cd::kLastPosition,
                                                       .lastModeAddress = cd::kLastMode,
                                                       .lastCommandAddress = cd::kLastCommand,
                                                       .statusAddress = cd::kDriveStatus};

} // namespace

Runtime::Runtime()
    : vsync_({.entry = sync::kVSync, .queryCounter = sync::kVSyncQueryCounter}),
      libcd_(kLibcdEntries, kLibcdWorkArea, 0u), dmaCallbacks_(resident::kDmaCallbackTable) {
}

const Runtime &Runtime::from(const Core &core) {
  const auto *const runtime = dynamic_cast<const Runtime *>(&core.runtime);
  if (runtime == nullptr) {
    lucent::error("vagrant-runtime", "a Vagrant Story owner ran on a core with no Vagrant Story runtime");
    std::abort();
  }
  return *runtime;
}

psx::cpu::PsxExeLoadResult Runtime::admitExecutable(Core &core, std::span<const std::uint8_t> bytes) {
  const auto parsed = psx::cpu::parsePsxExeImage(bytes);
  if (!parsed.image.has_value()) {
    return {std::nullopt, {}, parsed.detail};
  }
  if (!matchesResidentHeader(parsed.image.value())) {
    return {std::nullopt, {}, headerMismatch(parsed.image.value())};
  }
  auto loaded = psx::cpu::loadTopLevelPsxExe(core, bytes, kResidentImageName);
  if (!loaded.identity.has_value()) {
    return loaded;
  }
  const psx::cpu::ImageIdentity residentImage = *loaded.identity;
  // The only registration site: `registerOverrides` runs before any image exists. The bytes are authenticated
  // by now, so a leaf that does not register is a defect in the owner table, not a refusable input.
  const auto registration = installResidentNativeOwners(core, residentImage);
  if (!registration) {
    lucent::error("vagrant-boot",
                  "resident generation {}/{} registered {} of {} native leaves, {} refused, first at '{}'",
                  residentImage.id,
                  residentImage.generation,
                  registration.installed,
                  registration.attempts,
                  registration.refused,
                  registration.refusedOwner);
    std::abort();
  }
  lucent::info(
      "vagrant-boot", "resident generation {}/{} owns its native leaves", residentImage.id, residentImage.generation);
  return loaded;
}

void Runtime::startProgram(Core &core) {
  session(core).residentPhase.begin(core);
}

void Runtime::registerOverrides(Game &game) {
  vsync_.bind(game);
  // The libapi DMA table: channel 4's slot body at 0x8001DE94 is the only clearer of the transfer flag at
  // 0x800377F0, which `_waitTransferAvailable` polls and `_initSound` parks in.
  dmaCallbacks_.bind(game);
  libcd_.bind(game);
  // libds is owed the sync callback the controller interrupt would deliver after CD_cw.
  game.platform_hle.bindStock(cd::kCdCommand, cd::handleCdCommand);
}

std::unique_ptr<psx::game::TitleSessionState> Runtime::createSession(Game &game) {
  return std::make_unique<Session>(game.core);
}

std::unique_ptr<psx::game::FrameDriver> Runtime::createFrameDriver(Game &game) {
  return std::make_unique<FrameDriver>(game);
}

void Runtime::deliverPad(Core &core, const psx::input::PadDelivery &delivery) {
  pad_.deliver(core, delivery);
}

psx::present::PresentationAspect AspectPolicy::presentationAspect(const Core &core) const {
  if (!session(core).overlayImages.resident(OverlayKind::Battle).has_value() || battle_cards::opaqueCardShown(core) ||
      battle_menu::screenShown(core)) {
    return psx::present::PresentationAspect::Standard4x3;
  }
  return psx::present::GuestWidescreenProjection::presentationAspect(core);
}

bool Runtime::analogPad() const {
  return rightStickCameraOn();
}

bool Runtime::hostOwnsRightStick() const {
  return rightStickCameraOn();
}

psx::input::CameraStickAxes Runtime::cameraStickAxes() const {
  return psx::input::CameraStickAxes::TurnAndTilt;
}

bool Runtime::mouseLook() const {
  return true;
}

psx::input::KeyLayout Runtime::keyLayout() const {
  return controls::keyLayout();
}

const psx::ui::MenuSkin *Runtime::menuSkin() const {
  return &vagrant_menu::skin;
}

psx::input::TouchLayout Runtime::touchLayout() const {
  return controls::touchLayout();
}

std::span<const psx::game::TitleIntSetting> Runtime::titleIntSettings() const {
  return vagrant::titleIntSettings();
}

const psx::present::GuestWidescreenProjection *Runtime::guestWidescreenProjection() const {
  return &widescreen_;
}

psx::present::ReplayFrame *Runtime::replayFrame(Core &core) {
  return &session(core).drawReplay.frame();
}

psx::state::NativeStatePort *Runtime::nativeState(Core &core) const {
  return &session(core).titleState;
}

bool Runtime::sealedFrameIsCut(Core &core) const {
  return session(core).drawReplay.cuts().takeSealed();
}

void Runtime::reportRun(Core &core) const {
  lucent::info("vagrant-boot",
               "guest-leg producer census: {} OT span(s), {} overflow(s); zero means the guest submitted no primitive",
               core.rsub.otAttr.spanCount(),
               core.rsub.otAttr.spanOverflow());
  session(core).drawReplay.actors().report();
}

} // namespace vagrant
