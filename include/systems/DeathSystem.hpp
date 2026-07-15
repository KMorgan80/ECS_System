#pragma once
#include "core/SystemManager.hpp"

// Runs after all combat is resolved each tick.
// Pass 1: fully removes entities whose DeathMarker.justDied == false
//         (they were displayed with ✝ last round — now truly gone).
// Pass 2: flips justDied to false on any newly dead entities so they
//         appear with ✝ in RenderSystem this round.
// Pass 3: checks the win condition and calls world.stop() if one side
//         has no surviving (non-DeathMarker) entities.
class DeathSystem : public ISystem {
public:
    void tick(World& world) override;
};
