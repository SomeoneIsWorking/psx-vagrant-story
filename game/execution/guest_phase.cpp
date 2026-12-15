#include "execution/guest_phase.h"

#include "blob_codec.h"

#include <cstdlib>
#include <lucent/log.h>
#include <vector>

namespace vagrant::dynarec {

GuestPhase::GuestPhase() : GuestPhase(std::make_unique<ResumableContinuation>()) {
}

GuestPhase::GuestPhase(std::unique_ptr<GuestContinuation> continuation) : continuation_(std::move(continuation)) {
}

void GuestPhase::begin(Core &core, std::string_view owner, std::uint32_t entry, std::uint32_t returnPc) {
  owner_ = owner;
  continuation_->begin(core, entry, owner, returnPc);
}

ContinuationStep GuestPhase::advance() {
  ContinuationStep step = continuation_->advance();
  if (step.kind == ContinuationStep::Kind::Refused) {
    lucent::error("vagrant-phase", "{} stopped at 0x{:08X}: {}", owner_, step.pc, step.detail);
    std::abort();
  }
  return step;
}

void GuestPhase::save(psx::platform::BlobWriter &out) const {
  out.blob({reinterpret_cast<const std::uint8_t *>(owner_.data()), owner_.size()});
  continuation_->save(out);
}

bool GuestPhase::load(Core &core, psx::platform::BlobReader &in, std::string &error) {
  std::vector<std::uint8_t> owner;
  in.blob(owner);
  if (!in.decoded("guest phase", error) || !continuation_->load(core, in, error)) {
    return false;
  }
  owner_.assign(owner.begin(), owner.end());
  return true;
}

} // namespace vagrant::dynarec
