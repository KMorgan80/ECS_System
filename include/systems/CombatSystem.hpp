#pragma once
#include "core/SystemManager.hpp"

// Processes every ActionReady entity in descending Speed order.
// Basic attacks are resolved immediately (they're always free). An entity
// with a spell that's off cooldown and affordable in mana receives a
// PendingAbility component instead; AbilitySystem resolves it in the next
// pass. Out of mana or all spells on cooldown falls back to a basic attack.
class CombatSystem : public ISystem {
public:
    void tick(World& world) override;
};
