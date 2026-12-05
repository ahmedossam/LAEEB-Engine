#include "PyroSolver.hpp"

#include <algorithm>
#include <cmath>

namespace engine::simulation {

PyroSolver::PyroSolver(GridResolution resolution)
    : resolution_(resolution) {
    const auto count = static_cast<std::size_t>(resolution_.x) * resolution_.y * resolution_.z;
    velocity_.resize(count);
    density_.resize(count, 0.0f);
    temperature_.resize(count, 0.0f);
    fuel_.resize(count, 0.0f);
    densityScratch_.resize(count, 0.0f);
    temperatureScratch_.resize(count, 0.0f);
    fuelScratch_.resize(count, 0.0f);
}

std::size_t PyroSolver::index(std::uint32_t x, std::uint32_t y, std::uint32_t z) const {
    return (static_cast<std::size_t>(z) * resolution_.y + y) * resolution_.x + x;
}

void PyroSolver::reset() {
    std::fill(velocity_.begin(), velocity_.end(), Vec3{});
    std::fill(density_.begin(), density_.end(), 0.0f);
    std::fill(temperature_.begin(), temperature_.end(), 0.0f);
    std::fill(fuel_.begin(), fuel_.end(), 0.0f);
}

void PyroSolver::inject(const Vec3& position, float radius, float density,
                        float temperature, float fuel, const Vec3& velocity) {
    const auto toCell = [this](float value, std::uint32_t extent) {
        const auto normalized = std::clamp(value, 0.0f, 0.99999f);
        return static_cast<std::uint32_t>(normalized * static_cast<float>(extent));
    };
    const auto cx = toCell(position.x, resolution_.x);
    const auto cy = toCell(position.y, resolution_.y);
    const auto cz = toCell(position.z, resolution_.z);
    const auto cellRadius = std::max(1, static_cast<int>(radius * resolution_.x));

    for (int z = std::max(0, static_cast<int>(cz) - cellRadius);
         z <= std::min(static_cast<int>(resolution_.z) - 1, static_cast<int>(cz) + cellRadius); ++z) {
        for (int y = std::max(0, static_cast<int>(cy) - cellRadius);
             y <= std::min(static_cast<int>(resolution_.y) - 1, static_cast<int>(cy) + cellRadius); ++y) {
            for (int x = std::max(0, static_cast<int>(cx) - cellRadius);
                 x <= std::min(static_cast<int>(resolution_.x) - 1, static_cast<int>(cx) + cellRadius); ++x) {
                const auto dx = x - static_cast<int>(cx);
                const auto dy = y - static_cast<int>(cy);
                const auto dz = z - static_cast<int>(cz);
                const auto falloff = std::exp(-(dx * dx + dy * dy + dz * dz) /
                                              std::max(1.0f, static_cast<float>(cellRadius * cellRadius)));
                const auto i = index(static_cast<std::uint32_t>(x), static_cast<std::uint32_t>(y), static_cast<std::uint32_t>(z));
                density_[i] = std::max(density_[i], density * falloff);
                temperature_[i] = std::max(temperature_[i], temperature * falloff);
                fuel_[i] = std::max(fuel_[i], fuel * falloff);
                velocity_[i].x += velocity.x * falloff;
                velocity_[i].y += velocity.y * falloff;
                velocity_[i].z += velocity.z * falloff;
            }
        }
    }
}

void PyroSolver::advect(float dt) {
    // Reference placeholder: the production path will use semi-Lagrangian backtracing.
    // Keeping this pass isolated makes it replaceable by a Vulkan compute shader.
    densityScratch_ = density_;
    temperatureScratch_ = temperature_;
    fuelScratch_ = fuel_;
    for (std::uint32_t z = 1; z + 1 < resolution_.z; ++z) {
        for (std::uint32_t y = 1; y + 1 < resolution_.y; ++y) {
            for (std::uint32_t x = 1; x + 1 < resolution_.x; ++x) {
                const auto i = index(x, y, z);
                const auto& v = velocity_[i];
                const auto backX = static_cast<std::uint32_t>(std::clamp(static_cast<int>(x - v.x * dt), 0, static_cast<int>(resolution_.x) - 1));
                const auto backY = static_cast<std::uint32_t>(std::clamp(static_cast<int>(y - v.y * dt), 0, static_cast<int>(resolution_.y) - 1));
                const auto backZ = static_cast<std::uint32_t>(std::clamp(static_cast<int>(z - v.z * dt), 0, static_cast<int>(resolution_.z) - 1));
                const auto source = index(backX, backY, backZ);
                density_[i] = densityScratch_[source];
                temperature_[i] = temperatureScratch_[source];
                fuel_[i] = fuelScratch_[source];
            }
        }
    }
}

void PyroSolver::applyBuoyancy(float dt) {
    for (std::size_t i = 0; i < velocity_.size(); ++i) {
        velocity_[i].y += (temperature_[i] * 0.8f - density_[i] * 0.05f) * dt;
    }
}

void PyroSolver::dissipate(float dt) {
    const auto factor = std::exp(-0.15f * dt);
    for (std::size_t i = 0; i < density_.size(); ++i) {
        density_[i] *= factor;
        temperature_[i] *= factor;
        fuel_[i] *= factor;
    }
}

void PyroSolver::step(float dt) {
    advect(dt);
    applyBuoyancy(dt);
    dissipate(dt);
}

void PyroSolver::upload() {
    // Vulkan 3D-image upload/compute dispatch will be implemented by the renderer backend.
}

} // namespace engine::simulation
