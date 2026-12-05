#include "LearningModule.h"

namespace LAEEB {

LearningModule::LearningModule() {
    InitStandardCurriculum();
}

void LearningModule::RegisterLesson(LessonCard lesson) {
    m_Lessons.push_back(std::move(lesson));
}

void LearningModule::InitStandardCurriculum() {
    m_Lessons.clear();

    // -----------------------------------------------------------------------
    // Lesson 1: Build a Rising Volumetric Cloud
    // -----------------------------------------------------------------------
    {
        LessonCard l;
        l.Title    = "Build a Rising Volumetric Cloud";
        l.Category = "Volumetric Simulation";
        l.Summary  = "Explore how thermal buoyancy and advection propel a smoke plume upward through an Eulerian grid.";

        l.PhysicalIntuition =
            "Hot air is less dense than surrounding ambient air. Under gravity, the cooler, denser "
            "surrounding fluid exerts a net upward buoyant force on hot parcels of air. As the hot gas rises, "
            "it drags smoke density with it (advection), curling into turbulent vortices along the shear boundary.";

        l.MathFormulation =
            "Boussinesq Thermal Buoyancy Approximation:\n"
            "  F_buoyancy = -alpha * density * g + beta * (T - T_ambient) * y_hat\n\n"
            "Fluid Advection (Navier-Stokes Material Derivative):\n"
            "  dq/dt + (u . grad)q = 0\n"
            "where:\n"
            "  u = velocity field vector\n"
            "  q = advected quantity (density, temperature, or momentum)\n"
            "  beta = thermal expansion coefficient\n"
            "  alpha = particulate mass density drag";

        l.CodeImplementation =
            "Source References:\n"
            "- C++ Solver: engine/simulation/PyroSolver.cpp (lines 62-85)\n"
            "    void PyroSolver::applyBuoyancy(float dt) {\n"
            "        velocity_[i].y += (buoyancy * (temperature_[i] - ambient) - density_[i] * gravity) * dt;\n"
            "    }\n"
            "- Raymarching: assets/shaders/pyro/pyro_raymarch.frag\n"
            "    float density = textureLod(densityTexture, uvw, 0.0).r * params.densityScale;";

        l.GpuPerfImpact =
            "VRAM Footprint:\n"
            "- 3D Grid 64^3 R32F Density + Temperature + Velocity = ~6 MB VRAM.\n"
            "- Workgroup size: 8x8x8 compute threads (512 invocations per group).\n"
            "- Raymarching step count (64-128 steps) dominates fillrate; bounding box early exit saves ~60% compute.";

        m_Lessons.push_back(l);
    }

    // -----------------------------------------------------------------------
    // Lesson 2: The Mechanics of Stylization (Cel Shading & Banding)
    // -----------------------------------------------------------------------
    {
        LessonCard l;
        l.Title    = "The Mechanics of Stylization";
        l.Category = "Non-Photorealistic Rendering";
        l.Summary  = "Learn how continuous smooth PBR lighting is quantized into discrete artistic illumination steps.";

        l.PhysicalIntuition =
            "Traditional anime and comic illustration eliminates subtle continuous shading gradients in favor of "
            "sharp tonal boundaries. An artist places one or two crisp shadow cutoffs based on light angle. "
            "We replicate this digitally by quantizing the diffuse cosine term N . L into stepped bands.";

        l.MathFormulation =
            "Half-Lambert Remapping:\n"
            "  h = (dot(N, L) * 0.5 + 0.5)^1.5\n\n"
            "Quantized Step Function:\n"
            "  L_banded = floor(h * steps + threshold) / steps\n\n"
            "Silhouette Edge Detection:\n"
            "  edge = (dot(N, V) < cos(theta_edge)) ? 1.0 : 0.0";

        l.CodeImplementation =
            "Source References:\n"
            "- Slang Shader: assets/shaders/scene/scene_mesh.slang\n"
            "    float NdotL = dot(N, L);\n"
            "    float halfLambert = pow(NdotL * 0.5 + 0.5, 1.5);\n"
            "    float ramp = floor(halfLambert * density * 4.0 + 0.5) / (density * 4.0 + 0.001);\n"
            "    float diffuse = lerp(halfLambert, ramp, 0.45);\n"
            "- Style Profile: engine/renderer/StyleProfile.cpp\n"
            "    profile.BandingSteps = 3; // 3 distinct cel bands";

        l.GpuPerfImpact =
            "ALU Performance:\n"
            "- Negligible cost: 2 ALU operations (floor, mad) added to fragment shader.\n"
            "- Banding adds zero memory overhead (no 1D ramp texture fetch needed).\n"
            "- Highly cache-friendly; preserves full 60+ FPS on all GPU tiers.";

        m_Lessons.push_back(l);
    }

    // -----------------------------------------------------------------------
    // Lesson 3: Pressure Projection & Incompressible Flow
    // -----------------------------------------------------------------------
    {
        LessonCard l;
        l.Title    = "Pressure Projection & Incompressible Flow";
        l.Category = "Fluid Dynamics";
        l.Summary  = "Understand how the Poisson pressure equation enforces conservation of mass in fluids.";

        l.PhysicalIntuition =
            "Liquids and low-speed smoke cannot be compressed into a smaller volume. When fluids collide "
            "or converge into a voxel, pressure builds up and pushes outward in all directions so that the net "
            "inflow equals net outflow everywhere (divergence-free velocity).";

        l.MathFormulation =
            "Incompressibility Condition:\n"
            "  div(u) = nabla . u = 0\n\n"
            "Poisson Pressure Equation:\n"
            "  nabla^2 p = (rho / dt) * (nabla . u*)\n\n"
            "Velocity Projection:\n"
            "  u_new = u* - (dt / rho) * grad(p)\n"
            "where u* is intermediate velocity after advection and external forces.";

        l.CodeImplementation =
            "Source References:\n"
            "- Eulerian Solver: engine/simulation/PyroSolver.cpp\n"
            "- Jacobi Iteration Loop:\n"
            "    float p_new = (p_left + p_right + p_up + p_down + p_front + p_back - div * dx^2) / 6.0f;\n"
            "    vel.x -= 0.5f * (p_right - p_left) / dx;\n"
            "    vel.y -= 0.5f * (p_up - p_down) / dy;\n"
            "    vel.z -= 0.5f * (p_front - p_back) / dz;";

        l.GpuPerfImpact =
            "Iterative Solver Cost:\n"
            "- Requires 20-40 Jacobi iterations per frame.\n"
            "- Each iteration reads neighbor voxels across 6 axes (memory bandwidth intensive).\n"
            "- Ping-pong pressure buffers required to prevent data races.";

        m_Lessons.push_back(l);
    }

    // -----------------------------------------------------------------------
    // Lesson 4: Beer-Lambert Law & Volumetric Raymarching
    // -----------------------------------------------------------------------
    {
        LessonCard l;
        l.Title    = "Beer-Lambert Law & Volumetric Raymarching";
        l.Category = "Volumetric Rendering";
        l.Summary  = "Master how photons attenuate through participating media along a view ray.";

        l.PhysicalIntuition =
            "Light traveling through fog or smoke has a chance of being absorbed by particles or scattered "
            "away from the eye. The thicker the smoke, the less light penetrates. Once transmittance drops to zero, "
            "the medium is completely opaque, and the ray can safely terminate early.";

        l.MathFormulation =
            "Beer-Lambert Attenuation:\n"
            "  T(s) = exp( -integral_0^s sigma_t(t) dt )\n\n"
            "Discrete Raymarch Summation:\n"
            "  delta_tau = sigma_t * density(x_i) * delta_s\n"
            "  T_i = T_{i-1} * exp(-delta_tau)\n"
            "  Color_acc += T_i * Emission(x_i) * delta_s\n"
            "where:\n"
            "  sigma_t = extinction coefficient\n"
            "  T = transmittance (1.0 = clear, 0.0 = dark)";

        l.CodeImplementation =
            "Source References:\n"
            "- Volume Raymarcher: assets/shaders/pyro/pyro_raymarch.frag (lines 40-75)\n"
            "    float sampleDensity = textureLod(densityTexture, uvw, 0.0).r;\n"
            "    float opticalDepth = sampleDensity * params.densityScale * stepSize;\n"
            "    transmittance *= exp(-opticalDepth);\n"
            "    if (transmittance < 0.01) break; // Early ray termination";

        l.GpuPerfImpact =
            "Raymarching Fillrate Bottlenecks:\n"
            "- Raymarching is memory-bound due to trilinear 3D texture filtering.\n"
            "- Early ray termination (transmittance < 0.01) yields ~30% performance boost.\n"
            "- Box-ray intersection eliminates marching empty space around the volume.";

        m_Lessons.push_back(l);
    }
}

} // namespace LAEEB
