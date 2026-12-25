#include "render/battle_packets.h"

#include "core.h"
#include "emit_memory.h"
#include "execution/dynarec_dispatch.h"
#include "gte_registers.h"
#include "host_packets.h"

namespace vagrant::battle_packets {
namespace {

// rood-reverse vs_main_frameBuf, vs_main_ot[2] and vs_main_prims[2] (vs_battle_exec allocates 0x20000 bytes each);
// the walk starts at ot + 2081 entries.
constexpr std::uint32_t kBackBuffer = 0x8005E210u;
constexpr std::uint32_t kOrderingTables = 0x80055C80u;
constexpr std::uint32_t kPacketBuffers = 0x8005E0C0u;
constexpr std::uint32_t kPacketBufferBytes = 0x20000u;
constexpr std::uint32_t kWalkRoot = 0x2084u;

} // namespace

void makeRoom(Core &c) {
  const std::uint32_t buffer = c.mem_r32(kBackBuffer) * 4u;
  const std::uint32_t begin = c.mem_r32(kPacketBuffers + buffer);
  c.hostPackets.makeRoom(c,
                         {.root = c.mem_r32(kOrderingTables + buffer) + kWalkRoot,
                          .begin = begin,
                          .end = begin + kPacketBufferBytes,
                          .cursor = kPacketCursor},
                         kPacketBufferBytes / 2u);
}

void addPrim(Core &c, std::uint32_t bucket, std::uint32_t packet) {
  const std::uint32_t head = c.mem_r32(bucket);
  c.mem_w32(packet, (c.mem_r32(packet) & 0xFF000000u) | (head & 0x00FFFFFFu));
  c.mem_w32(bucket, (head & 0xFF000000u) | (packet & 0x00FFFFFFu));
}

std::uint32_t bucket(Core &c, std::int32_t depth) {
  return c.mem_r32(kOrderingTable) + static_cast<std::uint32_t>(depth) * 4u;
}

void insertTPage(Core &c, std::int32_t depth, std::uint32_t tpage) {
  const std::uint32_t packet = c.mem_r32(kPacketCursor);
  c.mem_w32(packet + 4u, 0xE1000200u | (tpage & 0x1FFu));
  c.mem_w32(packet + 8u, 0u);
  c.mem_w32(packet, 0x02000000u);
  addPrim(c, bucket(c, depth), packet);
  c.mem_w32(kPacketCursor, packet + 0x0Cu);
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
  gte.writeData(psx::gte::kVxy0,
                (static_cast<std::uint32_t>(static_cast<std::uint16_t>(vy)) << 16u) | static_cast<std::uint16_t>(vx));
  gte.writeData(psx::gte::kVz0, static_cast<std::uint32_t>(static_cast<std::int32_t>(vz)));
  gte.execute(psx::gte::kRtps);
  Projected out;
  out.vertex = gte.projected(2);
  out.x = static_cast<std::int16_t>(out.vertex.word() & 0xFFFFu);
  out.y = static_cast<std::int16_t>(out.vertex.word() >> 16u);
  out.depth = static_cast<std::int32_t>(gte.readData(psx::gte::kSz3)) >> 2;
  return out;
}

void storeVertex(Core &c, std::uint32_t address, const Projected &point) {
  psx::present::EmitMemory(c).storeVertex(address, point.vertex);
}

Vector rotTrans(Core &c, std::uint32_t address) {
  psx::cpu::Gte &gte = c.gte();
  gte.writeData(psx::gte::kVxy0, c.mem_r32(address));
  gte.writeData(psx::gte::kVz0, static_cast<std::uint32_t>(static_cast<std::int16_t>(c.mem_r16(address + 4u))));
  gte.execute(kRtv0Tr);
  return {static_cast<std::int32_t>(gte.readData(psx::gte::kMac1)),
          static_cast<std::int32_t>(gte.readData(psx::gte::kMac2)),
          static_cast<std::int32_t>(gte.readData(psx::gte::kMac3))};
}

std::uint32_t packXy(std::int32_t x, std::int32_t y) {
  return (static_cast<std::uint32_t>(x) & 0xFFFFu) | (static_cast<std::uint32_t>(y) << 16u);
}

std::int32_t rsin(Core &c, std::int32_t angle) {
  return static_cast<std::int32_t>(dynarec::callReturning1(c, kRsin, static_cast<std::uint32_t>(angle)));
}

std::int32_t rcos(Core &c, std::int32_t angle) {
  return static_cast<std::int32_t>(dynarec::callReturning1(c, kRcos, static_cast<std::uint32_t>(angle)));
}

} // namespace vagrant::battle_packets
