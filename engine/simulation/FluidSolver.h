#pragma once

#include "FluidDomain.h"
#include <memory>

namespace LAEEB {

    class FluidSolver {
    public:
        FluidSolver(const FluidParameters& params);
        ~FluidSolver();

        void Step(float dt);
        void AddDensity(uint32_t x, uint32_t y, uint32_t z, float amount);
        void AddVelocity(uint32_t x, uint32_t y, uint32_t z, const glm::vec3& vel);

        FluidDomain& GetDomain() { return *m_Domain; }
        const FluidDomain& GetDomain() const { return *m_Domain; }
        const FluidParameters& GetParameters() const { return m_Params; }
        FluidParameters& GetParametersMutable() { return m_Params; }

    private:
        void Advect(float dt);
        void ApplyVorticityConfinement(float dt);
        void ProjectPressure(float dt);

        FluidParameters m_Params;
        std::unique_ptr<FluidDomain> m_Domain;
        std::vector<glm::vec3> m_TempVelocity;
    };

} // namespace LAEEB
