#include "core/ComponentRegistry.hpp"

void ComponentRegistry::removeAll(uint32_t entity) {
    for (auto& [id, pool] : pools_) {
        if (pool->has(entity))
            pool->remove(entity);
    }
}
