#include "render/battle_sky.h"

#include "core.h"
#include "execution/dynarec_dispatch.h"
#include "game.h"
#include "gte_registers.h"
#include "render/battle_cull.h"

#include <array>
#include <cstdint>

namespace vagrant::battle_sky {
namespace {

// func_8008EC48 (rood-reverse BATTLE.PRG 146C.c): the room backdrop, a tiled picture, a flat fill or the sky dome.
constexpr std::uint32_t kBackdrop = 0x8008EC48u;
constexpr std::uint32_t kTiledBackdropShown = 0x800F1DC9u; // u8 backgroundVisible
constexpr std::uint32_t kTiledBackdropLayout = 0x800F1DCCu;
constexpr std::uint32_t kFlatFill = 0x800F1DC6u; // u8: the room's five sky colours are one
// The flat fill is one POLY_FT4 over 0..320 x 0..240; its x halves sit at these offsets.
constexpr std::array<std::uint32_t, 2> kFillLeftX{0x08u, 0x18u};
constexpr std::array<std::uint32_t, 2> kFillRightX{0x10u, 0x20u};

// func_8009820C (2EA3C.s): 34 vertices through rtv0tr into a scratchpad table, then 64 gouraud triangles kept unless
// all three lie past one screen edge, linked at OT + 0x1FFC.
constexpr std::uint32_t kSkyDome = 0x8009820Cu;
constexpr std::uint32_t kVertexTable = 0x1F800100u;
constexpr std::uint32_t kVertexCount = 0x22u;
constexpr std::uint32_t kTriangleCount = 0x40u;
constexpr std::uint32_t kPacketCursor = 0x1F800000u;
constexpr std::uint32_t kOrderingTable = 0x1F800004u;
constexpr std::uint32_t kSkyBucket = 0x1FFCu;
constexpr std::uint32_t kRtv0Tr = 0x4A480012u; // the word at 0x80098234
constexpr std::int32_t kCentreX = 0xA0;
constexpr std::int32_t kCentreY = 0x78;
constexpr std::uint32_t kPolyG3Words = 0x06000000u;
constexpr std::uint32_t kPolyG3Bytes = 0x1Cu;

// func_8009147C (2842C.c): the tiled backdrop, 32x32 POLY_GT4 tiles rotated by the camera roll, kept when the tile's
// corner lies in x [-64, 384], y [-64, 304], over a black TILE at 0,0 320x240, all linked at OT + 0x1FFC.
constexpr std::uint32_t kTiledBackdrop = 0x8009147Cu;
constexpr std::uint32_t kRcos = 0x80040F24u;
constexpr std::uint32_t kRsin = 0x80040F28u;
constexpr std::uint32_t kCameraRoll = 0x1F80005Cu; // vs_scratch.camera.angles.vz
constexpr std::int32_t kOne = 4096;
constexpr std::int32_t kTileSize = 32;
constexpr std::int32_t kTileRing = 1024;
constexpr std::int32_t kTileSlack = 64;
constexpr std::int32_t kScreenWidth = 320;
constexpr std::int32_t kScreenHeight = 240;
constexpr std::uint32_t kLayoutTiles = 0x0Cu;
constexpr std::uint32_t kTileBytes = 0x18u;
constexpr std::uint32_t kPolyGT4Bytes = 0x34u;
constexpr std::uint8_t kPolyGT4Words = 0x0Cu;
constexpr std::uint8_t kPolyGT4Code = 0x3Cu;
constexpr std::uint16_t kTileClut = (238u << 6u) | (768u >> 4u);
constexpr std::uint8_t kTileWords = 0x03u;
constexpr std::uint8_t kTileCode = 0x60u;

bool allBelow(const std::array<std::int32_t, 3> &values, int limit) {
  return values[0] < limit && values[1] < limit && values[2] < limit;
}

bool allAtLeast(const std::array<std::int32_t, 3> &values, int limit) {
  return values[0] >= limit && values[1] >= limit && values[2] >= limit;
}

void skyDomeOverride(Core *core) {
  Core &c = *core;
  psx::cpu::Gte &gte = c.gte();
  std::uint32_t source = c.r[4];
  for (std::uint32_t vertex = 0; vertex < kVertexCount; ++vertex, source += 12u) {
    gte.writeData(psx::gte::kVxy0, c.mem_r32(source));
    gte.writeData(psx::gte::kVz0, c.mem_r32(source + 4u));
    const std::uint32_t colour = c.mem_r32(source + 8u);
    gte.execute(kRtv0Tr);
    const std::uint32_t row = kVertexTable + vertex * 16u;
    c.mem_w32(row + 0xCu, colour);
    c.mem_w32(row + 0x0u, gte.readData(psx::gte::kMac1));
    c.mem_w32(row + 0x4u, gte.readData(psx::gte::kMac2));
    c.mem_w32(row + 0x8u, gte.readData(psx::gte::kMac3));
  }

  const battle_cull::ScreenBox box = battle_cull::widenedBox(battle_cull::canvasMargin(c));
  const std::uint32_t bucket = c.mem_r32(kOrderingTable) + kSkyBucket;
  std::uint32_t link = c.mem_r32(bucket);
  std::uint32_t packet = c.mem_r32(kPacketCursor);
  for (std::uint32_t triangle = 0; triangle < kTriangleCount; ++triangle, source += 4u) {
    const std::uint32_t indices = c.mem_r32(source);
    std::array<std::uint32_t, 3> rows{};
    std::array<std::int32_t, 3> x{};
    std::array<std::int32_t, 3> y{};
    std::array<std::int32_t, 3> z{};
    for (std::uint32_t corner = 0; corner < 3u; ++corner) {
      rows[corner] = kVertexTable + ((indices >> (corner * 8u)) & 0xFFu) * 16u;
      x[corner] = static_cast<std::int32_t>(c.mem_r32(rows[corner] + 0x0u)) + kCentreX;
      y[corner] = static_cast<std::int32_t>(c.mem_r32(rows[corner] + 0x4u)) + kCentreY;
      z[corner] = static_cast<std::int32_t>(c.mem_r32(rows[corner] + 0x8u));
    }
    if (z[0] <= 0 && z[1] <= 0 && z[2] <= 0) {
      continue;
    }
    if (allBelow(x, box.left) || allAtLeast(x, box.right) || allBelow(y, box.top) || allAtLeast(y, box.bottom)) {
      continue;
    }
    for (std::uint32_t corner = 0; corner < 3u; ++corner) {
      const std::uint32_t xy =
          (static_cast<std::uint32_t>(x[corner]) & 0xFFFFu) | (static_cast<std::uint32_t>(y[corner]) << 16u);
      c.mem_w32(packet + 0x4u + corner * 8u, c.mem_r32(rows[corner] + 0xCu));
      c.mem_w32(packet + 0x8u + corner * 8u, xy);
    }
    c.mem_w32(packet, (link & 0x00FFFFFFu) | kPolyG3Words);
    link = (link & 0xFF000000u) | (packet & 0x00FFFFFFu);
    packet += kPolyG3Bytes;
  }
  c.mem_w32(bucket, link);
  c.mem_w32(kPacketCursor, packet);
}

// Links `packet` at the head of `bucket`, as AddPrim does.
void addPrim(Core &c, std::uint32_t bucket, std::uint32_t packet) {
  const std::uint32_t head = c.mem_r32(bucket);
  c.mem_w32(packet, (c.mem_r32(packet) & 0xFF000000u) | (head & 0x00FFFFFFu));
  c.mem_w32(bucket, (head & 0xFF000000u) | (packet & 0x00FFFFFFu));
}

void writeXy(Core &c, std::uint32_t address, std::int32_t x, std::int32_t y) {
  c.mem_w16(address, static_cast<std::uint16_t>(x));
  c.mem_w16(address + 2u, static_cast<std::uint16_t>(y));
}

// The retail pass with its tile reject and black backing grown by the canvas margin.
void tiledBackdropOverride(Core *core) {
  Core &c = *core;
  const std::uint32_t layout = c.r[4];
  const std::int32_t offsetX = static_cast<std::int32_t>(c.r[5]);
  const std::int32_t offsetY = static_cast<std::int32_t>(c.r[6]);
  const std::uint32_t texturePage = c.r[7];
  const auto roll = c.mem_r32(kCameraRoll);
  const auto cosine = static_cast<std::int32_t>(dynarec::callReturning1(c, kRcos, roll));
  const auto sine = static_cast<std::int32_t>(dynarec::callReturning1(c, kRsin, roll));
  const std::int32_t cosStep = cosine * kTileSize;
  const std::int32_t sinStep = sine * kTileSize;
  const auto width = static_cast<std::int32_t>(c.mem_r32(layout));
  const auto height = static_cast<std::int32_t>(c.mem_r32(layout + 4u));
  const int margin = battle_cull::canvasMargin(c);
  const std::int32_t left = (-kTileSlack - margin) * kOne;
  const std::int32_t right = (kScreenWidth + kTileSlack + margin) * kOne;
  const std::uint32_t bucket = c.mem_r32(kOrderingTable) + kSkyBucket;
  std::uint32_t packet = c.mem_r32(kPacketCursor);

  for (std::int32_t row = 0; row < height * kTileSize; row += kTileSize) {
    const std::int32_t y = row - offsetY;
    for (std::int32_t col = 0; col < kTileRing; col += kTileSize) {
      const std::int32_t x = ((col + offsetX) & (kTileRing - 1)) - kTileRing / 2;
      const std::int32_t screenX = cosine * x - sine * y;
      const std::int32_t screenY = sine * x + cosine * y;
      if (screenX < left || screenX > right || screenY < -kTileSlack * kOne ||
          screenY > (kScreenHeight + kTileSlack) * kOne) {
        continue;
      }
      const std::uint32_t tile =
          layout + kLayoutTiles +
          static_cast<std::uint32_t>((row / kTileSize) * width + (col / kTileSize) % width) * kTileBytes;
      const std::uint16_t u = c.mem_r16(tile);
      const std::uint16_t v = c.mem_r16(tile + 2u);
      const std::uint16_t w = c.mem_r16(tile + 4u);
      const std::uint16_t h = c.mem_r16(tile + 6u);
      if (w == 0u && h == 0u) {
        continue;
      }
      c.mem_w8(packet + 3u, kPolyGT4Words);
      c.mem_w8(packet + 7u, kPolyGT4Code);
      writeXy(c, packet + 0x08u, screenX / kOne, screenY / kOne);
      writeXy(c, packet + 0x14u, (screenX + cosStep) / kOne, (screenY + sinStep) / kOne);
      writeXy(c, packet + 0x20u, (screenX - sinStep) / kOne, (screenY + cosStep) / kOne);
      writeXy(c, packet + 0x2Cu, (screenX + cosStep - sinStep) / kOne, (screenY + sinStep + cosStep) / kOne);
      for (std::uint32_t corner = 0; corner < 4u; ++corner) {
        const std::uint32_t colour = tile + 8u + corner * 4u;
        const std::uint32_t target = packet + 4u + corner * 12u;
        c.mem_w8(target, c.mem_r8(colour));
        c.mem_w8(target + 1u, c.mem_r8(colour + 1u));
        c.mem_w8(target + 2u, c.mem_r8(colour + 2u));
      }
      const auto u0 = static_cast<std::uint8_t>(u);
      const auto v0 = static_cast<std::uint8_t>(v);
      const auto u1 = static_cast<std::uint8_t>(u + w);
      const auto v1 = static_cast<std::uint8_t>(v + h);
      c.mem_w8(packet + 0x0Cu, u0);
      c.mem_w8(packet + 0x0Du, v0);
      c.mem_w8(packet + 0x18u, u1);
      c.mem_w8(packet + 0x19u, v0);
      c.mem_w8(packet + 0x24u, u0);
      c.mem_w8(packet + 0x25u, v1);
      c.mem_w8(packet + 0x30u, u1);
      c.mem_w8(packet + 0x31u, v1);
      const std::uint32_t paletteBit = static_cast<std::uint32_t>(c.mem_r8(tile + 8u + 4u + 3u)) << 7u;
      c.mem_w16(packet + 0x1Au, static_cast<std::uint16_t>(texturePage | paletteBit));
      c.mem_w16(packet + 0x0Eu, kTileClut);
      addPrim(c, bucket, packet);
      packet += kPolyGT4Bytes;
    }
  }

  const battle_cull::ScreenBox box = battle_cull::widenedBox(margin);
  c.mem_w8(packet + 3u, kTileWords);
  c.mem_w8(packet + 7u, kTileCode);
  c.mem_w8(packet + 4u, 0u);
  c.mem_w8(packet + 5u, 0u);
  c.mem_w8(packet + 6u, 0u);
  writeXy(c, packet + 8u, box.left, 0);
  writeXy(c, packet + 12u, box.right - box.left, kScreenHeight);
  addPrim(c, bucket, packet);
  c.mem_w32(kPacketCursor, packet + 16u);
}

// The flat fill's quad spans the retail 320 columns; it spans the canvas margins too.
void backdropOverride(Core *core) {
  Core &c = *core;
  const std::uint32_t packet = c.mem_r32(kPacketCursor);
  const bool tiled = c.mem_r8(kTiledBackdropShown) != 0u && c.mem_r32(kTiledBackdropLayout) != 0u;
  const bool fill = !tiled && c.mem_r8(kFlatFill) != 0u;
  dynarec::callOriginalToReturn(c, kBackdrop, "Vagrant BATTLE room backdrop");
  if (!fill) {
    return;
  }
  const battle_cull::ScreenBox box = battle_cull::widenedBox(battle_cull::canvasMargin(c));
  for (const std::uint32_t offset : kFillLeftX) {
    c.mem_w16(packet + offset, static_cast<std::uint16_t>(box.left));
  }
  for (const std::uint32_t offset : kFillRightX) {
    c.mem_w16(packet + offset, static_cast<std::uint16_t>(box.right));
  }
}

} // namespace

bool installBattleSky(Core &core) {
  return dynarec::installNativeOverride(core, kSkyDome, "Vagrant BATTLE sky dome", skyDomeOverride) &&
         dynarec::installNativeOverride(core, kBackdrop, "Vagrant BATTLE room backdrop", backdropOverride) &&
         dynarec::installNativeOverride(core, kTiledBackdrop, "Vagrant BATTLE tiled backdrop", tiledBackdropOverride);
}

} // namespace vagrant::battle_sky
