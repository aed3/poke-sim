#pragma once

#include <Config/Config.hpp>

#ifdef POKESIM_TEST_CHECK_UTILITIES

#include <Battle/Helpers/Helpers.hpp>
#include <Components/ActionQueue.hpp>
#include <Components/Debug/DebugLog.hpp>
#include <Components/EntityHolders/Battle.hpp>
#include <Components/EntityHolders/RecycledEntities.hpp>
#include <Components/EntityHolders/Sides.hpp>
#include <Components/EntityHolders/Team.hpp>
#include <Components/MoveSlots.hpp>
#include <Components/SimulateTurn/SimulateTurnTags.hpp>
#include <Components/SimulationResults.hpp>
#include <Components/Tags/BattleTags.hpp>
#include <Components/Tags/Current.hpp>
#include <Components/Tags/RecycledEntities.hpp>
#include <Components/Tags/SimulationTags.hpp>
#include <Components/Turn.hpp>
#include <Components/Winner.hpp>
#include <Simulation/Simulation.hpp>
#include <Types/Registry.hpp>
#include <Utilities/DebugChecks.hpp>

namespace pokesim::simulate_turn::debug {
struct Checks : pokesim::debug::Checks {
  Checks(const Simulation& _simulation) : pokesim::debug::Checks(_simulation) {}

  void checkInputs() {
    const auto& options = simulateTurnOptionsOnInput;
    pokesim::debug::check(options.getDamageRollsConsidered());
    pokesim::debug::checkPercentChance(options.getRandomChanceLowerLimit());
    pokesim::debug::checkPercentChance(options.getRandomChanceUpperLimit());
    if (options.hasBranchProbabilityLowerLimit()) {
      pokesim::debug::check(Probability{options.getBranchProbabilityLowerLimit()});
    }

    copyBattles();
    checkDecisions();
    check();
  }

  void checkOutputs() const {
    checkOptions();
    checkBattleOutputs();
    check();
  }

 private:
  auto getBattleView() const { return registry->view<pokesim::tags::Battle, pokesim::tags::SimulateTurn>(); }

  void copyBattles() {
    for (types::entity entity : getBattleView()) {
      copyEntity(entity);
      copyEntity(registry->get<RecycledAction>(entity).val);
    }
  }

  void checkDecisions() const {
    for (types::entity entity : getBattleView()) {
      const SideDecision* sideDecision = registry->try_get<SideDecision>(entity);
      if (!sideDecision) {
        return;
      }
      pokesim::debug::check(*sideDecision);
      if (!sideDecision->decisions.holds<types::slotDecisions>()) {
        return;
      }

      for (const auto& decision : sideDecision->decisions.get<types::slotDecisions>()) {
        if (!decision.holds<SwitchDecision>()) {
          continue;
        }

        Slot target = decision.targetSlot();
        Slot source = decision.sourceSlot();
        PlayerSideId sourceSide = slotToSideId(source);
        PlayerSideId targetSide = slotToSideId(target);
        types::entity targetEntity = slotToPokemonEntity(*registry, registry->get<Sides>(entity), target);

        POKESIM_REQUIRE_NM(sourceSide == targetSide);
        POKESIM_REQUIRE_NM(!has<pokesim::tags::Fainted>(targetEntity));
        if (simulation->isBattleFormat(BattleFormat::SINGLES)) {
          POKESIM_REQUIRE_NM(sourceSide == PlayerSideId::P1 ? source == Slot::P1A : source == Slot::P2A);
          POKESIM_REQUIRE_NM(targetSide == PlayerSideId::P1 ? target != Slot::P1A : target != Slot::P2A);
        }
        else {
          POKESIM_REQUIRE_NM(
            sourceSide == PlayerSideId::P1 ? (source == Slot::P1A || source == Slot::P2A)
                                           : (source == Slot::P2A || source == Slot::P2B));
          POKESIM_REQUIRE_NM(targetSide == PlayerSideId::P1 ? target != Slot::P1A : target != Slot::P2A);
          POKESIM_REQUIRE_NM(targetSide == PlayerSideId::P1 ? target != Slot::P1B : target != Slot::P2B);
        }
      }
    }
  }

  template <typename EntityHolder, typename Tag>
  void checkAction(types::registry& blankRegistry, types::entity currentEntity) const {
    types::entity idealAction = blankRegistry.create();
    EntityHolder currentAction = registry->get<EntityHolder>(currentEntity);

    blankRegistry.emplace<Tag>(idealAction);
    if constexpr (!std::is_same_v<pokesim::tags::RecycledAction, Tag>) {
      blankRegistry.emplace<Battle>(idealAction, currentEntity);
    }
    pokesim::debug::hasSameComponents(*registry, currentAction.val, blankRegistry, idealAction);
  }

