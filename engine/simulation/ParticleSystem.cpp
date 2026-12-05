#include "ParticleSystem.hpp"

#include <algorithm>
#include <cmath>

namespace engine::simulation {

ParticleSystem::ParticleSystem(std::size_t capacity)
    : capacity_(capacity) {
    positions_.reserve(capacity_);
    velocities_.reserve(capacity_);
    lifetimes_.reserve(capacity_);
    maxLifetimes_.reserve(capacity_);
}

void ParticleSystem::emit(const ParticleEmitter& emitter, float dt) {
    emissionRemainder_ += emitter.particlesPerSecond * dt;
    const auto count = static_cast<std::size_t>(emissionRemainder_);
    emissionRemainder_ -= static_cast<float>(count);

    const auto available = capacity_ - positions_.size();
    const auto toEmit = std::min(count, available);
    for (std::size_t i = 0; i < toEmit; ++i) {
        positions_.push_back(emitter.position);
        velocities_.push_back(emitter.initialVelocity);
        lifetimes_.push_back(emitter.lifetime);
        maxLifetimes_.push_back(emitter.lifetime);
    }
}

void ParticleSystem::simulate(float dt, Vec3 acceleration) {
    std::size_t i = 0;
    while (i < positions_.size()) {
        auto& position = positions_[i];
        auto& velocity = velocities_[i];
        velocity.x += acceleration.x * dt;
        velocity.y += acceleration.y * dt;
        velocity.z += acceleration.z * dt;
        position.x += velocity.x * dt;
        position.y += velocity.y * dt;
        position.z += velocity.z * dt;
        lifetimes_[i] -= dt;

        if (lifetimes_[i] <= 0.0f) {
            const auto last = positions_.size() - 1;
            positions_[i] = positions_[last];
            velocities_[i] = velocities_[last];
            lifetimes_[i] = lifetimes_[last];
            maxLifetimes_[i] = maxLifetimes_[last];
            positions_.pop_back();
            velocities_.pop_back();
            lifetimes_.pop_back();
            maxLifetimes_.pop_back();
        } else {
            ++i;
        }
    }
}

void ParticleSystem::clear() {
    positions_.clear();
    velocities_.clear();
    lifetimes_.clear();
    maxLifetimes_.clear();
    emissionRemainder_ = 0.0f;
}

} // namespace engine::simulation
