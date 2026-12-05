#pragma once

#include "../platform/Window.hpp"
#include "../renderer/VulkanRenderer.hpp"
#include "../simulation/ParticleSystem.hpp"
#include "../simulation/PyroSolver.hpp"
#include "../simulation/Simulation.hpp"

namespace engine::core {

class Engine {
public:
    Engine();
    void run();

private:
    platform::Window window_;
    simulation::SimulationClock clock_;
    simulation::ParticleSystem particles_;
    simulation::PyroSolver pyro_;
    renderer::VulkanRenderer renderer_;
};

} // namespace engine::core
