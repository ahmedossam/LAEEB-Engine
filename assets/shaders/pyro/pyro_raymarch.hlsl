// LAEEB Engine — DirectX 11 Volumetric Pyro Raymarcher (HLSL SM 5.0)
// Stages 1 & 3: Beer-Lambert absorption, self-shadowing light march,
//               blackbody fire emission, Henyey-Greenstein phase scattering,
//               coarse occupancy empty-space skipping, and stylized modes.

cbuffer PyroRaymarchParams : register(b0) {
    float4x4 ViewProj;
    float4x4 Model;
    float4   BoxMin;           // xyz = world box min, w = densityScale
    float4   BoxMax;           // xyz = world box max, w = temperatureScale
    float4   CameraPos;        // xyz = world camera pos, w = absorptionCoeff
    float4   LightDirAndInt;   // xyz = directional light dir, w = lightIntensity
    float4   VolumeParams;     // x = scatteringCoeff, y = hgAnisotropy, z = styleMode, w = time
};

Texture3D<float4> VolumeDTF     : register(t0); // r = density, g = temperature, b = fuel
Texture3D<float>  OccupancyGrid : register(t1); // 16^3 coarse occupancy
SamplerState      LinearClamp   : register(s0);
SamplerState      PointClamp    : register(s1);

struct VSInput {
    float3 Position : POSITION;
    float3 Normal   : NORMAL;
    float2 UV       : TEXCOORD0;
};

struct PSInput {
    float4 Position : SV_POSITION;
    float3 WorldPos : TEXCOORD0;
};

PSInput VSMain(VSInput input) {
    PSInput output;
    // Unit cube [-0.5, 0.5] transformed to world BoxMin..BoxMax
    float3 uvw      = input.Position + 0.5f;
    float3 worldPos = lerp(BoxMin.xyz, BoxMax.xyz, uvw);
    output.WorldPos = worldPos;
    output.Position = mul(ViewProj, float4(worldPos, 1.0f));
    return output;
}

float InterleavedGradientNoise(float2 pos) {
    float3 magic = float3(0.06711056f, 0.00583715f, 52.9829189f);
    return frac(magic.z * frac(dot(pos, magic.xy)));
}

// Henyey-Greenstein phase function for cloud forward scattering / silver lining
float HenyeyGreenstein(float cosTheta, float g) {
    float g2 = g * g;
    float denom = max(1.0f + g2 - 2.0f * g * cosTheta, 1e-4f);
    return (1.0f - g2) / (4.0f * 3.14159265f * pow(denom, 1.5f));
}

// Physically inspired blackbody fire emission curve
float3 BlackbodyFire(float temp) {
    float t = saturate(temp * 0.45f);
    float3 c1 = float3(0.95f, 0.14f, 0.02f); // deep red
    float3 c2 = float3(1.00f, 0.52f, 0.06f); // bright orange
    float3 c3 = float3(1.00f, 0.94f, 0.72f); // white-yellow core
    float3 col = (t < 0.5f)
        ? lerp(c1, c2, t * 2.0f)
        : lerp(c2, c3, (t - 0.5f) * 2.0f);
    return col * pow(max(temp, 0.0f), 1.65f) * 1.8f;
}

float2 IntersectAABB(float3 rayOrigin, float3 rayDir, float3 bMin, float3 bMax) {
    float3 invDir = 1.0f / (abs(rayDir) > 1e-6f ? rayDir : float3(1e-6f, 1e-6f, 1e-6f));
    float3 t0 = (bMin - rayOrigin) * invDir;
    float3 t1 = (bMax - rayOrigin) * invDir;
    float3 tSmall = min(t0, t1);
    float3 tBig   = max(t0, t1);
    float tNear = max(max(tSmall.x, tSmall.y), tSmall.z);
    float tFar  = min(min(tBig.x, tBig.y), tBig.z);
    return float2(max(tNear, 0.0f), tFar);
}

// Short self-shadowing light march toward the directional sun
float MarchLightTransmittance(float3 uvw, float3 lightDir, float absorption, float densityScale) {
    float lightT = 1.0f;
    const int kLightSteps = 6;
    float stepLen = 0.08f;
    float3 p = uvw;

    [unroll]
    for (int i = 0; i < kLightSteps; ++i) {
        p += lightDir * stepLen;
        if (any(p < 0.0f) || any(p > 1.0f)) break;
        float d = VolumeDTF.SampleLevel(LinearClamp, p, 0).r * densityScale;
        lightT *= exp(-d * absorption * stepLen * 2.5f);
        if (lightT < 0.05f) break;
    }
    return lightT;
}

