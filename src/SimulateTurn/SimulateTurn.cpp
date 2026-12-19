#include "SimulateTurn.hpp"

#include <Battle/Clone/Clone.hpp>
#include <Battle/Helpers/Helpers.hpp>
#include <Battle/Helpers/InternalHelpers.hpp>
#include <Battle/ManageBattleState.hpp>
#include <Battle/Pokemon/ManagePokemonState.hpp>
#include <CalcDamage/Helpers.hpp>
#include <Components/ActionQueue.hpp>
#include <Components/AddedTargets.hpp>
#include <Components/CloneFromCloneTo.hpp>
#include <Components/Current.hpp>
#include <Components/DisabledMoveSlots.hpp>
#include <Components/EntityHolders/Battle.hpp>
#include <Components/EntityHolders/BattleTree.hpp>
#include <Components/EntityHolders/Current.hpp>
#include <Components/EntityHolders/FaintQueue.hpp>
#include <Components/EntityHolders/FoeSide.hpp>
#include <Components/EntityHolders/RecycledEntities.hpp>
#include <Components/EntityHolders/Side.hpp>
#include <Components/EntityHolders/Sides.hpp>
#include <Components/EntityHolders/Team.hpp>
#include <Components/LastUsedMove.hpp>
#include <Components/MoveSlots.hpp>
#include <Components/Names/MoveNames.hpp>
#include <Components/Names/SourceSlotName.hpp>
#include <Components/Names/TargetSlotName.hpp>
#include <Components/PlayerSide.hpp>
#include <Components/Pokedex/PP.hpp>
#include <Components/SideDecisionOptions.hpp>
#include <Components/SimulateTurn/ActionTags.hpp>
#include <Components/SimulateTurn/SimulateTurnTags.hpp>
#include <Components/SimulationResults.hpp>
#include <Components/Tags/BattleTags.hpp>
#include <Components/Tags/Current.hpp>
#include <Components/Tags/MovePropertyTags.hpp>
#include <Components/Tags/PokemonTags.hpp>
#include <Components/Tags/RecycledEntities.hpp>
#include <Components/Tags/RunEventTags.hpp>
#include <Components/Tags/Selection.hpp>
#include <Components/Tags/SideTags.hpp>
#include <Components/Tags/SimulationTags.hpp>
#include <Components/Tags/TargetTags.hpp>
#include <Components/Tags/VolatileTags.hpp>
#include <Components/TeamRemaining.hpp>
#include <Components/Turn.hpp>
#include <Components/Winner.hpp>
#include <Config/Require.hpp>
#include <Pokedex/EnumToTag/MoveEnumToTag.hpp>
#include <Pokedex/Pokedex.hpp>
#include <Simulation/RunEvent.hpp>
#include <Simulation/Simulation.hpp>
#include <Types/Registry.hpp>
#include <Utilities/EntityFilter.hpp>
#include <Utilities/Tags.hpp>

#include "Decisions.hpp"
#include "ManageActionQueue.hpp"
#include "MoveHitSteps.hpp"
#include "SimulateTurnDebugChecks.hpp"
#include "SimulateTurnEvents.hpp"
#include "SpeedSort.hpp"

