#include "systems/InitiativeSystem.hpp"
#include "core/World.hpp"
#include "components/components.hpp"
#include <algorithm>

void InitiativeSystem::tick(World& world) {
    // Decay ability cooldowns at the start of each round (before CombatSystem checks them).
    for (uint32_t e : world.pool<Abilities>().entities()) {
        for (auto& ab : world.get<Abilities>(e)->list) {
            if (ab.cooldownCurrent > 0)
                --ab.cooldownCurrent;
        }
    }

    // Regenerate mana at the start of each round, capped at max.
    for (uint32_t e : world.pool<Mana>().entities()) {
        auto* mana = world.get<Mana>(e);
        mana->current = std::min(mana->max, mana->current + mana->regen);
    }

    // Mark every living entity as ready to act. Entities already carry an
    // ActionReady component from spawn (ready = false); set it to true here
    // rather than calling add<> (which silently ignores duplicates).
    for (uint32_t e : world.pool<ActionReady>().entities()) {
        if (!world.has<DeathMarker>(e))
            world.get<ActionReady>(e)->ready = true;
    }
}
