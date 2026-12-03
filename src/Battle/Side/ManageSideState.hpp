#pragma once

namespace pokesim {
class Simulation;

namespace internal {
void setSideCondition(Simulation& simulation);
void trySetSlotConditionFromEffect(Simulation& simulation);
}  // namespace internal
}  // namespace pokesim
