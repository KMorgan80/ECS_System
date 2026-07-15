#pragma once
#include <memory>
#include <vector>

class World; // forward declaration — World.hpp includes this header

class ISystem {
public:
    virtual ~ISystem() = default;
    virtual void tick(World& world) = 0;
};

class SystemManager {
    std::vector<std::unique_ptr<ISystem>> systems_;

public:
    template<typename T, typename... Args>
    void registerSystem(Args&&... args) {
        systems_.push_back(std::make_unique<T>(std::forward<Args>(args)...));
    }

    void   tick(World& world);
    size_t count() const { return systems_.size(); }
};
