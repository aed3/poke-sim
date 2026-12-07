#include <Pokedex/EnumToTag/headers.hpp>
#include <Types/Enums/Ability.hpp>
#include <Types/Enums/Item.hpp>
#include <Types/Enums/Move.hpp>
#include <Types/Enums/Nature.hpp>
#include <Types/Enums/SideCondition.hpp>
#include <Types/Enums/Status.hpp>
#include <Types/Enums/Type.hpp>
#include <Types/Registry.hpp>
#include <entt/entity/handle.hpp>
#include <entt/entity/registry.hpp>

namespace pokesim::dex {
namespace {
template <typename Tag>
struct EmplaceTag {
  static void run(types::registry& registry, types::entity entity) { registry.emplace<Tag>(entity); }
};

template <typename Tag>
struct EraseTag {
  static void run(types::registry& registry, types::entity entity) { registry.erase<Tag>(entity); }
};

template <typename Tag>
struct HasTag {
  static bool run(const types::registry& registry, types::entity entity) { return registry.all_of<Tag>(entity); }
};

template <typename EnumType>
void callEmplace(EnumType enumValue, types::registry& registry, types::entity entity) {
  enumToTag<EmplaceTag>(enumValue, registry, entity);
}

template <typename EnumType>
void callEmplace(EnumType enumValue, types::handle handle) {
  callEmplace(enumValue, *handle.registry(), handle.entity());
}

template <typename EnumType>
void callErase(EnumType enumValue, types::registry& registry, types::entity entity) {
  enumToTag<EraseTag>(enumValue, registry, entity);
}

template <typename EnumType>
void callErase(EnumType enumValue, types::handle handle) {
  callErase(enumValue, *handle.registry(), handle.entity());
}

template <typename EnumType>
bool callHasTag(EnumType enumValue, const types::registry& registry, types::entity entity) {
  return enumToTag<HasTag>(enumValue, registry, entity);
}

template <typename EnumType>
bool callHasTag(EnumType enumValue, types::handle handle) {
  return callHasTag(enumValue, *handle.registry(), handle.entity());
}
}  // namespace

// clang-format off
void emplaceTagFromEnum(Ability ability, types::handle handle) { callEmplace(ability, handle); }
void emplaceTagFromEnum(AbilityProperty property, types::handle handle) { callEmplace(property, handle); }
void emplaceTagFromEnum(Item item, types::handle handle) { callEmplace(item, handle); }
void emplaceTagFromEnum(ItemProperty property, types::handle handle) { callEmplace(property, handle); }
void emplaceTagFromEnum(Move move, types::handle handle) { callEmplace(move, handle); }
void emplaceTagFromEnum(MoveProperty property, types::handle handle) { callEmplace(property, handle); }
void emplaceTagFromEnum(Nature nature, types::handle handle) { callEmplace(nature, handle); }
void emplaceTagFromEnum(SideCondition sideCondition, types::handle handle) { callEmplace(sideCondition, handle); }
void emplaceTagFromEnum(Status status, types::handle handle) { callEmplace(status, handle); }
void emplaceTagFromEnum(Type type, types::handle handle) { callEmplace(type, handle); }
void emplaceTagFromEnum(Volatile volatileCondition, types::handle handle) { callEmplace(volatileCondition, handle); }

void emplaceTagFromEnum(Ability ability, types::registry& registry, types::entity entity) { callEmplace(ability, registry, entity); }
void emplaceTagFromEnum(AbilityProperty property, types::registry& registry, types::entity entity) { callEmplace(property, registry, entity); }
void emplaceTagFromEnum(Item item, types::registry& registry, types::entity entity) { callEmplace(item, registry, entity); }
void emplaceTagFromEnum(ItemProperty property, types::registry& registry, types::entity entity) { callEmplace(property, registry, entity); }
void emplaceTagFromEnum(Move move, types::registry& registry, types::entity entity) { callEmplace(move, registry, entity); }
void emplaceTagFromEnum(MoveProperty property, types::registry& registry, types::entity entity) { callEmplace(property, registry, entity); }
void emplaceTagFromEnum(Nature nature, types::registry& registry, types::entity entity) { callEmplace(nature, registry, entity); }
void emplaceTagFromEnum(SideCondition sideCondition, types::registry& registry, types::entity entity) { callEmplace(sideCondition, registry, entity); }
void emplaceTagFromEnum(Status status, types::registry& registry, types::entity entity) { callEmplace(status, registry, entity); }
void emplaceTagFromEnum(Type type, types::registry& registry, types::entity entity) { callEmplace(type, registry, entity); }
void emplaceTagFromEnum(Volatile volatileCondition, types::registry& registry, types::entity entity) { callEmplace(volatileCondition, registry, entity); }

void eraseTagFromEnum(Ability ability, types::handle handle) { callErase(ability, handle); }
void eraseTagFromEnum(AbilityProperty property, types::handle handle) { callErase(property, handle); }
void eraseTagFromEnum(Item item, types::handle handle) { callErase(item, handle); }
void eraseTagFromEnum(ItemProperty property, types::handle handle) { callErase(property, handle); }
void eraseTagFromEnum(Move move, types::handle handle) { callErase(move, handle); }
void eraseTagFromEnum(MoveProperty property, types::handle handle) { callErase(property, handle); }
void eraseTagFromEnum(Nature nature, types::handle handle) { callErase(nature, handle); }
void eraseTagFromEnum(SideCondition sideCondition, types::handle handle) { callErase(sideCondition, handle); }
void eraseTagFromEnum(Status status, types::handle handle) { callErase(status, handle); }
void eraseTagFromEnum(Type type, types::handle handle) { callErase(type, handle); }
void eraseTagFromEnum(Volatile volatileCondition, types::handle handle) { callErase(volatileCondition, handle); }

void eraseTagFromEnum(Ability ability, types::registry& registry, types::entity entity) { callErase(ability, registry, entity); }
void eraseTagFromEnum(AbilityProperty property, types::registry& registry, types::entity entity) { callErase(property, registry, entity); }
void eraseTagFromEnum(Item item, types::registry& registry, types::entity entity) { callErase(item, registry, entity); }
void eraseTagFromEnum(ItemProperty property, types::registry& registry, types::entity entity) { callErase(property, registry, entity); }
void eraseTagFromEnum(Move move, types::registry& registry, types::entity entity) { callErase(move, registry, entity); }
void eraseTagFromEnum(MoveProperty property, types::registry& registry, types::entity entity) { callErase(property, registry, entity); }
void eraseTagFromEnum(Nature nature, types::registry& registry, types::entity entity) { callErase(nature, registry, entity); }
void eraseTagFromEnum(SideCondition sideCondition, types::registry& registry, types::entity entity) { callErase(sideCondition, registry, entity); }
void eraseTagFromEnum(Status status, types::registry& registry, types::entity entity) { callErase(status, registry, entity); }
void eraseTagFromEnum(Type type, types::registry& registry, types::entity entity) { callErase(type, registry, entity); }
void eraseTagFromEnum(Volatile volatileCondition, types::registry& registry, types::entity entity) { callErase(volatileCondition, registry, entity); }

bool hasTag(Ability ability, types::handle handle) { return callHasTag(ability, handle); }
bool hasTag(Item item, types::handle handle) { return callHasTag(item, handle); }
bool hasTag(Move move, types::handle handle) { return callHasTag(move, handle); }
bool hasTag(Nature nature, types::handle handle) { return callHasTag(nature, handle); }
bool hasTag(SideCondition sideCondition, types::handle handle) { return callHasTag(sideCondition, handle); }
bool hasTag(Status status, types::handle handle) { return callHasTag(status, handle); }
bool hasTag(Type type, types::handle handle) { return callHasTag(type, handle); }
bool hasTag(Volatile volatileCondition, types::handle handle) { return callHasTag(volatileCondition, handle); }

bool hasTag(Ability ability, const types::registry& registry, types::entity entity) { return callHasTag(ability, registry, entity); }
bool hasTag(Item item, const types::registry& registry, types::entity entity) { return callHasTag(item, registry, entity); }
bool hasTag(Move move, const types::registry& registry, types::entity entity) { return callHasTag(move, registry, entity); }
bool hasTag(Nature nature, const types::registry& registry, types::entity entity) { return callHasTag(nature, registry, entity); }
bool hasTag(SideCondition sideCondition, const types::registry& registry, types::entity entity) { return callHasTag(sideCondition, registry, entity); }
bool hasTag(Status status, const types::registry& registry, types::entity entity) { return callHasTag(status, registry, entity); }
bool hasTag(Type type, const types::registry& registry, types::entity entity) { return callHasTag(type, registry, entity); }
bool hasTag(Volatile volatileCondition, const types::registry& registry, types::entity entity) { return callHasTag(volatileCondition, registry, entity); }
// clang-format on
}  // namespace pokesim::dex
