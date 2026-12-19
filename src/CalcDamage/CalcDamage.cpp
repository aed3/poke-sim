#include "CalcDamage.hpp"

#include <Battle/Helpers/IntegerModify.hpp>
#include <Battle/Pokemon/ManagePokemonState.hpp>
#include <Battle/Pokemon/PokemonProperties.hpp>
#include <Components/BasePower.hpp>
#include <Components/Boosts.hpp>
#include <Components/CalcDamage/Aliases.hpp>
#include <Components/CalcDamage/CriticalHit.hpp>
#include <Components/CalcDamage/DamageRollSides.hpp>
#include <Components/CalcDamage/TemporaryMoveProperties.hpp>
#include <Components/Damage.hpp>
#include <Components/Debug/DebugLog.hpp>
#include <Components/EntityHolders/Battle.hpp>
#include <Components/EntityHolders/Side.hpp>
#include <Components/HitCount.hpp>
#include <Components/Level.hpp>
#include <Components/Names/TypeNames.hpp>
#include <Components/PlayerSide.hpp>
#include <Components/Pokedex/CritStageBoost.hpp>
#include <Components/RNGSeed.hpp>
#include <Components/RandomEventOutputs.hpp>
#include <Components/SimulationResults.hpp>
#include <Components/SpeciesTypes.hpp>
#include <Components/Stats.hpp>
#include <Components/Tags/MovePropertyTags.hpp>
#include <Components/Tags/PokemonTags.hpp>
#include <Components/Tags/Selection.hpp>
#include <Components/Tags/SimulationTags.hpp>
#include <Components/Tags/TargetTags.hpp>
#include <Config/Require.hpp>
#include <Pokedex/Effects/headers.hpp>
#include <Pokedex/EnumToTag/MoveEnumToTag.hpp>
#include <Pokedex/Pokedex.hpp>
#include <SimulateTurn/CalcDamageSpecifics.hpp>
#include <Simulation/Formulas.hpp>
#include <Simulation/RunEvent.hpp>
#include <Simulation/Simulation.hpp>
#include <Simulation/SimulationOptions.hpp>
#include <Types/Constants.hpp>
#include <Types/Damage.hpp>
#include <Types/Enums/DamageRollKind.hpp>
#include <Types/Enums/PlayerSideId.hpp>
#include <Types/Enums/StabBoostKind.hpp>
#include <Types/Event.hpp>
#include <Types/MechanicConstants.hpp>
#include <Types/Registry.hpp>
#include <Utilities/EntityFilter.hpp>
#include <cmath>
#include <cstddef>
#include <type_traits>

#include "CalcDamageDebugChecks.hpp"

