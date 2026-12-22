#pragma once

#include <cstdint>

namespace pokesim::dex {
// Pokemon nature name
enum class Nature : std::uint8_t {
  HARDY = 0U,
  LONELY = 1U,
  BRAVE = 2U,
  ADAMANT = 3U,
  NAUGHTY = 4U,
  BOLD = 5U,
  DOCILE = 6U,
  RELAXED = 7U,
  IMPISH = 8U,
  LAX = 9U,
  TIMID = 10U,
  HASTY = 11U,
  SERIOUS = 12U,
  JOLLY = 13U,
  NAIVE = 14U,
  MODEST = 15U,
  MILD = 16U,
  QUIET = 17U,
  BASHFUL = 18U,
  RASH = 19U,
  CALM = 20U,
  GENTLE = 21U,
  SASSY = 22U,
  CAREFUL = 23U,
  QUIRKY = 24U,

  NO_NATURE = 255U,
};

static constexpr std::uint8_t TOTAL_NATURE_COUNT = 25U;
}  // namespace pokesim::dex
