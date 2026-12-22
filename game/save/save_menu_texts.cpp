#include "save/save_menu_texts.h"

#include "core.h"

#include <cstdint>
#include <cstdlib>
#include <lucent/log.h>
#include <string_view>

namespace vagrant::save_menu {
namespace {

// MCMAN.BIN: 137 halfword offsets, in halfwords, and then the texts (rood-reverse assets/MENU/MCMAN.BIN.yaml).
constexpr std::uint32_t kTextCount = 137u;

constexpr std::uint8_t kSpace = 0x8Fu;
constexpr std::uint8_t kPeriod = 0xA0u;
constexpr std::uint8_t kWaitArrow = 0xE6u; // the text waits for a button
constexpr std::uint8_t kEnd = 0xE7u;
constexpr std::uint8_t kNewLine = 0xE8u;

enum class Closing : std::uint8_t { None, WaitArrow };

struct Text {
  std::uint32_t index;
  std::string_view words;
  Closing closing = Closing::None;
};

// The format texts (25, 28 to 31) are left: psxport formats a blank card file itself, so they cannot come up.
constexpr Text kTexts[]{
    {4u, "SAVED GAMES"},                                                          // slot1, the heading over the list
    {7u, "Reading saved games..."},                                               // checking
    {8u, "The saved games cannot be read.", Closing::WaitArrow},                  // insertError
    {9u, "No saved game found.", Closing::WaitArrow},                             // emptyCard
    {11u, "Loading failed.\nThe saved game cannot be read.", Closing::WaitArrow}, // loadfailed
    {12u, "Select a saved game."},                                                // selectFile
    {14u, "Saving..."},                                                           // saving
    {15u, "Loading..."},                                                          // loading
    {21u, "Saves cannot be read.\nPlease try again.", Closing::WaitArrow},        // removed
    {22u, "Reading saved games..."},                                              // accessing0
    {23u, "Reading saved games..."},                                              // accessing1
    {34u, "No saved games found.", Closing::WaitArrow},                           // noData
    {35u, "There is no room for another save.", Closing::WaitArrow},              // cardFull
};

std::uint8_t glyph(char letter) {
  if (letter >= 'A' && letter <= 'Z') {
    return static_cast<std::uint8_t>(0x0A + (letter - 'A'));
  }
  if (letter >= 'a' && letter <= 'z') {
    return static_cast<std::uint8_t>(0x24 + (letter - 'a'));
  }
  switch (letter) {
  case ' ':
    return kSpace;
  case '.':
    return kPeriod;
  case '\n':
    return kNewLine;
  default:
    lucent::error("vagrant-saves", "the save menu's font has no code here for '{}'", letter);
    std::abort();
  }
}

} // namespace

void rewordTexts(Core &core, std::uint32_t tablePointer) {
  const std::uint32_t table = core.mem_r32(tablePointer);
  if (core.mem_r16(table) != kTextCount) {
    lucent::error("vagrant-saves", "no save menu texts at 0x{:08X}; the game's own words stay", table);
    return;
  }
  for (const Text &text : kTexts) {
    const std::uint32_t start = table + (core.mem_r16(table + text.index * 2u) * 2u);
    const std::uint32_t limit = table + (core.mem_r16(table + (text.index + 1u) * 2u) * 2u);
    const std::uint32_t length =
        static_cast<std::uint32_t>(text.words.size()) + (text.closing == Closing::WaitArrow ? 2u : 1u);
    if (start + length > limit) {
      lucent::error("vagrant-saves", "save menu text {} has no room for '{}'", text.index, text.words);
      std::abort();
    }
    std::uint32_t at = start;
    for (const char letter : text.words) {
      core.mem_w8(at++, glyph(letter));
    }
    if (text.closing == Closing::WaitArrow) {
      core.mem_w8(at++, kWaitArrow);
    }
    core.mem_w8(at, kEnd);
  }
}

} // namespace vagrant::save_menu