namespace pokesim::calc_damage {
namespace {
auto getMoveFilter(Simulation& simulation) {
  return pokesim::internal::EntityFilter<pokesim::tags::CurrentMoveHit>{simulation};
}

#ifdef POKESIM_TEST_CHECK_UTILITIES
void addDamageToDebugLog(
  types::handle handle, Battle battle, internal::calc_damage::DamageFormulaVariables damageFormulaVariables,
  Damage damage, Attacker attacker, Defender defender, const Simulation& simulation) {
  pokesim::debug::DebugMoveData moveData{handle.all_of<tags::Crit>(), damage.val, damageFormulaVariables};

  types::registry& registry = *handle.registry();
  moveData.attacker = registry.get<Id>(attacker.val).val;
  moveData.defender = registry.get<Id>(defender.val).val;
  simulation.pokedex().forEachLoadedMove([&moveData, &handle](dex::Move move) {
    if (dex::hasTag(move, handle)) {
      moveData.move = move;
    }
  });
  registry.get_or_emplace<pokesim::debug::DebugLog>(battle.val).val.push_back({moveData});
}
#endif  // POKESIM_TEST_CHECK_UTILITIES

void clearRunVariables(Simulation& simulation) {
#ifdef POKESIM_TEST_CHECK_UTILITIES
  simulation.view<addDamageToDebugLog, Tags<pokesim::tags::SimulateTurn>>(simulation);
#endif

  simulation.registry.clear<
    tags::Crit,
    internal::calc_damage::DamageRollModifiers,
    internal::calc_damage::DamageFormulaVariables,
    internal::calc_damage::tags::UsesAtk,
    internal::calc_damage::tags::UsesDef,
    internal::calc_damage::tags::UsesSpa,
    internal::calc_damage::tags::UsesSpd,
    internal::calc_damage::tags::UsesDefAsOffense,
    internal::calc_damage::tags::IgnoresAttackingBoost,
    internal::calc_damage::tags::IgnoresDefendingBoost>();
  simulation.eraseFromEntities<Damage, pokesim::tags::CalculateDamage>();
}

void checkForAndApplyStab(
  types::handle moveHandle, Attacker attacker, TypeName type, internal::calc_damage::DamageRollModifiers& modifier) {
  SpeciesTypes attackerTypes = moveHandle.registry()->get<SpeciesTypes>(attacker.val);

  if (attackerTypes.has(type.val)) {
    modifier.stab = StabBoostKind::STANDARD;
  }
}

void checkForAndApplyTypeEffectiveness(
  types::handle moveHandle, Defender defender, TypeName type, internal::calc_damage::DamageRollModifiers& modifier,
  const Pokedex& pokedex) {
  SpeciesTypes defenderTypes = moveHandle.registry()->get<SpeciesTypes>(defender.val);

  modifier.typeEffectiveness = getAttackEffectiveness(defenderTypes, type.val, pokedex.typeChart());
}

void applyMultiTargetModifier(Damage& damage) {
  damage.val = (types::damage)(internal::fixedPointMultiply(damage.val, Constants::MULTI_TARGET_MODIFIER));
}

void applyCritDamageIncrease(Damage& damage, types::effectMultiplier critMultiplier) {
  damage.val = (types::damage)(damage.val * critMultiplier);
}

void setDamageToMinimumPossible(Damage& damage) {
  damage.val = std::max(damage.val, Constants::Damage::MIN);
}

void setDefendingSide(types::handle moveHandle, Defender defender) {
  types::registry& registry = *moveHandle.registry();
  PlayerSideId playerSide = registry.get<PlayerSide>(registry.get<Side>(defender.val).val).val;
  switch (playerSide) {
    case PlayerSideId::P1: {
      moveHandle.emplace<internal::calc_damage::tags::P1Defending>();
      break;
    }
    case PlayerSideId::P2: {
      moveHandle.emplace<internal::calc_damage::tags::P2Defending>();
      break;
    }
    default: {
      POKESIM_REQUIRE_FAIL("Player side wasn't set properly.");
      break;
    }
  }
}

void modifyDamage(Damage& damage, const internal::calc_damage::DamageRollModifiers& modifiers, const Pokedex& pokedex) {
  types::effectMultiplier stab = ((std::underlying_type_t<StabBoostKind>)modifiers.stab) / 100.0F;
  damage.val = (types::damage)internal::fixedPointMultiply(damage.val, stab);

  types::eventModifier typeEffectivenessModifier = Constants::FIXED_POINT_SCALE;
  if (modifiers.typeEffectiveness < 0) {
    typeEffectivenessModifier = typeEffectivenessModifier >> -modifiers.typeEffectiveness;
  }
  else {
    typeEffectivenessModifier = typeEffectivenessModifier << modifiers.typeEffectiveness;
  }

  damage.val = internal::applyChainedModifier(damage.val, typeEffectivenessModifier);
  damage.val = internal::applyChainedModifier(damage.val, modifiers.damageEventModifier);

  if (modifiers.burn) {
    types::effectMultiplier multiplier = pokedex.getStaticValue<dex::Burn::physicalDamageMultiplier>();

    damage.val = (types::damage)internal::fixedPointMultiply(damage.val, multiplier);
  }

  setDamageToMinimumPossible(damage);
}

void calculateAllDamageRolls(
  DamageRolls& damageRolls, Damage damage, const internal::calc_damage::DamageRollModifiers& modifier,
  const Pokedex& pokedex) {
  for (types::damageRollIndex i = 0U; i < Constants::DamageRollCount::MAX; i++) {
    Damage& damageRoll = damageRolls.val.emplace_back(damage);
    damageRoll.val = computeDamageRoll(damageRoll.val, i);
    modifyDamage(damageRoll, modifier, pokedex);
  }
}

void applyAverageDamageRollModifier(
  DamageRolls& damageRolls, Damage damage, const internal::calc_damage::DamageRollModifiers& modifier,
  const Pokedex& pokedex) {
  modifyDamage(damage, modifier, pokedex);
  damage.val = computeAverageDamageRoll(damage.val);
  damageRolls.val.emplace_back(damage);
}

void applyMinDamageRollModifier(
  DamageRolls& damageRolls, Damage damage, const internal::calc_damage::DamageRollModifiers& modifier,
  const Pokedex& pokedex) {
  damage.val = computeMinDamageRoll(damage.val);
  modifyDamage(damage, modifier, pokedex);
  damageRolls.val.emplace_back(damage);
}

void applyDamageRollModifier(
  DamageRolls& damageRolls, Damage damage, const internal::calc_damage::DamageRollModifiers& modifier,
  const Pokedex& pokedex) {
  modifyDamage(damage, modifier, pokedex);
  damageRolls.val.emplace_back(damage);
}

void reduceDamageRollsToDefenderHp(
  types::handle moveHandle, DamageRolls& damageRolls, Damage& damage, Defender defender) {
  stat::CurrentHp defenderHp = moveHandle.registry()->get<stat::CurrentHp>(defender.val);
  for (auto& damageRoll : damageRolls.val) {
    damageRoll.val = std::min(defenderHp.val, damageRoll.val);
  }
  damage.val = std::min(defenderHp.val, damage.val);
}

void copyPokedexCritBoosts(calc_damage::CritStage& calcDamageBoost, pokesim::CritStageBoost from) {
  calcDamageBoost.val = from.val;
}

void assignCritChanceDivisor(
  types::handle moveHandle, CritStage critBoost, std::array<types::percentChance, 4U> critChanceDivisors) {
  std::size_t index = std::min((std::size_t)critBoost.val, critChanceDivisors.size() - 1U);
  moveHandle.emplace<CritChanceDivisor>(critChanceDivisors[index]);
}

void setSourceLevel(
  types::handle moveHandle, Attacker attacker, internal::calc_damage::DamageFormulaVariables& damageFormulaVariables) {
  damageFormulaVariables.attackingLevel = moveHandle.registry()->get<Level>(attacker.val).val;
}

template <typename Category>
void setUsedAttackStat(
  types::handle moveHandle, Attacker attacker, internal::calc_damage::DamageFormulaVariables& damageFormulaVariables) {
  types::stat attackingStat = Constants::PokemonEffectiveStat::DEFAULT;
  if constexpr (std::is_same_v<Category, move::tags::Physical>) {
    attackingStat = moveHandle.registry()->get<stat::EffectiveAtk>(attacker.val).val;
    moveHandle.emplace<internal::calc_damage::tags::UsesAtk>();
  }
  else {
    attackingStat = moveHandle.registry()->get<stat::EffectiveSpa>(attacker.val).val;
    moveHandle.emplace<internal::calc_damage::tags::UsesSpa>();
  }
  damageFormulaVariables.attackingStat = attackingStat;
}

template <typename Category>
void setUsedDefenseStat(
  types::handle moveHandle, Defender defender, internal::calc_damage::DamageFormulaVariables& damageFormulaVariables) {
  types::stat defendingStat = Constants::PokemonEffectiveStat::DEFAULT;
  if constexpr (std::is_same_v<Category, move::tags::Physical>) {
    defendingStat = moveHandle.registry()->get<stat::EffectiveDef>(defender.val).val;
    moveHandle.emplace<internal::calc_damage::tags::UsesDef>();
  }
  else {
    defendingStat = moveHandle.registry()->get<stat::EffectiveSpd>(defender.val).val;
    moveHandle.emplace<internal::calc_damage::tags::UsesSpd>();
  }
  damageFormulaVariables.defendingStat = defendingStat;
}

template <typename BoostType>
void setIgnoreAttackingBoostIfNegative(types::handle moveHandle, Attacker attacker) {
  BoostType* boost = moveHandle.registry()->try_get<BoostType>(attacker.val);
  if (boost && boost->val < Constants::PokemonStatBoost::DEFAULT) {
    moveHandle.emplace<internal::calc_damage::tags::IgnoresAttackingBoost>();
  }
}

template <typename BoostType>
void setIgnoreDefendingBoostIfPositive(types::handle moveHandle, Defender defender) {
  BoostType* boost = moveHandle.registry()->try_get<BoostType>(defender.val);
  if (boost && boost->val > Constants::PokemonStatBoost::DEFAULT) {
    moveHandle.emplace<internal::calc_damage::tags::IgnoresDefendingBoost>();
  }
}

void calculateBaseDamage(
  types::handle moveHandle, const internal::calc_damage::DamageFormulaVariables& damageFormulaVariables) {
  types::damage damage = computeBaseDamage(
    damageFormulaVariables.power,
    damageFormulaVariables.attackingLevel,
    damageFormulaVariables.attackingStat,
    damageFormulaVariables.defendingStat);
  moveHandle.emplace<Damage>(damage);
}

void applyTotalDamageDoneOverUses(types::handle moveHandle, const DamageRolls& damageRolls, Defender defender) {
  stat::CurrentHp defenderHp = moveHandle.registry()->get<stat::CurrentHp>(defender.val);
  if (doesDamageKo(defenderHp.val, damageRolls.min())) {
    return;
  }

  UsesUntilKo usesUntilKo;
  internal::calc_damage::TotalDamageDoneOverUses totalDamageDoneOverUses;
  POKESIM_REQUIRE(
    damageRolls.val.size() == Constants::DamageRollCount::MAX,
    "All the damage rolls are needed to calculate this correctly.");

  types::damageRollIndex damageRollsKOed = 0U;
  for (Damage damageRoll : damageRolls.val) {
    types::stat hpRemaining = Constants::PokemonCurrentHpStat::MIN;
    if (doesDamageKo(defenderHp.val, damageRoll.val)) {
      damageRollsKOed++;
    }
    else {
      hpRemaining = defenderHp.val - damageRoll.val;
    }
    totalDamageDoneOverUses.hpRemaining.push_back(hpRemaining);
  }

  if (damageRollsKOed) {
    usesUntilKo.val.push_back({1U, damageRollsKOed});
  }

  moveHandle.emplace<UsesUntilKo>(usesUntilKo);
  if (damageRollsKOed != damageRolls.val.size()) {
    moveHandle.emplace<internal::calc_damage::TotalDamageDoneOverUses>(totalDamageDoneOverUses);
  }
}

void applyUsesUntilKo(types::handle moveHandle, const DamageRolls& damageRolls, Defender defender) {
  POKESIM_REQUIRE(
    damageRolls.val.size() == Constants::DamageRollCount::MAX,
    "All the damage rolls are needed to calculate this correctly.");
  UsesUntilKo usesUntilKo;
  stat::CurrentHp defenderHp = moveHandle.registry()->get<stat::CurrentHp>(defender.val);

  for (Damage damageRoll : damageRolls.val) {
    types::moveUses uses = (types::moveUses)std::ceil(defenderHp.val / (float)damageRoll.val);
    if (usesUntilKo.val.empty() || usesUntilKo.val.back().uses != uses) {
      usesUntilKo.val.push_back({uses});
    }

    usesUntilKo.val.back().damageRollsIncluded++;
  }
  moveHandle.emplace<UsesUntilKo>(usesUntilKo);
}

void setDefenderImmune(types::handle handle, Defender defender, TypeName typeName, const Pokedex& pokedex) {
  types::registry& registry = *handle.registry();

  if (internal::isTargetImmune(registry, defender, typeName, pokedex)) {
    handle.emplace<tags::DefenderImmune>();
  }
}

template <typename CurrentActionMoves>
void removeNullifiedMoves(types::handle handle, CurrentActionMoves& moves) {
  static constexpr bool ForAttacker = std::is_same_v<CurrentActionMoves, CurrentActionMovesAsSource>;
  using UsedMovesExtended =
    std::conditional_t<ForAttacker, CurrentActionMovesAsSourceExtended, CurrentActionMovesAsTargetExtended>;
  types::registry& registry = *handle.registry();
  UsedMovesExtended* movesExtended = handle.try_get<UsedMovesExtended>();

  auto isMoveNullified = [&registry](types::entity move) {
    return !registry.all_of<pokesim::tags::CurrentMoveHit>(move);
  };

  bool removedAll = true;
  if (movesExtended) {
    auto end = movesExtended->val.end();
    end = std::remove_if(movesExtended->val.begin(), end, isMoveNullified);

    movesExtended->val.resize(std::distance(movesExtended->val.begin(), end));
    removedAll = movesExtended->val.empty();
    if (removedAll) {
      handle.erase<UsedMovesExtended>();
    }
  }

  bool removeShort = false;
  if constexpr (ForAttacker) {
    auto end = moves.val.end();
    end = std::remove_if(moves.val.begin(), end, isMoveNullified);

    using size_type = typename decltype(CurrentActionMoves::val)::size_type;
    moves.val.pop_count((size_type)std::distance(end, moves.val.end()));
    removeShort = moves.val.empty();
  }
  else {
    removeShort = isMoveNullified(moves.val);
  }

  if (removeShort) {
    handle.erase<CurrentActionMoves>();
  }
  removedAll &= removeShort;

  if (removedAll) {
    if constexpr (ForAttacker) {
      handle.erase<tags::Attacker>();
    }
    else {
      handle.erase<tags::Defender>();
    }
  }
}

template <typename SimulationTag>
void modifyMoves(Simulation& simulation) {
  static constexpr bool isCalculateDamage = std::is_same_v<pokesim::tags::CalculateDamage, SimulationTag>;
  static constexpr bool isAnalyzeEffect = std::is_same_v<pokesim::tags::AnalyzeEffect, SimulationTag>;

  static_assert(isCalculateDamage || isAnalyzeEffect, "Using a type that isn't a valid simulation tag.");

  pokesim::internal::EntityFilter<SimulationTag, pokesim::tags::CurrentMoveHit> moveFilter{simulation};
  if (moveFilter.hasNoneSelected()) {
    return;
  }

  POKESIM_REQUIRE(
    (pokesim::internal::EntityFilter<pokesim::tags::SimulateTurn, pokesim::tags::CurrentMoveHit>{simulation}
       .hasNoneSelected() ||
     pokesim::internal::EntityFilter<pokesim::tags::SimulateTurn, pokesim::tags::CurrentActionMove>{simulation}
       .hasNoneSelected()),
    "The code below will edit simulate turn entities when it should not. If this assert hits, how moves are chosen to "
    "be modified needs to change.");
  POKESIM_REQUIRE(
    (isCalculateDamage ==
     !pokesim::internal::EntityFilter<pokesim::tags::CalculateDamage, pokesim::tags::CurrentMoveHit>{simulation}
        .hasNoneSelected()),
    "The code below will edit calc damage entities when it should not. If this assert hits, how moves are chosen to be "
    "modified needs to change.");
  POKESIM_REQUIRE(
    (isAnalyzeEffect ==
     !pokesim::internal::EntityFilter<pokesim::tags::AnalyzeEffect, pokesim::tags::CurrentMoveHit>{simulation}
        .hasNoneSelected()),
    "The code below will edit analyze effect entities when it should not. If this assert hits, how moves are chosen to "
    "be modified needs to change.");

  moveFilter.template addToSelected<tags::IgnoredStatusMove, move::tags::Status>();
  simulation.eraseFromEntities<pokesim::tags::CurrentMoveHit, tags::IgnoredStatusMove>();

  // ModifyType
  internal::runModifyMove(simulation);
  internal::runSetBasePower(simulation);

  moveFilter.template addToSelected<tags::DefenderImmune, pokesim::tags::FailedCurrentActionMove>();
  moveFilter.template view<setDefenderImmune, Tags<>, entt::exclude_t<move::tags::IgnoreImmunities>>(
    simulation.pokedex());

  Damage damage{Constants::Damage::IMMUNE};
  moveFilter.template addToSelected<DamageRolls, tags::DefenderImmune>(DamageRolls{{damage.val}});
  moveFilter.template addToSelected<DamageRolls, tags::IgnoredStatusMove>(DamageRolls{{damage.val}});

  if constexpr (isAnalyzeEffect) {
    moveFilter.template addToSelected<Damage, tags::DefenderImmune>(damage);
    moveFilter.template addToSelected<Damage, tags::IgnoredStatusMove>(damage);
  }

  if (
    moveFilter.template hasNoneSelected<tags::DefenderImmune>() &&
    simulation.hasNone<SimulationTag, tags::IgnoredStatusMove>()) {
    return;
  }

  simulation.eraseFromEntities<pokesim::tags::CurrentMoveHit, tags::DefenderImmune>();

  simulation.view<removeNullifiedMoves<CurrentActionMovesAsSource>>();
  simulation.view<removeNullifiedMoves<CurrentActionMovesAsTarget>>();
}

template <typename SimulationTag, auto ApplyDamageRollKind>
void applySideDamageRollOptions(Simulation& simulation) {
  static constexpr bool isSimulateTurn = std::is_same_v<pokesim::tags::SimulateTurn, SimulationTag>;
  static constexpr bool isCalculateDamage = std::is_same_v<pokesim::tags::CalculateDamage, SimulationTag>;
  static constexpr bool isAnalyzeEffect = std::is_same_v<pokesim::tags::AnalyzeEffect, SimulationTag>;

  static_assert(
    isSimulateTurn || isCalculateDamage || isAnalyzeEffect,
    "Using a type that isn't a valid simulation tag.");

  pokesim::internal::EntityFilter<SimulationTag, pokesim::tags::CurrentMoveHit> moveFilter{simulation};
  if (moveFilter.hasNoneSelected()) {
    return;
  }

  static constexpr bool onlyPassDamageRoll = pokesim::internal::getArgumentCount(ApplyDamageRollKind) == 2U;

  DamageRollOptions damageRollOptions;
  bool noKoChanceCalculation = false;
  bool calculateUpToFoeHp = false;
  bool successiveUseEffectsInKoCalculation = false;
  if constexpr (isSimulateTurn) {
    damageRollOptions = simulation.simulateTurnOptions.getDamageRollsConsidered();
    calculateUpToFoeHp = true;
  }
  else if constexpr (isCalculateDamage) {
    damageRollOptions = simulation.calculateDamageOptions.getDamageRollOptions();
    calculateUpToFoeHp = simulation.calculateDamageOptions.getCalculateUpToFoeHp();
    noKoChanceCalculation = simulation.calculateDamageOptions.getNoKoChanceCalculation();
    successiveUseEffectsInKoCalculation =
      simulation.calculateDamageOptions.getSuccessiveUseEffectsInKoChanceCalculation();
  }
  else if constexpr (isAnalyzeEffect) {
    damageRollOptions = simulation.analyzeEffectOptions.getDamageRollOptions();
    calculateUpToFoeHp = simulation.analyzeEffectOptions.getCalculateUpToFoeHp();
    noKoChanceCalculation = simulation.analyzeEffectOptions.getNoKoChanceCalculation();
    successiveUseEffectsInKoCalculation =
      simulation.analyzeEffectOptions.getSuccessiveUseEffectsInKoChanceCalculation();
  }

  if (damageRollOptions.sidesMatch()) {
    moveFilter.template addToSelected<internal::tags::ApplySideDamageRollOptions>();
    simulation.eraseFromEntities<internal::tags::ApplySideDamageRollOptions, move::tags::Status>();
    if constexpr (onlyPassDamageRoll) {
      ApplyDamageRollKind(simulation, damageRollOptions.getP1());
    }
    else {
      ApplyDamageRollKind(
        simulation,
        damageRollOptions.getP1(),
        calculateUpToFoeHp,
        noKoChanceCalculation,
        successiveUseEffectsInKoCalculation);
    }
    simulation.eraseFromEntities<internal::tags::ApplySideDamageRollOptions>();
  }
  else {
    moveFilter.template view<setDefendingSide>();

    simulation.addToEntities<internal::tags::ApplySideDamageRollOptions, internal::calc_damage::tags::P1Defending>();
    simulation.eraseFromEntities<internal::tags::ApplySideDamageRollOptions, move::tags::Status>();
    if constexpr (onlyPassDamageRoll) {
      ApplyDamageRollKind(simulation, damageRollOptions.getP1());
    }
    else {
      ApplyDamageRollKind(
        simulation,
        damageRollOptions.getP1(),
        calculateUpToFoeHp,
        noKoChanceCalculation,
        successiveUseEffectsInKoCalculation);
    }
    simulation.registry.clear<internal::tags::ApplySideDamageRollOptions, internal::calc_damage::tags::P1Defending>();

    simulation.addToEntities<internal::tags::ApplySideDamageRollOptions, internal::calc_damage::tags::P2Defending>();
    simulation.eraseFromEntities<internal::tags::ApplySideDamageRollOptions, move::tags::Status>();
    if constexpr (onlyPassDamageRoll) {
      ApplyDamageRollKind(simulation, damageRollOptions.getP2());
    }
    else {
      ApplyDamageRollKind(
        simulation,
        damageRollOptions.getP2(),
        calculateUpToFoeHp,
        noKoChanceCalculation,
        successiveUseEffectsInKoCalculation);
    }
    simulation.registry.clear<internal::tags::ApplySideDamageRollOptions, internal::calc_damage::tags::P2Defending>();
  }
}

template <typename SimulationTag>
void setIfMoveCrits(Simulation& simulation, DamageRollKind damageRollKind) {
  if (damageRollKind & DamageRollKind::NO_CRIT_CHANCE) {
    internal::runRemoveCriticalHitEvent(simulation);
    return;
  }

  if (damageRollKind & DamageRollKind::GUARANTEED_CRIT_CHANCE) {
    simulation.addToEntities<tags::Crit, internal::tags::ApplySideDamageRollOptions>();
    internal::runRemoveCriticalHitEvent(simulation);
    return;
  }

  if constexpr (std::is_same_v<SimulationTag, pokesim::tags::SimulateTurn>) {
    simulation.addToEntitiesWithExclude<calc_damage::CritStage, internal::tags::ApplySideDamageRollOptions>(
      entt::exclude<tags::Crit>);
    simulation.view<copyPokedexCritBoosts, Tags<internal::tags::ApplySideDamageRollOptions>>();

    internal::runRemoveCriticalHitEvent(simulation);
    internal::runModifyCritBoostEvent(simulation);

    simulation.view<assignCritChanceDivisor>(
      simulation.pokedex().getStaticValue<MechanicConstants::CRIT_CHANCE_DIVISORS>());
    simulation.eraseFromEntities<calc_damage::CritStage>();

    internal::simulate_turn::setIfMoveCrits(simulation);
    simulation.eraseFromEntities<CritChanceDivisor>();
  }
}

template <typename SimulationTag>
void applyDamageRollsAndModifiers(
  Simulation& simulation, DamageRollKind damageRollKind, bool calculateUpToFoeHp, bool noKoChanceCalculation,
  bool successiveUseEffectInKoChanceCalculation) {
  POKESIM_REQUIRE(
    damageRollKind != DamageRollKind::NONE,
    "Cannot calculate damage without knowing what rolls to consider.");
  POKESIM_REQUIRE(
    damageRollKind != DamageRollKind::GUARANTEED_CRIT_CHANCE,
    "Must pick a damage roll kind to go along with crits.");
  POKESIM_REQUIRE(
    damageRollKind != DamageRollKind::NO_CRIT_CHANCE,
    "Must pick a damage roll kind to go along with no crits.");

  pokesim::internal::EntityFilter<internal::tags::ApplySideDamageRollOptions> moveFilter{simulation};
  if (moveFilter.hasNoneSelected()) {
    return;
  }

  simulation.addToEntities<
    DamageRolls,
    internal::calc_damage::DamageRollModifiers,
    internal::tags::ApplySideDamageRollOptions>();
  if (damageRollKind & DamageRollKind::ALL_DAMAGE_ROLLS) {
    moveFilter.view<calculateAllDamageRolls>(simulation.pokedex());
  }
  else {
    if (damageRollKind & DamageRollKind::MAX_DAMAGE) {
      moveFilter.view<applyDamageRollModifier>(simulation.pokedex());
    }

    if (damageRollKind & DamageRollKind::AVERAGE_DAMAGE) {
      moveFilter.view<applyAverageDamageRollModifier>(simulation.pokedex());
    }

    if (damageRollKind & DamageRollKind::MIN_DAMAGE) {
      moveFilter.view<applyMinDamageRollModifier>(simulation.pokedex());
    }
  }

  if constexpr (std::is_same_v<pokesim::tags::SimulateTurn, SimulationTag>) {
    if (calculateUpToFoeHp) {
      moveFilter.view<reduceDamageRollsToDefenderHp>();
    }
    internal::simulate_turn::cloneFromDamageRolls(simulation, damageRollKind);
  }
  else {
    moveFilter.view<modifyDamage>(simulation.pokedex());
    if (calculateUpToFoeHp) {
      moveFilter.view<reduceDamageRollsToDefenderHp>();
    }
    if (!noKoChanceCalculation && damageRollKind & DamageRollKind::ALL_DAMAGE_ROLLS) {
      if (successiveUseEffectInKoChanceCalculation) {
        moveFilter.view<applyTotalDamageDoneOverUses, Tags<SimulationTag>>();
        moveFilter.view<applyUsesUntilKo, Tags<SimulationTag>, entt::exclude_t<UsesUntilKo>>();
      }
      else {
        moveFilter.view<applyUsesUntilKo, Tags<SimulationTag>>();
      }
    }
  }
}

template <typename EffectiveStat>
void saveRealEffectiveAttackerStat(types::registry& registry, Attacker attacker) {
  EffectiveStat effectiveStat = registry.get<EffectiveStat>(attacker.val);
  registry.emplace<internal::calc_damage::RealEffectiveStat>(attacker.val, effectiveStat.val);
}

template <typename EffectiveStat>
void saveRealEffectiveDefenderStat(types::registry& registry, Defender defender) {
  EffectiveStat effectiveStat = registry.get<EffectiveStat>(defender.val);
  registry.emplace<internal::calc_damage::RealEffectiveStat>(defender.val, effectiveStat.val);
}

template <typename EffectiveStat>
void resetEffectiveAndAttackingStat(
  types::registry& registry, Attacker attacker, internal::calc_damage::DamageFormulaVariables& damageFormulaVariables) {
  auto [effectiveStat, realEffectiveStat] =
    registry.get<EffectiveStat, internal::calc_damage::RealEffectiveStat>(attacker.val);
  damageFormulaVariables.attackingStat = effectiveStat.val;
  effectiveStat.val = realEffectiveStat.val;
}

template <typename EffectiveStat>
void resetEffectiveAndDefendingStat(
  types::registry& registry, Defender defender, internal::calc_damage::DamageFormulaVariables& damageFormulaVariables) {
  auto [effectiveStat, realEffectiveStat] =
    registry.get<EffectiveStat, internal::calc_damage::RealEffectiveStat>(defender.val);
  damageFormulaVariables.defendingStat = effectiveStat.val;
  effectiveStat.val = realEffectiveStat.val;
}

template <typename EffectiveStat, typename IgnoresBoostTag, typename UsesStatTag>
void setUnboostedStat(Simulation& simulation) {
  static constexpr bool forAttacker =
    std::is_same_v<IgnoresBoostTag, internal::calc_damage::tags::IgnoresAttackingBoost>;
  auto moveFilter = getMoveFilter(simulation);

  if constexpr (forAttacker) {
    moveFilter.view<saveRealEffectiveAttackerStat<EffectiveStat>, Tags<IgnoresBoostTag, UsesStatTag>>();
  }
  else {
    moveFilter.view<saveRealEffectiveDefenderStat<EffectiveStat>, Tags<IgnoresBoostTag, UsesStatTag>>();
  }

  if (simulation.hasNone<internal::calc_damage::RealEffectiveStat>()) {
    return;
  }

  if constexpr (std::is_same_v<UsesStatTag, internal::calc_damage::tags::UsesAtk>) {
    simulation.addToEntities<pokesim::tags::AtkStatUpdateRequired, internal::calc_damage::RealEffectiveStat>();
    internal::updateAtk(simulation, true);
  }
  else if constexpr (
    std::is_same_v<UsesStatTag, internal::calc_damage::tags::UsesDef> ||
    std::is_same_v<UsesStatTag, internal::calc_damage::tags::UsesDefAsOffense>) {
    simulation.addToEntities<pokesim::tags::DefStatUpdateRequired, internal::calc_damage::RealEffectiveStat>();
    internal::updateDef(simulation, true);
  }
  else if constexpr (std::is_same_v<UsesStatTag, internal::calc_damage::tags::UsesSpa>) {
    simulation.addToEntities<pokesim::tags::SpaStatUpdateRequired, internal::calc_damage::RealEffectiveStat>();
    internal::updateSpa(simulation, true);
  }
  else if constexpr (std::is_same_v<UsesStatTag, internal::calc_damage::tags::UsesSpd>) {
    simulation.addToEntities<pokesim::tags::SpdStatUpdateRequired, internal::calc_damage::RealEffectiveStat>();
    internal::updateSpd(simulation, true);
  }
  else {
    POKESIM_REQUIRE_FAIL("No other stat is used as the attacking or defending stat.");
  }

  if constexpr (forAttacker) {
    moveFilter.view<resetEffectiveAndAttackingStat<EffectiveStat>, Tags<IgnoresBoostTag, UsesStatTag>>();
  }
  else {
    moveFilter.view<resetEffectiveAndDefendingStat<EffectiveStat>, Tags<IgnoresBoostTag, UsesStatTag>>();
  }

  simulation.eraseFromEntities<internal::calc_damage::RealEffectiveStat>();
}

void setDamageFormulaVariables(Simulation& simulation) {
  auto moveFilter = getMoveFilter(simulation);
  moveFilter.view<setSourceLevel>();

  moveFilter.view<setUsedAttackStat<move::tags::Physical>, Tags<move::tags::Physical>>();
  moveFilter.view<setUsedAttackStat<move::tags::Special>, Tags<move::tags::Special>>();
  moveFilter.view<setUsedDefenseStat<move::tags::Physical>, Tags<move::tags::Physical>>();
  moveFilter.view<setUsedDefenseStat<move::tags::Special>, Tags<move::tags::Special>>();

  moveFilter
    .view<setIgnoreAttackingBoostIfNegative<AtkBoost>, Tags<tags::Crit, internal::calc_damage::tags::UsesAtk>>();
  moveFilter
    .view<setIgnoreAttackingBoostIfNegative<SpaBoost>, Tags<tags::Crit, internal::calc_damage::tags::UsesSpa>>();
  moveFilter
    .view<setIgnoreDefendingBoostIfPositive<DefBoost>, Tags<tags::Crit, internal::calc_damage::tags::UsesDef>>();
  moveFilter
    .view<setIgnoreDefendingBoostIfPositive<SpdBoost>, Tags<tags::Crit, internal::calc_damage::tags::UsesSpd>>();
  // moveFilter.view<setIgnoreAttackingBoostIfNegative<DefBoost>, Tags<tags::Crit, tags::UsesDefAsOffense>>();

  // moveFilter.view<dex::latest::Unaware::onUsesBoost, Tags<dex::Unaware, tags::Attacker>>();

  setUnboostedStat<
    stat::EffectiveAtk,
    internal::calc_damage::tags::IgnoresAttackingBoost,
    internal::calc_damage::tags::UsesAtk>(simulation);
  setUnboostedStat<
    stat::EffectiveSpa,
    internal::calc_damage::tags::IgnoresAttackingBoost,
    internal::calc_damage::tags::UsesSpa>(simulation);
  setUnboostedStat<
    stat::EffectiveDef,
    internal::calc_damage::tags::IgnoresDefendingBoost,
    internal::calc_damage::tags::UsesDef>(simulation);
  setUnboostedStat<
    stat::EffectiveSpd,
    internal::calc_damage::tags::IgnoresDefendingBoost,
    internal::calc_damage::tags::UsesSpd>(simulation);
  // setUnboostedStat<stat::EffectiveDef, tags::IgnoresAttackingBoost, tags::UsesDefAsOffense>(simulation);
}

void setDamageRollModifiers(Simulation& simulation) {
  auto moveFilter = getMoveFilter(simulation);
  moveFilter.view<checkForAndApplyStab>();
  moveFilter.view<checkForAndApplyTypeEffectiveness>(simulation.pokedex());
  dex::Burn::onSetDamageRollModifiers(simulation);
  internal::runModifyDamageEvent(simulation);
}

void resetDamageRollModifiers(
  internal::calc_damage::DamageRollModifiers& damageRollModifiers,
  const internal::calc_damage::TotalDamageDoneOverUses&) {
  damageRollModifiers = {};
}

template <typename BoostType, typename StatType>
void changeStatForSuccessiveBoost(
  types::registry&, BoostType, const internal::calc_damage::TotalDamageDoneOverUses&,
  internal::calc_damage::DamageFormulaVariables&) {
  // Contrary and Mirror Armor
}

void updateTotalDamageOverUses(
  types::handle moveHandle, internal::calc_damage::TotalDamageDoneOverUses& totalDamageDoneOverUses,
  const internal::calc_damage::DamageFormulaVariables& damageFormulaVariables,
  const internal::calc_damage::DamageRollModifiers& modifier, UsesUntilKo& usesUntilKo, const Pokedex& pokedex) {
  Damage damage{computeBaseDamage(
    damageFormulaVariables.power,
    damageFormulaVariables.attackingLevel,
    damageFormulaVariables.attackingStat,
    damageFormulaVariables.defendingStat)};

  if (moveHandle.all_of<tags::Crit>()) {
    applyCritDamageIncrease(damage, pokedex.getStaticValue<MechanicConstants::CRIT_MULTIPLIER>());
  }

  DamageRolls updatedDamageRolls;
  calculateAllDamageRolls(updatedDamageRolls, damage, modifier, pokedex);

  bool finishedFindingUses = true;
  bool nextHitDoesSameDamage = !moveHandle.all_of<internal::calc_damage::tags::NextSuccessiveUseMayChangeDamage>();
  UsesUntilKo::Uses* usesThatKOed = nullptr;

  for (types::damageRollIndex i = 0U; i < updatedDamageRolls.val.size(); i++) {
    types::stat& hpRemaining = totalDamageDoneOverUses.hpRemaining[i];
    if (hpRemaining == Constants::PokemonCurrentHpStat::MIN) {
      continue;
    }

    types::damage damageRoll = updatedDamageRolls.val[i].val;
    if (doesDamageKo(hpRemaining, damageRoll)) {
      hpRemaining = Constants::PokemonCurrentHpStat::MIN;
      if (!usesThatKOed) {
        usesThatKOed = &usesUntilKo.val.emplace_back(types::moveUses(totalDamageDoneOverUses.uses + 1U));
      }
      usesThatKOed->damageRollsIncluded++;
    }
    else if (nextHitDoesSameDamage) {
      types::moveUses uses = (types::moveUses)std::ceil(hpRemaining / (float)damageRoll) + totalDamageDoneOverUses.uses;
      if (usesUntilKo.val.empty() || usesUntilKo.val.back().uses != uses) {
        usesUntilKo.val.push_back({uses});
      }

      usesUntilKo.val.back().damageRollsIncluded++;
    }
    else {
      hpRemaining -= damageRoll;
      finishedFindingUses = false;
    }
  }

  totalDamageDoneOverUses.uses++;

  if (finishedFindingUses) {
    moveHandle.erase<internal::calc_damage::TotalDamageDoneOverUses>();
  }
}

void usesUntilKoFromSuccessiveUseEffects(Simulation& simulation) {
  using EffectChangeLimits = Constants::PokemonStatBoost;
  auto iterations = EffectChangeLimits::MIN;
  while (!simulation.hasNone<internal::calc_damage::TotalDamageDoneOverUses>()) {
    POKESIM_REQUIRE(
      iterations < EffectChangeLimits::MAX,
      "Effects changed the damage amount more than should be possible.");

    simulation.view<resetDamageRollModifiers>();
    simulation.view<
      changeStatForSuccessiveBoost<AtkBoost, stat::Atk>,
      Tags<internal::calc_damage::tags::UsesAtk, move::effect::tags::Primary, move::effect::tags::MoveSource>>();
    simulation.view<
      changeStatForSuccessiveBoost<SpaBoost, stat::Spa>,
      Tags<internal::calc_damage::tags::UsesSpa, move::effect::tags::Primary, move::effect::tags::MoveSource>>();
    simulation.view<
      changeStatForSuccessiveBoost<DefBoost, stat::Def>,
      Tags<internal::calc_damage::tags::UsesDef, move::effect::tags::Primary, move::effect::tags::MoveTarget>>();
    simulation.view<
      changeStatForSuccessiveBoost<SpdBoost, stat::Spd>,
      Tags<internal::calc_damage::tags::UsesSpd, move::effect::tags::Primary, move::effect::tags::MoveTarget>>();
    // Knock Off, Stamina, Water Compaction, Weak Armor, single use berries

    setDamageRollModifiers(simulation);
    simulation.view<updateTotalDamageOverUses>(simulation.pokedex());
    simulation.eraseFromEntities<internal::calc_damage::tags::NextSuccessiveUseMayChangeDamage>();

    iterations++;
  }
}

void calcDamage(Simulation& simulation) {
  auto moveFilter = getMoveFilter(simulation);
  if (moveFilter.hasNoneSelected()) {
    return;
  }

  using SimulateTurn = pokesim::tags::SimulateTurn;
  using CalculateDamage = pokesim::tags::CalculateDamage;
  using AnalyzeEffect = pokesim::tags::AnalyzeEffect;

  modifyMoves<CalculateDamage>(simulation);
  modifyMoves<AnalyzeEffect>(simulation);

  applySideDamageRollOptions<SimulateTurn, setIfMoveCrits<SimulateTurn>>(simulation);
  applySideDamageRollOptions<CalculateDamage, setIfMoveCrits<CalculateDamage>>(simulation);
  applySideDamageRollOptions<AnalyzeEffect, setIfMoveCrits<AnalyzeEffect>>(simulation);

  moveFilter.addToSelectedWithExclude<internal::calc_damage::DamageFormulaVariables>(entt::exclude<move::tags::Status>);
  internal::runBasePowerEvent(simulation);
  setDamageFormulaVariables(simulation);

  moveFilter.view<calculateBaseDamage>();
  if (simulation.isBattleFormat(BattleFormat::DOUBLES)) {
    moveFilter.view<applyMultiTargetModifier, Tags<move::doubles_target::tags::MultiTarget>>();
  }
  moveFilter.view<applyCritDamageIncrease, Tags<tags::Crit>>(
    simulation.pokedex().getStaticValue<MechanicConstants::CRIT_MULTIPLIER>());

  simulation.addToEntities<internal::calc_damage::DamageRollModifiers, Damage, pokesim::tags::CurrentMoveHit>();
  setDamageRollModifiers(simulation);

  applySideDamageRollOptions<SimulateTurn, applyDamageRollsAndModifiers<SimulateTurn>>(simulation);
  applySideDamageRollOptions<CalculateDamage, applyDamageRollsAndModifiers<CalculateDamage>>(simulation);
  applySideDamageRollOptions<AnalyzeEffect, applyDamageRollsAndModifiers<AnalyzeEffect>>(simulation);

  internal::runAfterModifyDamageEvent(simulation);

  usesUntilKoFromSuccessiveUseEffects(simulation);

  clearRunVariables(simulation);
}
}  // namespace

void run(Simulation& simulation) {
  debug::Checks debugChecks{simulation};
  debugChecks.checkInputs();

  calcDamage(simulation);

  debugChecks.checkOutputs();
  simulation.eraseFromEntities<pokesim::tags::CalculateDamage>();
}
}  // namespace pokesim::calc_damage
