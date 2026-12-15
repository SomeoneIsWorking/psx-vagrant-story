#include "images/overlay_images.h"

#include "core.h"
#include "invalidation.h"
#include "lucent/content.h"

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <lucent/log.h>
#include <utility>

namespace vagrant {
namespace {

constexpr std::size_t kCdSectorBytes = 2048u;
// TITLE/BATTLE, INITBTL and the effect plugins, the MENU?.PRG overlays.
constexpr std::array<std::uint32_t, 3> kSlotBases{0x80068800u, 0x800F9800u, 0x80102800u};

std::optional<std::size_t> slotFor(std::uint32_t guestBase) {
  const auto found = std::find(kSlotBases.begin(), kSlotBases.end(), guestBase);
  if (found == kSlotBases.end()) {
    return std::nullopt;
  }
  return static_cast<std::size_t>(found - kSlotBases.begin());
}

// The catalog's content identity: the digest's first eight bytes, little-endian.
std::uint64_t contentIdentityOf(std::span<const std::uint8_t> digest) {
  std::uint64_t identity = 0;
  for (unsigned index = 0; index < sizeof(identity); ++index) {
    identity |= static_cast<std::uint64_t>(digest[index]) << (index * 8);
  }
  return identity;
}

std::optional<std::uint64_t> contentIdentityOfHex(const std::string &sha256) {
  std::array<std::uint8_t, sizeof(std::uint64_t)> digest{};
  if (sha256.size() < digest.size() * 2u) {
    return std::nullopt;
  }
  for (std::size_t index = 0; index < digest.size(); ++index) {
    unsigned value = 0;
    for (const char c : sha256.substr(index * 2u, 2u)) {
      const int nibble = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1;
      if (nibble < 0) {
        return std::nullopt;
      }
      value = value * 16u + static_cast<unsigned>(nibble);
    }
    digest[index] = static_cast<std::uint8_t>(value);
  }
  return contentIdentityOf(digest);
}

constexpr std::uint8_t kNoKind = 0xFFu;

bool aliasesRam(const Core &core, std::span<const std::uint8_t> bytes) {
  const auto input = reinterpret_cast<std::uintptr_t>(bytes.data());
  const auto ram = reinterpret_cast<std::uintptr_t>(core.ram);
  return input > std::numeric_limits<std::uintptr_t>::max() - bytes.size() ||
         (input < ram + sizeof(core.ram) && input + bytes.size() > ram);
}

} // namespace

// SHA-256 of the files whose SHA-1 and load bases provisioning also checks; built with this Core's owner so
// allocation failure surfaces at construction.
OverlayImages::OverlayImages(Core &core)
    : core_(core), specs_({{{OverlayKind::Title,
                             "TITLE.PRG",
                             0x80068800u,
                             554568u,
                             "6370c7d1af22d448ce9c4d4863e5e78d71a77749bf160326dbec49b6cf188112"},
                            {OverlayKind::Battle,
                             "BATTLE.PRG",
                             0x80068800u,
                             577828u,
                             "ad6914c81be92a008af8dece6ad394ce39c5aa42360542b5531716ebd00bba12"},
                            {OverlayKind::InitBattle,
                             "INITBTL.PRG",
                             0x800F9800u,
                             7036u,
                             "c2d6eeb4347b01b3e2ffaf5a812a074601f1878ce8399f48e1e2adad943024fc"}}}) {
}

OverlayImages::OverlayImages(Core &core, std::array<OverlaySpec, 3> specs) : core_(core), specs_(std::move(specs)) {
}

namespace {

struct PluginEntry {
  const char *name;
  std::uint32_t base;
  std::uint32_t lba;
  std::size_t byteCount;
  const char *sha256;
};

constexpr PluginEntry kPlugins[] = {
#include "images/plugin_catalog.inc"
};

const PluginEntry *findPlugin(const std::string &name, std::uint32_t base) {
  const auto found = std::find_if(std::begin(kPlugins), std::end(kPlugins), [&](const PluginEntry &entry) {
    return entry.base == base && name == entry.name;
  });
  return found == std::end(kPlugins) ? nullptr : found;
}

} // namespace

const OverlaySpec *OverlayImages::specFor(OverlayKind kind) const {
  if (kind == OverlayKind::Plugin) {
    return plugin_.byteCount == 0 ? nullptr : &plugin_;
  }
  const auto found = std::find_if(specs_.begin(), specs_.end(), [kind](const OverlaySpec &spec) {
    return spec.kind == kind;
  });
  return found == specs_.end() ? nullptr : &*found;
}

OverlayLoadResult OverlayImages::adoptPlugin(std::uint32_t lba, std::uint32_t destination) {
  const auto found =
      std::find_if(std::begin(kPlugins), std::end(kPlugins), [lba, destination](const PluginEntry &entry) {
        return entry.lba == lba && entry.base == destination;
      });
  if (found == std::end(kPlugins)) {
    return {std::nullopt, {}};
  }
  plugin_ = {OverlayKind::Plugin, found->name, found->base, found->byteCount, found->sha256};
  return adoptTransfer(OverlayKind::Plugin);
}

OverlayLoadResult OverlayImages::load(OverlayKind kind, std::span<const std::uint8_t> bytes) {
  return publish(kind, bytes, {}, false);
}

OverlayLoadResult OverlayImages::loadTransfer(OverlayKind kind, std::span<const std::uint8_t> sectors) {
  return publishTransfer(kind, sectors, false);
}

OverlayLoadResult OverlayImages::adoptTransfer(OverlayKind kind) {
  const OverlaySpec *spec = specFor(kind);
  if (!spec) {
    return {std::nullopt, "unknown Vagrant overlay kind"};
  }
  const auto physical = spec->guestBase & 0x1fffffffu;
  const std::size_t tailBytes = (kCdSectorBytes - spec->byteCount % kCdSectorBytes) % kCdSectorBytes;
  if (!slotFor(spec->guestBase) || physical > sizeof(core_.ram) || spec->byteCount > sizeof(core_.ram) - physical ||
      tailBytes > sizeof(core_.ram) - physical - spec->byteCount) {
    return {std::nullopt, spec->name + " has an invalid measured load range or byte count"};
  }
  return publishTransfer(kind, {core_.ram + physical, spec->byteCount + tailBytes}, true);
}

OverlayLoadResult
OverlayImages::publishTransfer(OverlayKind kind, std::span<const std::uint8_t> sectors, bool alreadyResident) {
  const OverlaySpec *spec = specFor(kind);
  if (!spec) {
    return {std::nullopt, "unknown Vagrant overlay kind"};
  }
  const std::size_t tailBytes = (kCdSectorBytes - spec->byteCount % kCdSectorBytes) % kCdSectorBytes;
  if (spec->byteCount > sectors.size() || sectors.size() - spec->byteCount != tailBytes) {
    return {std::nullopt, spec->name + " transfer is not the measured whole-sector extent"};
  }
  const auto image = sectors.first(spec->byteCount);
  const auto tail = sectors.subspan(spec->byteCount);
  if (!std::all_of(tail.begin(), tail.end(), [](std::uint8_t byte) {
        return byte == 0u;
      })) {
    return {std::nullopt, spec->name + " final-sector padding differs from the authenticated disc"};
  }
  return publish(kind, image, tail, alreadyResident);
}

OverlayLoadResult OverlayImages::publish(OverlayKind kind,
                                         std::span<const std::uint8_t> bytes,
                                         std::span<const std::uint8_t> sectorTail,
                                         bool alreadyResident) {
  const OverlaySpec *spec = specFor(kind);
  if (!spec) {
    return {std::nullopt, "unknown Vagrant overlay kind"};
  }
  const auto slot = slotFor(spec->guestBase);
  const auto physical = spec->guestBase & 0x1fffffffu;
  if (!slot || spec->name.empty() || spec->byteCount == 0 || (spec->guestBase & 3u) != 0 ||
      physical > sizeof(core_.ram) || spec->byteCount > sizeof(core_.ram) - physical ||
      sectorTail.size() > sizeof(core_.ram) - physical - spec->byteCount || bytes.size() != spec->byteCount) {
    return {std::nullopt, spec->name + " has an invalid measured load range or byte count"};
  }
  if (!alreadyResident && (aliasesRam(core_, bytes) || aliasesRam(core_, sectorTail))) {
    return {std::nullopt, spec->name + " input aliases destination RAM"};
  }
  const auto digest = lucent::content::sha256({reinterpret_cast<const std::byte *>(bytes.data()), bytes.size()});
  if (lucent::content::sha256_hex(digest) != spec->sha256) {
    return {std::nullopt, spec->name + " SHA-256 differs from the authenticated retail image"};
  }
  if (core_.imageCatalog().resolve(spec->guestBase) != active_[*slot]) {
    return {std::nullopt, spec->name + " slot residency changed outside its owner"};
  }
  for (std::size_t offset = 0; offset < sectorTail.size(); ++offset) {
    const auto identity =
        core_.imageCatalog().resolve(spec->guestBase + static_cast<std::uint32_t>(bytes.size() + offset));
    if (identity && identity != active_[*slot]) {
      return {std::nullopt, spec->name + " final-sector range belongs to another image"};
    }
  }

  const std::uint64_t contentIdentity = contentIdentityOf(digest);
  const GuestAddressRange imageRange{physical, physical + static_cast<std::uint32_t>(bytes.size())};
  const GuestAddressRange transferRange{physical, imageRange.end + static_cast<std::uint32_t>(sectorTail.size())};
  if (!alreadyResident) {
    std::memcpy(core_.ram + physical, bytes.data(), bytes.size());
    if (!sectorTail.empty()) {
      std::memcpy(core_.ram + imageRange.end, sectorTail.data(), sectorTail.size());
    }
  }
  psx::cpu::notifyExecutableWrite(core_, transferRange, psx::cpu::ExecutableWriteSource::ModuleLoad);
  auto previous = active_[*slot];
  if (previous.has_value()) {
    core_.imageCatalog().deactivate(previous.value());
  }
  const auto identity = core_.imageCatalog().activate(spec->name, imageRange, contentIdentity);
  active_[*slot] = identity;
  activeKind_[*slot] = kind;
  return {identity, {}};
}

std::optional<psx::cpu::ImageIdentity> OverlayImages::resident(OverlayKind kind) const {
  const OverlaySpec *spec = specFor(kind);
  const auto slot = spec == nullptr ? std::nullopt : slotFor(spec->guestBase);
  if (!slot || activeKind_[*slot] != kind) {
    return std::nullopt;
  }
  return active_[*slot];
}

OverlayResidency OverlayImages::residency() const {
  return {activeKind_, plugin_.name, plugin_.guestBase};
}

void OverlayImages::saveResidency(psx::platform::BlobWriter &out, const OverlayResidency &residency) {
  for (const std::optional<OverlayKind> kind : residency.slots) {
    out.u8(kind ? static_cast<std::uint8_t>(*kind) : kNoKind);
  }
  out.blob({reinterpret_cast<const std::uint8_t *>(residency.pluginName.data()), residency.pluginName.size()});
  out.u32(residency.pluginBase);
}

bool OverlayImages::loadResidency(psx::platform::BlobReader &in, OverlayResidency &residency, std::string &error) {
  OverlayResidency read;
  for (std::size_t slot = 0; slot < read.slots.size(); ++slot) {
    const std::uint8_t raw = in.u8();
    if (raw == kNoKind) {
      continue;
    }
    if (raw > static_cast<std::uint8_t>(OverlayKind::Plugin)) {
      error =
          "overlay slot " + std::to_string(slot) + " holds kind " + std::to_string(raw) + ", which this build lacks";
      return false;
    }
    read.slots[slot] = static_cast<OverlayKind>(raw);
  }
  std::vector<std::uint8_t> name;
  in.blob(name);
  read.pluginName.assign(name.begin(), name.end());
  read.pluginBase = in.u32();
  if (!in.decoded("overlay residency", error)) {
    return false;
  }
  if (!read.pluginName.empty()) {
    if (findPlugin(read.pluginName, read.pluginBase) == nullptr) {
      error = "the last plugin " + read.pluginName + " is not in this build's catalogue";
      return false;
    }
  }
  residency = std::move(read);
  return true;
}

std::optional<OverlaySpec> OverlayImages::specAt(OverlayKind kind, std::size_t slot, const std::string &name) const {
  if (kind != OverlayKind::Plugin) {
    const OverlaySpec *spec = specFor(kind);
    if (spec == nullptr || slotFor(spec->guestBase) != slot) {
      return std::nullopt;
    }
    return *spec;
  }
  const PluginEntry *found = findPlugin(name, kSlotBases[slot]);
  if (found == nullptr) {
    return std::nullopt;
  }
  return OverlaySpec{OverlayKind::Plugin, found->name, found->base, found->byteCount, found->sha256};
}

std::vector<OverlayKind> OverlayImages::adoptRestored(const OverlayResidency &residency) {
  std::vector<OverlayKind> republished;
  std::array<std::optional<psx::cpu::ImageIdentity>, 3> active{};
  for (std::size_t slot = 0; slot < kSlotBases.size(); ++slot) {
    const std::optional<OverlayKind> kind = residency.slots[slot];
    if (!kind) {
      continue;
    }
    const std::optional<psx::cpu::ImageIdentity> identity = core_.imageCatalog().resolve(kSlotBases[slot]);
    const std::optional<psx::cpu::ImageDescription> image =
        identity ? core_.imageCatalog().describe(*identity) : std::nullopt;
    const std::optional<OverlaySpec> spec = image ? specAt(*kind, slot, image->name) : std::nullopt;
    const std::optional<std::uint64_t> content = spec ? contentIdentityOfHex(spec->sha256) : std::nullopt;
    if (!spec || spec->name != image->name || content != image->contentIdentity) {
      lucent::error("vagrant-overlays",
                    "the loaded state's slot at 0x{:08X} records an overlay its images section does not hold ({})",
                    kSlotBases[slot],
                    image ? image->name : std::string("no image"));
      std::abort();
    }
    active[slot] = identity;
    if (identity != active_[slot]) {
      republished.push_back(*kind);
    }
  }
  if (!residency.pluginName.empty()) {
    const std::optional<std::size_t> slot = slotFor(residency.pluginBase);
    const std::optional<OverlaySpec> spec =
        slot ? specAt(OverlayKind::Plugin, *slot, residency.pluginName) : std::nullopt;
    if (!spec) {
      lucent::error(
          "vagrant-overlays", "the loaded state's last plugin {} is not in the catalogue", residency.pluginName);
      std::abort();
    }
    plugin_ = *spec;
  } else {
    plugin_ = {OverlayKind::Plugin, {}, 0, 0, {}};
  }
  active_ = active;
  activeKind_ = residency.slots;
  return republished;
}

} // namespace vagrant
