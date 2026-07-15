#pragma once
#include <cstdint>
#include <string>
#include "components/components.hpp"

class World;

namespace Spawner {

uint32_t spawnWarrior(World& world, const std::string& name, Faction::Side side);
uint32_t spawnMage   (World& world, const std::string& name, Faction::Side side);
uint32_t spawnRogue  (World& world, const std::string& name, Faction::Side side);
uint32_t spawnCleric (World& world, const std::string& name, Faction::Side side);
uint32_t spawnGrunt  (World& world, const std::string& name, Faction::Side side);

} // namespace Spawner
