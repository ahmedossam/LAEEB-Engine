// LAEEB Engine — GPU 3D Pyro Fluid Simulation (HLSL Compute Shaders, SM 5.0)
// Stages 2 & 3: Injection, Buoyancy/Combustion, Vorticity Confinement,
//               Jacobi Pressure Projection, Trilinear Semi-Lagrangian Advection,
//               and Coarse Occupancy Grid for Empty-Space Skipping.

cbuffer PyroSimParams : register(b0) {
    uint4  GridSize;        // xyz = grid resolution (e.g. 64,64,64), w = unused
    float4 EmitterPosRad;   // xyz = normalized emitter pos [0,1], w = radius
    float4 EmitterProps;    // x = density, y = temperature, z = fuel, w = unused
    float4 EmitterVelocity; // xyz = 3D directional jet velocity, w = swirl turbulence
    float4 WindForce;       // xyz = global wind acceleration, w = unused
    float4 SimParams;       // x = dt, y = buoyancy, z = vorticity, w = dissipation
    float4 ExtraParams;     // x = coolingRate, y = burnRate, z = ambientTemp, w = time
};

SamplerState LinearClamp : register(s0);

// ---------------------------------------------------------------------------
// 1. Source Injection (CSInject)
// ---------------------------------------------------------------------------
RWTexture3D<float4> OutVelInject : register(u0);
RWTexture3D<float4> OutDTFInject : register(u1);

[numthreads(8, 8, 8)]
void CSInject(uint3 id : SV_DispatchThreadID) {
    if (any(id >= GridSize.xyz)) return;

    float3 uvw  = (float3(id) + 0.5f) / float3(GridSize.xyz);
    float3 diff = uvw - EmitterPosRad.xyz;
    float  r    = max(EmitterPosRad.w, 0.01f);
    float  d2   = dot(diff, diff);
    float  r2   = r * r;

    if (d2 > r2 * 2.5f) return;

    // Subtle procedural turbulence so plumes never look artificially symmetric
    float swirl = sin(uvw.x * 27.0f + ExtraParams.w * 4.5f)
                * cos(uvw.z * 23.0f - ExtraParams.w * 3.7f);
    float falloff = exp(-d2 / max(r2 * 0.45f, 1e-5f));

    float4 dtf = OutDTFInject[id];
    dtf.r = max(dtf.r, EmitterProps.x * falloff);
    dtf.g = max(dtf.g, EmitterProps.y * falloff);
    dtf.b = max(dtf.b, EmitterProps.z * falloff);
    OutDTFInject[id] = dtf;

    float4 vel = OutVelInject[id];
    float turb = EmitterVelocity.w;
    vel.xyz += EmitterVelocity.xyz * falloff;
    vel.x   += swirl * turb * falloff;
    vel.z   += cos(uvw.x * 19.0f + ExtraParams.w * 3.1f) * turb * falloff;
    OutVelInject[id] = vel;
}

// ---------------------------------------------------------------------------
// 2. Buoyancy, Combustion & Cooling (CSBuoyancyCombustion)
// ---------------------------------------------------------------------------
RWTexture3D<float4> VelBC : register(u0);
RWTexture3D<float4> DTFBC : register(u1);

[numthreads(8, 8, 8)]
void CSBuoyancyCombustion(uint3 id : SV_DispatchThreadID) {
    if (any(id >= GridSize.xyz)) return;

    float  dt  = SimParams.x;
    float4 dtf = DTFBC[id];
    float4 vel = VelBC[id];

    float density = dtf.r;
    float temp    = dtf.g;
    float fuel    = dtf.b;

    // Combustion: fuel ignites when temperature > 0.25, generating heat & smoke
    if (fuel > 0.01f && temp > 0.25f) {
        float burned = min(fuel, ExtraParams.y * dt * (0.5f + temp));
        fuel    -= burned;
        temp    += burned * 2.4f;
        density += burned * 0.85f;
    }

    // Thermal buoyancy lifts hot gas; global wind pushes the plume in 3D
    float buoyancyForce = (temp - ExtraParams.z) * SimParams.y - density * 0.12f;
    vel.y   += buoyancyForce * dt;
    vel.xyz += WindForce.xyz * dt;

    // Cooling & smoke dissipation
    float cool = exp(-ExtraParams.x * dt);
    float diss = exp(-SimParams.w * dt);
    temp    *= cool;
    density *= diss;
    fuel    *= exp(-0.4f * dt);

    // Soft boundary damping near container walls
    float3 uvw = (float3(id) + 0.5f) / float3(GridSize.xyz);
    if (uvw.x < 0.03f || uvw.x > 0.97f || uvw.z < 0.03f || uvw.z > 0.97f || uvw.y < 0.02f) {
        vel.xyz *= 0.7f;
    }
    if (uvw.y > 0.95f) {
        density *= 0.85f;
        temp    *= 0.85f;
    }

    VelBC[id] = vel;
    DTFBC[id] = float4(max(density, 0.0f), max(temp, 0.0f), max(fuel, 0.0f), 0.0f);
}

