#include "core/World.hpp"

void World::destroyEntity(uint32_t entity) {
    registry_.removeAll(entity);
    entities_.destroy(entity);
}

void World::tick() {
    ++round_;
    // Trim to kMaxHistoryRounds - 1 so this round's (about to be created)
    // entry brings the total back up to kMaxHistoryRounds.
    while (eventHistory_.size() >= kMaxHistoryRounds)
        eventHistory_.erase(eventHistory_.begin());
    systems_.tick(*this);
}
