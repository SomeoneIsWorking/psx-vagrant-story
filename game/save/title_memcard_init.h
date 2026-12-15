#pragma once

#include "blob_codec.h"
#include "boot/resident_phase.h"

#include <cstdint>
#include <string>

class Core;

namespace vagrant {

enum class TitleMemcardInitState : std::uint8_t {
  Cold,
  FirstExtentReady,
  SecondExtentReady,
  EventSetupReady,
  Complete,
};

// Owner for TITLE `_initMemcard`; replaces the libds CD queue, whose interrupt completion cannot occur here.
class TitleMemcardInit {
public:
  TitleMemcardInit();
  explicit TitleMemcardInit(ResidentCallServices services);

  std::uint32_t invoke(Core &core, std::uint32_t init);

  TitleMemcardInitState state() const {
    return state_;
  }

  // The machine-state fields; `load` fills a staged owner, which the title section adopts after every section loaded.
  void save(psx::platform::BlobWriter &out) const;
  bool load(psx::platform::BlobReader &in, std::string &error);

private:
  void begin(Core &core);
  void finishFirstExtent(Core &core);
  void finishSecondExtent(Core &core);
  void setupEvents(Core &core);

  ResidentCallServices services_;
  TitleMemcardInitState state_ = TitleMemcardInitState::Cold;
};

} // namespace vagrant
