#include "ui/options_menu.h"

#include "core.h"
#include "execution/dynarec_dispatch.h"
#include "frame/vsync_facts.h"
#include "game.h"
#include "gpu_device.h"
#include "resumable_guest_call.h"
#include "runtime/session.h"

#include <lucent/log.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace vagrant::options_menu {
namespace {

// `vs_main_buttonsPressed`, after the game's own button mapping.
constexpr std::uint32_t kButtonsPressed = 0x8005E1D0u;
constexpr std::uint32_t kConfirm = 0x20u; // PADRright

// TITLE.PRG (rood-reverse src/TITLE/TITLE.PRG/22C.c).
constexpr std::uint32_t kInitMenu = 0x8006FEC4u;
constexpr std::uint32_t kVibrationSettings = 0x80070A88u;
constexpr std::uint32_t kSoundSettings = 0x80070E64u;
constexpr std::uint32_t kButtonsLastPressed = 0x800DEA88u;

// BATTLE.PRG `func_800C930C`, the pause menu's command list. Its cursor word is below zero while the rows slide in.
constexpr std::uint32_t kCommandList = 0x800C930Cu;
constexpr std::uint32_t kCommandListCursor = 0x800F4CC0u;
constexpr std::uint32_t kCommandListRow = 0x800F4E70u; // vs_battle_submenuStates[0]
constexpr std::uint32_t kOptionsRow = 7u;
constexpr std::uint32_t kPlaySelectSound = 0x800C02F0u;

constexpr const char *kSpeakersRow = "title:speakers";

// The word Vibration in the title's texture page, 4-bit texels, and the port's Options for the same place.
constexpr std::size_t kWordWidth = 128u;
constexpr std::size_t kWordHeight = 32u;
constexpr std::size_t kTexelsPerWord = 4u;
constexpr std::int32_t kWordVramX = 608;
constexpr std::int32_t kWordVramY = 480;
constexpr std::array<std::string_view, kWordHeight> kOptionsWord{
#include "ui/options_word.inc"
};

using WordTexels = std::array<std::uint16_t, kWordWidth / kTexelsPerWord * kWordHeight>;

constexpr WordTexels wordTexels() {
  WordTexels texels{};
  for (std::size_t y = 0; y < kWordHeight; ++y) {
    for (std::size_t x = 0; x < kWordWidth; ++x) {
      const char digit = kOptionsWord[y][x];
      const unsigned index =
          digit >= 'a' ? static_cast<unsigned>(digit - 'a') + 10u : static_cast<unsigned>(digit - '0');
      std::uint16_t &texel = texels[(y * kWordWidth + x) / kTexelsPerWord];
      texel = static_cast<std::uint16_t>(texel | index << (4u * (x % kTexelsPerWord)));
    }
  }
  return texels;
}
constexpr WordTexels kOptionsTexels = wordTexels();

void open(Core &core) {
  core.game->rml_overlay.setVisible(true);
  lucent::info("vagrant-options", "Options opens the port's menu");
}

// The title's words are in VRAM by now, and its menu is not drawn yet.
void initMenu(Core *core) {
  core->gpuDevice().loadImage({.x = kWordVramX,
                               .y = kWordVramY,
                               .width = static_cast<std::int32_t>(kWordWidth / kTexelsPerWord),
                               .height = static_cast<std::int32_t>(kWordHeight)},
                              kOptionsTexels,
                              core->owners.port(psx::present::WriterKind::LoadImage));
  psx::cpu::callOriginalResumingToReturn(*core, "Vagrant title initMenu", kInitMenu, core->r[31]);
}

void titleOptions(Core *core) {
  open(*core);
}

void titleSound(Core *core) {
  open(*core);
  core->game->rml_overlay.revealMenuRow(kSpeakersRow);
}

// A press on Options opens the port's menu and never reaches the list, which waits behind it.
void commandList(Core *core) {
  const std::uint32_t mode = core->r[4];
  const std::uint32_t link = core->r[31];
  const std::uint32_t pressed = core->mem_r32(kButtonsPressed);
  const bool chosen = mode == 0u && (pressed & kConfirm) != 0u && core->mem_r8(kCommandListRow) == kOptionsRow &&
                      static_cast<std::int32_t>(core->mem_r32(kCommandListCursor)) >= 0;
  if (chosen) {
    core->mem_w32(kButtonsPressed, pressed & ~kConfirm);
    dynarec::callReturning0(*core, kPlaySelectSound);
    open(*core);
    core->r[4] = mode;
    core->r[31] = link;
  }
  dynarec::callOriginalToReturn(*core, kCommandList, "Vagrant pause command list");
}

} // namespace

bool installTitle(Core &core) {
  return dynarec::installNativeOverride(core, kInitMenu, "Vagrant title initMenu", initMenu) &&
         dynarec::installNativeOverride(core, kVibrationSettings, "Vagrant title Options", titleOptions) &&
         dynarec::installNativeOverride(core, kSoundSettings, "Vagrant title Sound", titleSound);
}

bool installBattle(Core &core) {
  return dynarec::installNativeOverride(core, kCommandList, "Vagrant pause command list", commandList);
}

void frameStart(Core &core) {
  if (core.game->rml_overlay.visible() && session(core).overlayImages.resident(OverlayKind::Title).has_value()) {
    core.mem_w32(kButtonsLastPressed, core.mem_r32(sync::kVSyncQueryCounter));
  }
}

} // namespace vagrant::options_menu
