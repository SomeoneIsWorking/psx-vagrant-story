#include "execution/dynarec_dispatch.h"

#include "blob_codec.h"
#include "core.h"
#include "frame/vsync_facts.h"
#include "game.h"
#include "guest_call.h"
#include "native_dispatch.h"
#include "resumable_guest_call.h"

#include <lucent/log.h>

#include <cstdlib>
#include <utility>

namespace vagrant::dynarec {

bool installNativeOverride(Core &core,
                           std::uint32_t address,
                           std::string_view name,
                           Override function,
                           psx::cpu::ImageIdentity expectedImage) {
  if (function == nullptr) {
    lucent::error("vagrant-dynarec", "override '{}' at 0x{:08X} has no handler; refusing to install", name, address);
    return false;
  }
  const auto image = core.imageCatalog().resolve(address);
  if (!image) {
    lucent::error("vagrant-dynarec",
                  "override '{}' at 0x{:08X} resolves to no unambiguous active image, so it is not this "
                  "title's leaf at that address; refusing rather than attributing it to whichever "
                  "module happens to be resident",
                  name,
                  address);
    return false;
  }
  if (expectedImage != psx::cpu::ImageIdentity{} && *image != expectedImage) {
    lucent::error("vagrant-dynarec",
                  "override '{}' at 0x{:08X} resolves to image {}/{}, not the generation this owner "
                  "publishes ({}/{}); refusing because a retired generation's key is unreachable by "
                  "construction and installing against the new one would own a different body",
                  name,
                  address,
                  image->id,
                  image->generation,
                  expectedImage.id,
                  expectedImage.generation);
    return false;
  }
  // Image and generation are checked; the framework refuses a key that already has an owner.
  return psx::cpu::tryInstallNativeOverride(core, address, name, function).has_value();
}

psx::cpu::ExecutionResult callGuest(Core &core, std::uint32_t address) {
  return psx::cpu::dispatchGuest(
      core, address, psx::cpu::ExecutionBudget::currentTurn(core), "vagrant::dynarec::callGuest");
}

std::uint32_t callReturning0(Core &core, std::uint32_t address) {
  psx::cpu::callGuestNow(core, "guest call0", address);
  return core.r[2];
}

std::uint32_t callReturning1(Core &core, std::uint32_t address, std::uint32_t a0) {
  psx::cpu::callGuestNow(core, "guest call1", address, a0);
  return core.r[2];
}

std::uint32_t callReturning2(Core &core, std::uint32_t address, std::uint32_t a0, std::uint32_t a1) {
  psx::cpu::callGuestNow(core, "guest call2", address, a0, a1);
  return core.r[2];
}

std::uint32_t callReturning4(
    Core &core, std::uint32_t address, std::uint32_t a0, std::uint32_t a1, std::uint32_t a2, std::uint32_t a3) {
  psx::cpu::callGuestNow(core, "guest call4", address, a0, a1, a2, a3);
  return core.r[2];
}

psx::cpu::ExecutionResult executeTurn(Core &core, std::uint32_t address) {
  return psx::cpu::dispatchGuestUntilExitNow(core, address);
}

psx::cpu::ExecutionResult callOriginal(Core &core, psx::cpu::NativeKey key) {
  return psx::cpu::callOriginal(core, key, psx::cpu::ExecutionBudget::currentTurn(core));
}

psx::cpu::ExecutionResult callOriginal(Core &core, std::uint32_t address) {
  return psx::cpu::callOriginal(core, address, psx::cpu::ExecutionBudget::currentTurn(core));
}

void callOriginalToReturn(Core &core, std::uint32_t address, std::string_view owner) {
  psx::cpu::callOriginalToReturn(core, address, psx::cpu::ExecutionBudget::currentTurn(core), owner);
}

psx::cpu::ExecutionResult callOriginalResuming(Core &core, psx::cpu::NativeKey key) {
  return psx::cpu::callOriginalResumingToExit(core, "vagrant::dynarec::callOriginalResuming", key);
}

void requireGuestReturn(const psx::cpu::ExecutionResult &result, std::string_view owner) {
  if (psx::cpu::requireGuestReturn(result, owner)) {
    return;
  }
  std::abort();
}

void ResumableContinuation::begin(Core &core, std::uint32_t entry, std::string_view owner, std::uint32_t returnPc) {
  core_ = &core;
  call_.begin(core, owner, psx::cpu::GuestCallSite{entry, returnPc}, psx::cpu::kUnboundedCallTurns);
}

ContinuationStep ResumableContinuation::advance() {
  if (std::exchange(atVSync_, false)) {
    core_->mem_w32(sync::kVSyncReturnLine, core_->game->timing.hSyncCounter());
  }
  // A phase turn ends on the field edge, after the field's CD and libds work.
  const psx::cpu::CallStep step = call_.advance(std::nullopt, psx::cpu::ExecutionBudget::untilFieldEdge(*core_));
  switch (step.outcome) {
  case psx::cpu::CallOutcome::Returned:
    return {ContinuationStep::Kind::Returned, step.value, step.guestPc, {}};
  case psx::cpu::CallOutcome::Suspended:
    atVSync_ = step.reason == psx::cpu::ExecutionExitReason::FrameBoundary;
    return {ContinuationStep::Kind::Suspended, 0u, step.guestPc, {}, atVSync_};
  case psx::cpu::CallOutcome::Refused:
    break;
  }
  return {ContinuationStep::Kind::Refused, 0u, step.guestPc, step.detail};
}

void ResumableContinuation::save(psx::platform::BlobWriter &out) const {
  call_.save(out);
}

bool ResumableContinuation::load(Core &core, psx::platform::BlobReader &in, std::string &error) {
  if (!call_.load(core, in, error)) {
    return false;
  }
  core_ = &core;
  return true;
}

bool hasNativeOverride(Core &core, psx::cpu::ImageIdentity image, std::uint32_t address) {
  if (image == psx::cpu::ImageIdentity{}) {
    return false;
  }
  if (core.imageCatalog().resolve(address) != image) {
    return false;
  }
  return core.nativeDispatcher().isInstalled({image, address});
}

} // namespace vagrant::dynarec
