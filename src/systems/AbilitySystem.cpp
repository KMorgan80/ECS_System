#include "systems/AbilitySystem.hpp"
#include "core/World.hpp"
#include "core/Rng.hpp"
#include "components/components.hpp"
#include <algorithm>
#include <sstream>
#include <vector>

static void applyDeath(World& world, uint32_t target) {
    if (!world.has<DeathMarker>(target))
        world.add<DeathMarker>(target, DeathMarker{true});
}

void AbilitySystem::tick(World& world) {
    // Copy entity list — we remove PendingAbility during iteration.
    const std::vector<uint32_t> actors(world.pool<PendingAbility>().entities());

    for (uint32_t actor : actors) {
        auto* pending   = world.get<PendingAbility>(actor);
        auto* abilities = world.get<Abilities>(actor);
        auto* actorName = world.get<Name>(actor);
        if (!pending || !abilities || pending->abilityIndex >= abilities->list.size()) {
            world.remove<PendingAbility>(actor);
            continue;
        }
        AbilityDef* ability = &abilities->list[pending->abilityIndex];

        const std::string who = actorName ? actorName->value : "?";

        switch (ability->type) {

        case AbilityType::AoEAttack: {
            auto* actorFaction = world.get<Faction>(actor);
            Faction::Side enemySide = (actorFaction && actorFaction->side == Faction::Side::Heroes)
                                    ? Faction::Side::Enemies : Faction::Side::Heroes;

            // Collect targets first to avoid pool invalidation.
            std::vector<uint32_t> targets;
            for (uint32_t e : world.pool<Faction>().entities()) {
                if (!world.has<DeathMarker>(e) && world.get<Faction>(e)->side == enemySide)
                    targets.push_back(e);
            }

            std::ostringstream log;
            log << "> " << who << " casts " << ability->name << "; hits";
            bool first = true;
            for (uint32_t t : targets) {
                int dmg = rng::withVariance(std::max(1, ability->value - world.get<Defense>(t)->armor));
                world.get<Health>(t)->current -= dmg;
                if (!first) log << ",";
                log << " " << dmg;
                first = false;
                if (world.get<Health>(t)->current <= 0) {
                    log << " (" << world.get<Name>(t)->value << " killed)";
                    applyDeath(world, t);
                }
            }
            log << " damage (-" << ability->manaCost << " MP)";
            world.logEvent(log.str());
            break;
        }

        case AbilityType::SingleAttack: {
            uint32_t t = pending->targetEntity;
            if (t == NULL_ENTITY || world.has<DeathMarker>(t)) break;

            // Only ignoresArmor spells (Backstab) bypass Defense; the rest are
            // mitigated like any other hit.
            const int armor = ability->ignoresArmor ? 0 : world.get<Defense>(t)->armor;
            const int raw   = world.get<Attack>(actor)->power + ability->value - armor;
            int dmg = rng::withVariance(std::max(1, raw));
            world.get<Health>(t)->current -= dmg;

            std::ostringstream log;
            log << "> " << who << " uses " << ability->name
                << " on " << world.get<Name>(t)->value << "; " << dmg
                << " damage (-" << ability->manaCost << " MP)";
            if (world.get<Health>(t)->current <= 0) {
                log << " (killed)";
                applyDeath(world, t);
            }
            world.logEvent(log.str());
            break;
        }

        case AbilityType::Heal: {
            uint32_t t = pending->targetEntity;
            if (t == NULL_ENTITY || world.has<DeathMarker>(t)) {
                world.logEvent(std::string("> ") + who + "'s " + ability->name + " fizzles — target has fallen");
                break;
            }

            auto* hp = world.get<Health>(t);
            int restored = std::min(ability->value, hp->max - hp->current);
            hp->current += restored;

            std::ostringstream log;
            log << "> " << who << " casts " << ability->name
                << " on " << world.get<Name>(t)->value << "; restores " << restored
                << " HP (-" << ability->manaCost << " MP)";
            world.logEvent(log.str());
            break;
        }
        }

        // Reset cooldown and consume the handoff.
        // Cooldown decay is handled by InitiativeSystem at the start of each round.
        ability->cooldownCurrent = ability->cooldownMax;
        world.remove<PendingAbility>(actor);
    }
}
