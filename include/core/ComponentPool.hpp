#pragma once
#include <cstdint>
#include <limits>
#include <vector>

// Non-owning base so ComponentRegistry can call remove/has without knowing T.
class IComponentPool {
public:
    virtual ~IComponentPool() = default;
    virtual void remove(uint32_t entity) = 0;
    virtual bool has(uint32_t entity) const = 0;
};

// Dense-packed sparse-set storage for one component type.
// Components of the same type are contiguous in memory; iteration is O(n) over
// only the entities that actually own the component.
template<typename T>
class ComponentPool final : public IComponentPool {
    static constexpr uint32_t INVALID = std::numeric_limits<uint32_t>::max();

    std::vector<T>        dense_;    // packed component data
    std::vector<uint32_t> indices_;  // dense index → entity ID
    std::vector<uint32_t> sparse_;   // entity ID  → dense index (or INVALID)

    void grow(uint32_t entity) {
        if (entity >= sparse_.size())
            sparse_.resize(entity + 1, INVALID);
    }

public:
    void add(uint32_t entity, T component) {
        grow(entity);
        if (sparse_[entity] != INVALID) return; // already present — no-op
        sparse_[entity] = static_cast<uint32_t>(dense_.size());
        dense_.push_back(std::move(component));
        indices_.push_back(entity);
    }

    // Swap-with-last removal keeps the dense array packed.
    void remove(uint32_t entity) override {
        if (entity >= sparse_.size() || sparse_[entity] == INVALID) return;
        const uint32_t idx  = sparse_[entity];
        const uint32_t last = static_cast<uint32_t>(dense_.size()) - 1;
        if (idx != last) {
            dense_[idx]            = std::move(dense_.back());
            indices_[idx]          = indices_.back();
            sparse_[indices_[idx]] = idx;
        }
        dense_.pop_back();
        indices_.pop_back();
        sparse_[entity] = INVALID;
    }

    T* get(uint32_t entity) {
        if (entity >= sparse_.size() || sparse_[entity] == INVALID) return nullptr;
        return &dense_[sparse_[entity]];
    }

    const T* get(uint32_t entity) const {
        if (entity >= sparse_.size() || sparse_[entity] == INVALID) return nullptr;
        return &dense_[sparse_[entity]];
    }

    bool has(uint32_t entity) const override {
        return entity < sparse_.size() && sparse_[entity] != INVALID;
    }

    std::vector<T>&              components()       { return dense_;   }
    const std::vector<T>&        components() const { return dense_;   }
    const std::vector<uint32_t>& entities()   const { return indices_; }
    size_t                       size()        const { return dense_.size(); }
};
