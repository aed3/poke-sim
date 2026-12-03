#pragma once

#include <Types/Entity.hpp>
#include <Types/Enums/Stat.hpp>
#include <Types/Indexes.hpp>
#include <Types/Registry.hpp>
#include <Types/State.hpp>
#include <Types/Stats.hpp>

namespace pokesim {
class Simulation;
struct Battle;
struct Sides;
struct Side;
struct CurrentAction;
struct CurrentActionSource;
struct CurrentActionTarget;

namespace internal {
bool sideHasPossibleSwitch(types::registry& registry, Side side, const Simulation& simulation);
void swapActionQueueSourceSlots(
  types::registry& registry, Battle battle, Side side, types::teamPositionIndex index1,
  types::teamPositionIndex index2);

void setCurrentActionSource(types::handle battleHandle, const Sides& sides, CurrentAction& action);
void setCurrentActionSwitchSource(types::handle battleHandle, const Sides& sides, CurrentAction& action);
void setCurrentActionSwitchTarget(types::handle battleHandle, const Sides& sides, CurrentAction& action);
void setCurrentActionMoveTarget(
  types::handle battleHandle, const Sides& sides, CurrentAction& action, const Simulation& simulation);
void setFailedActionMove(
  types::handle moveHandle, Battle battle, CurrentActionSource source, CurrentActionTarget target);
void clearMoveAction(Simulation& simulation);
void clearSwitchAction(Simulation& simulation);

void trySetWeatherFromEffect(Simulation& simulation);
void trySetTerrainFromEffect(Simulation& simulation);
void trySetPseudoWeatherFromEffect(Simulation& simulation);

void runEffect(Simulation& simulation);
void clearCurrentEffect(Simulation& simulation);
void setCurrentEffectFromStack(Simulation& simulation);
void clearCurrentBattleEffect(Simulation& simulation);

void runEffectLoop(Simulation& simulation, types::callback initialEffectFunction = runEffect);

void setCurrentEffectAsBoost(
  types::registry& registry, types::entity source, types::entity target, types::entity battle, dex::Stat boostStat,
  types::boost boost);
void removeFromActiveWithUpdateEvents(types::handle pokemonHandle, Battle battle);
void tryAddToActiveWithUpdateEvents(types::handle pokemonHandle, Battle battle);
void checkIfRemoveFromActiveWithUpdateEvents(types::handle pokemonHandle, Battle battle);
}  // namespace internal
}  // namespace pokesim
