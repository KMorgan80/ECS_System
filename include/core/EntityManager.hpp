#pragma once
#include <cstdint>
#include <vector>

class EntityManager {
    uint32_t              nextID_   = 0;
    std::vector<uint32_t> freeList_;
    std::vector<bool>     alive_;

public:
    uint32_t create();
    void     destroy(uint32_t entity);
    bool     isAlive(uint32_t entity) const;
    uint32_t liveCount() const;
};
