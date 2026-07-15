#include <catch2/catch_test_macros.hpp>
#include <algorithm>
#include "core/EntityManager.hpp"
#include "core/ComponentPool.hpp"
#include "core/ComponentRegistry.hpp"
#include "core/World.hpp"

// ── Test components ────────────────────────────────────────────────────────────
struct Health { int hp; };
struct Speed  { int value; };
struct Name   { const char* str; };

// ── EntityManager ──────────────────────────────────────────────────────────────

TEST_CASE("EntityManager creates sequential IDs", "[entity]") {
    EntityManager em;
    REQUIRE(em.create() == 0);
    REQUIRE(em.create() == 1);
    REQUIRE(em.create() == 2);
}

TEST_CASE("EntityManager isAlive after create", "[entity]") {
    EntityManager em;
    const auto id = em.create();
    REQUIRE(em.isAlive(id));
}

TEST_CASE("EntityManager destroy marks entity dead", "[entity]") {
    EntityManager em;
    const auto id = em.create();
    em.destroy(id);
    REQUIRE_FALSE(em.isAlive(id));
}

TEST_CASE("EntityManager recycles IDs after destroy", "[entity]") {
    EntityManager em;
    const auto a = em.create();
    em.destroy(a);
    const auto b = em.create();
    REQUIRE(b == a);
    REQUIRE(em.isAlive(b));
}

TEST_CASE("EntityManager double-destroy is safe", "[entity]") {
    EntityManager em;
    const auto id = em.create();
    em.destroy(id);
    REQUIRE_NOTHROW(em.destroy(id)); // should be a no-op
    REQUIRE(em.liveCount() == 0);
}

TEST_CASE("EntityManager liveCount tracks correctly", "[entity]") {
    EntityManager em;
    REQUIRE(em.liveCount() == 0);
    const auto a = em.create();
    const auto b = em.create();
    REQUIRE(em.liveCount() == 2);
    em.destroy(a);
    REQUIRE(em.liveCount() == 1);
    em.destroy(b);
    REQUIRE(em.liveCount() == 0);
}

// ── ComponentPool ──────────────────────────────────────────────────────────────

TEST_CASE("ComponentPool add and get", "[pool]") {
    ComponentPool<Health> pool;
    pool.add(0, Health{100});
    REQUIRE(pool.has(0));
    REQUIRE(pool.get(0)->hp == 100);
}

TEST_CASE("ComponentPool get returns nullptr when absent", "[pool]") {
    ComponentPool<Health> pool;
    REQUIRE(pool.get(99) == nullptr);
    REQUIRE_FALSE(pool.has(99));
}

TEST_CASE("ComponentPool add ignores duplicates", "[pool]") {
    ComponentPool<Health> pool;
    pool.add(0, Health{100});
    pool.add(0, Health{200}); // second add should be silently ignored
    REQUIRE(pool.get(0)->hp == 100);
    REQUIRE(pool.size() == 1);
}

TEST_CASE("ComponentPool remove last element", "[pool]") {
    ComponentPool<Health> pool;
    pool.add(0, Health{10});
    pool.remove(0);
    REQUIRE_FALSE(pool.has(0));
    REQUIRE(pool.size() == 0);
}

TEST_CASE("ComponentPool remove absent entity is safe", "[pool]") {
    ComponentPool<Health> pool;
    REQUIRE_NOTHROW(pool.remove(42));
}

TEST_CASE("ComponentPool remove middle element preserves others", "[pool]") {
    ComponentPool<Health> pool;
    pool.add(0, Health{10});
    pool.add(1, Health{20});
    pool.add(2, Health{30});

    pool.remove(1);

    REQUIRE_FALSE(pool.has(1));
    REQUIRE(pool.has(0));
    REQUIRE(pool.has(2));
    REQUIRE(pool.get(0)->hp == 10);
    REQUIRE(pool.get(2)->hp == 30);
    REQUIRE(pool.size() == 2);
}

TEST_CASE("ComponentPool dense array stays packed after removal", "[pool]") {
    ComponentPool<Health> pool;
    for (uint32_t i = 0; i < 5; ++i)
        pool.add(i, Health{static_cast<int>(i * 10)});

    pool.remove(2);

    REQUIRE(pool.size() == 4);
    for (uint32_t i = 0; i < 5; ++i) {
        if (i == 2) REQUIRE_FALSE(pool.has(i));
        else        REQUIRE(pool.has(i));
    }
    // Dense array should be contiguous — components() has no holes
    REQUIRE(pool.components().size() == 4);
}

TEST_CASE("ComponentPool entities() lists all tracked entity IDs", "[pool]") {
    ComponentPool<Health> pool;
    pool.add(5,  Health{50});
    pool.add(10, Health{100});

    const auto& ents = pool.entities();
    REQUIRE(ents.size() == 2);
    REQUIRE(std::find(ents.begin(), ents.end(), 5u)  != ents.end());
    REQUIRE(std::find(ents.begin(), ents.end(), 10u) != ents.end());
}

TEST_CASE("ComponentPool handles non-contiguous entity IDs", "[pool]") {
    ComponentPool<Speed> pool;
    pool.add(0,   Speed{1});
    pool.add(100, Speed{2});
    pool.add(999, Speed{3});
    REQUIRE(pool.size() == 3);
    REQUIRE(pool.get(100)->value == 2);
    pool.remove(100);
    REQUIRE_FALSE(pool.has(100));
    REQUIRE(pool.has(0));
    REQUIRE(pool.has(999));
}

