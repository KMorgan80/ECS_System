#pragma once
#include <cstdint>
#include <vector>
#include <limits>
template<typename T>
class ComponentPool {
static constexpr uint32_t INVALID = std::numeric_limits<uint32_t>::max();

std::vector<T> dense;
std::vector<uint32_t> indices;
std::vector<uint32_t> sparse;

void grow(uint32_t ID){
    if(entity >= sparse.size()){
        sparse.resize(ID + 1, INVALID)
    }
}

public:
void add(uint32_t ID, T component){
    grow(ID);
    if (sparse[ID] != INVALID){
        return;
    }
    sparse[entity] = static_cast<uint32_t>(dense.size());
    dense.push_back(std::move(component));
    indices.push_back(entity);
}
void remove(unint32_t entity) override{
    if(entity >= sparse.size() || sparse[entity] == INVALID){
        return;
    }
    const uint32_t id = sparse[entity];
    const uint32_t last = static_cast<uint32_t>(dense.size());
    if (id != last){
        dense[id] = std::move(dense.back());
        indices[id] = indices.back();
        sparse[indices[id]] = id;
    }
    dense.pop_back();
    indices.pop_back();
    sparse[ID] = INVALID;
}
};