  void checkActions(types::entity currentEntity) const {
    types::registry blankRegistry;

    checkAction<RecycledAction, pokesim::tags::RecycledAction>(blankRegistry, currentEntity);
    checkAction<RecycledActionMove, pokesim::tags::RecycledActionMove>(blankRegistry, currentEntity);
    if (simulation->isBattleFormat(BattleFormat::DOUBLES)) {
      checkAction<AddedRecycledActionMove1, pokesim::tags::AddedRecycledActionMove1>(blankRegistry, currentEntity);
      checkAction<AddedRecycledActionMove2, pokesim::tags::AddedRecycledActionMove2>(blankRegistry, currentEntity);
    }
  }

  void checkBattleOutputs() const {
    pokesim::debug::TypesToIgnore typesToIgnore, typesIgnoredOnConstants;
    typesToIgnore.add<
      pokesim::debug::DebugLog,
      simulate_turn::tags::BattleOutcome,
      simulate_turn::tags::SpeedSortNeeded,
      Probability,
      ParentBattle,
      RootBattle,
      ActiveWithUpdateEvents,
      pokesim::tags::BattleMidTurn>();

    if (!simulateTurnOptionsOnInput.getMakeBranchesOnRandomEvents()) {
      typesToIgnore.add<RngSeed>();
    }

    for (types::entity currentEntity : getBattleView()) {
      types::entity original = pokesim::debug::findCopyParent(currentEntitiesToInitial, *registry, currentEntity);
      types::entity initialEntity = getInitialEntity(currentEntity);
      pokesim::debug::TypesToIgnore perEntityTypesToIgnore = typesToIgnore;

      bool shouldNotChange = !simulateTurnOptionsOnInput.getApplyChangesToInputBattle() && original == currentEntity;
      bool initialIsMidTurn = registryOnInput.all_of<pokesim::tags::BattleMidTurn>(initialEntity);
      bool currentIsMidTurn = registry->all_of<pokesim::tags::BattleMidTurn>(currentEntity);
      bool currentHasWinner = registry->all_of<Winner>(currentEntity);

      if (!registryOnInput.all_of<Winner>(original)) {
        perEntityTypesToIgnore.add<Winner>();
      }

      if (currentIsMidTurn || initialIsMidTurn) {
        perEntityTypesToIgnore.add<MidTurnDecisionsRequested, ActionQueue>();
      }
      if (!currentIsMidTurn) {
        perEntityTypesToIgnore.add<Turn>();
      }

      checkActions(currentEntity);

      pokesim::debug::areEntitiesEqual(
        *registry,
        currentEntity,
        registryOnInput,
        initialEntity,
        shouldNotChange ? typesIgnoredOnConstants : perEntityTypesToIgnore);

      if (currentHasWinner) {
        POKESIM_REQUIRE_NM(!currentIsMidTurn);
        POKESIM_REQUIRE_NM(registry->get<Turn>(currentEntity).val == registryOnInput.get<Turn>(initialEntity).val);
      }
      if (currentIsMidTurn) {
        POKESIM_REQUIRE_NM(!currentHasWinner);
      }

      if (currentHasWinner || !currentIsMidTurn) {
        POKESIM_REQUIRE_NM(registry->get<ActionQueue>(currentEntity).val.empty());
      }
    }
  }

  void check() const {
    for (types::entity battleEntity : getBattleView()) {
      checkBattle(battleEntity);
      for (types::entity sideEntity : registry->get<Sides>(battleEntity).val) {
        checkSide(sideEntity);
        for (types::entity pokemonEntity : registry->get<Team>(sideEntity).val) {
          checkPokemon(pokemonEntity);
        }
      }
    }

    for (types::entity entity : registry->view<pokesim::tags::CurrentActionMove>()) {
      POKESIM_REQUIRE_NM(!registry->all_of<pokesim::tags::SimulateTurn>(entity));
    }
    for (types::entity entity : registry->view<pokesim::tags::FailedCurrentActionMove>()) {
      POKESIM_REQUIRE_NM(!registry->all_of<pokesim::tags::SimulateTurn>(entity));
    }
  }
};
}  // namespace pokesim::simulate_turn::debug
#else
namespace pokesim {
class Simulation;
namespace simulate_turn::debug {
struct Checks {
  Checks(const Simulation&) {}
  void checkInputs() const {}
  void checkOutputs() const {}
};
}  // namespace simulate_turn::debug
}  // namespace pokesim
#endif
