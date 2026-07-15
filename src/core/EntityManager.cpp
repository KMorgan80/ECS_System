#include "core/EntityManager.hpp"

uint32_t EntityManager::create() {
    if (!freeList_.empty()) {
        const uint32_t id = freeList_.back();
        freeList_.pop_back();
        alive_[id] = true;
        return id;
    }
    alive_.push_back(true);
    return nextID_++;
}

void EntityManager::destroy(uint32_t entity) {
    if (entity < alive_.size() && alive_[entity]) {
        alive_[entity] = false;
        freeList_.push_back(entity);
    }
}

bool EntityManager::isAlive(uint32_t entity) const {
    return entity < alive_.size() && alive_[entity];
}

uint32_t EntityManager::liveCount() const {
    return nextID_ - static_cast<uint32_t>(freeList_.size());
}
