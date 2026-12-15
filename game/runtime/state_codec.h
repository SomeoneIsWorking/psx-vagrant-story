// The host owners' fields in the title's machine-state section.
#pragma once

#include "blob_codec.h"

#include <cstdint>

namespace vagrant::state {

template <class Enum> void writeEnum(psx::platform::BlobWriter &out, Enum value) {
  out.u8(static_cast<std::uint8_t>(value));
}

// False, leaving `value` alone, when the byte is past `last`.
template <class Enum> bool readEnum(psx::platform::BlobReader &in, Enum &value, Enum last) {
  const std::uint8_t raw = in.u8();
  if (!in.ok() || raw > static_cast<std::uint8_t>(last)) {
    return false;
  }
  value = static_cast<Enum>(raw);
  return true;
}

} // namespace vagrant::state
