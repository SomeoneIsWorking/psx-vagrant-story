#include "render/battle_cards.h"

#include "render/guest_ram.h"

#include "core.h"
#include "execution/dynarec_dispatch.h"
#include "render/battle_cull.h"
#include "render/battle_packets.h"

#include <lucent/log.h>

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
inline constexpr std::uint32_t kDrawCard = 0x800CBBCCu; // (gim, clut, ot)
inline constexpr std::uint32_t kDrawSemi = 0x800F51C8u; // D_800F51C8: the passes' semi-transparency, over a command
inline constexpr std::uint32_t kWipeCard = 0x800CC204u; // (gim, clut, ot), draw mode 2
inline constexpr std::uint32_t kGimSlot = 0x2u;         // u8, the picture's first texture page, from page 2
inline constexpr std::uint32_t kGimWidths = 0x18u;      // u16[240]: how far each line's torn edge runs in a whole wipe
inline constexpr std::uint32_t kGimScaleOne = 0x1000u;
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

std::uint32_t backgroundColour(std::uint32_t background, std::uint32_t brightness) {
  const auto channel = [&](std::uint32_t shift) {
    return ((background >> shift & 0x1Fu) << 3u) * brightness / kGimFullBrightness;
  };
  return channel(0) | channel(5) << 8u | channel(10) << 16u;
}

void addTile(Core &core,
             std::uint32_t bucket,
             std::uint32_t command,
             std::int32_t x,
             std::int32_t y,
             std::int32_t width,
             std::int32_t height) {
  const std::uint32_t packet = core.mem_r32(battle_packets::kPacketCursor);
  core.mem_w32(packet, 3u << 24u);
  core.mem_w32(packet + 0x04u, command);
  core.mem_w32(packet + 0x08u, battle_packets::packXy(x, y));
  core.mem_w32(packet + 0x0Cu, battle_packets::packXy(width, height));
  battle_packets::addPrim(core, bucket, packet);
  core.mem_w32(battle_packets::kPacketCursor, packet + 0x10u);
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

// A card with a background colour paints it around its picture, 320 columns wide: the same colour goes on over the
// margins. A mixing card's margins are fadeRoomOverride's.
void drawCardOverride(Core *host) {
  Core &core = *host;
  const std::uint32_t gim = core.r[4];
  const std::uint32_t bucket = core.r[6];
  dynarec::callOriginalToReturn(core, kDrawCard, "Vagrant BATTLE card");
  const std::uint32_t background = readGuest<2>(core, gim + kGimBackground);
  const std::int32_t margin = battle_cull::canvasMargin(core);
  if (margin == 0 || background == 0u || gimState(core, gim).mixing()) {
    return;
  }
  const std::uint32_t brightness = readGuest<1>(core, gim + kGimBrightness);
  const std::uint32_t command = (core.mem_r8(kDrawSemi) + 48u) << 25u | backgroundColour(background, brightness);
  for (const std::int32_t x : {-margin, 320}) {
    addTile(core, bucket, command, x, 0, margin, 240);
  }
}

// func_800CC204: a torn edge crosses the screen, line by line, and lays the card over the scene (scale up to 1:1) or
// takes it off (past it), from the left or, with a brightness, from the right. The edge crosses the whole canvas in the
// same time; the picture keeps its place and the card's background goes on beside it.
void wipeCardOverride(Core *host) {
  Core &core = *host;
  const std::uint32_t gim = core.r[4];
  const std::uint32_t clut = core.r[5];
  const std::uint32_t bucket = core.r[6];
  const std::int32_t margin = battle_cull::canvasMargin(core);
  const std::uint32_t scale = readGuest<2>(core, gim + kGimScale) & 0x3FFFu;
  const std::uint32_t background = readGuest<2>(core, gim + kGimBackground);
  if (margin == 0 || scale == kGimScaleOne || background == 0u) {
    dynarec::callOriginalToReturn(core, kWipeCard, "Vagrant BATTLE card wipe");
    return;
  }
  const bool entering = scale < kGimScaleOne;
  const bool fromRight = readGuest<1>(core, gim + kGimBrightness) != 0u;
  const std::uint32_t progress = entering ? scale : scale - kGimScaleOne;
  const std::int32_t canvas = 320 + margin * 2;
  const std::uint32_t command = 0x60000000u | backgroundColour(background, kGimFullBrightness);
  const std::uint32_t depth = readGuest<2>(core, gim + kGimFlags) >> 2u & 1u; // 4 or 8 bits per texel
  const std::uint32_t page = readGuest<1>(core, gim + kGimSlot) - 18u;
  for (std::int32_t y = 0; y < 240; ++y) {
    const auto line = static_cast<std::uint32_t>(y);
    const std::uint32_t reach =
        readGuest<2>(core, gim + kGimWidths + line * 2u) + static_cast<std::uint32_t>(margin) * 2u;
    const std::int32_t edge = std::min(static_cast<std::int32_t>(reach * progress >> 12u), canvas);
    // The card's columns of this line: what the edge has covered, or what it has left.
    std::int32_t left = -margin;
    std::int32_t right = 320 + margin;
    if (entering) {
      (fromRight ? left : right) = fromRight ? right - edge : left + edge;
    } else {
      (fromRight ? right : left) = fromRight ? right - edge : left + edge;
    }
    if (left >= right) {
      continue;
    }
    for (std::int32_t column = 0; column < 5; ++column) {
      const std::int32_t start = std::max(left, column * 64);
      const std::int32_t end = std::min(right, (column + 1) * 64);
      const std::uint32_t tile =
          readGuest<2>(core, gim + kGimTiles + (line / 15u * 5u + static_cast<std::uint32_t>(column)) * 2u);
      if (start >= end || tile == 0u) {
        continue;
      }
      const std::uint32_t texel = ((tile & 3u) * 64u + (static_cast<std::uint32_t>(start) & 0x3Fu)) |
                                  ((tile >> 2u & 0x1Fu) * 15u + line % 15u) << 8u;
      const std::uint32_t packet = core.mem_r32(battle_packets::kPacketCursor);
      core.mem_w32(packet, 5u << 24u);
      // Page (page + tile >> 8) of the VRAM's lower half, added when the texel asks for it.
      core.mem_w32(packet + 0x04u, 0xE1000000u | depth << 7u | 1u << 5u | 1u << 4u | ((page + (tile >> 8u)) & 0xFu));
      core.mem_w32(packet + 0x08u, 0x64808080u);
      core.mem_w32(packet + 0x0Cu, battle_packets::packXy(start, y));
      core.mem_w32(packet + 0x10u, texel | clut);
      core.mem_w32(packet + 0x14u, battle_packets::packXy(end - start, 1));
      battle_packets::addPrim(core, bucket, packet);
      core.mem_w32(battle_packets::kPacketCursor, packet + 0x18u);
    }
    // Under the picture, for the line is linked in front of what was linked before it.
    addTile(core, bucket, command, left, y, right - left, 1);
  }
}

} // namespace

