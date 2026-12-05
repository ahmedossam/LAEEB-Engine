#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace engine::simulation {

struct Vec3 {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
};

struct ParticleEmitter {
    Vec3 position{};
    Vec3 initialVelocity{};
    float particlesPerSecond = 100.0f;
    float lifetime = 2.0f;
    float lifetimeVariance = 0.0f;
};

class ParticleSystem {
public:
    explicit ParticleSystem(std::size_t capacity = 100'000);

    void emit(const ParticleEmitter& emitter, float dt);
    void simulate(float dt, Vec3 acceleration = {0.0f, -9.81f, 0.0f});
    void clear();

    [[nodiscard]] std::size_t size() const { return positions_.size(); }
    [[nodiscard]] std::size_t capacity() const { return capacity_; }

    [[nodiscard]] const std::vector<Vec3>& positions() const { return positions_; }
    [[nodiscard]] const std::vector<Vec3>& velocities() const { return velocities_; }
    [[nodiscard]] const std::vector<float>& lifetimes() const { return lifetimes_; }

private:
    std::size_t capacity_;
    float emissionRemainder_ = 0.0f;
    std::vector<Vec3> positions_;
    std::vector<Vec3> velocities_;
    std::vector<float> lifetimes_;
    std::vector<float> maxLifetimes_;
};

} // namespace engine::simulation
