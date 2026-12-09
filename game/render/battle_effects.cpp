#include "render/battle_effects.h"

#include "core.h"
#include "execution/dynarec_dispatch.h"
#include "gte_registers.h"
#include "render/battle_cull.h"

#include <cstdint>

namespace vagrant::battle_effects {
namespace {

constexpr std::uint32_t kPacketCursor = 0x1F800000u;
constexpr std::uint32_t kOrderingTable = 0x1F800004u;
constexpr std::uint32_t kViewMatrix = 0x1F800014u; // vs_Scratch.viewMatrix: 5 rotation words, then the translation

// func_800BB874 (4DEA8.c): one LINE_F2 per odd row from x 0 to the published width, then a DR_TPAGE.
constexpr std::uint32_t kScanlines = 0x800BB874u;
constexpr std::uint32_t kLineF2Bytes = 0x10u;
constexpr std::uint32_t kTPageBytes = 0x08u;
constexpr std::uint8_t kLineF2SemiTrans = 0x42u;

// func_8008F440 (146C.c): the rain pass over the drop array at *0x800F1DD4.
constexpr std::uint32_t kRain = 0x8008F440u;
constexpr std::uint32_t kTickSpeed = 0x8005E24Cu; // vs_gametime_tickspeed
constexpr std::uint32_t kFrozen = 0x800F1BA4u;
constexpr std::uint32_t kFall = 0x800F1D98u; // s16[3]: one tick's drift
constexpr std::uint32_t kDropCount = 0x800F1DC0u;
constexpr std::uint32_t kDrops = 0x800F1DD4u;
constexpr std::uint32_t kDropBytes = 0x10u;
constexpr std::uint32_t kDropState = 0x0Cu; // u8: 0 falling, 1 landed
constexpr std::uint32_t kDropSpeed = 0x0Eu; // u8: 0 after a draw, 2 before one
constexpr std::int32_t kRetailRows = 240;
constexpr std::int32_t kNearDepth = 4;
constexpr std::int32_t kFarDepth = 2048;
constexpr std::int32_t kReachLeft = -639;
constexpr std::int32_t kReachRight = 960;
constexpr std::uint32_t kLineG2Bytes = 0x14u;
constexpr std::uint8_t kLineG2Words = 4u;
constexpr std::uint8_t kLineG2SemiTrans = 0x52u;
constexpr std::uint32_t kTPagePacketBytes = 0x0Cu;
constexpr std::uint32_t kTPageWord = 0xE1000260u; // getTPage(0, 3, 0, 0)

struct Projected {
  std::int32_t x = 0;
  std::int32_t y = 0;
  std::int32_t depth = 0;
};

void scanlinesOverride(Core *core) {
  Core &c = *core;
  const int margin = battle_cull::canvasMargin(c);
  const std::uint32_t first = c.mem_r32(kPacketCursor);
  dynarec::callOriginalToReturn(c, kScanlines, "Vagrant BATTLE scanlines");
  if (margin == 0) {
    return;
  }
  const battle_cull::ScreenBox box = battle_cull::widenedBox(margin);
  const std::uint32_t last = c.mem_r32(kPacketCursor) - kTPageBytes;
  for (std::uint32_t line = first; line < last; line += kLineF2Bytes) {
    if (c.mem_r8(line + 7u) != kLineF2SemiTrans) {
      continue;
    }
    c.mem_w16(line + 8u, static_cast<std::uint16_t>(box.left));
    c.mem_w16(line + 12u, static_cast<std::uint16_t>(box.right));
  }
}

void loadViewMatrix(Core &c) {
  psx::cpu::Gte &gte = c.gte();
  for (std::uint32_t word = 0; word < 5u; ++word) {
    gte.writeControl(word, c.mem_r32(kViewMatrix + word * 4u));
  }
  for (std::uint32_t axis = 0; axis < 3u; ++axis) {
    gte.writeControl(psx::gte::kTranslationX + axis, c.mem_r32(kViewMatrix + 0x14u + axis * 4u));
  }
}

Projected project(Core &c, std::int16_t vx, std::int16_t vy, std::int16_t vz) {
  psx::cpu::Gte &gte = c.gte();
  gte.writeData(psx::gte::kVxy0, (static_cast<std::uint32_t>(static_cast<std::uint16_t>(vy)) << 16u) |
                                     static_cast<std::uint16_t>(vx));
  gte.writeData(psx::gte::kVz0, static_cast<std::uint32_t>(static_cast<std::int32_t>(vz)));
  gte.execute(psx::gte::kRtps);
  const std::uint32_t xy = gte.projected(2).word();
  Projected out;
  out.x = static_cast<std::int16_t>(xy & 0xFFFFu);
  out.y = static_cast<std::int16_t>(xy >> 16u);
  out.depth = static_cast<std::int32_t>(gte.readData(psx::gte::kSz3)) >> 2;
  return out;
}

void addPrim(Core &c, std::uint32_t bucket, std::uint32_t packet) {
  const std::uint32_t head = c.mem_r32(bucket);
  c.mem_w32(packet, (c.mem_r32(packet) & 0xFF000000u) | (head & 0x00FFFFFFu));
  c.mem_w32(bucket, (head & 0xFF000000u) | (packet & 0x00FFFFFFu));
}

std::uint32_t packXy(std::int32_t x, std::int32_t y) {
  return (static_cast<std::uint32_t>(x) & 0xFFFFu) | (static_cast<std::uint32_t>(y) << 16u);
}

// Retail draws a falling drop only when it projects inside x (0, 320). A drop's motion and respawn never read that
// verdict's packet, so the same streaks are emitted for drops beside it, from the position the pass is about to
// project; the pass itself then runs unchanged and owns every state write.
void rainOverride(Core *core) {
  Core &c = *core;
  const int margin = battle_cull::canvasMargin(c);
  if (margin > 0) {
    loadViewMatrix(c);
    const auto fall = [&c](std::uint32_t axis) { return static_cast<std::int16_t>(c.mem_r16(kFall + axis * 2u)); };
    const std::int32_t ticks = static_cast<std::int32_t>(c.mem_r32(kTickSpeed)) >> 1;
    const bool frozen = c.mem_r16(kFrozen) != 0u;
    const auto count = static_cast<std::int16_t>(c.mem_r16(kDropCount));
    std::uint32_t drop = c.mem_r32(kDrops);
    for (std::int32_t i = 0; i < count; ++i, drop += kDropBytes) {
      if (c.mem_r8(drop + kDropState) != 0u) {
        continue;
      }
      auto vx = static_cast<std::int16_t>(c.mem_r16(drop));
      auto vy = static_cast<std::int16_t>(c.mem_r16(drop + 2u));
      auto vz = static_cast<std::int16_t>(c.mem_r16(drop + 4u));
      const std::uint8_t speed = c.mem_r8(drop + kDropSpeed);
      if (!frozen) {
        for (std::int32_t tick = 0; tick < ticks; ++tick) {
          vy = static_cast<std::int16_t>(vy + (fall(1) << speed));
          if (speed == 0u) {
            vx = static_cast<std::int16_t>(vx + fall(0));
            vz = static_cast<std::int16_t>(vz + fall(2));
          }
        }
      }
      const Projected head = project(c, vx, vy, vz);
      const bool retail = head.x > 0 && head.x < battle_cull::kRetailWidth;
      const battle_cull::ScreenBox box = battle_cull::widenedBox(margin);
      if (retail || head.x < kReachLeft || head.x >= kReachRight || head.depth >= kFarDepth || head.y <= 0 ||
          head.y >= kRetailRows || head.x <= box.left || head.x >= box.right || head.depth <= kNearDepth) {
        continue;
      }
      const Projected tail = project(c, static_cast<std::int16_t>(vx - fall(0)), static_cast<std::int16_t>(vy - fall(1)),
                                     static_cast<std::int16_t>(vz - fall(2)));
      const std::uint32_t bucket = c.mem_r32(kOrderingTable) + static_cast<std::uint32_t>(head.depth) * 4u;
      std::uint32_t packet = c.mem_r32(kPacketCursor);
      c.mem_w8(packet + 3u, kLineG2Words);
      c.mem_w32(packet + 4u, 0x00806060u | (static_cast<std::uint32_t>(kLineG2SemiTrans) << 24u));
      c.mem_w32(packet + 8u, packXy(head.x, head.y));
      c.mem_w32(packet + 12u, 0x00642020u);
      c.mem_w32(packet + 16u, packXy(tail.x, tail.y));
      addPrim(c, bucket, packet);
      packet += kLineG2Bytes;
      c.mem_w8(packet + 3u, 2u);
      c.mem_w32(packet + 4u, kTPageWord);
      c.mem_w32(packet + 8u, 0u);
      addPrim(c, bucket, packet);
      c.mem_w32(kPacketCursor, packet + kTPagePacketBytes);
    }
  }
  dynarec::callOriginalToReturn(c, kRain, "Vagrant BATTLE rain");
}

} // namespace

bool installBattleEffects(Core &core) {
  return dynarec::installNativeOverride(core, kScanlines, "Vagrant BATTLE scanlines", scanlinesOverride) &&
         dynarec::installNativeOverride(core, kRain, "Vagrant BATTLE rain", rainOverride);
}

} // namespace vagrant::battle_effects
