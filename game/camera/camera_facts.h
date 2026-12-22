#pragma once

#include <cstdint>

namespace vagrant::camera {

// BATTLE `cameraOrbitInput` (func_8006E158): L1/R1 turn the follow camera's yaw by 0x200 at up to 40 a frame.
inline constexpr std::uint32_t kOrbitInput = 0x8006E158u;
inline constexpr std::int32_t kOrbitTopSpeed = 40;
// BATTLE `firstPersonLook` (func_8006EC7C): free look; the analog stick turns yaw and pitch by its byte's offset past
// the dead zone (`vs_battle_mapStickDeadZone`, [64, 192) centred) over 3 a frame, 21 at full travel.
inline constexpr std::uint32_t kFirstPersonLook = 0x8006EC7Cu;
inline constexpr std::int32_t kLookTopSpeed = (0xFF - 192) / 3;
// The same function's D-pad turn: 32 a frame on each axis, the left stick's speed in free look.
inline constexpr std::int32_t kLookPadSpeed = 32;

// BATTLE `vs_battle_cameraCurrentSpherical`: yaw, pitch (negative is above the target), distance, then the L1/R1
// turn in flight (0 none).
inline constexpr std::uint32_t kSpherical = 0x800F19D0u;
inline constexpr std::uint32_t kYaw = kSpherical;
inline constexpr std::uint32_t kPitch = kSpherical + 4u;
inline constexpr std::uint32_t kTurnInFlight = kSpherical + 0x10u;
inline constexpr std::int32_t kAngleMask = 0xFFF;
inline constexpr std::int32_t kFullTurn = 0x1000;
// The port's mouse speed at 100% sensitivity: a full turn is 4096 counts, about 13 cm of an 800 dpi mouse.
inline constexpr double kMouseStepsPerCount = 1.0;

// BATTLE `cameraRoomPitch` (func_8007CE74): the pitches a room script gives the follow camera, highest and lowest.
inline constexpr std::int32_t kRoomPitchHighest = -0x300;
inline constexpr std::int32_t kRoomPitchLowest = -0x80;

// BATTLE `cameraMode`; cameraOrbitInput ignores input while `battleLoopState` is 3, or 2 with this mode 4 or 11.
inline constexpr std::uint32_t kCameraMode = 0x800F18F0u;
inline constexpr std::uint32_t kLoopStateEvent = 3u;
inline constexpr std::uint32_t kLoopStateCamera = 2u;
inline constexpr std::uint32_t kLockedCameraModeA = 4u;
inline constexpr std::uint32_t kLockedCameraModeB = 11u;

} // namespace vagrant::camera
