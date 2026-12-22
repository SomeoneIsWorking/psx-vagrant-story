#pragma once

#include <cstdint>

namespace vagrant::sync {

// libetc VSync, the native frame boundary.
inline constexpr std::uint32_t kVSync = 0x8001F6C4u;

// The libetc field counter VSync polls; startIntrVSync clears it and the resident VBlank handler increments it.
// StockVSync refuses a negative query without it, and CD_cw 0x80021470 calls VSync(-1).
inline constexpr std::uint32_t kVSyncQueryCounter = 0x80032114u;

// VSync leaves the HBlank count (root counter 1) here as it returns from a wait. BATTLE's lineCount func_800E45B4 is
// the counter less this word: the scan lines since the frame's wait, which the enemy AI compares with its budget
// D_800F16F4 (490) before it lets an enemy decide or act.
inline constexpr std::uint32_t kVSyncReturnLine = 0x80030FE4u;

} // namespace vagrant::sync