// ── ComponentRegistry ──────────────────────────────────────────────────────────

TEST_CASE("ComponentRegistry type-safe add/get/has", "[registry]") {
    ComponentRegistry reg;
    reg.add<Health>(0, Health{75});
    reg.add<Speed>(0, Speed{10});
    REQUIRE(reg.has<Health>(0));
    REQUIRE(reg.has<Speed>(0));
    REQUIRE(reg.get<Health>(0)->hp    == 75);
    REQUIRE(reg.get<Speed>(0)->value  == 10);
}

TEST_CASE("ComponentRegistry remove strips one component type", "[registry]") {
    ComponentRegistry reg;
    reg.add<Health>(0, Health{50});
    reg.add<Speed>(0, Speed{5});
    reg.remove<Health>(0);
    REQUIRE_FALSE(reg.has<Health>(0));
    REQUIRE(reg.has<Speed>(0));
}

TEST_CASE("ComponentRegistry removeAll strips every component", "[registry]") {
    ComponentRegistry reg;
    reg.add<Health>(0, Health{50});
    reg.add<Speed>(0, Speed{5});
    reg.add<Name>(0, Name{"Aldric"});
    reg.removeAll(0);
    REQUIRE_FALSE(reg.has<Health>(0));
    REQUIRE_FALSE(reg.has<Speed>(0));
    REQUIRE_FALSE(reg.has<Name>(0));
}

TEST_CASE("ComponentRegistry keeps pools independent per type", "[registry]") {
    ComponentRegistry reg;
    reg.add<Health>(1, Health{100});
    reg.add<Speed>(2, Speed{20});
    REQUIRE_FALSE(reg.has<Speed>(1));
    REQUIRE_FALSE(reg.has<Health>(2));
}

TEST_CASE("ComponentRegistry getPool provides direct pool access", "[registry]") {
    ComponentRegistry reg;
    reg.add<Health>(3, Health{42});
    auto& p = reg.getPool<Health>();
    REQUIRE(p.size() == 1);
    REQUIRE(p.get(3)->hp == 42);
}

// ── World integration ──────────────────────────────────────────────────────────

TEST_CASE("World entity lifecycle", "[world]") {
    World world;
    const auto e = world.createEntity();
    REQUIRE(world.isAlive(e));
    world.destroyEntity(e);
    REQUIRE_FALSE(world.isAlive(e));
}

TEST_CASE("World add/get/has/remove components", "[world]") {
    World world;
    const auto e = world.createEntity();
    world.add<Health>(e, Health{80});
    REQUIRE(world.has<Health>(e));
    REQUIRE(world.get<Health>(e)->hp == 80);
    world.remove<Health>(e);
    REQUIRE_FALSE(world.has<Health>(e));
}

TEST_CASE("World destroyEntity removes all components", "[world]") {
    World world;
    const auto e = world.createEntity();
    world.add<Health>(e, Health{50});
    world.add<Speed>(e, Speed{7});
    world.destroyEntity(e);
    REQUIRE_FALSE(world.has<Health>(e));
    REQUIRE_FALSE(world.has<Speed>(e));
}

TEST_CASE("World liveCount reflects current entity population", "[world]") {
    World world;
    REQUIRE(world.liveCount() == 0);
    const auto a = world.createEntity();
    const auto b = world.createEntity();
    REQUIRE(world.liveCount() == 2);
    world.destroyEntity(a);
    REQUIRE(world.liveCount() == 1);
    (void)b;
}

TEST_CASE("World pool() provides direct pool access", "[world]") {
    World world;
    const auto e = world.createEntity();
    world.add<Health>(e, Health{42});
    auto& p = world.pool<Health>();
    REQUIRE(p.size() == 1);
    REQUIRE(p.get(e)->hp == 42);
}

// ── SystemManager / tick order ─────────────────────────────────────────────────

class OrderSystem : public ISystem {
    int               id_;
    std::vector<int>& log_;
public:
    OrderSystem(int id, std::vector<int>& log) : id_(id), log_(log) {}
    void tick(World&) override { log_.push_back(id_); }
};

TEST_CASE("World systems tick in registration order", "[world][system]") {
    World world;
    std::vector<int> log;
    world.registerSystem<OrderSystem>(1, log);
    world.registerSystem<OrderSystem>(2, log);
    world.registerSystem<OrderSystem>(3, log);
    world.tick();
    REQUIRE(log == std::vector<int>{1, 2, 3});
}

TEST_CASE("World systems run every tick", "[world][system]") {
    World world;
    std::vector<int> log;
    world.registerSystem<OrderSystem>(1, log);
    world.tick();
    world.tick();
    world.tick();
    REQUIRE(log == std::vector<int>{1, 1, 1});
}

// Verify a system can read and mutate world state via the World& reference.
class HealSystem : public ISystem {
public:
    void tick(World& world) override {
        for (uint32_t e : world.pool<Health>().entities())
            world.get<Health>(e)->hp += 5;
    }
};

TEST_CASE("System can mutate component data through World", "[world][system]") {
    World world;
    const auto e = world.createEntity();
    world.add<Health>(e, Health{10});
    world.registerSystem<HealSystem>();
    world.tick();
    REQUIRE(world.get<Health>(e)->hp == 15);
    world.tick();
    REQUIRE(world.get<Health>(e)->hp == 20);
}