// ---------------------------------------------------------------------------
// 3A. Compute Velocity Curl (CSVorticityCurl)
// ---------------------------------------------------------------------------
Texture3D<float4>   InVelCurl : register(t0);
RWTexture3D<float4> OutCurl   : register(u0);

[numthreads(8, 8, 8)]
void CSVorticityCurl(uint3 id : SV_DispatchThreadID) {
    if (any(id >= GridSize.xyz)) return;

    int3 p = int3(id);
    int3 m = int3(GridSize.xyz) - 1;

    float3 vL = InVelCurl[clamp(p - int3(1, 0, 0), 0, m)].xyz;
    float3 vR = InVelCurl[clamp(p + int3(1, 0, 0), 0, m)].xyz;
    float3 vD = InVelCurl[clamp(p - int3(0, 1, 0), 0, m)].xyz;
    float3 vU = InVelCurl[clamp(p + int3(0, 1, 0), 0, m)].xyz;
    float3 vB = InVelCurl[clamp(p - int3(0, 0, 1), 0, m)].xyz;
    float3 vF = InVelCurl[clamp(p + int3(0, 0, 1), 0, m)].xyz;

    float3 curl;
    curl.x = 0.5f * ((vU.z - vD.z) - (vF.y - vB.y));
    curl.y = 0.5f * ((vF.x - vB.x) - (vR.z - vL.z));
    curl.z = 0.5f * ((vR.y - vL.y) - (vU.x - vD.x));

    OutCurl[id] = float4(curl, length(curl));
}

// ---------------------------------------------------------------------------
// 3B. Apply Vorticity Confinement Force (CSVorticityConfinement)
// ---------------------------------------------------------------------------
Texture3D<float4>   InCurl   : register(t0);
RWTexture3D<float4> VelVort  : register(u0);

[numthreads(8, 8, 8)]
void CSVorticityConfinement(uint3 id : SV_DispatchThreadID) {
    if (any(id >= GridSize.xyz)) return;

    int3 p = int3(id);
    int3 m = int3(GridSize.xyz) - 1;

    float magL = InCurl[clamp(p - int3(1, 0, 0), 0, m)].w;
    float magR = InCurl[clamp(p + int3(1, 0, 0), 0, m)].w;
    float magD = InCurl[clamp(p - int3(0, 1, 0), 0, m)].w;
    float magU = InCurl[clamp(p + int3(0, 1, 0), 0, m)].w;
    float magB = InCurl[clamp(p - int3(0, 0, 1), 0, m)].w;
    float magF = InCurl[clamp(p + int3(0, 0, 1), 0, m)].w;

    float3 grad = 0.5f * float3(magR - magL, magU - magD, magF - magB);
    float  len  = length(grad);
    if (len > 1e-5f) {
        float3 N     = grad / len;
        float3 omega = InCurl[id].xyz;
        float3 force = cross(N, omega) * SimParams.z;
        float4 vel   = VelVort[id];
        vel.xyz += force * SimParams.x;
        VelVort[id] = vel;
    }
}

// ---------------------------------------------------------------------------
// 4A. Compute Velocity Divergence (CSDivergence)
// ---------------------------------------------------------------------------
Texture3D<float4>  InVelDiv : register(t0);
RWTexture3D<float> OutDiv   : register(u0);

[numthreads(8, 8, 8)]
void CSDivergence(uint3 id : SV_DispatchThreadID) {
    if (any(id >= GridSize.xyz)) return;

    int3 p = int3(id);
    int3 m = int3(GridSize.xyz) - 1;

    float vL = InVelDiv[clamp(p - int3(1, 0, 0), 0, m)].x;
    float vR = InVelDiv[clamp(p + int3(1, 0, 0), 0, m)].x;
    float vD = InVelDiv[clamp(p - int3(0, 1, 0), 0, m)].y;
    float vU = InVelDiv[clamp(p + int3(0, 1, 0), 0, m)].y;
    float vB = InVelDiv[clamp(p - int3(0, 0, 1), 0, m)].z;
    float vF = InVelDiv[clamp(p + int3(0, 0, 1), 0, m)].z;

    OutDiv[id] = 0.5f * ((vR - vL) + (vU - vD) + (vF - vB));
}

