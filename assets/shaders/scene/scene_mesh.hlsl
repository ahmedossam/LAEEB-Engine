// LAEEB Engine — Default DirectX 11 Scene Shader (HLSL SM 5.0)
// Cook-Torrance GGX PBR + 2048px Soft PCF Shadows + Dynamic Fire Point Light
// + Atmospheric Horizon Fog + ACES Filmic Tone Mapping
//
// Reflected Workbench Controls:
// [UIGroup("Lighting & Material")]
// [UIRange(0.1, 4.0)]
// float densityScale = 1.0;
// [UIRange(0.2, 5.0)]
// float lightIntensity = 2.0;
// [UIRange(0.05, 1.0)]
// float roughness = 0.45;

cbuffer SceneConstants : register(b0) {
    float4x4 ViewProj;
    float4x4 Model;
    float4x4 LightViewProj;
    float4   Color;
    float4   LightDirAndIntensity;   // xyz = directional light dir, w = lightIntensity
    float4   CameraPosAndRoughness;  // xyz = camera pos, w = roughness
    float4   ArtisticParams;         // x = densityScale, y = styleMode, z = metallic, w = emissive
    float4   PointLightPosRadius;    // xyz = dynamic fire/point light pos, w = radius
    float4   PointLightColorInt;     // xyz = fire light RGB, w = intensity
};

Texture2D<float>       ShadowMap     : register(t0);
SamplerComparisonState ShadowSampler : register(s0);

struct VSInput {
    float3 Position : POSITION;
    float3 Normal   : NORMAL;
    float2 UV       : TEXCOORD0;
};

struct PSInput {
    float4 Position : SV_POSITION;
    float3 WorldPos : TEXCOORD0;
    float3 Normal   : TEXCOORD1;
    float2 UV       : TEXCOORD2;
    float4 LightPos : TEXCOORD3;
};

static const float PI = 3.14159265359f;

PSInput VSMain(VSInput input) {
    PSInput output;
    float4 worldPos = mul(Model, float4(input.Position, 1.0f));
    output.Position = mul(ViewProj, worldPos);
    output.WorldPos = worldPos.xyz;
    output.Normal   = normalize(mul((float3x3)Model, input.Normal));
    output.UV       = input.UV;
    output.LightPos = mul(LightViewProj, worldPos);
    return output;
}

float ComputeShadowPCF(float4 lightSpacePos, float ndl) {
    float3 proj = lightSpacePos.xyz / max(lightSpacePos.w, 1e-5f);
    float2 uv   = proj.xy * float2(0.5f, -0.5f) + 0.5f;
    if (uv.x < 0.0f || uv.x > 1.0f || uv.y < 0.0f || uv.y > 1.0f || proj.z > 1.0f) {
        return 1.0f;
    }
    float bias = max(0.0014f * (1.0f - ndl), 0.0004f);
    float texel = 1.0f / 2048.0f;
    float sum = 0.0f;
    [unroll]
    for (int y = -1; y <= 1; ++y) {
        [unroll]
        for (int x = -1; x <= 1; ++x) {
            sum += ShadowMap.SampleCmpLevelZero(ShadowSampler, uv + float2(x, y) * texel, proj.z - bias);
        }
    }
    return lerp(0.26f, 1.0f, sum / 9.0f);
}

float DistributionGGX(float ndh, float roughness) {
    float a  = roughness * roughness;
    float a2 = a * a;
    float d  = (ndh * ndh) * (a2 - 1.0f) + 1.0f;
    return a2 / max(PI * d * d, 1e-5f);
}

float GeometrySchlickGGX(float ndv, float roughness) {
    float r = roughness + 1.0f;
    float k = (r * r) / 8.0f;
    return ndv / max(ndv * (1.0f - k) + k, 1e-5f);
}

float3 FresnelSchlick(float cosTheta, float3 F0) {
    return F0 + (1.0f - F0) * pow(saturate(1.0f - cosTheta), 5.0f);
}

float3 EvalPBR(float3 N, float3 V, float3 L, float3 albedo, float roughness, float metallic, float3 radiance) {
    float3 H   = normalize(V + L);
    float  ndl = max(dot(N, L), 0.0f);
    float  ndv = max(dot(N, V), 0.001f);
    float  ndh = max(dot(N, H), 0.0f);
    float  vdh = max(dot(V, H), 0.0f);

    float3 F0  = lerp(float3(0.04f, 0.04f, 0.04f), albedo, metallic);
    float  NDF = DistributionGGX(ndh, roughness);
    float  G   = GeometrySchlickGGX(ndv, roughness) * GeometrySchlickGGX(ndl, roughness);
    float3 F   = FresnelSchlick(vdh, F0);

    float3 spec = (NDF * G * F) / max(4.0f * ndv * ndl, 1e-4f);
    float3 kD   = (1.0f - F) * (1.0f - metallic);
    return (kD * albedo / PI + spec) * radiance * ndl;
}

