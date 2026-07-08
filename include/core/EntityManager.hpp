#pragma once
#include <cstdint>
#include <vector>

class EntityManager{
    uint32_t nextID;
    std::vector<uint32_t> freeIDs;
    std::vector<bool> IDalive;

public:
    uint32_t createID();
    void destroyID(uint32_t id);
    bool isAlive(uint32_t id) const;
    uint32_t getAliveCount() const;
};
