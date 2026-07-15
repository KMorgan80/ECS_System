# FORGE

**F**antasy **O**bject **R**untime and **G**ame **E**ngine — a data-oriented Entity Component System (ECS) written in C++20, built around a turn-based fantasy combat simulator.

FORGE spawns two factions of fantasy characters (warriors, mages, rogues, clerics, or hordes of grunts), then simulates combat round by round — initiative, ability casting, damage, healing, and death — rendering the fight live to the terminal until one side wins.

## Features

- Custom ECS core (no external ECS library): `EntityManager`, `ComponentRegistry`, `SystemManager`, and `World` drive everything.
- Turn-based combat pipeline: `InitiativeSystem → CombatSystem → AbilitySystem → DeathSystem → RenderSystem`, ticked once per round.
- Five classes with distinct kits: Warrior, Mage, Rogue, Cleric, and Grunt (horde-mode filler).
- Priority-ordered ability lists per entity — each actor casts the first spell that's off cooldown, affordable, and has a valid target, falling back to a free basic attack otherwise.
- Two built-in scenarios: `pvp` (4v4, heroes vs. enemies) and `horde` (4 heroes vs. a configurable number of grunts).
- Unit tests via [Catch2](https://github.com/catchorg/Catch2) (fetched automatically at configure time).

## Project structure

```
include/
  components/   Plain-data components (Health, Attack, Mana, Abilities, ...)
  core/         ECS engine: EntityManager, ComponentRegistry, SystemManager, World
  systems/      Combat pipeline systems
  simulation/   Spawner — builds entities for each class
src/            Implementation files mirroring include/
scenarios/      Example scenario JSON (see Roadmap — not yet loadable)
tests/          Catch2 test suite
```

## Building

Requires CMake 3.20+ and a C++20 compiler.

```bash
cmake -B build
cmake --build build
```

Catch2 is pulled automatically via `FetchContent` — no manual dependency setup needed.

## Running

```bash
./build/forge --help
```

```
Usage: forge [options]

Options:
  --mode pvp|horde   Combat scenario (default: pvp)
  --size N           Number of Grunt enemies in horde mode (default: 8)
  --delay N          Milliseconds between rounds (default: 1000)
  --scenario FILE    Load a custom scenario (Phase 3 — not yet supported)
  --help             Print this help message

Examples:
  forge --mode horde --size 12 --delay 500
  forge --mode pvp --delay 1500
```

## Testing

```bash
ctest --test-dir build
```

or run the test binary directly:

```bash
./build/forge_tests
```
