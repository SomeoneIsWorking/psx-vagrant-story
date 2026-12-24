#include "render/battle_hud.h"

#include "core.h"
#include "execution/dynarec_dispatch.h"
#include "game.h"
#include "gp0_command.h"
#include "guest_widescreen_projection.h"
#include "hud_anchor_packets.h"
#include "render/battle_packets.h"
#include "touch_pad.h"

#include <algorithm>
#include <cstdint>
#include <vector>

namespace vagrant::battle_hud {
namespace {

// func_800CA2DC draws the gauges, the body figure, the mode mark and the status icons into the eight slots before
// vs_scratch.unk4, after the quick menu (func_800C9FE8), which has slots of its own.
constexpr std::uint32_t kGauges = 0x800CA2DCu;
constexpr std::uint32_t kGaugeSlots = 8u;
// The gauges and the figure end left of the status icons, whose row starts at x 148; the mode mark is x 236..309.
constexpr int kIconsLeft = 148;
constexpr int kIconsRight = 224;
// func_8008AC78 draws the room, then the minimap into the slots 4 and 5 of vs_scratch.unk4: the whole draw area back,
// the map's lines (func_80098F8C, its only call), the map's own draw area (x 216..312) and its frame.
constexpr std::uint32_t kRoomAndMap = 0x8008AC78u;
constexpr std::uint32_t kMapLines = 0x80098F8Cu;
constexpr std::uint32_t kMapFirstSlot = 4u;
constexpr std::uint32_t kMapSlots = 2u;
constexpr std::uint32_t kMapAreaSlot = 5u;
// The table's first entry DrawOTag walks from (ot + 0x2084) past vs_scratch.unk4 (ot + 0x48).
constexpr std::uint32_t kWalkRoot = 0x203Cu;
// Drawers of one element at (a0, a1): the timing word, the chain count and the change of a point value.
constexpr std::uint32_t kTimingWord = 0x800958A4u;
constexpr std::uint32_t kChainCount = 0x80095A4Cu;
constexpr std::uint32_t kPointChange = 0x8009695Cu;
// func_8009651C(SVECTOR *place, direction): the arrow at the edge a target is past; direction 1 left, 2 right.
constexpr std::uint32_t kTargetArrow = 0x8009651Cu;
constexpr std::uint32_t kArrowLeft = 1u;
constexpr std::uint32_t kArrowRight = 2u;
// func_800C1DC4(D_800EB9B8_unk990 *label): a body part's name, x (s16) at +4, with the line from it to the part.
constexpr std::uint32_t kPartName = 0x800C1DC4u;
constexpr std::uint32_t kPartNameX = 4u;
constexpr int kCentre = 160;

// The map from its corner to beside the body figure, clear of the thumb's buttons.
constexpr int kMapBesideFigure = -164;

// The map stands at the picture's right; under the touch buttons there, it changes to the left.
int mapShift(Core &core) {
  if (core.game->hostInput.touchPad().visible()) {
    return kMapBesideFigure;
  }
  return psx::present::hudMargins(core).right;
}

std::uint32_t frontOfTable(Core &core) {
  return core.mem_r32(battle_packets::kOrderingTable);
}

// What starts above this row is clear of the touch stick.
constexpr int kStickTop = 80;

int leftMargin(Core &core, int y) {
  return psx::present::hudMargins(core, y < kStickTop ? psx::present::HudRow::Top : psx::present::HudRow::Other).left;
}

// The row of the first vertex the packet draws, past the draw state before it.
int rowOf(Core &core, std::uint32_t packet) {
  std::uint32_t at = packet + 4u;
  const std::uint32_t end = at + core.mem_r8(packet + 3u) * 4u;
  while (at + 4u < end && core.mem_r8(at + 3u) >= 0xE0u) {
    at += 4u;
  }
  return core.mem_r16s(at + 6u);
}

void gaugesOverride(Core *host) {
  Core &core = *host;
  const psx::present::HorizontalMargins edges = psx::present::hudMargins(core);
  const std::uint32_t front = frontOfTable(core);
  const psx::present::HudSlots slots(core, front - kGaugeSlots * 4u, kGaugeSlots);
  dynarec::callOriginalToReturn(core, kGauges, "Vagrant BATTLE gauges");
  if (psx::present::frameWindows(core).drawn.total() == 0) {
    return;
  }
  for (const std::uint32_t packet : slots.linkedSince(core)) {
    psx::present::HudColumns columns;
    columns.include(core, packet);
    if (columns.covered.empty()) {
      continue;
    }
    if (columns.covered.right <= kIconsLeft) {
      core.hostPackets.moveX(core, front + kWalkRoot, packet, -leftMargin(core, rowOf(core, packet)));
    } else if (columns.covered.left >= kIconsRight) {
      core.hostPackets.moveX(core, front + kWalkRoot, packet, edges.right);
    }
  }
}

void moveMap(Core &core, std::uint32_t front, std::uint32_t packet) {
  core.hostPackets.moveX(core, front + kWalkRoot, packet, mapShift(core));
}

bool setsDrawArea(Core &core, std::uint32_t packet) {
  return core.mem_r8(packet + 3u) != 0u &&
         psx::gpu::Gp0Command(core.mem_r32(packet + 4u)).opcode() == psx::gpu::Gp0Opcode::SetDrawAreaTopLeft;
}

// A move takes a draw area to the picture's edge, not to a place within it: under the touch controls the packet is
// drawn with both corners moved.
void moveMapArea(Core &core, std::uint32_t front, std::uint32_t packet) {
  if (!core.game->hostInput.touchPad().visible()) {
    moveMap(core, front, packet);
    return;
  }
  std::vector<std::uint32_t> words(core.mem_r8(packet + 3u));
  for (std::uint32_t at = packet + 4u; std::uint32_t &word : words) {
    word = core.mem_r32(at);
    at += 4u;
    const psx::gpu::Gp0Opcode opcode = psx::gpu::Gp0Command(word).opcode();
    if (opcode == psx::gpu::Gp0Opcode::SetDrawAreaTopLeft || opcode == psx::gpu::Gp0Opcode::SetDrawAreaBottomRight) {
      word += static_cast<std::uint32_t>(kMapBesideFigure); // x is the lowest field, and the map's is past 164
    }
  }
  core.hostPackets.replace(core, front + kWalkRoot, packet, words);
}

void mapLinesOverride(Core *host) {
  Core &core = *host;
  const std::uint32_t front = frontOfTable(core);
  const psx::present::HudSlots slots(core, front + kMapFirstSlot * 4u, kMapSlots);
  dynarec::callOriginalToReturn(core, kMapLines, "Vagrant BATTLE minimap lines");
  if (mapShift(core) == 0) {
    return;
  }
  for (const std::uint32_t packet : slots.linkedSince(core)) {
    moveMap(core, front, packet);
  }
}

// What the walk draws before the lines is the map's: its frame and its draw area, the first of the two the pass links.
// The second, below the lines, gives the whole area back.
void roomAndMapOverride(Core *host) {
  Core &core = *host;
  const std::uint32_t front = frontOfTable(core);
  const psx::present::HudSlots slots(core, front + kMapAreaSlot * 4u, 1);
  dynarec::callOriginalToReturn(core, kRoomAndMap, "Vagrant BATTLE room and minimap");
  if (mapShift(core) == 0) {
    return;
  }
  const std::vector<std::uint32_t> packets = slots.linkedSince(core);
  const auto area = [&core](std::uint32_t packet) {
    return setsDrawArea(core, packet);
  };
  const auto mapArea = std::ranges::find_if(packets, area);
  if (mapArea == packets.end() || std::none_of(mapArea + 1, packets.end(), area)) {
    return;
  }
  for (auto packet = packets.begin(); packet < mapArea; ++packet) {
    moveMap(core, front, *packet);
  }
  moveMapArea(core, front, *mapArea);
}

// A drawer of an element at the picture's left, its place in a0 and a1.
template <std::uint32_t Address> void leftElementOverride(Core *host) {
  Core &core = *host;
  core.r[psx::cpu::kA0] -= static_cast<std::uint32_t>(leftMargin(core, static_cast<int>(core.r[psx::cpu::kA1])));
  dynarec::callOriginalToReturn(core, Address, "Vagrant BATTLE left element");
}

// The guest draws from the half word at `address` moved `dx` columns, and finds it as it was afterwards.
void drawMoved(Core &core, std::uint32_t address, int dx, std::uint32_t drawer) {
  const std::uint16_t place = core.mem_r16(address);
  core.mem_w16(address, static_cast<std::uint16_t>(place + dx));
  dynarec::callOriginalToReturn(core, drawer, "Vagrant BATTLE side element");
  core.mem_w16(address, place);
}

void targetArrowOverride(Core *host) {
  Core &core = *host;
  const std::uint32_t direction = core.r[psx::cpu::kA1];
  const psx::present::HorizontalMargins edges = psx::present::hudMargins(core);
  const int dx = (direction & kArrowLeft) != 0u ? -edges.left : (direction & kArrowRight) != 0u ? edges.right : 0;
  drawMoved(core, core.r[psx::cpu::kA0], dx, kTargetArrow);
}

void partNameOverride(Core *host) {
  Core &core = *host;
  const std::uint32_t place = core.r[psx::cpu::kA0] + kPartNameX;
  const psx::present::HorizontalMargins edges = psx::present::hudMargins(core);
  drawMoved(core, place, core.mem_r16s(place) < kCentre ? -edges.left : edges.right, kPartName);
}

} // namespace

bool installBattleHud(Core &core) {
  return dynarec::installNativeOverride(core, kGauges, "Vagrant BATTLE gauges", gaugesOverride) &&
         dynarec::installNativeOverride(core, kRoomAndMap, "Vagrant BATTLE room and minimap", roomAndMapOverride) &&
         dynarec::installNativeOverride(core, kMapLines, "Vagrant BATTLE minimap lines", mapLinesOverride) &&
         dynarec::installNativeOverride(
             core, kTimingWord, "Vagrant BATTLE timing word", leftElementOverride<kTimingWord>) &&
         dynarec::installNativeOverride(
             core, kChainCount, "Vagrant BATTLE chain count", leftElementOverride<kChainCount>) &&
         dynarec::installNativeOverride(
             core, kPointChange, "Vagrant BATTLE point change", leftElementOverride<kPointChange>) &&
         dynarec::installNativeOverride(core, kTargetArrow, "Vagrant BATTLE target arrow", targetArrowOverride) &&
         dynarec::installNativeOverride(core, kPartName, "Vagrant BATTLE part name", partNameOverride);
}

} // namespace vagrant::battle_hud
