// SCREFF2.PRG's white ring around what another person sees (Sydney's and Ashley's visions), drawn out to the edges of
// the wide picture.
#pragma once

#include <cstdint>

class Core;

namespace vagrant::vision_ring {

// Owns the ring of the overlay just published at `base`; nothing when another overlay is there.
void install(Core &core, std::uint32_t base);

} // namespace vagrant::vision_ring
