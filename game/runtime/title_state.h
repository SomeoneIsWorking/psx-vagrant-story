// Vagrant Story's machine-state section: the overlay slots, the libds field and the resident/TITLE/BATTLE phases with
// their suspended guest calls. A load stages copies of the owners and the restore adopts them after RAM and images.
#pragma once

#include "boot/exec_title_tail.h"
#include "boot/resident_phase.h"
#include "cd/libds_field.h"
#include "images/overlay_images.h"
#include "machine_state.h"
#include "render/title_splash.h"
#include "save/title_memcard_init.h"
#include "save/title_save_check.h"
#include "title/title_exec_phase.h"

#include <memory>

class Core;

namespace vagrant {

class Session;

class TitleState final : public psx::state::NativeStatePort {
public:
  TitleState(Core &core, Session &session) : core_(core), session_(session) {
  }

  // Renaming the section is a format change.
  [[nodiscard]] const char *sectionName() const override {
    return "vagrant.host";
  }
  [[nodiscard]] std::uint32_t version() const override {
    return 1;
  }
  bool save(psx::platform::BlobWriter &out, std::string &error) const override;
  bool load(psx::platform::BlobReader &in, std::string &error) override;
  // Adopts the staged owners, rebuilds the overlay slots from the restored images and installs the native owners of a
  // BATTLE generation the restore published.
  void restored(Core &core) override;

private:
  struct Staged {
    OverlayResidency overlays;
    cd::LibDsField libDsField;
    ResidentPhase residentPhase;
    TitleSplashPhase titleSplash;
    TitleMemcardInit titleMemcardInit;
    TitleSaveCheck titleSaveCheck;
    TitleExecPhase titleExec;
    ExecTitleTail execTitleTail;
  };

  Core &core_;
  Session &session_;
  std::unique_ptr<Staged> staged_;
};

} // namespace vagrant
