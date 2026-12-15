#include "render/battle_effects.h"

#include "core.h"
#include "execution/dynarec_dispatch.h"
#include "render/battle_cull.h"
#include "render/battle_packets.h"

#include <array>
#include <cstdint>

namespace vagrant::battle_effects {
namespace {

using battle_packets::addPrim;
using battle_packets::bucket;
using battle_packets::insertTPage;
using battle_packets::kPacketCursor;
using battle_packets::packXy;
using battle_packets::project;
using battle_packets::Projected;

// func_800BB874 (4DEA8.c): one LINE_F2 per odd row from x 0 to the published width, then a DR_TPAGE.
constexpr std::uint32_t kScanlines = 0x800BB874u;
constexpr std::uint32_t kLineF2Bytes = 0x10u;
constexpr std::uint32_t kScanlineTPageBytes = 0x08u;
constexpr std::uint8_t kLineF2SemiTrans = 0x42u;

// The room particle state (146C.c, set by setParticleEffect): D_800F1DD4_t[*0x800F1DC0] at *0x800F1DD4.
constexpr std::uint32_t kTickSpeed = 0x8005E24Cu; // vs_gametime_tickspeed
constexpr std::uint32_t kFrozen = 0x800F1BA4u;
constexpr std::uint32_t kFall = 0x800F1D98u; // s16[3]: one tick's drift
constexpr std::uint32_t kParticleCount = 0x800F1DC0u;
constexpr std::uint32_t kParticles = 0x800F1DD4u;
constexpr std::uint32_t kParticleBytes = 0x10u;
constexpr std::uint32_t kLanded = 0x0Cu;  // u8 unkC: 0 in the air, 1 on the floor
constexpr std::uint32_t kAge = 0x0Du;     // u8 unkD
constexpr std::uint32_t kUnseen = 0x0Eu;  // u8 unkE: 0 after a draw, 2 before one
constexpr std::uint32_t kHeading = 0x0Fu; // u8 unkF
constexpr std::int32_t kRetailRows = 240;
constexpr std::int32_t kNearDepth = 4;
constexpr std::int32_t kFarDepth = 2048;
constexpr std::int32_t kReachLeft = -639;
constexpr std::int32_t kReachRight = 960;

// Resident rand and BATTLE's particle helpers, called as the passes call them.
constexpr std::uint32_t kRand = 0x80026EC4u;
constexpr std::uint32_t kRespawn = 0x80090A1Cu;      // func_80090A1C: back to the top of the room
constexpr std::uint32_t kFloorHeight = 0x8008DC7Cu;  // func_8008DC7C(x, z)
constexpr std::uint32_t kEmberRespawn = 0x8008FA14u; // func_8008FA14
constexpr std::uint32_t kFloorCell = 0x8008B764u;    // func_8008B764(x / 128, z / 128, 0): the MpdTile under a point
constexpr std::uint32_t kCellKindMask = 0x1Fu;       // MpdTile unk0_0
constexpr std::uint32_t kCellNoFloor = 0x1Fu;

// func_8008F440: the rain pass.
constexpr std::uint32_t kRain = 0x8008F440u;
constexpr std::uint32_t kLineG2Bytes = 0x14u;
constexpr std::uint8_t kLineG2Words = 4u;
constexpr std::uint8_t kLineG2SemiTrans = 0x52u;
constexpr std::uint32_t kTPageSemiQuarter = 0x60u; // getTPage(0, 3, 0, 0)
constexpr std::uint32_t kTPageQuarterAt64 = 0x71u; // getTPage(0, 3, 64, 256)
// A landed drop's splash: a POLY_FT4 48 units square on the floor, its 8 frames at v 192..208 of that page.
constexpr std::int32_t kSplashReach = 24;
constexpr std::int32_t kSplashLift = 64;
constexpr std::uint8_t kPolyFT4Words = 9u;
constexpr std::uint8_t kPolyFT4SemiTrans = 0x2Eu;
constexpr std::uint32_t kPolyFT4Bytes = 0x28u;
constexpr std::uint8_t kSplashTop = 192u;
constexpr std::uint8_t kSplashBottom = 208u;
constexpr std::uint16_t kSplashClut = (226u << 6u) | (1008u >> 4u);

// func_8008FDC4: the snow pass, two TILEs a flake.
constexpr std::uint32_t kFlakes = 0x8008FDC4u;
constexpr std::uint8_t kTileWords = 3u;
constexpr std::uint8_t kTileSemiTrans = 0x62u;
constexpr std::uint32_t kTileBytes = 0x10u;

// func_8008FAC8: the rising ember pass, one POLY_G4 a particle.
constexpr std::uint32_t kEmbers = 0x8008FAC8u;
constexpr std::int32_t kEmberTop = -1024;
constexpr std::int32_t kEmberNearDepth = 64;
constexpr std::int16_t kEmberLength = 192;
constexpr std::uint8_t kPolyG4Words = 8u;
constexpr std::uint8_t kPolyG4SemiTrans = 0x3Au;
constexpr std::uint32_t kPolyG4Bytes = 0x24u;
constexpr std::uint32_t kTPageEmbers = 0x20u; // getTPage(0, 1, 0, 0)

// func_80090434: the screen-space dust pass, linked at OT[4].
constexpr std::uint32_t kDust = 0x80090434u;
constexpr std::uint32_t kDustOrigin = 0x800F1CE0u; // D_800F1CE0, read as an SVECTOR
constexpr std::uint32_t kDustFade = 0x800F1DC7u;   // s8 D_800F1DC7: rises to 96 while frozen
constexpr std::int32_t kDustFadeMax = 96;
constexpr std::int32_t kDustDepth = 4;
constexpr std::uint32_t kLastX = 0x08u; // s16 unk8: last frame's screen point, -1 before one
constexpr std::uint32_t kLastY = 0x0Au;
constexpr std::uint32_t kTPageDust = 0x31u; // getTPage(0, 1, 64, 256)

struct Particle {
  Core &c;
  std::uint32_t at;
  std::int16_t get(std::uint32_t axis) const {
    return static_cast<std::int16_t>(c.mem_r16(at + axis * 2u));
  }
  void set(std::uint32_t axis, std::int32_t value) const {
    c.mem_w16(at + axis * 2u, static_cast<std::uint16_t>(value));
  }
  std::uint8_t byte(std::uint32_t offset) const {
    return c.mem_r8(at + offset);
  }
  void setByte(std::uint32_t offset, std::int32_t value) const {
    c.mem_w8(at + offset, static_cast<std::uint8_t>(value));
  }
  Projected project() const {
    return battle_packets::project(c, get(0), get(1), get(2));
  }
};

std::int16_t fall(Core &c, std::uint32_t axis) {
  return static_cast<std::int16_t>(c.mem_r16(kFall + axis * 2u));
}

// One tick of an unseen particle's fall: the drift's y shifted by its unseen byte (sllv, so modulo 32).
void fallUnseen(const Particle &p, std::uint8_t unseen) {
  p.set(1, p.get(1) + (fall(p.c, 1) << (unseen & 31u)));
}

std::int32_t frameTicks(Core &c) {
  return static_cast<std::int32_t>(c.mem_r32(kTickSpeed)) >> 1;
}

bool frozen(Core &c) {
  return c.mem_r16(kFrozen) != 0u;
}

std::int32_t rand(Core &c) {
  return static_cast<std::int32_t>(dynarec::callReturning0(c, kRand));
}

// One tick of a seen snow flake or dust speck: its heading takes a random turn, it drifts by `drift` and sways
// sideways along the heading, and an occasional one bobs (age 1..32) before settling again.
void wander(const Particle &p, const battle_packets::Vector &drift) {
  Core &c = p.c;
  const std::int32_t heading = (p.byte(kHeading) + ((rand(c) & 15) - 7)) & 127;
  p.setByte(kHeading, heading);
  const std::int32_t sine = battle_packets::rsin(c, heading << 5);
  const std::int32_t cosine = battle_packets::rcos(c, heading << 5);
  const std::uint8_t age = p.byte(kAge);
  if (age != 0u) {
    p.set(0, p.get(0) + drift.x + (sine >> 9));
    p.set(2, p.get(2) + drift.z - (cosine >> 9));
    p.set(1, p.get(1) - (battle_packets::rsin(c, age << 6) >> 9));
    p.setByte(kAge, age + 1 > 32 ? 0 : age + 1);
  } else {
    p.set(0, p.get(0) + drift.x + (sine >> 10));
    p.set(2, p.get(2) + drift.z - (cosine >> 10));
    if ((rand(c) & 127) == 0) {
      p.setByte(kAge, 1);
    }
  }
  p.set(1, p.get(1) + drift.y);
}

// A landed drop's splash or flake ages a frame and respawns after eight ticks.
void fadeLanded(const Particle &p, bool still, std::int32_t ticks) {
  if (!still) {
    p.setByte(kAge, p.byte(kAge) + ticks);
  }
  if (p.byte(kAge) >= 8u) {
    dynarec::callReturning1(p.c, kRespawn, p.at);
  }
}

bool inRows(std::int32_t y) {
  return y > 0 && y < kRetailRows;
}

bool inColumns(std::int32_t x, const battle_cull::ScreenBox &box) {
  return x > box.left && x < box.right;
}

void scanlinesOverride(Core *core) {
  Core &c = *core;
  const int margin = battle_cull::canvasMargin(c);
  const std::uint32_t first = c.mem_r32(kPacketCursor);
  dynarec::callOriginalToReturn(c, kScanlines, "Vagrant BATTLE scanlines");
  if (margin == 0) {
    return;
  }
  const battle_cull::ScreenBox box = battle_cull::widenedBox(margin);
  const std::uint32_t last = c.mem_r32(kPacketCursor) - kScanlineTPageBytes;
  for (std::uint32_t line = first; line < last; line += kLineF2Bytes) {
    if (c.mem_r8(line + 7u) != kLineF2SemiTrans) {
      continue;
    }
    c.mem_w16(line + 8u, static_cast<std::uint16_t>(box.left));
    c.mem_w16(line + 12u, static_cast<std::uint16_t>(box.right));
  }
}

// A particle that projected inside the screen moves as seen next tick, one that did not as unseen (straight down, four
// times as fast), and only seen ones land; that verdict, and through it the passes' rand draws, already follows the
// camera in retail. The native passes take it on the widened columns, so a particle beside the 4:3 screen moves,
// lands and respawns as one on it. At 4:3 every write and guest call is retail's.

// Respawns `p` from the top of the room unless a seen particle below the floor plane lands; `canLand` adds the rain
// pass's floor cell test.
template <typename CanLand> void settle(const Particle &p, std::int32_t i, CanLand canLand) {
  Core &c = p.c;
  if (p.get(1) <= 0) {
    return;
  }
  if (p.byte(kUnseen) == 0u && (i & 1) != 0 && canLand()) {
    p.setByte(kLanded, 1);
    p.setByte(kAge, 0);
    const auto floor = static_cast<std::int32_t>(static_cast<std::int16_t>(dynarec::callReturning2(
        c, kFloorHeight, static_cast<std::uint32_t>(p.get(0)), static_cast<std::uint32_t>(p.get(2)))));
    p.set(1, (floor << 17) >> 17);
    return;
  }
  dynarec::callReturning1(c, kRespawn, p.at);
}

void rainOverride(Core *core) {
  Core &c = *core;
  const battle_cull::ScreenBox box = battle_cull::widenedBox(battle_cull::canvasMargin(c));
  battle_packets::loadViewMatrix(c);
  const std::int32_t ticks = frameTicks(c);
  const bool still = frozen(c);
  const auto count = static_cast<std::int16_t>(c.mem_r16(kParticleCount));
  const std::uint32_t first = c.mem_r32(kParticles);
  for (std::int32_t i = 0; i < count; ++i) {
    const Particle p{c, first + static_cast<std::uint32_t>(i) * kParticleBytes};
    if (p.byte(kLanded) != 0u) {
      std::array<Projected, 4> corner{};
      for (std::uint32_t k = 0; k < corner.size(); ++k) {
        const std::int32_t dx = (k & 1u) != 0u ? kSplashReach : -kSplashReach;
        const std::int32_t dz = (k & 2u) != 0u ? kSplashReach : -kSplashReach;
        corner[k] = project(c, static_cast<std::int16_t>(p.get(0) + dx), p.get(1), static_cast<std::int16_t>(p.get(2) + dz));
      }
      const std::int32_t depth = corner[3].depth - kSplashLift;
      if (depth <= 0 || depth >= kFarDepth) {
        dynarec::callReturning1(c, kRespawn, p.at);
        continue;
      }
      const std::uint32_t prim = c.mem_r32(kPacketCursor);
      const auto u = static_cast<std::uint8_t>((p.byte(kAge) >> 1) * 16);
      c.mem_w8(prim + 3u, kPolyFT4Words);
      c.mem_w32(prim + 0x04u, 0x00808080u | (static_cast<std::uint32_t>(kPolyFT4SemiTrans) << 24u));
      for (std::uint32_t k = 0; k < corner.size(); ++k) {
        const std::uint32_t vertex = prim + 0x08u + k * 8u;
        battle_packets::storeVertex(c, vertex, corner[k]);
        c.mem_w8(vertex + 4u, static_cast<std::uint8_t>(u + ((k & 1u) != 0u ? 16u : 0u)));
        c.mem_w8(vertex + 5u, (k & 2u) != 0u ? kSplashBottom : kSplashTop);
      }
      c.mem_w16(prim + 0x0Eu, kSplashClut);
      c.mem_w16(prim + 0x16u, kTPageQuarterAt64);
      addPrim(c, bucket(c, depth), prim);
      c.mem_w32(kPacketCursor, prim + kPolyFT4Bytes);
      fadeLanded(p, still, ticks);
      continue;
    }
    if (!still) {
      for (std::int32_t tick = 0; tick < ticks; ++tick) {
        const std::uint8_t unseen = p.byte(kUnseen);
        fallUnseen(p, unseen);
        if (unseen == 0u) {
          p.set(0, p.get(0) + fall(c, 0));
          p.set(2, p.get(2) + fall(c, 2));
        }
      }
    }
    p.setByte(kUnseen, 2);
    const Projected head = p.project();
    if (head.x >= kReachLeft && head.x < kReachRight && head.depth < kFarDepth) {
      if (inRows(head.y) && inColumns(head.x, box) && head.depth > kNearDepth) {
        const Projected tail =
            project(c, static_cast<std::int16_t>(p.get(0) - fall(c, 0)), static_cast<std::int16_t>(p.get(1) - fall(c, 1)),
                    static_cast<std::int16_t>(p.get(2) - fall(c, 2)));
        const std::uint32_t packet = c.mem_r32(kPacketCursor);
        c.mem_w8(packet + 3u, kLineG2Words);
        c.mem_w32(packet + 4u, 0x00806060u | (static_cast<std::uint32_t>(kLineG2SemiTrans) << 24u));
        battle_packets::storeVertex(c, packet + 8u, head);
        c.mem_w32(packet + 12u, 0x00642020u);
        battle_packets::storeVertex(c, packet + 16u, tail);
        addPrim(c, bucket(c, head.depth), packet);
        c.mem_w32(kPacketCursor, packet + kLineG2Bytes);
        insertTPage(c, head.depth, kTPageSemiQuarter);
        p.setByte(kUnseen, 0);
      }
    } else {
      dynarec::callReturning1(c, kRespawn, p.at);
    }
    settle(p, i, [&] {
      const std::uint32_t cell =
          dynarec::callReturning4(c, kFloorCell, static_cast<std::uint32_t>(p.get(0) / 128),
                                  static_cast<std::uint32_t>(p.get(2) / 128), 0u, 0u);
      return cell != 0u && (c.mem_r32(cell) & kCellKindMask) != kCellNoFloor;
    });
  }
}

// One grey semi-transparent TILE at `packet`, linked at OT[depth]; its corner is `at` where the pass stored the
// projection there, else (x, y).
void emitFlake(Core &c, std::uint32_t packet, std::int32_t depth, const Projected *at, std::int32_t x, std::int32_t y,
               std::uint8_t size, std::uint8_t shade) {
  c.mem_w8(packet + 3u, kTileWords);
  c.mem_w8(packet + 4u, shade);
  c.mem_w8(packet + 5u, shade);
  c.mem_w8(packet + 6u, shade);
  c.mem_w8(packet + 7u, kTileSemiTrans);
  if (at != nullptr) {
    battle_packets::storeVertex(c, packet + 8u, *at);
  } else {
    c.mem_w32(packet + 8u, packXy(x, y));
  }
  c.mem_w16(packet + 12u, size);
  c.mem_w16(packet + 14u, size);
  addPrim(c, bucket(c, depth), packet);
}

void flakesOverride(Core *core) {
  Core &c = *core;
  const battle_cull::ScreenBox box = battle_cull::widenedBox(battle_cull::canvasMargin(c));
  battle_packets::loadViewMatrix(c);
  const std::int32_t ticks = frameTicks(c);
  const bool still = frozen(c);
  const auto count = static_cast<std::int16_t>(c.mem_r16(kParticleCount));
  const std::uint32_t first = c.mem_r32(kParticles);
  for (std::int32_t i = 0; i < count; ++i) {
    const Particle p{c, first + static_cast<std::uint32_t>(i) * kParticleBytes};
    std::uint32_t prim = c.mem_r32(kPacketCursor);
    if (p.byte(kLanded) != 0u) {
      const Projected at = p.project();
      if (!inRows(at.y) || !inColumns(at.x, box) || at.depth <= kNearDepth) {
        dynarec::callReturning1(c, kRespawn, p.at);
        continue;
      }
      const auto shade = static_cast<std::uint8_t>(128 - (p.byte(kAge) << 4));
      emitFlake(c, prim, at.depth, &at, at.x, at.y, 2u, shade);
      c.mem_w32(kPacketCursor, prim + kTileBytes);
      insertTPage(c, at.depth, kTPageSemiQuarter);
      fadeLanded(p, still, ticks);
      continue;
    }
    if (!still) {
      for (std::int32_t tick = 0; tick < ticks; ++tick) {
        const std::uint8_t unseen = p.byte(kUnseen);
        if (unseen != 0u) {
          fallUnseen(p, unseen);
          continue;
        }
        wander(p, {fall(c, 0) >> 3, fall(c, 1) >> 3, fall(c, 2) >> 3});
      }
    }
    p.setByte(kUnseen, 2);
    const Projected at = p.project();
    if (at.x >= kReachLeft && at.x < kReachRight && at.depth < kFarDepth) {
      if (at.depth > kNearDepth) {
        const auto flake = [&](const Projected *stored, std::int32_t x, std::int32_t y, std::uint8_t size) {
          if (!inRows(y) || !inColumns(x, box)) {
            return;
          }
          emitFlake(c, prim, at.depth, stored, x, y, size, 255u);
          prim += kTileBytes;
          p.setByte(kUnseen, 0);
        };
        flake(&at, at.x, at.y, (i & 1) != 0 ? 2u : 1u);
        flake(nullptr, at.x + (battle_packets::rsin(c, i << 5) >> 6), at.y - (battle_packets::rcos(c, i << 5) >> 6),
              (i & 1) == 0 ? 2u : 1u);
        if (p.byte(kUnseen) == 0u) {
          c.mem_w32(kPacketCursor, prim);
          insertTPage(c, at.depth, kTPageQuarterAt64);
        }
      }
    } else {
      dynarec::callReturning1(c, kRespawn, p.at);
    }
    settle(p, i, [] { return true; });
  }
}

// The ember pass's verdict only draws; it takes the widened columns.
void embersOverride(Core *core) {
  Core &c = *core;
  const battle_cull::ScreenBox box = battle_cull::widenedBox(battle_cull::canvasMargin(c));
  battle_packets::loadViewMatrix(c);
  const auto speed = static_cast<std::int32_t>(c.mem_r32(kTickSpeed));
  const bool still = frozen(c);
  const auto count = static_cast<std::int16_t>(c.mem_r16(kParticleCount));
  const std::uint32_t first = c.mem_r32(kParticles);
  for (std::int32_t i = 0; i < count; ++i) {
    const Particle p{c, first + static_cast<std::uint32_t>(i) * kParticleBytes};
    if (p.byte(kLanded) != 0u) {
      continue;
    }
    if (!still) {
      p.set(1, p.get(1) - p.byte(kHeading) * speed);
      if (p.get(1) < kEmberTop) {
        dynarec::callReturning1(c, kEmberRespawn, p.at);
      }
    }
    const Projected head = p.project();
    if (!inRows(head.y) || !inColumns(head.x, box) || head.depth <= kEmberNearDepth || head.depth >= kFarDepth) {
      continue;
    }
    const Projected tail = project(c, p.get(0), static_cast<std::int16_t>(p.get(1) + kEmberLength), p.get(2));
    const std::int32_t dx = (tail.x - head.x) / 32;
    const std::int32_t dy = (tail.y - head.y) / 32;
    const std::uint32_t prim = c.mem_r32(kPacketCursor);
    c.mem_w8(prim + 3u, kPolyG4Words);
    c.mem_w32(prim + 0x04u, 0x00200820u | (static_cast<std::uint32_t>(kPolyG4SemiTrans) << 24u));
    c.mem_w32(prim + 0x08u, packXy(head.x + dx + dy, head.y + dy - dx));
    c.mem_w32(prim + 0x0Cu, 0x004040C0u);
    battle_packets::storeVertex(c, prim + 0x10u, head);
    c.mem_w32(prim + 0x14u, 0x00000000u);
    battle_packets::storeVertex(c, prim + 0x18u, tail);
    c.mem_w32(prim + 0x1Cu, 0x00200820u);
    c.mem_w32(prim + 0x20u, packXy(head.x + dx - dy, head.y + dy + dx));
    addPrim(c, bucket(c, tail.depth), prim);
    c.mem_w32(kPacketCursor, prim + kPolyG4Bytes);
    insertTPage(c, tail.depth, kTPageEmbers);
  }
}

// The screen-space dust pass natively: positions wrap in a 320x240x256 box and project about the screen centre, so
// part of the field already lands beside the retail columns; the TILE verdicts, which only draw, take the widened
// columns. The box wraps every 320 columns, so a speck one period over is the same speck: those repeats land only
// beside the retail columns and fill the margins as evenly as the screen, drawn there and nowhere else.
void dustOverride(Core *core) {
  Core &c = *core;
  const int margin = battle_cull::canvasMargin(c);
  const battle_cull::ScreenBox box = battle_cull::widenedBox(margin);
  const auto inDustColumns = [&box](std::int32_t x) { return x >= box.left && x < box.right; };
  const auto inMargin = [&](std::int32_t x) { return inDustColumns(x) && (x < 0 || x >= battle_cull::kRetailWidth); };
  const std::int32_t periods = 1 + 2 * margin / battle_cull::kRetailWidth;
  battle_packets::loadViewMatrix(c);
  const battle_packets::Vector origin = battle_packets::rotTrans(c, kDustOrigin);
  const battle_packets::Vector velocity = battle_packets::rotTrans(c, kFall);
  const battle_packets::Vector drift{(velocity.x - origin.x) >> 3, (velocity.y - origin.y) >> 3,
                                     (velocity.z - origin.z) >> 3};
  const std::int32_t ticks = frameTicks(c);
  const bool still = frozen(c);
  std::int32_t fade = static_cast<std::int8_t>(c.mem_r8(kDustFade));
  if (!still) {
    if (fade != 0) {
      fade -= 8;
    }
  } else if (fade < kDustFadeMax) {
    fade += 8;
  }
  c.mem_w8(kDustFade, static_cast<std::uint8_t>(fade));
  std::uint32_t prim = c.mem_r32(kPacketCursor);
  const auto dust = [&](std::int32_t x, std::int32_t y, bool large, std::int32_t shade) {
    emitFlake(c, prim, kDustDepth, nullptr, x, y, large ? 2u : 1u, static_cast<std::uint8_t>(shade));
    prim += kTileBytes;
  };
  const auto count = static_cast<std::int16_t>(c.mem_r16(kParticleCount));
  const std::uint32_t first = c.mem_r32(kParticles);
  for (std::int32_t i = 0; i < count; ++i) {
    const Particle p{c, first + static_cast<std::uint32_t>(i) * kParticleBytes};
    if (!still) {
      for (std::int32_t tick = 0; tick < ticks; ++tick) {
        wander(p, drift);
        p.set(2, p.get(2) & 255);
        if (p.get(0) < 0) {
          p.set(0, p.get(0) + battle_cull::kRetailWidth);
        }
        if (p.get(0) > battle_cull::kRetailWidth) {
          p.set(0, p.get(0) - battle_cull::kRetailWidth);
        }
        if (p.get(1) < 0) {
          p.set(1, p.get(1) + kRetailRows);
        }
        if (p.get(1) > kRetailRows) {
          p.set(1, p.get(1) - kRetailRows);
        }
      }
    }
    const std::int32_t distance = (p.get(2) << 2) + 3072;
    const std::int32_t x = ((p.get(0) - 160) << 12) / distance + 160;
    const std::int32_t y = ((p.get(1) - 120) << 12) / distance + 120;
    std::int32_t shade = (255 - p.get(2)) / 4 - (fade - 32);
    if (shade < 0) {
      shade = 0;
    }
    const bool large = (i & 1) != 0;
    const bool inRows = static_cast<std::uint32_t>(y) < static_cast<std::uint32_t>(kRetailRows);
    const auto lastX = static_cast<std::int16_t>(c.mem_r16(p.at + kLastX));
    const std::uint16_t lastY = c.mem_r16(p.at + kLastY);
    const bool trail = lastY < kRetailRows;
    const std::int32_t trailY = y - (y - static_cast<std::int16_t>(lastY)) * 2;
    const std::int32_t speckShade = shade;
    if (inDustColumns(x) && inRows) {
      dust(x, y, large, shade);
    }
    if (inDustColumns(lastX) && trail) {
      shade >>= 1;
      dust(lastX, lastY, large, shade);
      shade >>= 1;
      dust(x - (x - lastX) * 2, trailY, large, shade);
    }
    for (std::int32_t period = 1; margin != 0 && period <= periods; ++period) {
      for (const std::int32_t side : {-period, period}) {
        // The repeat's trail keeps the speck's step, moved by the repeat's offset at this frame's depth.
        const std::int32_t shift =
            ((p.get(0) + side * battle_cull::kRetailWidth - 160) << 12) / distance + 160 - x;
        if (inRows && inMargin(x + shift)) {
          dust(x + shift, y, large, speckShade);
        }
        if (trail && inMargin(lastX + shift)) {
          dust(lastX + shift, lastY, large, speckShade >> 1);
          if (inMargin(x - (x - lastX) * 2 + shift)) {
            dust(x - (x - lastX) * 2 + shift, trailY, large, speckShade >> 2);
          }
        }
      }
    }
    if (!still) {
      c.mem_w16(p.at + kLastX, static_cast<std::uint16_t>(x));
      c.mem_w16(p.at + kLastY, static_cast<std::uint16_t>(y));
    }
  }
  c.mem_w32(kPacketCursor, prim);
  insertTPage(c, kDustDepth, kTPageDust);
}

} // namespace

bool installBattleEffects(Core &core) {
  return dynarec::installNativeOverride(core, kScanlines, "Vagrant BATTLE scanlines", scanlinesOverride) &&
         dynarec::installNativeOverride(core, kRain, "Vagrant BATTLE rain", rainOverride) &&
         dynarec::installNativeOverride(core, kFlakes, "Vagrant BATTLE snow", flakesOverride) &&
         dynarec::installNativeOverride(core, kEmbers, "Vagrant BATTLE embers", embersOverride) &&
         dynarec::installNativeOverride(core, kDust, "Vagrant BATTLE dust", dustOverride);
}

} // namespace vagrant::battle_effects
