// BATTLE's packet scratch (vs_Scratch at 0x1F800000): the packet cursor, the ordering table, the view matrix, and the
// SDK steps its native passes take on them.
#pragma once

#include "projected_vertex.h"

#include <cstdint>

class Core;

namespace vagrant::battle_packets {

inline constexpr std::uint32_t kPacketCursor = 0x1F800000u;
inline constexpr std::uint32_t kOrderingTable = 0x1F800004u;
// Where the walk of an ordering table starts, 2081 entries in.
inline constexpr std::uint32_t kWalkRoot = 0x2084u;
inline constexpr std::uint32_t kViewMatrix =
    0x1F800014u; // vs_Scratch.viewMatrix: 5 rotation words, then the translation

// Resident libgte rcos/rsin.
inline constexpr std::uint32_t kRcos = 0x80040F24u;
inline constexpr std::uint32_t kRsin = 0x80040F28u;

// MVMVA rotation * V0 + translation, sf 1 (RotTrans); the word at 0x80098234.
inline constexpr std::uint32_t kRtv0Tr = 0x4A480012u;

struct Projected {
  std::int32_t x = 0;
  std::int32_t y = 0;
  std::int32_t depth = 0;
  psx::gte::ProjectedVertex vertex; // SXY2 with the GTE's place
};

// vs_main_frameBuf: the buffer being drawn, 0 or 1.
std::uint32_t backBuffer(Core &c);

// The retail code never tests the packet buffer's end. Called between two drawers of the draw tail: once less than half
// of the buffer is free, its packets move to the host and the next drawer starts at its front.
void makeRoom(Core &c);

// Links `packet` at the head of `bucket`, as AddPrim does.
void addPrim(Core &c, std::uint32_t bucket, std::uint32_t packet);

// The OT entry for `depth`.
std::uint32_t bucket(Core &c, std::int32_t depth);

// BATTLE's insertTPage macro: a DR_TPAGE of `tpage` at the cursor, linked at OT[depth].
void insertTPage(Core &c, std::int32_t depth, std::uint32_t tpage);

// SetRotMatrix and SetTransMatrix on the view matrix.
void loadViewMatrix(Core &c);

// RotTransPers: the screen point and its OT depth.
Projected project(Core &c, std::int16_t vx, std::int16_t vy, std::int16_t vz);

// RotTransPers's SWC2 of the point into a packet word, its place kept as the guest's store keeps it.
void storeVertex(Core &c, std::uint32_t address, const Projected &point);

// RotTrans of the SVECTOR at `address`: the view-space VECTOR.
struct Vector {
  std::int32_t x = 0;
  std::int32_t y = 0;
  std::int32_t z = 0;
};
Vector rotTrans(Core &c, std::uint32_t address);

std::uint32_t packXy(std::int32_t x, std::int32_t y);

std::int32_t rsin(Core &c, std::int32_t angle);
std::int32_t rcos(Core &c, std::int32_t angle);

} // namespace vagrant::battle_packets
