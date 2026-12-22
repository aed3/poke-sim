#pragma once

#include <cstdint>

namespace pokesim::dex {
enum class Weather : std::uint8_t {
  NO_WEATHER = 0U,
  RAIN_DANCE,
  SUNNY_DAY,
  SANDSTORM,
  HAIL,
  DESOLATE_LAND,
  PRIMORDIAL_SEA,
  SNOWSCAPE,
};

static constexpr std::uint8_t TOTAL_WEATHER_COUNT = 7U;
}  // namespace pokesim::dex
