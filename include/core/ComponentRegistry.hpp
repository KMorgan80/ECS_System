#pragma once
#include "core/ComponentPool.hpp"
#include <cstddef>
#include <memory>
#include <unordered_map>

namespace detail {

inline size_t nextTypeID() {
    static size_t counter = 0;
    return counter++;
}

// Each distinct T gets a unique, stable integer ID across all translation units.
// The static local is shared under ODR because this is an inline template function.
template<typename T>
size_t typeID() {
    static const size_t id = nextTypeID();
    return id;
}

} // namespace detail

class ComponentRegistry {
    std::unordered_map<size_t, std::unique_ptr<IComponentPool>> pools_;

    template<typename T>
    ComponentPool<T>& pool() {
        const size_t id = detail::typeID<T>();
        auto it = pools_.find(id);
        if (it == pools_.end()) {
            auto [ins, ok] = pools_.emplace(id, std::make_unique<ComponentPool<T>>());
            return *static_cast<ComponentPool<T>*>(ins->second.get());
        }
        return *static_cast<ComponentPool<T>*>(it->second.get());
    }

public:
    template<typename T>
    void add(uint32_t entity, T component) {
        pool<T>().add(entity, std::move(component));
    }

    template<typename T>
    void remove(uint32_t entity) {
        pool<T>().remove(entity);
    }

    template<typename T>
    T* get(uint32_t entity) {
        return pool<T>().get(entity);
    }

    template<typename T>
    const T* get(uint32_t entity) const {
        const size_t id = detail::typeID<T>();
        auto it = pools_.find(id);
        if (it == pools_.end()) return nullptr;
        return static_cast<const ComponentPool<T>*>(it->second.get())->get(entity);
    }

    template<typename T>
    bool has(uint32_t entity) const {
        const size_t id = detail::typeID<T>();
        auto it = pools_.find(id);
        if (it == pools_.end()) return false;
        return it->second->has(entity);
    }

    template<typename T>
    ComponentPool<T>& getPool() { return pool<T>(); }

    // Remove every component belonging to entity across all registered pools.
    void removeAll(uint32_t entity);
};
