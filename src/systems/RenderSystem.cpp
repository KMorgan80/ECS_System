#include "systems/RenderSystem.hpp"
#include "core/World.hpp"
#include "components/components.hpp"
#include <algorithm>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <vector>

// ── Terminal helpers ───────────────────────────────────────────────────────────

static void clearScreen() {
    std::cout << "\033[2J\033[H";
}

// Count the number of Unicode codepoints (display columns) in a UTF-8 string.
// Block characters like █ and ░ are 3 bytes each but 1 display column.
static int displayWidth(const std::string& s) {
    int w = 0;
    for (size_t i = 0; i < s.size(); ) {
        const unsigned char c = static_cast<unsigned char>(s[i]);
        if      (c < 0x80) { ++w; i += 1; }
        else if (c < 0xE0) { ++w; i += 2; }
        else if (c < 0xF0) { ++w; i += 3; }
        else               { ++w; i += 4; }
    }
    return w;
}

// Print str left-aligned, padded with spaces to reach totalDisplayCols.
static void printPadded(const std::string& str, int totalDisplayCols) {
    std::cout << str;
    int pad = totalDisplayCols - displayWidth(str);
    while (pad-- > 0) std::cout << ' ';
}

// ── Formatting helpers ─────────────────────────────────────────────────────────

static const char* className(ClassTag::Class c) {
    switch (c) {
        case ClassTag::Class::Warrior: return "Warrior";
        case ClassTag::Class::Mage:    return "Mage";
        case ClassTag::Class::Rogue:   return "Rogue";
        case ClassTag::Class::Cleric:  return "Cleric";
        case ClassTag::Class::Grunt:   return "Grunt";
    }
    return "?";
}

// Returns a UTF-8 HP bar: "[████░░░░]" (8 blocks, each 3 bytes).
static std::string hpBar(int current, int max, int width = 8) {
    const int filled = (max > 0) ? std::clamp(current * width / max, 0, width) : 0;
    std::string bar = "[";
    for (int i = 0; i < width; ++i)
        bar += (i < filled) ? "\xe2\x96\x88" : "\xe2\x96\x91"; // █ / ░
    bar += "]";
    return bar; // display width = width + 2 = 10
}

// Build one entity row. Dead entities show a ✝ and zeroed bar.
// Display layout (all widths in display columns):
//   2 indent + 8 name + 1 + 1 ( + 7 class + 1 ) + 1 + 10 bar + 1 + 3 cur + 1 / + 3 max
//   + 6 " MP " + 3 cur + 1 / + 3 max = 51
static std::string entityRow(World& world, uint32_t e) {
    const bool  dead = world.has<DeathMarker>(e);
    auto* hp   = world.get<Health>(e);
    auto* mana = world.get<Mana>(e);
    auto* name = world.get<Name>(e);
    auto* cls  = world.get<ClassTag>(e);

    // Name: up to 8 display cols, left-aligned
    std::string nameStr = name ? name->value : "???";
    if (static_cast<int>(nameStr.size()) > 8) nameStr.resize(8);
    nameStr.resize(8, ' ');

    // Class name padded to 7 display cols
    std::string clsStr = cls ? className(cls->cls) : "???";
    clsStr.resize(7, ' ');

    const int curHP = (dead || !hp) ? 0 : hp->current;
    const int maxHP = hp ? hp->max : 0;

    std::ostringstream row;
    row << "  " << nameStr
        << " (" << clsStr << ") "
        << hpBar(curHP, maxHP)
        << " "
        << std::setw(3) << curHP << "/" << std::setw(3) << maxHP;

    if (mana && !dead)
        row << " MP " << std::setw(3) << mana->current << "/" << std::setw(3) << mana->max;
    else
        row << " MP " << std::setw(3) << "-" << "/" << std::setw(3) << "-";

    if (dead) row << " \xe2\x80\xa0"; // ✝ (U+2020, 3 bytes, 1 col)

    return row.str();
}

// ── RenderSystem ──────────────────────────────────────────────────────────────

void RenderSystem::tick(World& world) {
    clearScreen();
    std::cout << "=== FORGE | Round " << world.round() << " ===\n\n";

    // Gather and sort heroes and enemies by entity ID for a stable display order.
    std::vector<uint32_t> heroes, enemies;
    for (uint32_t e : world.pool<Faction>().entities()) {
        if (world.get<Faction>(e)->side == Faction::Side::Heroes)
            heroes.push_back(e);
        else
            enemies.push_back(e);
    }
    // Include just-died entities (they still have Faction until fully removed).
    std::sort(heroes.begin(),  heroes.end());
    std::sort(enemies.begin(), enemies.end());

    // Build row strings.
    std::vector<std::string> heroRows, enemyRows;
    for (uint32_t e : heroes)  heroRows.push_back(entityRow(world, e));
    for (uint32_t e : enemies) enemyRows.push_back(entityRow(world, e));

    // Print two-column battlefield (left = heroes, right = enemies).
    constexpr int LEFT_WIDTH = 56; // display columns for the hero panel
    std::cout << "  [HEROES]";
    printPadded("", LEFT_WIDTH - 10);
    std::cout << "  [ENEMIES]\n";

    const size_t rows = std::max(heroRows.size(), enemyRows.size());
    for (size_t i = 0; i < rows; ++i) {
        const std::string& left  = i < heroRows.size()  ? heroRows[i]  : "";
        const std::string& right = i < enemyRows.size() ? enemyRows[i] : "";
        printPadded(left, LEFT_WIDTH);
        std::cout << right << "\n";
    }

    // Print recent event log, grouped by round (oldest to newest).
    std::cout << "\n  --- Recent Events ---\n";
    for (const auto& round : world.eventHistory()) {
        std::cout << "  [Round " << round.round << "]\n";
        for (const std::string& ev : round.events)
            std::cout << "  " << ev << "\n";
    }

    std::cout << std::flush;
}
