#pragma once

#include <cstdint>

namespace pokesim::dex {
enum class SpeciesProperty : std::uint8_t {
  NONE = 0U,
  COSMETIC = 1U << 0U,
  BATTLE_ONLY = 1U << 1U,
  MEGA_EVOLUTION = 1U << 2U,
  PRIMAL_REVERSION = 1U << 3U,
  GIGANTAMAX = 1U << 4U,
  CANNOT_DYNAMAX = 1U << 5U,
};

constexpr SpeciesProperty operator|(SpeciesProperty propertyA, SpeciesProperty propertyB) {
  return static_cast<SpeciesProperty>(static_cast<std::uint8_t>(propertyA) | static_cast<std::uint8_t>(propertyB));
}

constexpr bool operator&(SpeciesProperty propertyA, SpeciesProperty propertyB) {
  return (static_cast<std::uint8_t>(propertyA) & static_cast<std::uint8_t>(propertyB)) != 0U;
}
}  // namespace pokesim::dex
