#pragma once

#include <Types/Damage.hpp>
#include <Types/Entity.hpp>
#include <Types/Enums/Ability.hpp>
#include <Types/Enums/Item.hpp>
#include <Types/Enums/Species.hpp>
#include <Types/Enums/Status.hpp>
#include <Types/Registry.hpp>
#include <Types/Stats.hpp>

namespace pokesim {
class Simulation;
class Pokedex;
struct Battle;
struct CurrentAction;
struct CurrentActionMoveSlot;
struct Damage;
struct LastUsedMove;
struct MoveSlots;
struct SpeciesName;
struct SpeciesTypes;

namespace stat {
struct Atk;
struct Def;
struct Spa;
struct Spd;
struct Spe;
struct CurrentHp;
}  // namespace stat

namespace internal {
void setItem(types::registry& registry, dex::Item item, types::entity entity, const Pokedex& pokedex);
void setAbility(types::registry& registry, dex::Ability ability, types::entity entity);
void setStatus(types::registry& registry, dex::Status status, types::entity entity);

void checkIfCanUseItem(Simulation& simulation);
void checkIfCanEatItem(Simulation& simulation);
void useItem(Simulation& simulation);
void eatItem(Simulation& simulation);
void tryUseItem(Simulation& simulation);
void tryEatItem(Simulation& simulation);
void checkIfCanRemoveItem(Simulation& simulation);
void removeItem(Simulation& simulation);
void tryRemoveItem(Simulation& simulation);

void checkIfCanSetStatus(Simulation& simulation);
void setStatus(Simulation& simulation);
void trySetStatus(Simulation& simulation);
void clearStatus(types::handle pokemonHandle);

void setVolatile(Simulation& simulation);
void clearVolatiles(Simulation& simulation);

void deductPp(MoveSlots& moveSlots, LastUsedMove lastUsedMove);
void setLastMoveUsed(types::registry& registry, CurrentAction& source, CurrentActionMoveSlot move);

void faint(types::handle handle, Battle battle);
void applyDamage(types::handle handle, types::damage damage);
void applyStatBoost(types::stat& stat, types::boost boost);

void tryBoost(Simulation& simulation);

void tryTrap(Simulation& simulation);
void trap(types::handle handle, SpeciesTypes types, const Pokedex& pokedex);

void temporaryFormChange(types::handle handle, SpeciesName species, dex::Species newSpecies, const Pokedex& pokedex);
void transformInto(types::handle transformerHandle, types::entity transformingInto, const Pokedex& pokedex);

void updateAllStats(Simulation& simulation);
void updateAtk(Simulation& simulation, bool ignoreBoosts);
void updateDef(Simulation& simulation, bool ignoreBoosts);
void updateSpa(Simulation& simulation, bool ignoreBoosts);
void updateSpd(Simulation& simulation, bool ignoreBoosts);
void updateSpe(Simulation& simulation, bool ignoreBoosts);
}  // namespace internal
}  // namespace pokesim
