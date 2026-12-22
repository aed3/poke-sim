#pragma once

#include <cstdint>

namespace pokesim::dex {
enum class Terrain : std::uint8_t {
  NO_TERRAIN = 0U,
  ELECTRIC_TERRAIN,
  GRASSY_TERRAIN,
  MISTY_TERRAIN,
  PSYCHIC_TERRAIN,
};

static constexpr std::uint8_t TOTAL_TERRAIN_COUNT = 4U;
}  // namespace pokesim::dex
