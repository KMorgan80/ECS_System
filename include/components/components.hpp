#pragma once
#include <cstddef>
#include <cstdint>
#include <limits>
#include <string>
#include <vector>

static constexpr uint32_t NULL_ENTITY = std::numeric_limits<uint32_t>::max();

// ── Core stat components ───────────────────────────────────────────────────────
struct Health  { int current; int max; };
struct Attack  { int power; };
struct Defense { int armor; };
struct Speed   { int value; };

// Resource spent to cast spells; basic attacks are always free.
// regen is restored at the start of every round (see InitiativeSystem), so
// running out doesn't lock a caster out for the rest of the fight forever —
// just until they've banked enough for their cheapest spell again.
struct Mana { int current; int max; int regen; };

// ── Identity components ────────────────────────────────────────────────────────
struct Name { std::string value; };

struct ClassTag {
    enum class Class { Warrior, Mage, Rogue, Cleric, Grunt };
    Class cls;
};

struct Faction {
    enum class Side { Heroes, Enemies };
    Side side;
};

// ── State components ───────────────────────────────────────────────────────────
struct ActionReady { bool ready = false; };

// justDied = true on the tick the entity reaches 0 HP.
// DeathSystem flips it to false so RenderSystem can show ✝ for one round,
// then fully removes the entity at the top of the following tick.
struct DeathMarker { bool justDied = true; };

// ── Ability component ──────────────────────────────────────────────────────────
enum class AbilityType { SingleAttack, AoEAttack, Heal };

struct AbilityDef {
    std::string name;
    AbilityType type;
    int         value;           // damage dealt or HP restored
    int         manaCost;
    int         cooldownMax;
    int         cooldownCurrent = 0;
    bool        ignoresArmor    = false; // true only for Backstab-style piercing hits
};

// An entity's full spell list, tried in priority order (index 0 first).
// CombatSystem casts the first entry that is off cooldown, affordable, and
// (for Heal) has a valid target — otherwise the entity falls back to a free
// basic attack.
struct Abilities {
    std::vector<AbilityDef> list;
};

// Handoff written by CombatSystem, consumed and removed by AbilitySystem.
// targetEntity: chosen single target (ignored for AoEAttack; set to lowest-HP
// ally below 50 % for Heal; set to lowest-HP enemy for SingleAttack).
// abilityIndex: index into the actor's Abilities.list identifying which spell was cast.
struct PendingAbility { uint32_t targetEntity; size_t abilityIndex; };