// ---------------------------------------------------------------------------
// 4B. Jacobi Pressure Iteration (CSJacobiPressure)
// ---------------------------------------------------------------------------
Texture3D<float>   InPressure   : register(t0);
Texture3D<float>   InDivergence : register(t1);
RWTexture3D<float> OutPressure  : register(u0);

[numthreads(8, 8, 8)]
void CSJacobiPressure(uint3 id : SV_DispatchThreadID) {
    if (any(id >= GridSize.xyz)) return;

    int3 p = int3(id);
    int3 m = int3(GridSize.xyz) - 1;

    float pL = InPressure[clamp(p - int3(1, 0, 0), 0, m)];
    float pR = InPressure[clamp(p + int3(1, 0, 0), 0, m)];
    float pD = InPressure[clamp(p - int3(0, 1, 0), 0, m)];
    float pU = InPressure[clamp(p + int3(0, 1, 0), 0, m)];
    float pB = InPressure[clamp(p - int3(0, 0, 1), 0, m)];
    float pF = InPressure[clamp(p + int3(0, 0, 1), 0, m)];

    float div = InDivergence[id];
    OutPressure[id] = (pL + pR + pD + pU + pB + pF - div) / 6.0f;
}

// ---------------------------------------------------------------------------
// 4C. Subtract Pressure Gradient (CSProjectVelocity)
// ---------------------------------------------------------------------------
Texture3D<float>    InPressProj : register(t0);
RWTexture3D<float4> VelProj     : register(u0);

[numthreads(8, 8, 8)]
void CSProjectVelocity(uint3 id : SV_DispatchThreadID) {
    if (any(id >= GridSize.xyz)) return;

    int3 p = int3(id);
    int3 m = int3(GridSize.xyz) - 1;

    float pL = InPressProj[clamp(p - int3(1, 0, 0), 0, m)];
    float pR = InPressProj[clamp(p + int3(1, 0, 0), 0, m)];
    float pD = InPressProj[clamp(p - int3(0, 1, 0), 0, m)];
    float pU = InPressProj[clamp(p + int3(0, 1, 0), 0, m)];
    float pB = InPressProj[clamp(p - int3(0, 0, 1), 0, m)];
    float pF = InPressProj[clamp(p + int3(0, 0, 1), 0, m)];

    float3 gradP = 0.5f * float3(pR - pL, pU - pD, pF - pB);
    float4 vel   = VelProj[id];
    vel.xyz -= gradP;
    VelProj[id] = vel;
}

// ---------------------------------------------------------------------------
// 5. Trilinear Semi-Lagrangian Advection (CSAdvect)
// ---------------------------------------------------------------------------
Texture3D<float4>   InVelAdv : register(t0);
Texture3D<float4>   InDTFAdv : register(t1);
RWTexture3D<float4> OutVelAdv : register(u0);
RWTexture3D<float4> OutDTFAdv : register(u1);

[numthreads(8, 8, 8)]
void CSAdvect(uint3 id : SV_DispatchThreadID) {
    if (any(id >= GridSize.xyz)) return;

    float3 invRes = 1.0f / float3(GridSize.xyz);
    float3 uvw    = (float3(id) + 0.5f) * invRes;
    float3 vel    = InVelAdv[id].xyz;

    // Backtrace in normalized UVW space (velocity is in grid-units/sec scaled by 0.25)
    float3 prevUVW = clamp(uvw - vel * SimParams.x * 0.25f, 0.5f * invRes, 1.0f - 0.5f * invRes);

    OutVelAdv[id] = InVelAdv.SampleLevel(LinearClamp, prevUVW, 0) * 0.995f;
    OutDTFAdv[id] = InDTFAdv.SampleLevel(LinearClamp, prevUVW, 0);
}

// ---------------------------------------------------------------------------
// 6. Stage 3: Coarse 16x16x16 Occupancy Grid (CSBuildOccupancy)
// ---------------------------------------------------------------------------
Texture3D<float4>  InDTFOcc  : register(t0);
RWTexture3D<float> OutOcc    : register(u0);

[numthreads(4, 4, 4)]
void CSBuildOccupancy(uint3 id : SV_DispatchThreadID) {
    uint3 occSize = GridSize.xyz / 4;
    if (any(id >= occSize)) return;

    uint3 base = id * 4;
    float maxVal = 0.0f;
    for (uint z = 0; z < 4; ++z) {
        for (uint y = 0; y < 4; ++y) {
            for (uint x = 0; x < 4; ++x) {
                float4 dtf = InDTFOcc[base + uint3(x, y, z)];
                maxVal = max(maxVal, max(dtf.r, dtf.g));
            }
        }
    }
    OutOcc[id] = (maxVal > 0.005f) ? 1.0f : 0.0f;
}
