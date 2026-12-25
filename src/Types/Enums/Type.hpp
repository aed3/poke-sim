#pragma once

#include <cstdint>

namespace pokesim::dex {
// Pokemon type name
enum class Type : std::uint8_t {
  NORMAL = 0U,
  FIGHTING = 1U,
  FLYING = 2U,
  POISON = 3U,
  GROUND = 4U,
  ROCK = 5U,
  BUG = 6U,
  GHOST = 7U,
  STEEL = 8U,
  FIRE = 9U,
  WATER = 10U,
  GRASS = 11U,
  ELECTRIC = 12U,
  PSYCHIC = 13U,
  ICE = 14U,
  DRAGON = 15U,
  DARK = 16U,
  FAIRY = 17U,

  STELLAR = 99U,
  NO_TYPE = 255U,
};

static constexpr std::uint8_t TOTAL_TYPE_COUNT = 18U;
}  // namespace pokesim::dex
