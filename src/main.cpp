#include "core/World.hpp"
#include "components/components.hpp"
#include "systems/InitiativeSystem.hpp"
#include "systems/CombatSystem.hpp"
#include "systems/AbilitySystem.hpp"
#include "systems/DeathSystem.hpp"
#include "systems/RenderSystem.hpp"
#include "simulation/Spawner.hpp"

#include <chrono>
#include <cstdlib>
#include <iostream>
#include <string>
#include <thread>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <conio.h>
static void platformInit() {
    // Enable UTF-8 output and ANSI escape processing in modern Windows terminals.
    SetConsoleOutputCP(CP_UTF8);
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD  mode = 0;
    if (GetConsoleMode(hOut, &mode))
        SetConsoleMode(hOut, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
}
#else
static void platformInit() {}
#endif

// ── CLI parsing ───────────────────────────────────────────────────────────────

struct Config {
    enum class Mode { PvP, Horde };
    Mode        mode        = Mode::PvP;
    int         hordeSize   = 8;
    int         delayMs     = 1000;
    bool        showHelp    = false;
    bool        badFlag     = false;
    std::string badFlagName;
    std::string scenarioFile;
};

static void printHelp() {
    std::cout <<
        "FORGE — Fantasy Object Runtime and Game Engine\n"
        "A data-oriented ECS combat simulator.\n\n"
        "Usage: forge [options]\n\n"
        "Options:\n"
        "  --mode pvp|horde   Combat scenario (default: pvp)\n"
        "  --size N           Number of Grunt enemies in horde mode (default: 8)\n"
        "  --delay N          Milliseconds between rounds (default: 1000)\n"
        "  --scenario FILE    Load a custom scenario (Phase 3 — not yet supported)\n"
        "  --help             Print this help message\n\n"
        "Examples:\n"
        "  forge --mode horde --size 12 --delay 500\n"
        "  forge --mode pvp --delay 1500\n";
}

static Config parseArgs(int argc, char* argv[]) {
    Config cfg;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--help") {
            cfg.showHelp = true;
        } else if (arg == "--mode") {
            if (++i >= argc) { cfg.badFlag = true; cfg.badFlagName = "--mode"; break; }
            const std::string val = argv[i];
            if      (val == "pvp")   cfg.mode = Config::Mode::PvP;
            else if (val == "horde") cfg.mode = Config::Mode::Horde;
            else { cfg.badFlag = true; cfg.badFlagName = "--mode " + val; }
        } else if (arg == "--size") {
            if (++i >= argc) { cfg.badFlag = true; cfg.badFlagName = "--size"; break; }
            cfg.hordeSize = std::atoi(argv[i]);
            if (cfg.hordeSize < 1) cfg.hordeSize = 1;
        } else if (arg == "--delay") {
            if (++i >= argc) { cfg.badFlag = true; cfg.badFlagName = "--delay"; break; }
            cfg.delayMs = std::atoi(argv[i]);
            if (cfg.delayMs < 0) cfg.delayMs = 0;
        } else if (arg == "--scenario") {
            if (++i >= argc) { cfg.badFlag = true; cfg.badFlagName = "--scenario"; break; }
            cfg.scenarioFile = argv[i];
        } else {
            cfg.badFlag = true;
            cfg.badFlagName = arg;
        }
    }
    return cfg;
}

// ── Scene setup ───────────────────────────────────────────────────────────────

static void setupPvP(World& world) {
    Spawner::spawnWarrior(world, "Aldric",  Faction::Side::Heroes);
    Spawner::spawnMage   (world, "Syra",    Faction::Side::Heroes);
    Spawner::spawnRogue  (world, "Vex",     Faction::Side::Heroes);
    Spawner::spawnCleric (world, "Maren",   Faction::Side::Heroes);

    Spawner::spawnWarrior(world, "Gorath",  Faction::Side::Enemies);
    Spawner::spawnMage   (world, "Zara",    Faction::Side::Enemies);
    Spawner::spawnRogue  (world, "Krix",    Faction::Side::Enemies);
    Spawner::spawnCleric (world, "Mord",    Faction::Side::Enemies);
}

static void setupHorde(World& world, int hordeSize) {
    Spawner::spawnWarrior(world, "Aldric",  Faction::Side::Heroes);
    Spawner::spawnMage   (world, "Syra",    Faction::Side::Heroes);
    Spawner::spawnRogue  (world, "Vex",     Faction::Side::Heroes);
    Spawner::spawnCleric (world, "Maren",   Faction::Side::Heroes);

    for (int i = 1; i <= hordeSize; ++i) {
        const std::string name = std::string("Orc") + (i < 10 ? "0" : "") + std::to_string(i);
        Spawner::spawnGrunt(world, name, Faction::Side::Enemies);
    }
}

// ── Entry point ───────────────────────────────────────────────────────────────

int main(int argc, char* argv[]) {
    platformInit();

    const Config cfg = parseArgs(argc, argv);

    if (cfg.showHelp) { printHelp(); return 0; }

    if (cfg.badFlag) {
        std::cerr << "forge: unknown or incomplete flag: " << cfg.badFlagName
                  << "\nRun with --help for usage.\n";
        return 1;
    }

    if (!cfg.scenarioFile.empty()) {
        std::cerr << "forge: --scenario is not yet supported (planned for Phase 3).\n";
        return 1;
    }

    // ── Build world ───────────────────────────────────────────────────────────
    World world;

    world.registerSystem<InitiativeSystem>();
    world.registerSystem<CombatSystem>();
    world.registerSystem<AbilitySystem>();
    world.registerSystem<DeathSystem>();
    world.registerSystem<RenderSystem>();

    if (cfg.mode == Config::Mode::PvP)
        setupPvP(world);
    else
        setupHorde(world, cfg.hordeSize);

    // ── Main loop ─────────────────────────────────────────────────────────────
    const auto delay = std::chrono::milliseconds(cfg.delayMs);
    while (world.isRunning()) {
        world.tick();
        if (world.isRunning())
            std::this_thread::sleep_for(delay);
    }

    // ── Final tick to render the last ✝ frame ─────────────────────────────────
    // world.isRunning() is now false, so we render the outcome manually.
    const std::string& outcome = world.outcome();
    std::cout << "\n";
    if (outcome == "Heroes")
        std::cout << "  === HEROES WIN! ===\n";
    else if (outcome == "Enemies")
        std::cout << "  === ENEMIES WIN! ===\n";
    else
        std::cout << "  === DRAW! ===\n";
    std::cout << "\n";

    // Keep the console open until the user acknowledges the result —
    // otherwise a double-clicked .exe closes the window before it can be read.
    std::cout << "Press any key to exit..." << std::flush;
#ifdef _WIN32
    _getch();
#else
    std::cin.get();
#endif

    return 0;
}
