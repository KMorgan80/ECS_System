#pragma once
#include "core/SystemManager.hpp"

// Runs first each tick. Decays ability cooldowns, regenerates mana, then sets
// ActionReady on every living entity so CombatSystem can sort them by Speed.
class InitiativeSystem : public ISystem {
public:
    void tick(World& world) override;
};
