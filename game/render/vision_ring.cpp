#include "render/vision_ring.h"

#include "core.h"
#include "execution/dynarec_dispatch.h"
#include "render/battle_cull.h"
#include "render/battle_packets.h"

#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <lucent/log.h>
#include <string_view>

namespace vagrant::vision_ring {
namespace {

constexpr std::string_view kImage = "SCREFF2.PRG";
constexpr std::uint32_t kBase = 0x800F9800u;
// func_800F9FB8: first 16 POLY_G3 of 7 words, a white screen corner over four steps of the ring each, then the ring's
// 64 POLY_G4, all linked at the bucket *0x1F800008.
constexpr std::uint32_t kDrawRing = 0x800F9FB8u;
constexpr std::uint32_t kBucketPointer = 0x1F800008u;
constexpr std::uint32_t kCornerTriangles = 16u;
constexpr std::uint32_t kTriangleBytes = 0x1Cu;
constexpr std::uint32_t kTriangleTag = 6u << 24u;
constexpr std::uint32_t kCorner = 0x08u;
constexpr std::uint32_t kWhite = 0x32FFFFFFu;
constexpr std::uint32_t kRingGrey = 0x00A0A0A0u;
constexpr std::int32_t kSteps = 64;
constexpr std::int32_t kBottom = 224;
// The ring reaches 18 columns past the 4:3 screen.
constexpr std::int32_t kReach = 24;

// func_800F9DF8(step, 0x80): the ring's outer point.
std::uint32_t ringPoint(Core &c, std::int32_t step) {
  const std::int32_t bulge = std::abs(8 - ((step + 8) & 0xF)) + 0x40;
  const std::int32_t x = ((((battle_packets::rcos(c, step << 6) * 0x80 * 0xB) >> 0xF) * bulge) >> 6) + 0xA0;
  const std::int32_t y = ((((battle_packets::rsin(c, step << 6) * 0x80) >> 0xC) * bulge) >> 6) + 0x70;
  return battle_packets::packXy(x, y);
}

void triangle(Core &c, std::uint32_t corner, std::uint32_t second, std::uint32_t colour, std::uint32_t third) {
  const std::uint32_t packet = c.mem_r32(battle_packets::kPacketCursor);
  c.mem_w32(packet, kTriangleTag);
  c.mem_w32(packet + 0x04u, kWhite);
  c.mem_w32(packet + kCorner, corner);
  c.mem_w32(packet + 0x0Cu, colour);
  c.mem_w32(packet + 0x10u, second);
  c.mem_w32(packet + 0x14u, kRingGrey);
  c.mem_w32(packet + 0x18u, third);
  battle_packets::addPrim(c, c.mem_r32(kBucketPointer), packet);
  c.mem_w32(battle_packets::kPacketCursor, packet + kTriangleBytes);
}

// The corners move to the wide picture's, and the ring's two sides, which retail leaves past the screen, get theirs.
void drawRingOverride(Core *host) {
  Core &c = *host;
  const std::int32_t margin = battle_cull::canvasMargin(c);
  if (margin == 0) {
    dynarec::callOriginalToReturn(c, kDrawRing, "Vagrant vision ring");
    return;
  }
  const std::uint32_t returnAddress = c.r[31];
  const battle_cull::ScreenBox box = battle_cull::widenedBox(std::max(margin, kReach));
  constexpr std::int32_t kQuarter = kSteps / 4;
  constexpr std::int32_t kFirstCorner = 6; // the steps the bottom right corner starts at; the others mirror it
  const auto side = [&](std::int32_t x, std::int32_t middle, std::int32_t down) {
    const std::uint32_t top = battle_packets::packXy(x, 0);
    const std::uint32_t bottom = battle_packets::packXy(x, kBottom);
    for (std::int32_t step = 0; step < kFirstCorner; ++step) {
      triangle(c, bottom, ringPoint(c, middle + down * step), kRingGrey, ringPoint(c, middle + down * (step + 1)));
      triangle(c, top, ringPoint(c, middle - down * step), kRingGrey, ringPoint(c, middle - down * (step + 1)));
    }
    triangle(c, top, bottom, kWhite & 0x00FFFFFFu, ringPoint(c, middle));
  };
  side(box.right, kSteps, 1);
  side(box.left, kQuarter * 2, -1);
  c.r[31] = returnAddress;

  const std::uint32_t corners = c.mem_r32(battle_packets::kPacketCursor);
  dynarec::callOriginalToReturn(c, kDrawRing, "Vagrant vision ring");
  for (std::uint32_t index = 0; index < kCornerTriangles; ++index) {
    const std::uint32_t corner = corners + index * kTriangleBytes + kCorner;
    c.mem_w16(corner, static_cast<std::uint16_t>(c.mem_r16(corner) == 0u ? box.left : box.right));
  }
}

} // namespace

void install(Core &core, std::uint32_t base) {
  if (base != kBase) {
    return;
  }
  const auto identity = core.imageCatalog().resolve(kDrawRing);
  const auto image = identity ? core.imageCatalog().describe(*identity) : std::nullopt;
  if (!image || image->name != kImage) {
    return;
  }
  if (!dynarec::installNativeOverride(core, kDrawRing, "Vagrant vision ring", drawRingOverride)) {
    lucent::error("vagrant-owners", "SCREFF2 vision ring was not installed");
    std::abort();
  }
}

} // namespace vagrant::vision_ring
