#include "render/battle_cards.h"

#include "render/guest_ram.h"

#include "core.h"
#include "execution/dynarec_dispatch.h"
#include "render/battle_cull.h"
#include "render/battle_packets.h"

#include <algorithm>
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

// D_800EC25C by draw mode: func_800CC128 adds the picture to the last displayed one, func_800CC600 mixes the two in a
// texture page, 64 columns at a time.
inline constexpr std::uint32_t kGimDrawModeAdd = 1u;
inline constexpr std::uint32_t kGimDrawModeMix = 3u;
inline constexpr std::uint32_t kGimFullBrightness = 128u;
inline constexpr std::uint32_t kAddCard = 0x800CC128u; // (gim, clut, ot)
inline constexpr std::uint32_t kMixCard = 0x800CC600u; // (gim, clut, ot)

struct GimState {
  bool shown = false;
  std::uint32_t drawMode = 0;
  std::uint32_t brightness = 0;
  bool mixing() const {
    return shown && (drawMode == kGimDrawModeAdd || drawMode == kGimDrawModeMix) && brightness != kGimFullBrightness;
  }
};

GimState gimState(const Core &core, std::uint32_t gim) {
  const std::uint32_t flags = readGuest<2>(core, gim + kGimFlags);
  GimState state{.drawMode = (flags >> 3u) & 7u, .brightness = readGuest<1>(core, gim + kGimBrightness)};
  state.shown = (flags & 1u) != 0u && ((flags >> 6u) & 7u) == kGimLoaded &&
                (state.brightness != 0u || state.drawMode == kGimDrawModeFlicker);
  return state;
}

template <typename Test> bool anyGim(const Core &core, Test test) {
  const std::uint32_t gims = readGuest<4>(core, kGims);
  if (gims == 0u) {
    return false;
  }
  for (std::uint32_t index = 0; index < kGimCount; ++index) {
    const std::uint32_t gim = gims + (index * kGimStride);
    if (test(gim, gimState(core, gim))) {
      return true;
    }
  }
  return false;
}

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

// Both passes fade the last picture's 320 columns and leave the margins as this buffer last showed them, for it draws
// every second frame only: they darken in place, as far as the middle fades in two frames.
template <std::uint32_t Pass> void fadeRoomOverride(Core *host) {
  Core &core = *host;
  const std::uint32_t gim = core.r[4];
  const std::uint32_t bucket = core.r[6];
  dynarec::callOriginalToReturn(core, Pass, "Vagrant BATTLE card crossfade");
  const std::uint32_t brightness = readGuest<1>(core, gim + kGimBrightness);
  const std::int32_t margin = battle_cull::canvasMargin(core);
  if (margin == 0 || brightness >= kGimFullBrightness) {
    return;
  }
  // The brightest a dark room's margins get; a subtraction takes the same from every pixel.
  constexpr std::uint32_t kReach = 96u;
  constexpr std::uint32_t kWhole = kGimFullBrightness * kGimFullBrightness;
  const std::uint32_t kept = kGimFullBrightness - brightness;
  const std::uint32_t step = (kReach * (kWhole - kept * kept) + kWhole - 1u) / kWhole;
  for (const std::int32_t x : {-margin, 320}) {
    const std::uint32_t packet = core.mem_r32(battle_packets::kPacketCursor);
    core.mem_w32(packet, 4u << 24u);
    core.mem_w32(packet + 0x04u, 0xE1000040u); // the buffer less the tile
    core.mem_w32(packet + 0x08u, 0x62000000u | step * 0x010101u);
    core.mem_w32(packet + 0x0Cu, battle_packets::packXy(x, 0));
    core.mem_w32(packet + 0x10u, battle_packets::packXy(margin, 240));
    battle_packets::addPrim(core, bucket, packet);
    core.mem_w32(battle_packets::kPacketCursor, packet + 0x14u);
  }
}

} // namespace

bool opaqueCardShown(const Core &core) {
  return anyGim(core, [&](std::uint32_t gim, const GimState &state) {
    return state.shown && !state.mixing() &&
           (readGuest<2>(core, gim + kGimBackground) != 0u || coversScreen(core, gim));
  });
}

bool crossfading(const Core &core) {
  return anyGim(core, [](std::uint32_t, const GimState &state) {
    return state.mixing();
  });
}

bool installBattleCards(Core &core) {
  return dynarec::installNativeOverride(core, kAddCard, "Vagrant BATTLE card crossfade", fadeRoomOverride<kAddCard>) &&
         dynarec::installNativeOverride(core, kMixCard, "Vagrant BATTLE card crossfade", fadeRoomOverride<kMixCard>);
}

} // namespace vagrant::battle_cards
