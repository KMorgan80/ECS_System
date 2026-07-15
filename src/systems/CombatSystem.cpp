#include "systems/CombatSystem.hpp"
#include "core/World.hpp"
#include "core/Rng.hpp"
#include "components/components.hpp"
#include <algorithm>
#include <limits>
#include <sstream>
#include <unordered_set>
#include <vector>

// ── Target selection helpers ───────────────────────────────────────────────────

// Returns the living enemy with the lowest current HP; entity ID breaks ties.
// Enemies in `avoid` are skipped when a fresh alternative exists, so a single
// round's worth of single-target hits spread across the enemy team instead of
// every actor piling onto whichever entity currently has the least HP (which
// could otherwise delete a squishy target in one round via focus fire).
// Falls back to including `avoid`ed entities once no fresh target remains.
static uint32_t pickLowestHPEnemy(World& world, Faction::Side mySide,
                                   const std::unordered_set<uint32_t>& avoid) {
    const Faction::Side enemySide = (mySide == Faction::Side::Heroes)
                                  ? Faction::Side::Enemies : Faction::Side::Heroes;
    uint32_t bestFresh   = NULL_ENTITY, bestAny = NULL_ENTITY;
    int      bestFreshHP = std::numeric_limits<int>::max();
    int      bestAnyHP   = std::numeric_limits<int>::max();

    for (uint32_t e : world.pool<Faction>().entities()) {
        if (world.has<DeathMarker>(e)) continue;
        if (world.get<Faction>(e)->side != enemySide) continue;
        auto* hp = world.get<Health>(e);
        if (!hp) continue;

        if (hp->current < bestAnyHP || (hp->current == bestAnyHP && e < bestAny)) {
            bestAnyHP = hp->current;
            bestAny   = e;
        }
        if (avoid.count(e)) continue;
        if (hp->current < bestFreshHP || (hp->current == bestFreshHP && e < bestFresh)) {
            bestFreshHP = hp->current;
            bestFresh   = e;
        }
    }
    return bestFresh != NULL_ENTITY ? bestFresh : bestAny;
}

// Returns the living ally with the lowest HP%, but only if that percentage is
// below 50. Returns NULL_ENTITY when no such ally exists (Cleric attacks instead).
static uint32_t pickHealTarget(World& world, Faction::Side mySide) {
    uint32_t best    = NULL_ENTITY;
    int      bestPct = 50; // threshold — only heal below 50 %

    for (uint32_t e : world.pool<Faction>().entities()) {
        if (world.has<DeathMarker>(e)) continue;
        if (world.get<Faction>(e)->side != mySide) continue;
        auto* hp = world.get<Health>(e);
        if (!hp || hp->max == 0) continue;
        int pct = hp->current * 100 / hp->max;
        if (pct < bestPct || (pct == bestPct && e < best)) {
            bestPct = pct;
            best    = e;
        }
    }
    return best;
}

// ── Basic attack resolution ────────────────────────────────────────────────────

static void resolveBasicAttack(World& world, uint32_t actor, uint32_t target) {
    auto* atk = world.get<Attack>(actor);
    auto* def = world.get<Defense>(target);
    auto* hp  = world.get<Health>(target);
    if (!atk || !hp) return;

    const int armor  = def ? def->armor : 0;
    const int damage = rng::withVariance(std::max(1, atk->power - armor));
    hp->current -= damage;

    const std::string& actorName  = world.get<Name>(actor)->value;
    const std::string& targetName = world.get<Name>(target)->value;

    std::ostringstream log;
    log << "> " << actorName << " attacks " << targetName << "; " << damage << " damage";
    if (hp->current <= 0) {
        log << " (killed)";
        if (!world.has<DeathMarker>(target))
            world.add<DeathMarker>(target, DeathMarker{true});
    }
    world.logEvent(log.str());
}

// ── CombatSystem ──────────────────────────────────────────────────────────────

void CombatSystem::tick(World& world) {
    // Collect all ActionReady entities and sort by Speed (desc),
    // then Faction (Heroes first), then entity ID (asc) for determinism.
    std::vector<uint32_t> actors;
    for (uint32_t e : world.pool<ActionReady>().entities()) {
        if (world.get<ActionReady>(e)->ready && !world.has<DeathMarker>(e))
            actors.push_back(e);
    }

    std::sort(actors.begin(), actors.end(), [&](uint32_t a, uint32_t b) {
        const int sa = world.get<Speed>(a)->value;
        const int sb = world.get<Speed>(b)->value;
        if (sa != sb) return sa > sb;
        const auto fa = world.get<Faction>(a)->side;
        const auto fb = world.get<Faction>(b)->side;
        if (fa != fb) return fa == Faction::Side::Heroes;
        return a < b;
    });

    // Enemies already on the receiving end of a single-target hit this round
    // (basic attack or SingleAttack spell). AoE hits everyone regardless and
    // doesn't touch this set.
    std::unordered_set<uint32_t> targetedThisRound;

    for (uint32_t actor : actors) {
        // Entity may have been killed earlier in this round's initiative order.
        if (world.has<DeathMarker>(actor)) continue;

        auto* fac = world.get<Faction>(actor);
        if (!fac) continue;

        const uint32_t enemyTarget = pickLowestHPEnemy(world, fac->side, targetedThisRound);
        if (enemyTarget == NULL_ENTITY) {
            // All enemies are down — mark this actor done and continue.
            world.get<ActionReady>(actor)->ready = false;
            continue;
        }

        bool usedAbility     = false;
        bool singleTargetHit = false;

        if (world.has<Abilities>(actor)) {
            auto* abilities = world.get<Abilities>(actor);
            auto* mana      = world.get<Mana>(actor);

            for (size_t i = 0; i < abilities->list.size(); ++i) {
                AbilityDef& ab = abilities->list[i];
                if (ab.cooldownCurrent != 0) continue;
                if (!mana || mana->current < ab.manaCost) continue;

                if (ab.type == AbilityType::AoEAttack || ab.type == AbilityType::SingleAttack) {
                    world.add<PendingAbility>(actor, PendingAbility{enemyTarget, i});
                    mana->current -= ab.manaCost;
                    usedAbility     = true;
                    singleTargetHit = (ab.type == AbilityType::SingleAttack);
                    break;
                } else if (ab.type == AbilityType::Heal) {
                    const uint32_t healTarget = pickHealTarget(world, fac->side);
                    if (healTarget != NULL_ENTITY) {
                        world.add<PendingAbility>(actor, PendingAbility{healTarget, i});
                        mana->current -= ab.manaCost;
                        usedAbility = true;
                        break;
                    }
                    // No valid heal target — leave cooldown/mana untouched and
                    // try the next spell in the list instead.
                }
            }
        }

        if (!usedAbility) {
            resolveBasicAttack(world, actor, enemyTarget);
            singleTargetHit = true;
        }

        if (singleTargetHit)
            targetedThisRound.insert(enemyTarget);

        world.get<ActionReady>(actor)->ready = false;
    }
}
