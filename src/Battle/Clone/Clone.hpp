#pragma once

#include <Types/Entity.hpp>
#include <optional>

namespace pokesim {
class Simulation;
struct CloneTo;

types::ClonedEntityMap clone(Simulation& simulation, std::optional<types::entityIndex> cloneCount);
void deleteClones(Simulation& simulation);
}  // namespace pokesim