bool opaqueCardShown(const Core &core) {
  return anyGim(core, [&](std::uint32_t gim, const GimState &state) {
    const bool still =
        state.shown && !state.mixing() && readGuest<2>(core, gim + kGimBackground) == 0u && coversScreen(core, gim);
    if (state.shown) {
      lucent::debug("cards",
                    "card 0x{:X} mode {} brightness {} background 0x{:X} {}x{} scale 0x{:X} at {},{}{}",
                    gim,
                    state.drawMode,
                    state.brightness,
                    readGuest<2>(core, gim + kGimBackground),
                    readGuest<1>(core, gim + kGimColumns),
                    readGuest<1>(core, gim + kGimRows),
                    readGuest<2>(core, gim + kGimScale),
                    static_cast<std::int16_t>(readGuest<2>(core, gim + kGimX)),
                    static_cast<std::int16_t>(readGuest<2>(core, gim + kGimY)),
                    still ? ": 4:3" : "");
    }
    return still;
  });
}

bool crossfading(const Core &core) {
  return anyGim(core, [](std::uint32_t, const GimState &state) {
    return state.mixing();
  });
}

bool installBattleCards(Core &core) {
  return dynarec::installNativeOverride(core, kDrawCard, "Vagrant BATTLE card", drawCardOverride) &&
         dynarec::installNativeOverride(core, kWipeCard, "Vagrant BATTLE card wipe", wipeCardOverride) &&
         dynarec::installNativeOverride(core, kAddCard, "Vagrant BATTLE card crossfade", fadeRoomOverride<kAddCard>) &&
         dynarec::installNativeOverride(core, kMixCard, "Vagrant BATTLE card crossfade", fadeRoomOverride<kMixCard>);
}

} // namespace vagrant::battle_cards
