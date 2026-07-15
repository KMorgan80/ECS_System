#include "core/SystemManager.hpp"
#include "core/World.hpp"

void SystemManager::tick(World& world) {
    for (auto& sys : systems_)
        sys->tick(world);
}
