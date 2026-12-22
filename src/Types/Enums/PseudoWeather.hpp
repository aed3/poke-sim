#pragma once

#include <cstdint>

namespace pokesim::dex {
enum class PseudoWeather : std::uint8_t {
  NO_PSEUDO_WEATHER = 0U,
  FAIRY_LOCK,
  GRAVITY,
  ION_DELUGE,
  MAGIC_ROOM,
  MUD_SPORT,
  TRICK_ROOM,
  WATER_SPORT,
  WONDER_ROOM,
};

static constexpr std::uint8_t TOTAL_PSEUDO_WEATHER_COUNT = 8U;
}  // namespace pokesim::dex
