#pragma once

#include <array>
#include <cstdint>
#include <entt/entity/entity.hpp>

namespace pokesim {
struct Constants {
  static constexpr std::uint64_t MAX_ENTITIES = entt::entt_traits<entt::id_type>::entity_mask;

  static constexpr std::uint8_t TYPES_PER_POKEMON = 2U;

  static constexpr std::array<float, 7U> STAT_BOOST_STAGES{1.0F, 1.5F, 2.0F, 2.5F, 3.0F, 3.5F, 4.0F};
  static constexpr float MULTI_TARGET_MODIFIER = 0.75;

  // The 35%-35%-15%-15% out of 100 for 2-3-4-5 hits added so each index is the sum of the chance of its hit count and
  // the hit counts less than it so it works with the randomEventChances function
  static constexpr std::array<std::uint8_t, 4U> PROGRESSIVE_MULTI_HIT_CHANCES{35U, 70U, 85U, 100U};

  static constexpr std::uint8_t FIXED_POINT_SCALING_FACTOR = 12U;
  static constexpr std::uint16_t FIXED_POINT_SCALE = 1U << FIXED_POINT_SCALING_FACTOR;
  static constexpr std::uint16_t FIXED_POINT_HALF_SCALE = FIXED_POINT_SCALE / 2U;

  static constexpr std::uint8_t SIDE_COUNT = 2U;

  static constexpr std::uint8_t PP_USE_DEDUCTION = 1U;

  struct PokemonLevel {
    static constexpr std::uint8_t MAX = 100U;
    static constexpr std::uint8_t MIN = 1U;
    static constexpr std::uint8_t DEFAULT = 100U;
  };

  struct PokemonBaseStat {
    static constexpr std::uint8_t MAX = 255U;
    static constexpr std::uint8_t MIN = 1U;
    static constexpr std::uint8_t DEFAULT = 1U;
  };

  struct PokemonHpStat {
    static constexpr std::uint16_t MAX = 1428U;
    static constexpr std::uint16_t MIN = 1U;
    static constexpr std::uint16_t DEFAULT = 1U;
  };

  struct PokemonCurrentHpStat {
    // TODO(aed3): Should this be doubled for dynamax or should that be a different value?
    static constexpr std::uint16_t MAX = 1428U;
    static constexpr std::uint16_t MIN = 0U;
    static constexpr std::uint16_t DEFAULT = 0U;
  };

  struct PokemonStat {
    static constexpr std::uint16_t MAX = 633U;
    static constexpr std::uint16_t MIN = 1U;
    static constexpr std::uint16_t DEFAULT = 1U;
  };

  struct PokemonEffectiveStat {
    static constexpr std::uint16_t MAX = 65535U;
    static constexpr std::uint16_t MIN = 1U;
    static constexpr std::uint16_t DEFAULT = 1U;
  };

  struct PokemonEffectiveSpeStat {
    static constexpr std::uint16_t MAX = 65535U;
    // A Pokemon with a speed stat of 7 or less (i.e. level 1 Shuckle) that is paralyzed with -6 speed boosts can have
    // no speed.
    static constexpr std::uint16_t MIN = 0U;
    static constexpr std::uint16_t DEFAULT = 1U;
  };

  struct PokemonEv {
    static constexpr std::uint8_t MAX = 255U;
    static constexpr std::uint8_t MIN = 0U;
    static constexpr std::uint8_t DEFAULT = 0U;
  };

  struct PokemonIv {
    static constexpr std::uint8_t MAX = 31U;
    static constexpr std::uint8_t MIN = 0U;
    static constexpr std::uint8_t DEFAULT = 0U;
  };

  struct PokemonStatBoost {
    static constexpr std::int8_t MAX = 6;
    static constexpr std::int8_t MIN = -6;
    static constexpr std::int8_t DEFAULT = 0;
  };

  struct PokemonStatBoostChange {
    static constexpr std::int8_t MAX = 12;
    static constexpr std::int8_t MIN = -12;
    static constexpr std::int8_t DEFAULT = 0;
  };

  struct PokemonHeightDecimeters {
    static constexpr std::uint16_t MAX = 1000;
    static constexpr std::uint16_t MIN = 1;
  };

  struct PokemonWeightHectograms {
    static constexpr std::uint16_t MAX = 10000;
    static constexpr std::uint16_t MIN = 0;
  };

  struct MoveMaxPp {
    static constexpr std::uint8_t MAX = 64U;
    static constexpr std::uint8_t MIN = 1U;
    static constexpr std::uint8_t DEFAULT = 1U;

    static constexpr std::uint8_t COPIED_WITH_TRANSFORM = 5U;
  };

  struct MovePp {
    static constexpr std::uint8_t MAX = MoveMaxPp::MAX;
    static constexpr std::uint8_t MIN = 0U;
    static constexpr std::uint8_t DEFAULT = 0U;
  };

  struct MoveBasePower {
    static constexpr std::uint8_t MAX = 255U;
    static constexpr std::uint8_t MIN = 1U;
    static constexpr std::uint8_t DEFAULT = 1U;
  };

  struct MovePower {
    // Last Respects (5050) user with Supreme Overlord (1.4x), boosted by ally's Power Spot (1.3x) and Helping Hand
    // (1.5x), holding a Spell Tag (1.2x)
    static constexpr std::uint16_t MAX = 16544U;
    static constexpr std::uint16_t MIN = 1U;
    static constexpr std::uint16_t DEFAULT = 1U;
  };

