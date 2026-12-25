#pragma once

#include "blob_codec.h"
#include "image_identity.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

class Core;

namespace vagrant {

enum class OverlayKind : std::uint8_t { Title, Battle, InitBattle, Plugin };

struct OverlaySpec {
  OverlayKind kind;
  std::string name;
  std::uint32_t guestBase;
  std::size_t byteCount;
  std::string sha256;
};

struct OverlayLoadResult {
  std::optional<psx::cpu::ImageIdentity> identity;
  std::string detail;

  explicit operator bool() const {
    return identity.has_value();
  }
};

// Which kind each overlay slot holds, and the plugin last adopted, for a machine state.
struct OverlayResidency {
  std::array<std::optional<OverlayKind>, 3> slots{};
  std::string pluginName;
  std::uint32_t pluginBase = 0;
};

// One overlay residency owner per Core; a load replaces the previous image in its slot only after identity checks.
class OverlayImages {
public:
  explicit OverlayImages(Core &core);
  OverlayImages(Core &core, std::array<OverlaySpec, 3> specs);
  OverlayImages(const OverlayImages &) = delete;
  OverlayImages &operator=(const OverlayImages &) = delete;

  // The shipping spec table, public so tests read the ranges.
  const std::array<OverlaySpec, 3> &specs() const {
    return specs_;
  }

  OverlayLoadResult load(OverlayKind kind, std::span<const std::uint8_t> bytes);
  // Publishes a completed whole-sector CD transfer; bytes past the ISO file length are written to RAM but are not part
  // of the image identity.
  OverlayLoadResult loadTransfer(OverlayKind kind, std::span<const std::uint8_t> sectors);
  // Admits bytes already delivered to the slot; the caller proves the transfer completed.
  OverlayLoadResult adoptTransfer(OverlayKind kind);
  // A disc file the game just read to `destination`: when it is one of the plugin overlays (EFFECT/PLG*.BIN, EFFPURGE,
  // SCREFF2, MAINMENU at INITBTL's base; MENU?.PRG at 0x80102800; ENDING.PRG at BATTLE's), publishes it in that base's
  // slot after the SHA-256 check. A load that is no plugin answers an empty detail; a plugin whose bytes differ from
  // the retail disc answers the refusal.
  OverlayLoadResult adoptPlugin(std::uint32_t lba, std::uint32_t destination);
  // The generation `kind` holds now, or nothing when another image owns its slot.
  std::optional<psx::cpu::ImageIdentity> resident(OverlayKind kind) const;

  OverlayResidency residency() const;
  static void saveResidency(psx::platform::BlobWriter &out, const OverlayResidency &residency);
  // False with `error` set when a slot kind or the plugin is not one this build publishes.
  static bool loadResidency(psx::platform::BlobReader &in, OverlayResidency &residency, std::string &error);
  // After a loaded state's RAM and images: each slot `residency` names takes the generation the image catalog now holds
  // at its base, checked against that image's authenticated name and digest. Returns the kinds whose generation is not
  // the one this owner held, so their native owners are installed again.
  std::vector<OverlayKind> adoptRestored(const OverlayResidency &residency);

private:
  const OverlaySpec *specFor(OverlayKind kind) const;
  // The spec `kind` would have at slot `slot` for an image named `name`; plugins come from the catalogue.
  std::optional<OverlaySpec> specAt(OverlayKind kind, std::size_t slot, const std::string &name) const;
  OverlayLoadResult publishTransfer(OverlayKind kind, std::span<const std::uint8_t> sectors, bool alreadyResident);
  OverlayLoadResult publish(OverlayKind kind,
                            std::span<const std::uint8_t> imageBytes,
                            std::span<const std::uint8_t> sectorTail,
                            bool alreadyResident);

  Core &core_;
  std::array<OverlaySpec, 3> specs_;
  OverlaySpec plugin_{OverlayKind::Plugin, {}, 0, 0, {}}; // the plugin last adopted
  std::array<std::optional<psx::cpu::ImageIdentity>, 3> active_{};
  std::array<std::optional<OverlayKind>, 3> activeKind_{};
};

} // namespace vagrant
