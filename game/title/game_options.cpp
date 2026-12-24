#include "title/game_options.h"

#include "core.h"
#include "execution/dynarec_dispatch.h"
#include "runtime/session.h"

#include <lucent/log.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

namespace vagrant {
namespace {

using psx::config::kSaved;
using psx::config::Var;

// The game's own defaults (TITLE.PRG initEnvironment).
Var<long> cvMap("PSXPORT_VAGRANT_MAP", 2, kSaved);
Var<long> cvAbilityTiming("PSXPORT_VAGRANT_ABILITY_TIMING", 1, kSaved);
Var<long> cvWeaponStatus("PSXPORT_VAGRANT_WEAPON_STATUS", 0, kSaved);
Var<long> cvArmorStatus("PSXPORT_VAGRANT_ARMOR_STATUS", 0, kSaved);
Var<long> cvCursorMemory("PSXPORT_VAGRANT_CURSOR_MEMORY", 1, kSaved);
Var<long> cvInformation("PSXPORT_VAGRANT_INFORMATION", 1, kSaved);
Var<long> cvTimedPuzzles("PSXPORT_VAGRANT_TIMED_PUZZLES", 1, kSaved);
Var<long> cvSpeakers("PSXPORT_VAGRANT_SPEAKERS", 0, kSaved);
const psx::config::Registration kRegistration{
    cvMap, cvAbilityTiming, cvWeaponStatus, cvArmorStatus, cvCursorMemory, cvInformation, cvTimedPuzzles, cvSpeakers};

constexpr std::array<const char *, 2> kOffOn{"Off", "On"};
constexpr std::array<const char *, 3> kMaps{"Off", "Plain", "Framed"};
constexpr std::array<const char *, 2> kSpeakers{"Stereo", "Mono"};

// `vs_main_settings` (rood-reverse src/SLUS_010.40/gameState.h).
constexpr std::uint32_t kSettings = 0x80060020u;
constexpr std::uint8_t kPuzzleModeOff = 0x08u;
constexpr std::uint8_t kAbilityTiming = 0x20u;
constexpr std::uint8_t kWeaponStatus = 0x40u;
constexpr std::uint8_t kArmorStatus = 0x80u;
constexpr std::uint32_t kCursorMemory = kSettings + 1u;
constexpr std::uint32_t kInformation = kSettings + 8u;
constexpr std::uint32_t kSimpleMap = kSettings + 9u;
constexpr std::uint32_t kMonoSound = kSettings + 0xAu;
constexpr std::array<std::uint8_t, 3> kMapValues{0u, 1u, 3u}; // in the order of kMaps

// `vs_main_stateFlags`: the timed puzzles in play, and that a puzzle has begun, during which the game keeps them.
constexpr std::uint32_t kPuzzleMode = 0x800616B4u;
constexpr std::uint32_t kPuzzleBegun = 0x800616B5u;

constexpr std::uint32_t kSetMonoSound = 0x800468BCu;

void follow(Core &core, std::uint32_t address, std::uint8_t value) {
  if (core.mem_r8(address) != value) {
    core.mem_w8(address, value);
  }
}

void followFlag(Core &core, std::uint8_t flag, bool on) {
  const std::uint8_t flags = core.mem_r8(kSettings);
  follow(core, kSettings, static_cast<std::uint8_t>(on ? flags | flag : flags & ~flag));
}

bool on(const Var<long> &option) {
  return option.get() != 0;
}

std::uint8_t byteOf(const Var<long> &option) {
  return on(option) ? 1u : 0u;
}

} // namespace

std::array<psx::game::TitleIntSetting, 8> gameOptionSettings() {
  const auto choice = [](const char *id, const char *label, Var<long> &var, std::span<const char *const> labels) {
    return psx::game::TitleIntSetting{.id = id,
                                      .label = label,
                                      .unit = "",
                                      .var = &var,
                                      .range = {.min = 0, .max = static_cast<long>(labels.size()) - 1, .step = 1},
                                      .labels = labels};
  };
  return {{choice("map", "Small map", cvMap, kMaps),
           choice("ability_timing", "Ability timing", cvAbilityTiming, kOffOn),
           choice("weapon_status", "Weapon changes", cvWeaponStatus, kOffOn),
           choice("armor_status", "Armor changes", cvArmorStatus, kOffOn),
           choice("cursor_memory", "Menu memory", cvCursorMemory, kOffOn),
           choice("information", "Item information", cvInformation, kOffOn),
           choice("timed_puzzles", "Timed puzzles", cvTimedPuzzles, kOffOn),
           choice("speakers", "Speakers", cvSpeakers, kSpeakers)}};
}

void followGameOptions(Core &core) {
  const OverlayImages &images = session(core).overlayImages;
  if (!images.resident(OverlayKind::Title).has_value() && !images.resident(OverlayKind::Battle).has_value()) {
    return;
  }
  followFlag(core, kAbilityTiming, on(cvAbilityTiming));
  followFlag(core, kWeaponStatus, on(cvWeaponStatus));
  followFlag(core, kArmorStatus, on(cvArmorStatus));
  follow(core, kCursorMemory, byteOf(cvCursorMemory));
  follow(core, kInformation, byteOf(cvInformation));
  follow(core, kSimpleMap, kMapValues.at(static_cast<std::size_t>(std::clamp(cvMap.get(), 0L, 2L))));
  if (core.mem_r8(kPuzzleBegun) == 0u) {
    followFlag(core, kPuzzleModeOff, !on(cvTimedPuzzles));
    follow(core, kPuzzleMode, byteOf(cvTimedPuzzles));
  }
  if (core.mem_r8(kMonoSound) != byteOf(cvSpeakers)) {
    core.mem_w8(kMonoSound, byteOf(cvSpeakers));
    // The guest waits inside its VSync: the call leaves its registers as they were.
    const R3000 resume = core;
    dynarec::callReturning1(core, kSetMonoSound, byteOf(cvSpeakers));
    static_cast<R3000 &>(core) = resume;
    lucent::info("vagrant-options", "speakers: {}", kSpeakers.at(byteOf(cvSpeakers)));
  }
}

} // namespace vagrant
