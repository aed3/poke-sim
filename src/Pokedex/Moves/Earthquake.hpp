#pragma once

#include <Types/Enums/GameMechanics.hpp>
#include <Types/Enums/Move.hpp>
#include <Types/Enums/MoveCategory.hpp>
#include <Types/Enums/MoveTarget.hpp>
#include <Types/Enums/Type.hpp>
#include <Types/Move.hpp>
#include <string_view>

namespace pokesim::dex {
struct Earthquake {
  static constexpr Move name(GameMechanics = {}) { return Move::EARTHQUAKE; }
  static constexpr Type type(GameMechanics) { return Type::GROUND; }
  static constexpr MoveCategory category(GameMechanics) { return MoveCategory::PHYSICAL; }

  static constexpr types::baseAccuracy accuracy(GameMechanics) { return 100U; }
  static constexpr types::basePower basePower(GameMechanics) { return 100U; }
  static constexpr types::pp basePp(GameMechanics) { return 10U; }

  static constexpr MoveTarget target(GameMechanics) { return MoveTarget::ALLIES_AND_FOES; }

  struct Strings {
    static constexpr std::string_view name() { return "Earthquake"; }
    static constexpr std::string_view smogonId() { return "earthquake"; }
  };

  static constexpr GameMechanics latest() { return GameMechanics::SCARLET_VIOLET; }
};
}  // namespace pokesim::dex