float3 ACESFilm(float3 x) {
    const float a = 2.51f, b = 0.03f, c = 2.43f, d = 0.59f, e = 0.14f;
    return saturate((x * (a * x + b)) / (x * (c * x + d) + e));
}

float4 PSMain(PSInput input) : SV_TARGET {
    float3 N = normalize(input.Normal);
    float3 L = normalize(-LightDirAndIntensity.xyz);
    float3 V = normalize(CameraPosAndRoughness.xyz - input.WorldPos);

    float  ndl       = max(dot(N, L), 0.0f);
    float  roughness = clamp(CameraPosAndRoughness.w, 0.06f, 1.0f);
    float  metallic  = clamp(ArtisticParams.z, 0.0f, 1.0f);
    float  density   = max(ArtisticParams.x, 0.1f);
    int    styleMode = (int)(ArtisticParams.y + 0.5f);

    float3 albedo = Color.rgb * density;
    float  shadow = ComputeShadowPCF(input.LightPos, ndl);

    // Dynamic Fire / Point Light
    float3 pointPBR = float3(0.0f, 0.0f, 0.0f);
    if (PointLightColorInt.w > 0.01f && PointLightPosRadius.w > 0.1f) {
        float3 toP   = PointLightPosRadius.xyz - input.WorldPos;
        float  dist  = length(toP);
        float3 Lp    = toP / max(dist, 1e-4f);
        float  atten = saturate(1.0f - dist / PointLightPosRadius.w);
        atten       *= atten;
        float3 pRad  = PointLightColorInt.rgb * PointLightColorInt.w * atten * 2.2f;
        pointPBR     = EvalPBR(N, V, Lp, albedo, roughness, metallic, pRad);
    }

    float3 finalColor = albedo;
    if (styleMode == 1) {
        // Cel / Anime Toon Shading
        float bands = floor(ndl * shadow * 4.0f) / 4.0f;
        float rim   = step(0.68f, 1.0f - max(dot(N, V), 0.0f)) * 0.35f;
        finalColor  = albedo * (0.25f + bands * 0.85f * LightDirAndIntensity.w * 0.5f) + pointPBR * 0.7f + albedo * rim;
    } else if (styleMode == 3) {
        // Ink / Technical Illustration
        float edge  = step(0.72f, 1.0f - max(dot(N, V), 0.0f));
        float hatch = step(0.32f, (ndl * 0.5f + 0.5f) * shadow);
        finalColor  = lerp(albedo * (0.18f + 0.82f * hatch) + pointPBR * 0.45f, float3(0.04f, 0.04f, 0.06f), edge);
    } else {
        // Realistic Cook-Torrance GGX PBR + Hemisphere Sky/Ground IBL Approximation
        float3 sunRad = float3(1.00f, 0.96f, 0.88f) * LightDirAndIntensity.w * 1.15f;
        float3 dirPBR = EvalPBR(N, V, L, albedo, roughness, metallic, sunRad) * shadow;

        float3 skyAmb    = float3(0.14f, 0.20f, 0.32f);
        float3 groundAmb = float3(0.07f, 0.06f, 0.05f);
        float3 ambient   = lerp(groundAmb, skyAmb, N.y * 0.5f + 0.5f) * albedo * (1.0f - metallic * 0.65f);

        // Subtle sky reflection fresnel for metallic surfaces
        float3 R = reflect(-V, N);
        float3 envReflect = lerp(groundAmb, skyAmb * 1.6f, saturate(R.y * 0.5f + 0.5f));
        float3 F0 = lerp(float3(0.04f, 0.04f, 0.04f), albedo, metallic);
        float3 envSpec = envReflect * FresnelSchlick(max(dot(N, V), 0.0f), F0) * (1.0f - roughness) * 0.55f;

        finalColor = ambient + dirPBR + pointPBR + envSpec + albedo * ArtisticParams.w;
    }

    // Distance atmospheric horizon fog (blends floor edges smoothly into sky)
    float distCam = length(CameraPosAndRoughness.xyz - input.WorldPos);
    float fogAmt  = saturate((distCam - 14.0f) / 38.0f);
    float3 fogCol = float3(0.09f, 0.12f, 0.18f);
    finalColor    = lerp(finalColor, fogCol, fogAmt * fogAmt);

    // ACES Filmic Tone Mapping
    finalColor = ACESFilm(finalColor);
    return float4(finalColor, Color.a);
}
