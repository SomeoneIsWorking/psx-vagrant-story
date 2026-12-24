#include "runtime/title_state.h"

#include "blob_codec.h"
#include "core.h"
#include "execution/native_owners.h"
#include "runtime/session.h"
#include "save/card_slot_answer.h"

#include <algorithm>
#include <lucent/log.h>

namespace vagrant {

bool TitleState::save(psx::platform::BlobWriter &out, std::string &error) const {
  (void)error;
  OverlayImages::saveResidency(out, session_.overlayImages.residency());
  session_.libDsField.save(out);
  session_.residentPhase.save(out);
  session_.titleSplash.save(out);
  session_.titleMemcardInit.save(out);
  session_.titleSaveCheck.save(out);
  session_.titleExec.save(out);
  session_.execTitleTail.save(out);
  return true;
}

bool TitleState::load(psx::platform::BlobReader &in, std::string &error) {
  auto staged = std::make_unique<Staged>();
  if (!OverlayImages::loadResidency(in, staged->overlays, error) || !staged->libDsField.load(in, error) ||
      !staged->residentPhase.load(in, error) || !staged->titleSplash.load(in, error) ||
      !staged->titleMemcardInit.load(in, error) || !staged->titleSaveCheck.load(in, error) ||
      !staged->titleExec.load(core_, in, error) || !staged->execTitleTail.load(core_, in, error)) {
    error = std::string(sectionName()) + ": " + error;
    return false;
  }
  staged_ = std::move(staged);
  return true;
}

void TitleState::restored(Core &core) {
  if (!staged_) {
    return;
  }
  Staged &staged = *staged_;
  session_.libDsField = staged.libDsField;
  session_.residentPhase = staged.residentPhase;
  session_.titleSplash = staged.titleSplash;
  session_.titleMemcardInit = staged.titleMemcardInit;
  session_.titleSaveCheck = staged.titleSaveCheck;
  session_.titleExec = std::move(staged.titleExec);
  session_.execTitleTail = std::move(staged.execTitleTail);
  const std::vector<OverlayKind> republished = session_.overlayImages.adoptRestored(staged.overlays);
  if (std::find(republished.begin(), republished.end(), OverlayKind::Battle) != republished.end()) {
    installBattleNativeOwners(core);
    lucent::info("vagrant-state", "the loaded state's BATTLE generation took its native owners");
  }
  if (std::find(republished.begin(), republished.end(), OverlayKind::Title) != republished.end()) {
    installTitleNativeOwners(core);
  }
  if (std::find(republished.begin(), republished.end(), OverlayKind::Plugin) != republished.end()) {
    card_slot::install(core, card_slot::kMenuBase);
  }
  staged_.reset();
}

} // namespace vagrant
