#include "simulation/Spawner.hpp"
#include "core/World.hpp"

// Archetype stats. Every hit (basic attack, AoE, and single-target spells
// other than Backstab) is mitigated by the target's Defense and rolls +/-15%
// variance (see core/Rng.hpp), so identical mirror matchups no longer play
// out identically. Mage and Rogue carry less Defense than Warrior/Cleric by
// design, but enough to survive several hits rather than being one- or
// two-shot by spells.
//
// Mana regenerates at the start of every round (InitiativeSystem); once a
// caster can't afford anything in their spell list they fall back to a free
// basic attack until they've banked enough again.

static uint32_t spawnBase(World& world,
                          const std::string& name,
                          ClassTag::Class    cls,
                          Faction::Side      side,
                          int hp, int atk, int def, int spd)
{
    uint32_t e = world.createEntity();
    world.add<Health>   (e, Health{hp, hp});
    world.add<Attack>   (e, Attack{atk});
    world.add<Defense>  (e, Defense{def});
    world.add<Speed>    (e, Speed{spd});
    world.add<Name>     (e, Name{name});
    world.add<ClassTag> (e, ClassTag{cls});
    world.add<Faction>  (e, Faction{side});
    world.add<ActionReady>(e, ActionReady{false});
    return e;
}

static void addMana(World& world, uint32_t e, int max, int regen) {
    world.add<Mana>(e, Mana{max, max, regen});
}

namespace Spawner {

uint32_t spawnWarrior(World& world, const std::string& name, Faction::Side side) {
    uint32_t e = spawnBase(world, name, ClassTag::Class::Warrior, side,
                     /*hp*/80, /*atk*/15, /*def*/8, /*spd*/6);
    addMana(world, e, /*max*/30, /*regen*/6);
    world.add<Abilities>(e, Abilities{{
        AbilityDef{ .name = "Shield Bash", .type = AbilityType::SingleAttack,
                    .value = 9, .manaCost = 15, .cooldownMax = 3 }
    }});
    return e;
}

uint32_t spawnMage(World& world, const std::string& name, Faction::Side side) {
    uint32_t e = spawnBase(world, name, ClassTag::Class::Mage, side,
                           /*hp*/55, /*atk*/7, /*def*/6, /*spd*/7);
    addMana(world, e, /*max*/60, /*regen*/10);
    world.add<Abilities>(e, Abilities{{
        AbilityDef{ .name = "Fireball", .type = AbilityType::AoEAttack,
                    .value = 15, .manaCost = 24, .cooldownMax = 2 },
        AbilityDef{ .name = "Frost Bolt", .type = AbilityType::SingleAttack,
                    .value = 9, .manaCost = 14, .cooldownMax = 1 }
    }});
    return e;
}

uint32_t spawnRogue(World& world, const std::string& name, Faction::Side side) {
    uint32_t e = spawnBase(world, name, ClassTag::Class::Rogue, side,
                           /*hp*/65, /*atk*/14, /*def*/7, /*spd*/9);
    addMana(world, e, /*max*/40, /*regen*/8);
    world.add<Abilities>(e, Abilities{{
        // Backstab is the one deliberate exception to armor mitigation —
        // a sneak attack that ignores Defense entirely.
        AbilityDef{ .name = "Backstab", .type = AbilityType::SingleAttack,
                    .value = 8, .manaCost = 16, .cooldownMax = 3, .cooldownCurrent = 0,
                    .ignoresArmor = true },
        AbilityDef{ .name = "Fan of Knives", .type = AbilityType::AoEAttack,
                    .value = 6, .manaCost = 18, .cooldownMax = 3 }
    }});
    return e;
}

uint32_t spawnCleric(World& world, const std::string& name, Faction::Side side) {
    uint32_t e = spawnBase(world, name, ClassTag::Class::Cleric, side,
                           /*hp*/80, /*atk*/7, /*def*/6, /*spd*/5);
    addMana(world, e, /*max*/50, /*regen*/10);
    world.add<Abilities>(e, Abilities{{
        AbilityDef{ .name = "Mend", .type = AbilityType::Heal,
                    .value = 22, .manaCost = 20, .cooldownMax = 2 },
        AbilityDef{ .name = "Smite", .type = AbilityType::SingleAttack,
                    .value = 8, .manaCost = 12, .cooldownMax = 2 }
    }});
    return e;
}

uint32_t spawnGrunt(World& world, const std::string& name, Faction::Side side) {
    // Weak baseline enemy; no special ability, no mana.
    return spawnBase(world, name, ClassTag::Class::Grunt, side,
                     /*hp*/60, /*atk*/9, /*def*/4, /*spd*/4);
}

} // namespace Spawner
