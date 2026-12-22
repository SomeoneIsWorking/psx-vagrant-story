#include "render/battle_cards.h"

#include "render/guest_ram.h"

#include "core.h"

#include <cstdint>
#include <cstdlib>

namespace vagrant::battle_cards {

namespace {

using render::readGuest;

// rood-reverse BATTLE.PRG `gims` (5BF94.c): Gim[3] from vs_main_allocHeapR, null while none is loaded.
inline constexpr std::uint32_t kGims = 0x800EB9BCu;
inline constexpr std::uint32_t kGimCount = 3u;
inline constexpr std::uint32_t kGimStride = 0x3F8u;
inline constexpr std::uint32_t kGimFlags = 0x0u;      // u16: bit 0 visible, bits 3-5 drawMode, bits 6-8 loadState
inline constexpr std::uint32_t kGimBrightness = 0x3u; // u8
inline constexpr std::uint32_t kGimColumns = 0x4u;    // u8, tiles of 64x15
inline constexpr std::uint32_t kGimRows = 0x5u;       // u8
inline constexpr std::uint32_t kGimX = 0x8u;          // s16, the picture's centre from the screen's
inline constexpr std::uint32_t kGimY = 0xAu;          // s16
inline constexpr std::uint32_t kGimScale = 0xCu;      // u16: bits 0-13, 0x1000 is 1:1
inline constexpr std::uint32_t kGimTiles = 0x200u;    // u16[columns * rows]: 0 leaves the tile open
inline constexpr std::uint32_t kGimTileLimit = 250u;
inline constexpr std::uint32_t kGimBackground = 0xEu; // u16 15-bit colour; func_800CBBCC tiles it around the picture
inline constexpr std::uint32_t kGimLoaded = 3u;
inline constexpr std::uint32_t kGimDrawModeFlicker = 2u; // func_800CCA90 draws mode 2 at zero brightness too

// The picture leaves nothing of the 320x240 screen open.
bool coversScreen(const Core &core, std::uint32_t gim) {
  const std::uint32_t columns = readGuest<1>(core, gim + kGimColumns);
  const std::uint32_t rows = readGuest<1>(core, gim + kGimRows);
  const std::uint32_t scale = readGuest<2>(core, gim + kGimScale) & 0x3FFFu;
  // func_800CBBCC draws the picture this far to each side of its centre.
  const auto reachX = static_cast<std::int32_t>(columns * scale / 128u);
  const auto reachY = static_cast<std::int32_t>(rows * scale * 15u / 8192u);
  const std::int32_t x = static_cast<std::int16_t>(readGuest<2>(core, gim + kGimX));
  const std::int32_t y = static_cast<std::int16_t>(readGuest<2>(core, gim + kGimY));
  if (columns * rows > kGimTileLimit || reachX < 160 + std::abs(x) || reachY < 120 + std::abs(y)) {
    return false;
  }
  for (std::uint32_t tile = 0; tile < columns * rows; ++tile) {
    if (readGuest<2>(core, gim + kGimTiles + tile * 2u) == 0u) {
      return false;
    }
  }
  return true;
}

} // namespace

bool opaqueCardShown(const Core &core) {
  const std::uint32_t gims = readGuest<4>(core, kGims);
  if (gims == 0u) {
    return false;
  }
  for (std::uint32_t index = 0; index < kGimCount; ++index) {
    const std::uint32_t gim = gims + (index * kGimStride);
    const std::uint32_t flags = readGuest<2>(core, gim + kGimFlags);
    const bool visible = (flags & 1u) != 0u;
    const std::uint32_t drawMode = (flags >> 3u) & 7u;
    const std::uint32_t loadState = (flags >> 6u) & 7u;
    const bool drawn = readGuest<1>(core, gim + kGimBrightness) != 0u || drawMode == kGimDrawModeFlicker;
    if (visible && loadState == kGimLoaded && drawn &&
        (readGuest<2>(core, gim + kGimBackground) != 0u || coversScreen(core, gim))) {
      return true;
    }
  }
  return false;
}

} // namespace vagrant::battle_cards