  struct MoveBaseAccuracy {
    static constexpr std::uint8_t MAX = 100U;
    static constexpr std::uint8_t MIN = 1U;
    static constexpr std::uint8_t DEFAULT = 100U;
  };

  struct MoveAccuracy {
    // +6 Accuracy boosted with Compound Eyes holding a Zoom Lens
    static constexpr std::uint16_t MAX = 468U;
    static constexpr std::uint16_t MIN = 1U;
    static constexpr std::uint16_t DEFAULT = 100U;
  };

  struct MoveHits {
    static constexpr std::uint8_t MAX = 10U;
    static constexpr std::uint8_t MIN = 1U;
    static constexpr std::uint8_t DEFAULT = 1U;
  };

  struct MoveBaseEffectChance {
    static constexpr std::uint8_t MAX = 100U;
    static constexpr std::uint8_t MIN = 1U;
    static constexpr std::uint8_t DEFAULT = 100U;
  };

  struct MovePriority {
    static constexpr std::int8_t MAX = 5;  // 8 is theoretically possible, but no existing move has more than 5
    static constexpr std::int8_t MIN = -7;
    static constexpr std::int8_t DEFAULT = 0;
  };

  struct BadPoisonStages {
    static constexpr std::uint8_t MAX = 15U;
    static constexpr std::uint8_t MIN = 0U;
    static constexpr std::uint8_t DEFAULT = 0U;
  };

  struct StallMoveUses {
    static constexpr std::uint8_t MAX = 6U;
    static constexpr std::uint8_t MIN = 1U;
    static constexpr std::uint8_t DEFAULT = 1U;
  };

  struct EffectDuration {
    static constexpr std::uint8_t MAX = 8U;
    static constexpr std::uint8_t MIN = 0U;
    static constexpr std::uint8_t DEFAULT = 5U;

    static constexpr std::uint8_t STALL_MOVE = 2U;
  };

  struct CritStage {
    // 255 is theoretically possible, but the various effects that can increase crit chance can be added up to 6 at most
    // as of now. 6 is possible from a Farfetch'd with Super Luck holding a Leek using Slash after Focus Energy.
    static constexpr std::uint8_t MAX = 6U;
    static constexpr std::uint8_t MIN = 0U;
    static constexpr std::uint8_t DEFAULT = 0U;
  };

  struct Damage {
    static constexpr std::uint16_t MAX = 65535U;
    static constexpr std::uint16_t MIN = 1U;
    static constexpr std::uint16_t DEFAULT = 1U;
    static constexpr std::uint16_t IMMUNE = 0U;
  };

  struct DamageRollCount {
    static constexpr std::uint8_t MAX = 16U;
    static constexpr std::uint8_t MIN = 1U;
    static constexpr std::uint8_t DEFAULT = 16U;
  };

  struct TypeEffectivenessShift {
    static constexpr std::int8_t MAX = 3;
    static constexpr std::int8_t MIN = -7;
    static constexpr std::int8_t DEFAULT = 0;
  };

  struct TeamSize {
    static constexpr std::uint8_t MAX = 6U;
    static constexpr std::uint8_t MIN = 1U;
  };

  struct ActivePokemonSlotsPerSide {
    static constexpr std::uint8_t MAX = 2U;
    static constexpr std::uint8_t MIN = 1U;

    static constexpr std::uint8_t DOUBLES = 2U;
    static constexpr std::uint8_t SINGLES = 1U;
  };

  struct ActivePokemon {
    static constexpr std::uint8_t MAX = ActivePokemonSlotsPerSide::MAX * SIDE_COUNT;
    static constexpr std::uint8_t MIN = 0U;
  };

  struct MoveSlots {
    static constexpr std::uint8_t MAX = 4U;
    static constexpr std::uint8_t MIN = 1U;
  };

  struct Targets {
    static constexpr std::uint8_t MAX = 3U;
    static constexpr std::uint8_t MIN = 1U;
    static constexpr std::uint8_t DEFAULT = 1U;
  };

  struct PercentChance {
    static constexpr std::uint8_t MAX = 100U;
    static constexpr std::uint8_t MIN = 0U;
    static constexpr std::uint8_t DEFAULT = 100U;
  };

  struct Probability {
    static constexpr float MAX = 1.0F;
    static constexpr float MIN = 0.0F;
    static constexpr float DEFAULT = 1.0F;
  };

  static constexpr auto ProbabilityToPercentChance = PercentChance::MAX / Probability::MAX;
  static constexpr auto PercentChanceToProbability = Probability::MAX / PercentChance::MAX;

  struct AnalyzeEffectMultiplier {
    static constexpr float MAX = PokemonHpStat::MAX;
    static constexpr float MIN = 0.0F;
    static constexpr float DEFAULT = 1.0F;
  };

  struct ActionQueueLength {
    // TODO(aed3): 64 is a guess, so find out what the actual number is
    static constexpr std::uint8_t MAX = 64U;
    static constexpr std::uint8_t MIN = 0U;
  };

  // Synonymous with Showdown's `Battle.eventDepth` property
  struct EffectStackLength {
    static constexpr std::uint8_t MAX = 8U;
    static constexpr std::uint8_t MIN = 1U;
  };

  struct TurnCount {
    // Technically 65535, but battles over 1000 turns aren't usually supported on Showdown
    static constexpr std::uint16_t MAX = 1000U;
    static constexpr std::uint16_t MIN = 0U;
    static constexpr std::uint16_t DEFAULT = 0U;
  };
};
}  // namespace pokesim
