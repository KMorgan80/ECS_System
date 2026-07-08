#include "core/EntityManager.hpp"

uint32_t EntityManager::createID() {
    if (!freeIDs.empty()) {
        uint32_t id = freeIDs.back();
        freeIDs.pop_back();
        IDalive[id] = true;
        return id;
    }
    IDalive.push_back(true);
    return nextID++;
}

void EntityManager::destroyID(uint32_t id) {
    if (id < IDalive.size() && IDalive[id]) {
        aliveIDs[id] = false;
        freeIDs.push_back(id);
    }
}

bool EntityManager::isAlive(uint32_t id) const {
    return id < IDalive.size() && IDalive[id];
}

uint32_t EntityManager::getAliveCount() const {
    uint32_t count = 0;
    for (bool alive : IDalive) {
        if (alive) {
            count++;
        }
    }
    return count;
}