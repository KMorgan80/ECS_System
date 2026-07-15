#pragma once
#include "core/EntityManager.hpp"
#include "core/ComponentRegistry.hpp"
#include "core/SystemManager.hpp"
#include <string>
#include <vector>

// Top-level simulation object. Owns all three managers and exposes a unified
// API so systems never need to reach into individual managers directly.
class World {
public:
    // All events logged during one round, kept around so the console can show
    // a short scrollback instead of only the current round.
    struct RoundEvents {
        int                      round;
        std::vector<std::string> events;
    };

private:
    EntityManager             entities_;
    ComponentRegistry         registry_;
    SystemManager             systems_;
    bool                      running_ = true;
    int                       round_   = 0;
    std::vector<RoundEvents>  eventHistory_;
    std::string               outcome_;

    // How many rounds of events (including the current one) are retained.
    static constexpr size_t kMaxHistoryRounds = 3;

public:
    // ── Entity API ────────────────────────────────────────────────────────────
    uint32_t createEntity()                      { return entities_.create(); }
    void     destroyEntity(uint32_t entity);
    bool     isAlive(uint32_t entity)      const { return entities_.isAlive(entity); }
    uint32_t liveCount()                   const { return entities_.liveCount(); }

    // ── Component API ─────────────────────────────────────────────────────────
    template<typename T>
    void add(uint32_t entity, T component) {
        registry_.add<T>(entity, std::move(component));
    }

    template<typename T>
    void remove(uint32_t entity) { registry_.remove<T>(entity); }

    template<typename T>
    T* get(uint32_t entity) { return registry_.get<T>(entity); }

    template<typename T>
    const T* get(uint32_t entity) const { return registry_.get<T>(entity); }

    template<typename T>
    bool has(uint32_t entity) const { return registry_.has<T>(entity); }

    template<typename T>
    ComponentPool<T>& pool() { return registry_.getPool<T>(); }

    // ── System API ────────────────────────────────────────────────────────────
    template<typename T, typename... Args>
    void registerSystem(Args&&... args) {
        systems_.registerSystem<T>(std::forward<Args>(args)...);
    }

    void tick();

    // ── Simulation control ────────────────────────────────────────────────────
    bool isRunning()  const { return running_; }
    void stop()             { running_ = false; }
    int  round()      const { return round_; }

    // ── Round event log ───────────────────────────────────────────────────────
    // Appends to the current round's event list, starting a new one on first
    // use each tick. Older rounds beyond kMaxHistoryRounds are dropped in tick().
    void logEvent(std::string msg) {
        if (eventHistory_.empty() || eventHistory_.back().round != round_)
            eventHistory_.push_back(RoundEvents{round_, {}});
        eventHistory_.back().events.push_back(std::move(msg));
    }
    const std::vector<RoundEvents>& eventHistory() const { return eventHistory_; }

    // ── Game outcome ──────────────────────────────────────────────────────────
    void               setOutcome(std::string s)       { outcome_ = std::move(s); }
    const std::string& outcome()                 const { return outcome_; }

    // Direct manager access for advanced system use (e.g. iterating all alive entities).
    EntityManager&     entityManager()     { return entities_; }
    ComponentRegistry& componentRegistry() { return registry_; }
};
