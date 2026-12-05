#pragma once

#include <vector>
#include <cstdint>
#include <glm.hpp>

namespace LAEEB {

    struct FluidParameters {
        uint32_t ResolutionX = 64;
        uint32_t ResolutionY = 64;
        uint32_t ResolutionZ = 64;
        float Viscosity = 0.0001f;
        float VorticityStrength = 2.5f;
        float Buoyancy = 1.0f;
        float Dissipation = 0.995f;
        uint32_t PressureIterations = 40;
    };

    class FluidDomain {
    public:
        FluidDomain(uint32_t rx, uint32_t ry, uint32_t rz);

        uint32_t GetIndex(uint32_t x, uint32_t y, uint32_t z) const {
            return x + y * m_Rx + z * m_Rx * m_Ry;
        }

        std::vector<float>& GetDensity() { return m_Density; }
        std::vector<glm::vec3>& GetVelocity() { return m_Velocity; }
        std::vector<float>& GetPressure() { return m_Pressure; }
        std::vector<float>& GetTemperature() { return m_Temperature; }

        uint32_t GetRx() const { return m_Rx; }
        uint32_t GetRy() const { return m_Ry; }
        uint32_t GetRz() const { return m_Rz; }
        size_t GetTotalCells() const { return (size_t)m_Rx * m_Ry * m_Rz; }

    private:
        uint32_t m_Rx, m_Ry, m_Rz;
        std::vector<float> m_Density;
        std::vector<glm::vec3> m_Velocity;
        std::vector<float> m_Pressure;
        std::vector<float> m_Temperature;
    };

} // namespace LAEEB
