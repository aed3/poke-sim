#pragma once

#include <Types/Enums/GameMechanics.hpp>
#include <Types/Enums/Move.hpp>
#include <Types/Enums/MoveCategory.hpp>
#include <Types/Enums/MoveProperty.hpp>
#include <Types/Enums/MoveTarget.hpp>
#include <Types/Enums/Type.hpp>
#include <Types/Move.hpp>
#include <Types/Stats.hpp>
#include <string_view>

namespace pokesim::dex {
struct Howl {
  static constexpr Move name(GameMechanics = {}) { return Move::HOWL; }
  static constexpr Type type(GameMechanics) { return Type::NORMAL; }
  static constexpr MoveCategory category(GameMechanics) { return MoveCategory::STATUS; }

  static constexpr types::baseAccuracy accuracy(GameMechanics) { return 100U; }
  static constexpr types::pp basePp(GameMechanics) { return 40U; }

  struct targetPrimaryEffect {
    static constexpr types::boost atkBoost(GameMechanics) { return 1; }
  };

  static constexpr MoveProperty properties(GameMechanics) { return MoveProperty::SOUND | MoveProperty::BYPASS_PROTECT; }
  static constexpr MoveTarget target(GameMechanics) { return MoveTarget::ALLIES_AND_SELF; }

  struct Strings {
    static constexpr std::string_view name() { return "Howl"; }
    static constexpr std::string_view smogonId() { return "howl"; }
  };

  static constexpr GameMechanics latest() { return GameMechanics::SCARLET_VIOLET; }
};
}  // namespace pokesim::dex
