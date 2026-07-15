#pragma once
#include "core/SystemManager.hpp"

// Redraws the terminal after all combat and death processing is complete.
// Clears the screen, prints a two-column battlefield (Heroes | Enemies),
// then prints the event log for the last few rounds.
class RenderSystem : public ISystem {
public:
    void tick(World& world) override;
};
