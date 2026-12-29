#pragma once

#include <cstdint>

namespace vagrant::pad {

// Read from SLUS_010.40's unique _sysInit -> PadInitDirect call and its two driver-record stores.
inline constexpr std::uint32_t kSlot0Buffer = 0x8005DFF0u;
inline constexpr std::uint32_t kSlot1Buffer = 0x8005E012u;
inline constexpr std::uint32_t kDriverPointerTable = 0x8003FCF0u;
inline constexpr std::uint32_t kDriverPointerStride = 240u;

// `vs_main_portInfo[0]`: the controller's mode, and its left stick, which upstream calls rStick.
inline constexpr std::uint32_t kPortMode = 0x80050190u;
inline constexpr std::uint32_t kPortLeftX = kPortMode + 3u;
inline constexpr std::uint32_t kPortLeftY = kPortMode + 4u;
inline constexpr std::uint8_t kModeAnalog = 7u;
// `vs_main_buttonsPreviousState`, by then this frame's held buttons; R2 walks.
inline constexpr std::uint32_t kHeldButtons = 0x8005E1C0u;
inline constexpr std::uint32_t kHeldWalk = 0x2u;

// BATTLE func_8006E7F0: moves Ashley by the stick past its dead zone, else the d-pad, turned by the camera's yaw. The
// push only gives the angle: stats +0x33 is the speed, +0x31 with R2 held or under actor flag 0x80000.
inline constexpr std::uint32_t kFieldMovement = 0x8006E7F0u;
inline constexpr int kStickCentre = 0x80;
inline constexpr int kStickDeadZone = 64;
inline constexpr int kStickTravel = 63; // from the dead zone's edge to the axis's end

static_assert(kSlot1Buffer - kSlot0Buffer == 34u);

} // namespace vagrant::pad
