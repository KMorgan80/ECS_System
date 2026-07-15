#include "systems/DeathSystem.hpp"
#include "core/World.hpp"
#include "components/components.hpp"
#include <iostream>
#include <vector>

void DeathSystem::tick(World& world) {
    // Pass 1: fully remove entities whose ✝ marker was shown last round.
    {
        std::vector<uint32_t> toRemove;
        for (uint32_t e : world.pool<DeathMarker>().entities()) {
            if (!world.get<DeathMarker>(e)->justDied)
                toRemove.push_back(e);
        }
        for (uint32_t e : toRemove)
            world.destroyEntity(e);
    }

    // Pass 2: flip justDied on entities that died this tick so they get
    //         rendered with ✝ this round and removed next round.
    for (uint32_t e : world.pool<DeathMarker>().entities())
        world.get<DeathMarker>(e)->justDied = false;

    // Pass 3: check win condition among surviving (non-DeathMarker) entities.
    int livingHeroes = 0, livingEnemies = 0;
    for (uint32_t e : world.pool<Faction>().entities()) {
        if (world.has<DeathMarker>(e)) continue;
        if (world.get<Faction>(e)->side == Faction::Side::Heroes)
            ++livingHeroes;
        else
            ++livingEnemies;
    }

    if (livingHeroes == 0 && livingEnemies == 0) {
        world.setOutcome("Draw");
        world.stop();
    } else if (livingHeroes == 0) {
        world.setOutcome("Enemies");
        world.stop();
    } else if (livingEnemies == 0) {
        world.setOutcome("Heroes");
        world.stop();
    }
}
