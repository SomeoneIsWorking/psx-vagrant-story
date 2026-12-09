// Little-endian reads of guest main RAM by KSEG0 address, 0 outside RAM.
#pragma once

#include "core.h"
#include "guest_memory_map.h"

#include <cstdint>
#include <optional>

namespace vagrant::render {

template <std::uint32_t Bytes> std::uint32_t readGuest(const Core &core, std::uint32_t address) {
  const std::optional<std::uint32_t> offset = psx::mainRamOffset(address);
  if (!offset.has_value()) {
    return 0u;
  }
  std::uint32_t value = 0u;
  for (std::uint32_t i = 0; i < Bytes; ++i) {
    value |= static_cast<std::uint32_t>(core.ram[(*offset + i) & (psx::kMainRamBytes - 1u)]) << (8u * i);
  }
  return value;
}

} // namespace vagrant::render
