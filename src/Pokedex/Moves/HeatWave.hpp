#pragma once

#include <Types/Enums/GameMechanics.hpp>
#include <Types/Enums/Move.hpp>
#include <Types/Enums/MoveCategory.hpp>
#include <Types/Enums/MoveTarget.hpp>
#include <Types/Enums/Status.hpp>
#include <Types/Enums/Type.hpp>
#include <Types/Move.hpp>
#include <Types/Random.hpp>
#include <string_view>

namespace pokesim::dex {
struct HeatWave {
  static constexpr Move name(GameMechanics = {}) { return Move::HEAT_WAVE; }
  static constexpr Type type(GameMechanics) { return Type::FIRE; }
  static constexpr MoveCategory category(GameMechanics) { return MoveCategory::SPECIAL; }

  static constexpr types::baseAccuracy accuracy(GameMechanics) { return 90U; }
  static constexpr types::basePower basePower(GameMechanics) { return 95U; }
  static constexpr types::pp basePp(GameMechanics) { return 10U; }

  struct targetSecondaryEffect {
    static constexpr types::percentChance chance(GameMechanics) { return 10U; }
    static constexpr Status status(GameMechanics) { return Status::BRN; }
  };

  static constexpr MoveTarget target(GameMechanics) { return MoveTarget::ALL_FOES; }

  struct Strings {
    static constexpr std::string_view name() { return "Heat Wave"; }
    static constexpr std::string_view smogonId() { return "heatwave"; }
  };

  static constexpr GameMechanics latest() { return GameMechanics::SCARLET_VIOLET; }
};
}  // namespace pokesim::dex
