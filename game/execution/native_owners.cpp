#include "execution/native_owners.h"

#include "boot/game_heap.h"
#include "boot/resident_facts.h"
#include "camera/stick_camera.h"
#include "cd/cd_facts.h"
#include "cd/disk_loads.h"
#include "cd/ds_control.h"
#include "core.h"
#include "execution/dynarec_dispatch.h"
#include "frame/draw_replay.h"
#include "images/battle_transfer.h"
#include "images/title_transfer.h"
#include "input/stick_walk.h"
#include "render/battle_cards.h"
#include "render/battle_cull.h"
#include "render/battle_effects.h"
#include "render/battle_hud.h"
#include "render/battle_projection.h"
#include "render/battle_sky.h"
#include "render/motion_blur.h"
#include "runtime/session.h"
#include "save/card_slot_answer.h"
#include "ui/options_menu.h"

#include <cstdlib>
#include <lucent/log.h>

namespace vagrant {
namespace {

// Runs the native allocator initialiser, then the original guest body for the rest of the function.
void initHeapOverride(Core *core) {
  const auto image = core->imageCatalog().resolve(heap::kInitHeap);
  heap::initHeap(core);
  if (!image) {
    lucent::warn("vagrant-heap",
                 "vs_main_initHeap ran with no active image at 0x{:08X}, so no original guest body was "
                 "reachable; the native free-list seed is in place and the guest's own remaining work "
                 "in that function did not run",
                 heap::kInitHeap);
    return;
  }
  const psx::cpu::NativeKey key{*image, heap::kInitHeap};
  // Resume across host turns if the original body needs more than one.
  const psx::cpu::ExecutionResult result = dynarec::callOriginalResuming(*core, key);
  if (result.reason == psx::cpu::ExecutionExitReason::GuestReturn) {
    return;
  }
  lucent::error("vagrant-heap",
                "vs_main_initHeap: the original guest body at 0x{:08X} exited as {} at 0x{:08X} after {} "
                "cycles instead of returning; the native free-list seed is not a substitute for the "
                "rest of that function",
                heap::kInitHeap,
                psx::cpu::executionExitName(result.reason),
                result.guestPc,
                result.cycles);
}

} // namespace

namespace {

// libds's blocking `DsControl`/`DsControlB` spin in DS_getready -> DS_sync -> CD_sync (0x80020F28) on 0x800324D8,
// written only by libcd's CD interrupt handler, which nothing in the port raises.
void dsControlOverride(Core *core) {
  cd::handleDsControl(*core);
}

// ds_cbready: the command's completion is owed before its first sector, which instant reads would otherwise put first.
void dsReadyOverride(Core *core) {
  const std::uint32_t intr = core->r[4];
  const std::uint32_t result = core->r[5];
  const std::uint32_t returnAddress = core->r[31];
  session(*core).libDsField.completeOwedCommand(*core);
  core->r[4] = intr;
  core->r[5] = result;
  core->r[31] = returnAddress;
  dynarec::callOriginalToReturn(*core, cd::kDsReadyCallback, "Vagrant libds ds_cbready");
}

} // namespace

namespace {

// A return to the title (after the attract demo, a reset or the ending) reloads TITLE over BATTLE; it is published so
// the BATTLE generation and its owners retire.
void loadTitleProgramOverride(Core *core) {
  const OverlayLoadResult loaded = readAndLoadTitle(*core, session(*core).overlayImages, cd::readDiscSector);
  if (loaded) {
    installTitleNativeOwners(*core);
    lucent::info("vagrant-owners", "TITLE.PRG reloaded as a published image");
    return;
  }
  lucent::error("vagrant-owners", "TITLE.PRG reload refused: {}", loaded.detail);
  std::abort();
}

void processCdQueueOverride(Core *core) {
  cd::processCdQueue(*core);
}

void diskLoadFileOverride(Core *core) {
  cd::loadFile(*core);
}

// `_loadBattlePrg` waits on the CD queue for both overlays; the finite read publishes them whole instead, and the
// trailing `vs_overlay_wait` is a 4096-instruction nop sled.
void loadBattleProgramsOverride(Core *core) {
  const OverlayLoadResult loaded = readAndLoadBattle(*core, session(*core).overlayImages, cd::readDiscSector);
  if (loaded) {
    lucent::info("vagrant-owners", "BATTLE.PRG and INITBTL.PRG loaded as published images");
    installBattleNativeOwners(*core);
    return;
  }
  lucent::error("vagrant-owners", "BATTLE.PRG/INITBTL.PRG load refused: {}", loaded.detail);
  std::abort();
}

} // namespace

void installTitleNativeOwners(Core &core) {
  card_slot::install(core, card_slot::kTitleBase);
  if (!options_menu::installTitle(core)) {
    lucent::error("vagrant-owners", "TITLE Options entries were not installed");
    std::abort();
  }
}

void installBattleNativeOwners(Core &core) {
  if (!battle_cull::installBattleCull(core)) {
    lucent::error("vagrant-owners", "BATTLE room quad reject was not installed");
    std::abort();
  }
  if (!battle_sky::installBattleSky(core)) {
    lucent::error("vagrant-owners", "BATTLE sky dome and backdrop were not installed");
    std::abort();
  }
  if (!battle_cards::installBattleCards(core)) {
    lucent::error("vagrant-owners", "BATTLE card crossfade was not installed");
    std::abort();
  }
  if (!battle_effects::installBattleEffects(core)) {
    lucent::error("vagrant-owners", "BATTLE scanlines and rain were not installed");
    std::abort();
  }
  if (!motion_blur::installMotionBlur(core)) {
    lucent::error("vagrant-owners", "BATTLE motion blur was not installed");
    std::abort();
  }
  if (!battle_hud::installBattleHud(core)) {
    lucent::error("vagrant-owners", "BATTLE HUD side elements were not installed");
    std::abort();
  }
  if (!stick_camera::installStickCamera(core)) {
    lucent::error("vagrant-owners", "BATTLE camera orbit input and free look were not installed");
    std::abort();
  }
  if (!stick_walk::install(core)) {
    lucent::error("vagrant-owners", "BATTLE field movement was not installed");
    std::abort();
  }
  if (!DrawReplay::install(core)) {
    lucent::error("vagrant-owners", "BATTLE draw tail replay was not installed");
    std::abort();
  }
  if (!options_menu::installBattle(core)) {
    lucent::error("vagrant-owners", "BATTLE Options entry was not installed");
    std::abort();
  }
}

NativeOwnerRegistration installResidentNativeOwners(Core &core, psx::cpu::ImageIdentity residentImage) {
  NativeOwnerRegistration registration;
  const struct Binding {
    std::uint32_t address;
    const char *owner;
    psx::cpu::NativeFunction function;
  } bindings[]{
      {heap::kInitHeap, "Vagrant vs_main_initHeap", initHeapOverride},
      {cd::kDsControl, "Vagrant libds DsControl", dsControlOverride},
      {cd::kDsControlB, "Vagrant libds DsControlB", dsControlOverride},
      {cd::kDsReadyCallback, "Vagrant libds ds_cbready", dsReadyOverride},
      {resident::kLoadBattlePrg, "Vagrant _loadBattlePrg", loadBattleProgramsOverride},
      {resident::kLoadTitlePrg, "Vagrant _loadTitlePrg", loadTitleProgramOverride},
      {cd::disk::kDiskLoadFile, "Vagrant vs_main_diskLoadFile", diskLoadFileOverride},
      {cd::disk::kProcessCdQueue, "Vagrant _processCdQueue", processCdQueueOverride},
  };
  for (const Binding &binding : bindings) {
    ++registration.attempts;
    if (dynarec::installNativeOverride(core, binding.address, binding.owner, binding.function, residentImage)) {
      ++registration.installed;
      continue;
    }
    ++registration.refused;
    registration.refusedOwner = binding.owner;
  }
  // Projection publication leaves go through the same seam.
  if (!installBattleProjection(core, residentImage)) {
    ++registration.refused;
    registration.refusedOwner = "Vagrant guest projection publication";
  }
  if (!DrawReplay::installResident(core, residentImage)) {
    ++registration.refused;
    registration.refusedOwner = "Vagrant sound and upload steps of the draw tail";
  }
  if (!registration) {
    lucent::error("vagrant-owners",
                  "resident native owners: installed {} of {} attempted leaf/leaves; {} refused, first "
                  "at '{}'",
                  registration.installed,
                  registration.attempts,
                  registration.refused,
                  registration.refusedOwner);
    return registration;
  }
  lucent::info("vagrant-owners",
               "resident native owners registered against image {}/{}: {} of {} title leaf/leaves + "
               "4 measured projection publication leaves",
               residentImage.id,
               residentImage.generation,
               registration.installed,
               registration.attempts);
  return registration;
}

} // namespace vagrant
