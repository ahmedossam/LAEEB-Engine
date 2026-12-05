#pragma once

#include "Simulation.hpp"
#include "ParticleSystem.hpp"

#include <cstddef>
#include <vector>

namespace engine::simulation {

struct GridResolution {
    std::uint32_t x = 64;
    std::uint32_t y = 64;
    std::uint32_t z = 64;
};

class PyroSolver final : public ISolver {
public:
    explicit PyroSolver(GridResolution resolution);

    void reset() override;
    void step(float dt) override;
    void upload() override;

    void inject(const Vec3& position, float radius, float density,
                float temperature, float fuel, const Vec3& velocity);

    [[nodiscard]] GridResolution resolution() const { return resolution_; }
    [[nodiscard]] const std::vector<float>& density() const { return density_; }
    [[nodiscard]] const std::vector<float>& temperature() const { return temperature_; }
    [[nodiscard]] const std::vector<float>& fuel() const { return fuel_; }

private:
    [[nodiscard]] std::size_t index(std::uint32_t x, std::uint32_t y,
                                    std::uint32_t z) const;
    void advect(float dt);
    void applyBuoyancy(float dt);
    void dissipate(float dt);

    GridResolution resolution_;
    std::vector<Vec3> velocity_;
    std::vector<float> density_;
    std::vector<float> temperature_;
    std::vector<float> fuel_;
    std::vector<float> densityScratch_;
    std::vector<float> temperatureScratch_;
    std::vector<float> fuelScratch_;
};

} // namespace engine::simulation
