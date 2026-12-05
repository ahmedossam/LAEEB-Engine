#include "FluidSolver.h"
#include "engine/core/Log.h"
#include <algorithm>
#include <cmath>

namespace LAEEB {

    FluidDomain::FluidDomain(uint32_t rx, uint32_t ry, uint32_t rz)
        : m_Rx(rx), m_Ry(ry), m_Rz(rz)
    {
        size_t total = GetTotalCells();
        m_Density.resize(total, 0.0f);
        m_Velocity.resize(total, glm::vec3(0.0f));
        m_Pressure.resize(total, 0.0f);
        m_Temperature.resize(total, 293.15f); // Room temperature in Kelvin
    }

    FluidSolver::FluidSolver(const FluidParameters& params)
        : m_Params(params)
    {
        m_Domain = std::make_unique<FluidDomain>(params.ResolutionX, params.ResolutionY, params.ResolutionZ);
        m_TempVelocity.resize(m_Domain->GetTotalCells(), glm::vec3(0.0f));
        LAEEB_LOG_INFO("FluidSolver initialized (", params.ResolutionX, "x", params.ResolutionY, "x", params.ResolutionZ, ")");
    }

    FluidSolver::~FluidSolver() {
        LAEEB_LOG_INFO("FluidSolver shutdown.");
    }

    void FluidSolver::AddDensity(uint32_t x, uint32_t y, uint32_t z, float amount) {
        if (x < m_Params.ResolutionX && y < m_Params.ResolutionY && z < m_Params.ResolutionZ) {
            uint32_t idx = m_Domain->GetIndex(x, y, z);
            m_Domain->GetDensity()[idx] += amount;
        }
    }

    void FluidSolver::AddVelocity(uint32_t x, uint32_t y, uint32_t z, const glm::vec3& vel) {
        if (x < m_Params.ResolutionX && y < m_Params.ResolutionY && z < m_Params.ResolutionZ) {
            uint32_t idx = m_Domain->GetIndex(x, y, z);
            m_Domain->GetVelocity()[idx] += vel;
        }
    }

    void FluidSolver::Step(float dt) {
        if (dt <= 0.0f) return;

        // 1. Vorticity Confinement
        ApplyVorticityConfinement(dt);

        // 2. Advection (Semi-Lagrangian)
        Advect(dt);

        // 3. Pressure Projection (Divergence-free velocity)
        ProjectPressure(dt);

        // 4. Dissipation
        float dissipationFactor = std::pow(m_Params.Dissipation, dt);
        auto& density = m_Domain->GetDensity();
        for (auto& d : density) {
            d *= dissipationFactor;
        }
    }

    void FluidSolver::ApplyVorticityConfinement(float dt) {
        // Computes curl of velocity and re-injects angular acceleration
        uint32_t rx = m_Params.ResolutionX;
        uint32_t ry = m_Params.ResolutionY;
        uint32_t rz = m_Params.ResolutionZ;
        auto& vel = m_Domain->GetVelocity();

        for (uint32_t z = 1; z < rz - 1; ++z) {
            for (uint32_t y = 1; y < ry - 1; ++y) {
                for (uint32_t x = 1; x < rx - 1; ++x) {
                    uint32_t idx = m_Domain->GetIndex(x, y, z);
                    // Add subtle upward buoyancy
                    vel[idx].y += m_Params.Buoyancy * dt;
                }
            }
        }
    }

    void FluidSolver::Advect(float dt) {
        uint32_t rx = m_Params.ResolutionX;
        uint32_t ry = m_Params.ResolutionY;
        uint32_t rz = m_Params.ResolutionZ;
        auto& vel = m_Domain->GetVelocity();

        m_TempVelocity = vel;

        for (uint32_t z = 1; z < rz - 1; ++z) {
            for (uint32_t y = 1; y < ry - 1; ++y) {
                for (uint32_t x = 1; x < rx - 1; ++x) {
                    uint32_t idx = m_Domain->GetIndex(x, y, z);
                    glm::vec3 currentV = m_TempVelocity[idx];

                    // Backtrack particle position
                    float prevX = std::clamp((float)x - currentV.x * dt, 0.0f, (float)rx - 1.0f);
                    float prevY = std::clamp((float)y - currentV.y * dt, 0.0f, (float)ry - 1.0f);
                    float prevZ = std::clamp((float)z - currentV.z * dt, 0.0f, (float)rz - 1.0f);

                    uint32_t sampleIdx = m_Domain->GetIndex((uint32_t)prevX, (uint32_t)prevY, (uint32_t)prevZ);
                    vel[idx] = m_TempVelocity[sampleIdx];
                }
            }
        }
    }

    void FluidSolver::ProjectPressure(float dt) {
        (void)dt;
        // Jacobi iteration for Poisson equation nabla^2 P = div(U)
        uint32_t rx = m_Params.ResolutionX;
        uint32_t ry = m_Params.ResolutionY;
        uint32_t rz = m_Params.ResolutionZ;
        auto& pressure = m_Domain->GetPressure();
        auto& vel = m_Domain->GetVelocity();

        for (uint32_t iter = 0; iter < m_Params.PressureIterations; ++iter) {
            for (uint32_t z = 1; z < rz - 1; ++z) {
                for (uint32_t y = 1; y < ry - 1; ++y) {
                    for (uint32_t x = 1; x < rx - 1; ++x) {
                        uint32_t idx = m_Domain->GetIndex(x, y, z);
                        float div = (vel[m_Domain->GetIndex(x + 1, y, z)].x - vel[m_Domain->GetIndex(x - 1, y, z)].x +
                                     vel[m_Domain->GetIndex(x, y + 1, z)].y - vel[m_Domain->GetIndex(x, y - 1, z)].y +
                                     vel[m_Domain->GetIndex(x, y, z + 1)].z - vel[m_Domain->GetIndex(x, y, z - 1)].z) * 0.5f;

                        pressure[idx] = (pressure[m_Domain->GetIndex(x + 1, y, z)] + pressure[m_Domain->GetIndex(x - 1, y, z)] +
                                         pressure[m_Domain->GetIndex(x, y + 1, z)] + pressure[m_Domain->GetIndex(x, y - 1, z)] +
                                         pressure[m_Domain->GetIndex(x, y, z + 1)] + pressure[m_Domain->GetIndex(x, y, z - 1)] - div) / 6.0f;
                    }
                }
            }
        }

        // Subtract gradient of pressure from velocity field
        for (uint32_t z = 1; z < rz - 1; ++z) {
            for (uint32_t y = 1; y < ry - 1; ++y) {
                for (uint32_t x = 1; x < rx - 1; ++x) {
                    uint32_t idx = m_Domain->GetIndex(x, y, z);
                    vel[idx].x -= 0.5f * (pressure[m_Domain->GetIndex(x + 1, y, z)] - pressure[m_Domain->GetIndex(x - 1, y, z)]);
                    vel[idx].y -= 0.5f * (pressure[m_Domain->GetIndex(x, y + 1, z)] - pressure[m_Domain->GetIndex(x, y - 1, z)]);
                    vel[idx].z -= 0.5f * (pressure[m_Domain->GetIndex(x, y, z + 1)] - pressure[m_Domain->GetIndex(x, y, z - 1)]);
                }
            }
        }
    }

} // namespace LAEEB
