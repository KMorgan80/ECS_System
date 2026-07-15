#pragma once
#include "core/SystemManager.hpp"

// Consumes PendingAbility components written by CombatSystem.
// Resolves AoE, single-target, and heal abilities, then removes the
// PendingAbility component and advances the ability cooldown.
class AbilitySystem : public ISystem {
public:
    void tick(World& world) override;
};
