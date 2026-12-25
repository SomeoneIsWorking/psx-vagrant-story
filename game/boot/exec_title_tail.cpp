#include "boot/exec_title_tail.h"

#include "boot/resident_facts.h"
#include "core.h"
#include "runtime/state_codec.h"

#include <cstdlib>
#include <lucent/log.h>

namespace vagrant {

ExecTitleTail::ExecTitleTail() = default;

ExecTitleTail::ExecTitleTail(std::unique_ptr<dynarec::GuestContinuation> continuation)
    : phase_(std::move(continuation)) {
}

void ExecTitleTail::begin(Core &core, std::uint32_t startState) {
  if (state_ != ExecTitleTailState::Cold) {
    lucent::error("vagrant-exec-tail", "vs_main_execTitle tail began more than once");
    std::abort();
  }
  // The prologue's frame, so the guest epilogue restores the caller's s0 and returns into vs_main_exec.
  core.r[29] -= resident::kExecTitleFrameSize;
  const std::uint32_t frame = core.r[29];
  core.mem_w32(frame + resident::kExecTitleSavedS0, core.r[16]);
  core.mem_w32(frame + resident::kExecTitleSavedRa, resident::kExecTitleReturn);
  core.r[16] = resident::kExecTitleStackSlot;
  core.r[2] = startState;

  phase_.begin(core, "vs_main_execTitle tail", resident::kExecTitleTail, resident::kExecTitleReturn);
  state_ = ExecTitleTailState::Running;
  advanceAfterField(core);
}

void ExecTitleTail::advanceAfterField(Core &core) {
  if (state_ != ExecTitleTailState::Running) {
    return;
  }
  const dynarec::ContinuationStep step = phase_.advance();
  suspendedAtField_ = step.kind == dynarec::ContinuationStep::Kind::Suspended && step.frameBoundary;
  if (step.kind == dynarec::ContinuationStep::Kind::Suspended) {
    lucent::debug(
        "vagrant-exec-tail", "suspended at 0x{:08X} ra=0x{:08X} sp=0x{:08X}", step.pc, core.r[31], core.r[29]);
    return;
  }
  state_ = ExecTitleTailState::Complete;
  lucent::info("vagrant-exec-tail", "vs_main_execTitle returned {}", step.value);
}

void ExecTitleTail::showEnding(Core &core) {
  phase_ = dynarec::GuestPhase();
  phase_.begin(core, "vs_main_showEndingAndReturnToTitle", resident::kShowEnding, resident::kExecTitleReturn);
  suspendedAtField_ = false;
}

void ExecTitleTail::save(psx::platform::BlobWriter &out) const {
  state::writeEnum(out, state_);
  out.boolean(suspendedAtField_);
  phase_.save(out);
}

bool ExecTitleTail::load(Core &core, psx::platform::BlobReader &in, std::string &error) {
  if (!state::readEnum(in, state_, ExecTitleTailState::Complete)) {
    error = "the vs_main_execTitle tail phase is not one this build knows";
    return false;
  }
  suspendedAtField_ = in.boolean();
  return in.decoded("exec title tail", error) && phase_.load(core, in, error);
}

} // namespace vagrant
