#pragma once

#include <Types/Damage.hpp>
#include <Types/Enums/GameMechanics.hpp>
#include <Types/Enums/Move.hpp>
#include <Types/Enums/MoveCategory.hpp>
#include <Types/Enums/MoveTarget.hpp>
#include <Types/Enums/Type.hpp>
#include <Types/Move.hpp>
#include <string_view>

namespace pokesim::dex {
struct RazorLeaf {
  static constexpr Move name(GameMechanics = {}) { return Move::RAZOR_LEAF; }
  static constexpr Type type(GameMechanics) { return Type::GRASS; }
  static constexpr MoveCategory category(GameMechanics) { return MoveCategory::PHYSICAL; }

  static constexpr types::baseAccuracy accuracy(GameMechanics) { return 95U; }
  static constexpr types::basePower basePower(GameMechanics) { return 55U; }
  static constexpr types::pp basePp(GameMechanics) { return 25U; }
  static constexpr types::critStage critStageBoost(GameMechanics) { return 1U; }

  static constexpr MoveTarget target(GameMechanics) { return MoveTarget::ALL_FOES; }

  struct Strings {
    static constexpr std::string_view name() { return "Razor Leaf"; }
    static constexpr std::string_view smogonId() { return "razorleaf"; }
  };

  static constexpr GameMechanics latest() { return GameMechanics::SCARLET_VIOLET; }
};
}  // namespace pokesim::dex
