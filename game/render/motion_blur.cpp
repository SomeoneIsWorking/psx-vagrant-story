#include "render/motion_blur.h"

#include "core.h"
#include "execution/dynarec_dispatch.h"
#include "gp0_primitive_decode.h"
#include "render/battle_cull.h"
#include "render/battle_packets.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <numbers>

namespace vagrant::motion_blur {
namespace {

// func_8007D734(ot): five 64-column strips of a displayed buffer, turned, scaled and moved about the screen's centre.
constexpr std::uint32_t kDrawBlur = 0x8007D734u;
// rood-reverse names of its state in BATTLE.PRG.
constexpr std::uint32_t kAngle = 0x800F1A2Cu;   // D_800F1A28.vz, 4096 a turn
constexpr std::uint32_t kScale = 0x800F1A30u;   // VECTOR, 4096 is 1:1
constexpr std::uint32_t kDepth = 0x800F1A44u;   // the ordering table entry it links at
constexpr std::uint32_t kOffset = 0x800F1A68u;  // VECTOR, screen pixels
constexpr std::uint32_t kPackets = 0x800F1ABCu; // POLY_FT4[2 buffers][5], then the 1:1 sprites
constexpr std::uint32_t kState = 0x800F1B98u;
constexpr std::uint32_t kDrawing = 2u;
constexpr std::uint32_t kBufferPacketBytes = 5u * 0x28u;
constexpr std::uint32_t kColour = 0x04u;
constexpr std::uint32_t kTexPage = 0x16u;

constexpr double kOne = 4096.0;
constexpr int kColumns = battle_cull::kRetailWidth;
constexpr int kRows = battle_cull::kRetailHeight;
constexpr int kSourceRows = 223;
constexpr int kPageColumns = 64;
// A tile inside the picture's edge; psxport carries a 1:1 read of a displayed buffer on into the margin it reaches.
constexpr int kTile = 16;

struct Shift {
  int x = 0;
  int y = 0;
  bool operator==(const Shift &) const = default;
};

struct Blur {
  double cosine = 1.0;
  double sine = 0.0;
  double scaleX = 1.0;
  double scaleY = 1.0;
  double centreX = 0.0;
  double centreY = 0.0;

  // From a screen point to the pixel of the last picture the blur shows there.
  Shift at(double x, int row) const {
    const double dx = x - centreX;
    const double dy = row + 0.5 - centreY;
    const double u = (cosine * dx + sine * dy) / scaleX + kColumns / 2.0;
    const double v = (cosine * dy - sine * dx) / scaleY + kRows / 2.0;
    return {static_cast<int>(std::lround(u - x)), static_cast<int>(std::floor(v)) - row};
  }
};

double word(Core &c, std::uint32_t address) {
  return static_cast<std::int32_t>(c.mem_r32(address));
}

// Rows [top, bottom) of one margin, all read `shift` away.
void addTile(Core &c, std::uint32_t table, std::uint32_t strip, int left, int top, int bottom, Shift shift) {
  const int page = (left + shift.x) / kPageColumns;
  const int u = left + shift.x - page * kPageColumns;
  const auto texel = [&](int column, int row) {
    return static_cast<std::uint32_t>(((row + shift.y) << 8) | (u + column));
  };
  const std::uint32_t texPage = c.mem_r16(strip + kTexPage) + static_cast<std::uint32_t>(page);
  const std::array<std::uint32_t, 9> words{c.mem_r32(strip + kColour),
                                           battle_packets::packXy(left, top),
                                           texel(0, top),
                                           battle_packets::packXy(left + kTile, top),
                                           (texPage << 16u) | texel(kTile, top),
                                           battle_packets::packXy(left, bottom),
                                           texel(0, bottom),
                                           battle_packets::packXy(left + kTile, bottom),
                                           texel(kTile, bottom)};
  c.hostPackets.insertAfter(c,
                            table + battle_packets::kWalkRoot,
                            table + c.mem_r32(kDepth) * 4u,
                            psx::gpu::PacketView{.words = words, .places = {}, .marginsOnly = true},
                            kDrawBlur);
}

// The blur in one margin, in runs of rows that read the last picture the same whole pixels away.
void addMargin(Core &c, std::uint32_t table, std::uint32_t strip, const Blur &blur, int margin, bool right) {
  const int left = right ? kColumns - kTile : 0;
  const double middle = right ? kColumns + margin / 2.0 : -margin / 2.0;
  int top = 0;
  Shift run;
  const auto close = [&](int bottom) {
    const int first = std::max(top, -run.y);
    const int end = std::min(bottom, kSourceRows - run.y);
    if (first < end) {
      addTile(c, table, strip, left, first, end, run);
    }
  };
  for (int row = 0; row < kRows; ++row) {
    Shift shift = blur.at(middle, row);
    // The tile's own pixels stay inside the buffer; a shrunken picture's margin starts from its edge.
    shift.x = right ? std::clamp(shift.x, -left, 0) : std::clamp(shift.x, 0, kColumns - kTile);
    if (row == 0) {
      run = shift;
    } else if (shift != run) {
      close(row);
      top = row;
      run = shift;
    }
  }
  close(kRows);
}

void drawBlurOverride(Core *host) {
  Core &c = *host;
  const std::uint32_t table = c.r[psx::cpu::kA0];
  const int margin = battle_cull::canvasMargin(c);
  const std::uint32_t angle = c.mem_r16(kAngle) & 0xFFFu;
  const double scaleX = word(c, kScale) / kOne;
  const double scaleY = word(c, kScale + 4u) / kOne;
  // At 1:1 it draws sprites, which reach the margins by themselves.
  const bool widens = margin != 0 && c.mem_r32(kState) == kDrawing && scaleX > 0.0 && scaleY > 0.0 &&
                      (angle != 0u || scaleX != 1.0 || scaleY != 1.0);
  dynarec::callOriginalToReturn(c, kDrawBlur, "Vagrant motion blur");
  if (!widens) {
    return;
  }
  const double radians = angle * 2.0 * std::numbers::pi / kOne;
  const Blur blur{.cosine = std::cos(radians),
                  .sine = std::sin(radians),
                  .scaleX = scaleX,
                  .scaleY = scaleY,
                  .centreX = kColumns / 2.0 + word(c, kOffset),
                  .centreY = kRows / 2.0 + word(c, kOffset + 4u)};
  const std::uint32_t strip = c.mem_r32(kPackets) + battle_packets::backBuffer(c) * kBufferPacketBytes;
  addMargin(c, table, strip, blur, margin, false);
  addMargin(c, table, strip, blur, margin, true);
}

} // namespace

bool installMotionBlur(Core &core) {
  return dynarec::installNativeOverride(core, kDrawBlur, "Vagrant motion blur", drawBlurOverride);
}

} // namespace vagrant::motion_blur
