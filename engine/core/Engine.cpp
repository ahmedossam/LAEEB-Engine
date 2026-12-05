#include "Engine.hpp"

#include <chrono>

namespace engine::core {

Engine::Engine()
    : window_(1280, 720, "Vulkan Engine Sandbox"),
      particles_(100'000),
      pyro_({64, 64, 64}),
      renderer_(window_.nativeHandle()) {
    pyro_.inject({0.5f, 0.1f, 0.5f}, 0.08f, 1.0f, 4.0f, 1.0f, {0.0f, 2.0f, 0.0f});
}

void Engine::run() {
    using clock = std::chrono::steady_clock;
    auto previous = clock::now();

    while (!window_.shouldClose()) {
        const auto now = clock::now();
        const auto frameDt = std::chrono::duration<float>(now - previous).count();
        previous = now;

        window_.pollEvents();
        clock_.advance(frameDt, [this](float dt) {
            particles_.emit({{0.5f, 0.1f, 0.5f}, {0.0f, 3.0f, 0.0f}, 500.0f, 2.0f, 0.1f}, dt);
            particles_.simulate(dt);
            pyro_.step(dt);
        });

        renderer_.beginFrame();
        renderer_.drawParticles();
        renderer_.drawPyroVolume();
        renderer_.endFrame();
    }
}

} // namespace engine::core
