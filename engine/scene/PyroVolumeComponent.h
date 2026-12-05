#pragma once

#include <glm.hpp>
#include <string>

namespace LAEEB {

enum class PyroVolumeStyle {
    RealisticSmoke = 0,
    StylizedInk,
    ToonCloud,
    Wildfire
};

enum class PyroEmitterMode {
    Campfire = 0,
    Flamethrower,
    Explosion,
    RollingCloud
};

struct PyroVolumeComponent {
    glm::vec3 BoxMin = glm::vec3(-1.8f, 0.0f, -1.8f);
    glm::vec3 BoxMax = glm::vec3( 1.8f, 3.6f,  1.8f);

    float     DensityScale     = 1.6f;
    float     TemperatureScale = 1.2f;
    float     AbsorptionCoeff  = 1.4f;
    float     ScatteringCoeff  = 1.1f;
    float     StepSize         = 0.03f;
    int       MaxSteps         = 72;

    // Scene-driven emitter controls (rotating entity Transform rotates EmitDirection!)
    PyroEmitterMode EmitterMode = PyroEmitterMode::Campfire;
    glm::vec3 EmitterLocalPos   = glm::vec3(0.50f, 0.14f, 0.50f);
    glm::vec3 EmitDirection     = glm::vec3(0.0f, 1.0f, 0.0f);
    float     JetSpeed          = 2.8f;
    float     EmitterRadius     = 0.11f;
    float     EmitDensity       = 2.2f;
    float     EmitTemperature   = 2.8f;
    float     EmitFuel          = 1.4f;
    float     Turbulence        = 0.35f;
    glm::vec3 Wind              = glm::vec3(0.0f, 0.0f, 0.0f);
    bool      ContinuousEmit    = true;
    bool      TriggerBurst      = false;

    PyroVolumeStyle Style       = PyroVolumeStyle::RealisticSmoke;
    bool      IsSimulating      = true;

    PyroVolumeComponent() = default;
};

} // namespace LAEEB