float4 PSMain(PSInput input) : SV_TARGET {
    float3 rayOrigin = CameraPos.xyz;
    float3 rayDir    = normalize(input.WorldPos - rayOrigin);

    float2 hit = IntersectAABB(rayOrigin, rayDir, BoxMin.xyz, BoxMax.xyz);
    if (hit.y <= hit.x) discard;

    float3 boxExtent    = max(BoxMax.xyz - BoxMin.xyz, float3(1e-4f, 1e-4f, 1e-4f));
    float  densityScale = max(BoxMin.w, 0.01f);
    float  tempScale    = max(BoxMax.w, 0.0f);
    float  absorption   = max(CameraPos.w, 0.1f);
    float  scattering   = max(VolumeParams.x, 0.1f);
    float  hgG          = clamp(VolumeParams.y, -0.8f, 0.85f);
    int    styleMode    = (int)(VolumeParams.z + 0.5f);

    float3 lightDir     = normalize(-LightDirAndInt.xyz);
    float  lightInt     = max(LightDirAndInt.w, 0.2f);
    float  cosTheta     = dot(rayDir, lightDir);
    float  phase        = lerp(0.25f, HenyeyGreenstein(cosTheta, hgG) * 3.0f, 0.65f);

    const int kMaxSteps = 72;
    float totalDist     = hit.y - hit.x;
    float baseStep      = totalDist / (float)kMaxSteps;
    float jitter        = InterleavedGradientNoise(input.Position.xy + VolumeParams.w * 13.7f);

    float  t             = hit.x + jitter * baseStep;
    float  transmittance = 1.0f;
    float3 accumLight    = float3(0.0f, 0.0f, 0.0f);

    [loop]
    for (int i = 0; i < kMaxSteps; ++i) {
        if (t >= hit.y || transmittance < 0.015f) break;

        float3 worldPos = rayOrigin + rayDir * t;
        float3 uvw      = (worldPos - BoxMin.xyz) / boxExtent;

        // Stage 3: Coarse occupancy empty-space skipping
        float occupied = OccupancyGrid.SampleLevel(PointClamp, uvw, 0);
        if (occupied < 0.5f) {
            t += baseStep * 2.5f;
            continue;
        }

        // Optional Pixel Retro quantization
        float3 sampleUVW = uvw;
        if (styleMode == 2) {
            sampleUVW = floor(uvw * 24.0f) / 24.0f;
        }

        float4 dtf     = VolumeDTF.SampleLevel(LinearClamp, sampleUVW, 0);
        float  density = dtf.r * densityScale;
        float  temp    = dtf.g * tempScale;

        if (density > 0.005f || temp > 0.05f) {
            float shadow = MarchLightTransmittance(uvw, lightDir, absorption, densityScale);
            float3 smokeAlbedo = float3(0.82f, 0.85f, 0.90f);
            float3 sunColor    = float3(1.00f, 0.95f, 0.86f) * lightInt;
            float3 skyAmbient  = float3(0.18f, 0.24f, 0.34f);

            // Stylized volume lighting modes
            if (styleMode == 1) {
                // Cel / Anime quantized smoke bands
                shadow = floor(shadow * 3.0f + 0.35f) / 3.0f;
                smokeAlbedo = float3(0.95f, 0.96f, 1.00f);
            } else if (styleMode == 3) {
                // Ink Wash high-contrast sumi-e smoke
                shadow = smoothstep(0.15f, 0.75f, shadow);
                smokeAlbedo = float3(0.18f, 0.20f, 0.24f);
                skyAmbient  = float3(0.06f, 0.07f, 0.09f);
            }

            float3 inScatter = smokeAlbedo * (skyAmbient + sunColor * shadow * phase * scattering);
            float3 emission  = (temp > 0.15f) ? BlackbodyFire(temp) : float3(0.0f, 0.0f, 0.0f);

            float stepExtinction = max(density * absorption * baseStep * 2.2f, 0.0f);
            float stepTrans      = exp(-stepExtinction);
            float stepAlpha      = 1.0f - stepTrans;

            accumLight    += transmittance * (inScatter * stepAlpha + emission * baseStep * 1.4f);
            transmittance *= stepTrans;
        }

        t += baseStep;
    }

    float alpha = saturate(1.0f - transmittance);
    if (alpha < 0.004f) discard;

    // Subtle filmic tone mapping on bright fire cores
    float3 finalRGB = accumLight / (1.0f + accumLight * 0.35f);
    return float4(finalRGB, alpha);
}