namespace pokesim::simulate_turn {
namespace {
auto getSimulateTurnFilter(Simulation& simulation) {
  return pokesim::internal::EntityFilter<pokesim::tags::SimulateTurn>{simulation};
}

auto getBattleFilter(Simulation& simulation) {
  return pokesim::internal::EntityFilter<pokesim::tags::SimulateTurn, pokesim::tags::Battle>{simulation};
}

template <typename Filter>
void speedSort(Filter battleFilter, Simulation& simulation) {
  battleFilter.template view<internal::simulate_turn::speedSort, Tags<tags::SpeedSortNeeded>>();
  battleFilter.template eraseFromSelected<tags::SpeedSortNeeded>();
  internal::simulate_turn::resolveActionQueueSpeedTies(simulation);
}

void midTurnSwitch(Simulation& simulation) {
  auto sideFilter = getSimulateTurnFilter(simulation);
  if (sideFilter.hasNoneSelected<MidTurnSideDecision>()) {
    return;
  }

  sideFilter.view<internal::simulate_turn::resolveMidTurnDecisions>();
  sideFilter.eraseFromSelected<MidTurnSideDecision>();
  getBattleFilter(simulation).view<internal::simulate_turn::speedSortMidTurnSwitches>();
  internal::simulate_turn::resolveActionQueueSpeedTies(simulation);
}

template <typename ActionTag>
void removeActionBySource(types::handle sourceHandle, Battle battle) {
  types::registry& registry = *sourceHandle.registry();
  registry.remove<ActionTag>(battle.val);
  registry.remove<CurrentActionSource>(battle.val);
  sourceHandle.erase<pokesim::tags::CurrentActionSource>();
}

template <typename ActionTag>
auto setSourceForAction(Simulation& simulation) {
  getBattleFilter(simulation).view<internal::setCurrentActionSource, Tags<ActionTag>>();

  simulation.view<removeActionBySource<ActionTag>, Tags<pokesim::tags::CurrentActionSource, pokesim::tags::Fainted>>();
  simulation.view<
    removeActionBySource<ActionTag>,
    Tags<pokesim::tags::CurrentActionSource>,
    entt::exclude_t<pokesim::tags::ActivePokemon>>();

  return pokesim::internal::EntityFilter<ActionTag, pokesim::tags::Battle>{simulation};
}

template <typename Move>
struct SetSinglesMoveTargets {
  static void run(types::handle handle, const Pokedex& pokedex) {
    switch (pokedex.getStaticValue<Move::target>()) {
      case MoveTarget::ANY_SINGLE_TARGET:
      case MoveTarget::ANY_SINGLE_FOE:
      case MoveTarget::ANY_SINGLE_ALLY:
      case MoveTarget::ALLY_OR_SELF:
      case MoveTarget::SELF:
      case MoveTarget::ALL_FOES:
      case MoveTarget::ALLIES_AND_FOES:
      case MoveTarget::ALLIES_AND_SELF:   {
        handle.emplace<move::added_targets::tags::RemoveFainted>();
        break;
      }
      case MoveTarget::ALLY_TEAM:
      case MoveTarget::ALLY_SIDE:
      case MoveTarget::FOE_SIDE:
      case MoveTarget::FIELD:     {
        break;
      }
      case MoveTarget::RANDOM_FOE: {
        handle.emplace<move::tags::RandomFoe>();
        break;
      }
      case MoveTarget::RETALIATION: {
        handle.emplace<move::tags::Retaliation>();
        break;
      }

      default: POKESIM_REQUIRE_FAIL("Target wasn't set properly.");
    }
  }
};

template <typename Move>
struct SetDoublesMoveTargets {
  static void run(types::handle handle, const Pokedex& pokedex) {
    switch (pokedex.getStaticValue<Move::target>()) {
      case MoveTarget::ANY_SINGLE_ALLY:
      case MoveTarget::ALLY_OR_SELF:
      case MoveTarget::SELF:            {
        handle.emplace<move::added_targets::tags::RemoveFainted>();
        break;
      }
      case MoveTarget::ANY_SINGLE_TARGET:
      case MoveTarget::ANY_SINGLE_FOE:    {
        handle.emplace<move::added_targets::tags::RedirectFromFainted>();
        handle.emplace<move::added_targets::tags::RemoveFainted>();
        break;
      }
      case MoveTarget::ALL_FOES: {
        handle.emplace<move::added_targets::tags::TargetAlly>();
        handle.emplace<move::added_targets::tags::RemoveFainted>();
        break;
      }
      case MoveTarget::ALLIES_AND_FOES: {
        handle.emplace<move::added_targets::tags::TargetAlly>();
        handle.emplace<move::added_targets::tags::SourceAlly>();
        handle.emplace<move::added_targets::tags::RemoveFainted>();
        break;
      }
      case MoveTarget::ALLIES_AND_SELF: {
        // Deliberately not SourceAlly as the target of AlliesAndSelf moves is the user.
        handle.emplace<move::added_targets::tags::TargetAlly>();
        handle.emplace<move::added_targets::tags::RemoveFainted>();
        break;
      }
      case MoveTarget::ALLY_TEAM:
      case MoveTarget::ALLY_SIDE:
      case MoveTarget::FOE_SIDE:
      case MoveTarget::FIELD:     {
        break;
      }
      case MoveTarget::RANDOM_FOE: {
        handle.emplace<move::tags::RandomFoe>();
        break;
      }
      case MoveTarget::RETALIATION: {
        handle.emplace<move::tags::Retaliation>();
        break;
      }
      default: POKESIM_REQUIRE_FAIL("Target wasn't set properly.");
    }
  }
};

void addAddedTarget(types::handle handle, const Sides& sides, CurrentAction& action, Slot allySlot, bool checkFainted) {
  types::entity allyEntity = slotToAllyPokemonEntity(*handle.registry(), sides, allySlot);
  if (allyEntity == entt::null) {
    return;
  }

  if (checkFainted && handle.registry()->all_of<pokesim::tags::Fainted>(allyEntity)) {
    return;
  }
  action.targets.push_back(allyEntity);
}

void addTargetAllyToTargets(types::handle handle, const Sides& sides, CurrentAction& action, bool checkFainted) {
  TargetSlotName targetSlotName = handle.registry()->get<TargetSlotName>(action.action);
  addAddedTarget(handle, sides, action, targetSlotName.val, checkFainted);
}

void addUserAllyToTargets(types::handle handle, const Sides& sides, CurrentAction& action) {
  SourceSlotName sourceSlotName = handle.registry()->get<SourceSlotName>(action.action);
  addAddedTarget(handle, sides, action, sourceSlotName.val, false);
}

void removeFaintedTargets(types::registry& registry, CurrentAction& action) {
  auto& targets = action.targets;
  for (int i = targets.size() - 1; i >= 0; i--) {
    if (registry.all_of<pokesim::tags::Fainted>(targets[(types::activePokemonIndex)i])) {
      targets[(types::activePokemonIndex)i] = targets.back();
      targets.pop_back();
    }
  }
}

void redirectFromFaintedTargets(types::handle handle, CurrentAction& action, const Sides& sides) {
  if (!action.targets.empty()) {
    return;
  }
  addTargetAllyToTargets(handle, sides, action, true);
}

void setTargetReferenceComponents(types::handle handle, CurrentAction& action, RecycledActionMove actionMove) {
  types::registry& registry = *handle.registry();
  if (action.targets.empty()) {
    handle.emplace<FailedCurrentActionSource>(action.source);
    registry.erase<pokesim::tags::CurrentActionSource>(action.source);
    registry.emplace<pokesim::tags::FailedCurrentActionSource>(action.source);
    return;
  }

  bool multiTargetMove = action.targets.size() > 1U;
  for (types::activePokemonIndex i = 0U; i < action.targets.size(); i++) {
    types::entity target = action.targets[i];
    registry.emplace<pokesim::tags::CurrentActionTarget>(target);
    registry.emplace<CurrentActionSource>(target, action.source);

    types::entity targetActionMove;
    switch (i) {
      case 0U: targetActionMove = actionMove.val; break;
      case 1U: targetActionMove = handle.get<AddedRecycledActionMove1>().val; break;
      case 2U: targetActionMove = handle.get<AddedRecycledActionMove2>().val; break;
      default: POKESIM_REQUIRE_FAIL("More targets than are supported."); return;
    }

    MoveName move = registry.get<MoveName>(action.action);
    internal::setupActionMoveBuild(registry, action.source, target, targetActionMove, move.val, false);
    if (multiTargetMove) {
      registry.emplace<move::doubles_target::tags::MultiTarget>(targetActionMove);
    }
  }
}

void setSinglesMoveTargetComponents(types::handle handle, CurrentAction action, const Pokedex& pokedex) {
  MoveName move = handle.registry()->get<MoveName>(action.action);
  dex::enumToTag<SetSinglesMoveTargets>(move.val, handle, pokedex);
}

void setDoublesMoveTargetComponents(types::handle handle, CurrentAction action, const Pokedex& pokedex) {
  MoveName move = handle.registry()->get<MoveName>(action.action);
  dex::enumToTag<SetDoublesMoveTargets>(move.val, handle, pokedex);
}

void setCurrentActionMoveSlot(types::handle handle, CurrentAction& action) {
  types::registry& registry = *handle.registry();
  MoveName move = registry.get<MoveName>(action.action);
  const MoveSlots& moveSlots = registry.get<MoveSlots>(action.source);

  types::moveSlotIndex moveSlotIndex = moveToMoveSlot(moveSlots, move.val);
  handle.emplace<CurrentActionMoveSlot>(moveSlotIndex);
}

void setMoveTargets(Simulation& simulation) {
  pokesim::internal::EntityFilter<action::tags::Move, pokesim::tags::Battle> battleFilter{simulation};
  if (battleFilter.hasNoneSelected()) {
    return;
  }

  battleFilter.view<internal::setCurrentActionMoveTarget>();
  if (simulation.isBattleFormat(BattleFormat::SINGLES)) {
    battleFilter.view<setSinglesMoveTargetComponents>(simulation.pokedex());
  }
  else {
    battleFilter.view<setDoublesMoveTargetComponents>(simulation.pokedex());
  }

  internal::runModifyTarget(simulation);
  if (simulation.isBattleFormat(BattleFormat::DOUBLES)) {
    battleFilter.view<addTargetAllyToTargets, Tags<move::added_targets::tags::TargetAlly>>(false);
    battleFilter.view<addUserAllyToTargets, Tags<move::added_targets::tags::SourceAlly>>();
  }

  simulation.view<removeFaintedTargets, Tags<move::added_targets::tags::RemoveFainted>>();

  if (simulation.isBattleFormat(BattleFormat::DOUBLES)) {
    simulation.view<redirectFromFaintedTargets, Tags<move::added_targets::tags::RedirectFromFainted>>();
  }

  battleFilter.view<setTargetReferenceComponents>();
  POKESIM_REQUIRE(
    (!simulation.isBattleFormat(BattleFormat::SINGLES) ||
     simulation.hasNone<move::doubles_target::tags::MultiTarget, pokesim::tags::SimulateTurn>()),
    "Multi-target moves are not possible in single battles");
  simulation.addToEntities<pokesim::tags::SimulateTurn, pokesim::internal::tags::BuildActionMove>();
  simulation.pokedex().buildMoves(simulation.registry);
  simulation.registry.clear<
    pokesim::internal::tags::BuildActionMove,
    move::added_targets::tags::SourceAlly,
    move::added_targets::tags::TargetAlly,
    move::added_targets::tags::RemoveFainted,
    move::added_targets::tags::RedirectFromFainted>();
}

void swapPokemonSlots(types::registry& registry, const CurrentAction& action, const Sides& sides) {
  auto [sourceSlot, targetSlot] = registry.get<SourceSlotName, TargetSlotName>(action.action);

  swapEntitySlots(registry, sides, sourceSlot.val, targetSlot.val);
}

void useMove(Simulation& simulation) {
  // ModifyType
  internal::runModifyMove(simulation);
  internal::runSetBasePower(simulation);
  internal::runTryMoveEvent(simulation);

  internal::simulate_turn::runMoveHitChecks(simulation);
  internal::runMoveFailEvent(simulation);
  internal::runAfterMoveUsedEvent(simulation);
}

void runMoveAction(Simulation& simulation) {
  auto battleFilter = setSourceForAction<action::tags::Move>(simulation);
  if (battleFilter.hasNoneSelected()) {
    return;
  }

  setMoveTargets(simulation);
  battleFilter.view<setCurrentActionMoveSlot>();

  internal::runBeforeMove(simulation);

  simulation.view<internal::setLastMoveUsed>();
  simulation.view<internal::deductPp, Tags<pokesim::tags::CurrentActionSource>>();

  useMove(simulation);

  internal::runAfterMove(simulation);

  internal::clearMoveAction(simulation);
}

void runSwitchAction(Simulation& simulation) {
  auto battleFilter = internal::EntityFilter<action::tags::Switch, pokesim::tags::Battle>{simulation};
  if (battleFilter.hasNoneSelected()) {
    return;
  }

  battleFilter.view<internal::setCurrentActionSwitchSource>();
  battleFilter.view<internal::setCurrentActionSwitchTarget>();
  internal::runBeforeSwitchOutEvent(simulation);
  internal::simulate_turn::runActiveUpdateEvents(simulation);
  internal::runSwitchOutEvent(simulation);

  internal::runEndAbilityEvent(simulation);

  simulation.addToEntities<
    pokesim::internal::tags::ClearVolatiles,
    pokesim::tags::CurrentActionSource,
    action::tags::NotFaintedActiveSwitch>();
  internal::clearVolatiles(simulation);
  simulation.view<internal::removeFromActiveWithUpdateEvents, Tags<pokesim::internal::tags::ClearVolatiles>>();
  simulation.eraseFromEntities<pokesim::internal::tags::ClearVolatiles>();

  simulation.eraseFromEntities<pokesim::tags::ActivePokemon, pokesim::tags::CurrentActionSource>();
  simulation.addToEntities<pokesim::tags::ActivePokemon, pokesim::tags::CurrentActionTarget>();
  battleFilter.view<swapPokemonSlots>();

  internal::runSwitchInEvent(simulation);

  internal::clearSwitchAction(simulation);
}

void runResidualAction(Simulation& simulation) {
  pokesim::internal::EntityFilter<action::tags::Residual, pokesim::tags::Battle> battleFilter{simulation};
  if (battleFilter.hasNoneSelected()) {
    return;
  }

  internal::runResidual(simulation);

  simulation.eraseFromEntities<action::tags::Residual>();
}

void runBeforeTurnAction(Simulation&) {
  // Barely used, will find different way of handling it
  // simulation.eraseFromEntities<action::tags::BeforeTurn>();
}

void setFainting(types::registry& registry, FaintQueue& faintQueue) {
  types::entity pokemon = faintQueue.val.front();
  faintQueue.val.pop_front();
  registry.emplace<pokesim::tags::Fainting>(pokemon);

  Side side = registry.get<Side>(pokemon);
  registry.get<TeamRemaining>(side.val).val--;
  registry.get_or_emplace<pokesim::tags::SideFaintOnThisTurn>(side.val);
}

void clearFaintQueue(types::handle battleHandle, const FaintQueue& faintQueue) {
  if (faintQueue.val.empty()) {
    battleHandle.erase<FaintQueue>();
  }
}

void checkWin(types::handle battleHandle, const Sides& sides) {
  types::registry& registry = *battleHandle.registry();

  for (types::entity sideEntity : sides.val) {
    types::teamPositionIndex foesRemaining = registry.get<TeamRemaining>(sides.val.foe(sideEntity)).val;
    if (!foesRemaining) {
      battleHandle.emplace<Winner>(registry.get<PlayerSide>(sideEntity).val);
      battleHandle.get<ActionQueue>().val.clear();
      return;
    }
  }
}

void forceSwitch(Simulation&) {
  // Use internal::swapActionQueueSourceSlots
}

void faintPokemon(Simulation& simulation) {
  auto battleFilter = getBattleFilter(simulation);
  if (battleFilter.hasNoneSelected()) {
    return;
  }

  auto faintCallback = simulation.simulateTurnOptions.faintCallback;
  bool useFaintCallback = faintCallback.has_value();

  using LoopLimits = Constants::ActivePokemon;
  types::activePokemonIndex iterations = LoopLimits::MIN;
  while (!simulation.hasNone<FaintQueue>()) {
    POKESIM_REQUIRE(
      iterations < LoopLimits::MAX,
      "More Pokemon were queued to faint in at least one battle than possible.");

    battleFilter.view<setFainting>();

    pokesim::internal::EntityFilter<pokesim::tags::Fainting> pokemonFilter{simulation};
    POKESIM_REQUIRE(
      !pokemonFilter.hasNoneSelected(),
      "This loop should only be run if setFainting had Pokemon to set as fainting.");

    internal::runFaintEvent(simulation);
    internal::runEndAbilityEvent(simulation);

    pokemonFilter.addToSelected<pokesim::internal::tags::ClearVolatiles>();
    internal::clearVolatiles(simulation);
    simulation.view<internal::removeFromActiveWithUpdateEvents, Tags<pokesim::internal::tags::ClearVolatiles>>();
    simulation.eraseFromEntities<pokesim::internal::tags::ClearVolatiles>();

    simulation.addToEntities<pokesim::tags::Fainted, pokesim::tags::Fainting>();
    simulation.eraseFromEntities<pokesim::tags::ActivePokemon, pokesim::tags::Fainting>();

    if (useFaintCallback) {
      faintCallback.value()(simulation);
    }

    simulation.eraseFromEntities<pokesim::tags::Fainting>();
    battleFilter.view<clearFaintQueue>();
    iterations++;
  }

  if (iterations != LoopLimits::MIN) {
    battleFilter.view<checkWin, Tags<>, entt::exclude_t<Winner>>();
  }

  internal::runAfterFaintEvent(simulation);
}

void requestMidTurnDecision(types::registry& registry, Battle battle, Side side) {
  registry.get_or_emplace<pokesim::MidTurnDecisionsRequested>(battle.val).val++;
  registry.get_or_emplace<pokesim::MidTurnDecisionsRequested>(side.val).val++;
}

void requestMidTurnSwitch(Simulation& simulation) {
  internal::EntityFilter<pokesim::tags::Switching, pokesim::tags::SimulateTurn> switchingFilter{simulation};
  switchingFilter.view<requestMidTurnDecision, Tags<>, entt::exclude_t<pokesim::tags::RequestingMidTurnDecision>>();
  switchingFilter.addToSelectedWithExclude<pokesim::tags::RequestingMidTurnDecision>(
    entt::exclude<pokesim::tags::RequestingMidTurnDecision>);
}

void runCurrentAction(Simulation& simulation) {
  runBeforeTurnAction(simulation);
  runMoveAction(simulation);
  runSwitchAction(simulation);
  runResidualAction(simulation);

  simulation.eraseFromEntities<MoveName, action::tags::Current>();
  simulation.registry.clear<CurrentAction, SourceSlotName, TargetSlotName, action::tags::Current>();

  forceSwitch(simulation);
  faintPokemon(simulation);
  requestMidTurnSwitch(simulation);

  // Update

  internal::updateAllStats(simulation);
  speedSort(getBattleFilter(simulation), simulation);
}

void incrementTurn(Turn& turn) {
  turn.val++;
}

void setActiveAtTurnEnd(types::handle handle, Battle battle) {
  if (handle.registry()->any_of<pokesim::tags::BattleMidTurn, Winner>(battle.val)) {
    return;
  }

  handle.emplace<pokesim::internal::tags::ActiveAtTurnEnd>();
}

void progressFaintedOnTurn(types::handle handle, Battle battle) {
  if (handle.registry()->all_of<pokesim::tags::BattleMidTurn>(battle.val)) {
    return;
  }

  handle.erase<pokesim::tags::SideFaintOnThisTurn>();

  // if (!handle.registry()->all_of<Winner>(battle.val)) {
  //   handle.emplace<pokesim::tags::SideHadFaintOnLastTurn>();
  // }
}

void setFaintedToSwitchOut(
  types::registry& registry, Battle battle, const Team& team, TeamRemaining teamRemaining,
  types::activePokemonIndex activePerSide) {
  if (registry.all_of<Winner>(battle.val)) {
    return;
  }

  types::activePokemonIndex active = 0U;
  for (types::activePokemonIndex i = 0U; i < team.val.size() && i < activePerSide; i++) {
    if (!registry.all_of<pokesim::tags::Fainted>(team.val[i])) {
      active++;
    }
  }

  POKESIM_REQUIRE(active <= teamRemaining.val, "Cannot have more team members active than remaining.");
  if (active == teamRemaining.val) {
    return;
  }

  for (types::activePokemonIndex i = 0U; i < team.val.size() && i < activePerSide && i < teamRemaining.val; i++) {
    if (registry.all_of<pokesim::tags::Fainted>(team.val[i])) {
      registry.emplace<pokesim::tags::Switching>(team.val[i]);
    }
  }
}

void nextTurn(Simulation& simulation) {
  getBattleFilter(simulation).view<incrementTurn, Tags<>, entt::exclude_t<pokesim::tags::BattleMidTurn, Winner>>();
  auto simulateTurnFilter = getSimulateTurnFilter(simulation);

  simulateTurnFilter.view<setActiveAtTurnEnd, Tags<pokesim::tags::ActivePokemon>>();
  simulateTurnFilter.view<progressFaintedOnTurn, Tags<pokesim::tags::SideFaintOnThisTurn>>();

  pokesim::internal::EntityFilter<pokesim::internal::tags::ActiveAtTurnEnd> pokemonFilter{simulation};
  if (pokemonFilter.hasNoneSelected()) {
    return;
  }
  pokemonFilter.eraseFromSelected<DisabledMoveSlots>();

  internal::runResetDisabledMove(simulation);
  internal::runResetTrappedPokemon(simulation);

  simulation.eraseFromEntities<pokesim::internal::tags::ActiveAtTurnEnd>();
}

void cloneToPreventInputChanges(Simulation& simulation) {
  getBattleFilter(simulation).addToSelected<pokesim::tags::CloneFrom>();
  const auto entityMap = clone(simulation, 1U);
  for (const auto& inputBattleMapping : entityMap) {
    types::entity original = inputBattleMapping.first;
    if (simulation.registry.all_of<pokesim::tags::SimulateTurn>(original)) {
      simulation.registry.emplace<internal::simulate_turn::tags::Input>(original);
      simulation.registry.erase<pokesim::tags::SimulateTurn>(original);
    }
  }
}

void resolveDecisions(Simulation& simulation) {
  auto simulateTurnFilter = getSimulateTurnFilter(simulation);

  midTurnSwitch(simulation);
  simulateTurnFilter.view<internal::simulate_turn::resolveDecision>(simulation.pokedex());
  internal::runFractionalPriority(simulation);
  internal::runModifyPriority(simulation);

  simulateTurnFilter.eraseFromSelected<SideDecision>();
  if (simulation.isBattleFormat(BattleFormat::SINGLES)) {
    simulateTurnFilter.eraseFromSelected<SinglesSideOptions>();
  }
  else {
    simulateTurnFilter.eraseFromSelected<DoublesSideOptions>();
  }
}

void simulateTurn(Simulation& simulation) {
  const auto& options = simulation.simulateTurnOptions;
  auto simulateTurnFilter = getSimulateTurnFilter(simulation);
  if (simulateTurnFilter.hasNoneSelected()) {
    return;
  }

  auto battleFilter = getBattleFilter(simulation);
  if (battleFilter.hasNoneSelected()) {
    return;
  }

#ifndef POKESIM_ALL_DAMAGE_ALL_BRANCHES
  POKESIM_REQUIRE(
    !options.getMakeBranchesOnRandomEvents() ||
      !(options.getDamageRollsConsidered().getP1() & DamageRollKind::ALL_DAMAGE_ROLLS ||
        options.getDamageRollsConsidered().getP2() & DamageRollKind::ALL_DAMAGE_ROLLS),
    "Creating a branch for every damage roll is disabled by default to prevent easily reaching the battle count limit. "
    "Rebuild PokeSim with the flag POKESIM_ALL_DAMAGE_ALL_BRANCHES to enable this option combination.");
#endif

  simulation.eraseFromEntities<tags::BattleOutcome>();

  if (!options.getApplyChangesToInputBattle()) {
    cloneToPreventInputChanges(simulation);
  }

  internal::updateAllStats(simulation);
  resolveDecisions(simulation);

  // battleFilter.view<internal::simulate_turn::addBeforeTurnAction, Tags<>,
  // entt::exclude_t<pokesim::tags::BattleMidTurn>>();
  speedSort(battleFilter, simulation);
  battleFilter
    .view<internal::simulate_turn::addResidualAction, Tags<>, entt::exclude_t<pokesim::tags::BattleMidTurn>>();

  battleFilter.addToSelectedWithExclude<pokesim::tags::BattleMidTurn>(entt::exclude<pokesim::tags::BattleMidTurn>);

  bool triedEndTurnSwitches = false;
  bool useDecisionCallback = options.decisionCallback.has_value();
  using ActionsLimit = Constants::ActionQueueLength;
  for (types::actionQueueIndex actionsTaken = ActionsLimit::MIN; actionsTaken <= ActionsLimit::MAX; actionsTaken++) {
    POKESIM_REQUIRE(
      actionsTaken < ActionsLimit::MAX,
      "More actions in a turn were queued to be taken than are possible in at least one battle.");

    battleFilter.view<
      internal::simulate_turn::setCurrentAction,
      Tags<>,
      entt::exclude_t<Winner, pokesim::MidTurnDecisionsRequested>>();

    if (simulation.hasNone<action::tags::Current>()) {
      if (triedEndTurnSwitches || simulateTurnFilter.hasNoneSelected<pokesim::tags::SideFaintOnThisTurn>()) {
        break;
      }

      triedEndTurnSwitches = true;
      simulateTurnFilter.view<setFaintedToSwitchOut, Tags<pokesim::tags::SideFaintOnThisTurn>>(
        simulation.activePokemonSlotsPerSide());
    }

    runCurrentAction(simulation);

    if (useDecisionCallback && !simulation.hasNone<pokesim::tags::RequestingMidTurnDecision>()) {
      options.decisionCallback.value()(simulation);
      midTurnSwitch(simulation);
    }

    if (!useDecisionCallback && triedEndTurnSwitches) {
      break;
    }
  }

  battleFilter.eraseFromSelected<pokesim::tags::BattleMidTurn>(entt::exclude<pokesim::MidTurnDecisionsRequested>);
  battleFilter.eraseFromSelected<pokesim::tags::BattleMidTurn, Winner>();
  nextTurn(simulation);

  battleFilter.addToSelected<tags::BattleOutcome>();
  simulation.addToEntities<pokesim::tags::SimulateTurn, internal::simulate_turn::tags::Input>();
  simulation.eraseFromEntities<internal::simulate_turn::tags::Input>();
}
}  // namespace

void run(Simulation& simulation) {
  debug::Checks debugChecks{simulation};
  debugChecks.checkInputs();

  simulateTurn(simulation);

  debugChecks.checkOutputs();
}
}  // namespace pokesim::simulate_turn
