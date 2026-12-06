// LAEEB Engine — Default DirectX 11 Scene Shader (HLSL SM 5.0)
// Live-editable in the Shader Workbench (Press Compile & Apply / F5)
//
// Reflected Workbench Controls:
// [UIGroup("Lighting & Material")]
// [UIRange(0.1, 4.0)]
// float densityScale = 1.0;
// [UIRange(0.2, 5.0)]
// float lightIntensity = 2.0;
// [UIRange(0.05, 1.0)]
// float roughness = 0.5;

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

Texture2D<float>          ShadowMap     : register(t0);
SamplerComparisonState    ShadowSampler : register(s0);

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
    float bias = max(0.0015f * (1.0f - ndl), 0.0005f);
    float texel = 1.0f / 2048.0f;
    float sum = 0.0f;
    [unroll]
    for (int y = -1; y <= 1; ++y) {
        [unroll]
        for (int x = -1; x <= 1; ++x) {
            sum += ShadowMap.SampleCmpLevelZero(ShadowSampler, uv + float2(x, y) * texel, proj.z - bias);
        }
    }
    return lerp(0.32f, 1.0f, sum / 9.0f);
}

float4 PSMain(PSInput input) : SV_TARGET {
    float3 N = normalize(input.Normal);
    float3 L = normalize(-LightDirAndIntensity.xyz);
    float3 V = normalize(CameraPosAndRoughness.xyz - input.WorldPos);
    float3 H = normalize(L + V);

    float ndl         = max(dot(N, L), 0.0f);
    float halfLambert = ndl * 0.5f + 0.5f;
    float roughness   = clamp(CameraPosAndRoughness.w, 0.05f, 1.0f);
    float lightScale  = LightDirAndIntensity.w * 0.5f;
    float density     = max(ArtisticParams.x, 0.1f);
    int   styleMode   = (int)(ArtisticParams.y + 0.5f);

    // Specular highlight (Blinn-Phong)
    float specPower = lerp(96.0f, 8.0f, roughness);
    float spec      = pow(max(dot(N, H), 0.0f), specPower) * (1.0f - roughness) * 0.5f;

    // Subtle rim light for strong silhouette readability
    float rim = pow(1.0f - max(dot(N, V), 0.0f), 3.0f) * 0.22f;

    float shadowFactor = ComputeShadowPCF(input.LightPos, ndl);

    // Dynamic Fire / Point Light contribution (illuminates floor, cubes & humanoids!)
    float3 pointContrib = float3(0.0f, 0.0f, 0.0f);
    if (PointLightColorInt.w > 0.01f && PointLightPosRadius.w > 0.1f) {
        float3 toP   = PointLightPosRadius.xyz - input.WorldPos;
        float  dist  = length(toP);
        float3 Lp    = toP / max(dist, 1e-4f);
        float  atten = saturate(1.0f - dist / PointLightPosRadius.w);
        atten       *= atten;
        float  pNdl  = max(dot(N, Lp), 0.0f);
        float3 Hp    = normalize(Lp + V);
        float  pSpec = pow(max(dot(N, Hp), 0.0f), specPower) * (1.0f - roughness) * 0.6f;
        pointContrib = (Color.rgb * pNdl + float3(pSpec, pSpec, pSpec)) * PointLightColorInt.rgb * PointLightColorInt.w * atten;
    }

    float3 baseColor = Color.rgb * density;
    float3 finalColor = baseColor;

    if (styleMode == 1) {
        // Cel / Toon Shading
        float bands = floor(ndl * shadowFactor * 4.0f) / 4.0f;
        float celSpec = step(0.55f, spec) * 0.35f * shadowFactor;
        finalColor = baseColor * (0.28f + bands * 0.72f * lightScale) + celSpec + rim * 0.6f + pointContrib * 0.85f;
    } else if (styleMode == 3) {
        // Ink / Technical Illustration
        float edge = step(0.72f, 1.0f - max(dot(N, V), 0.0f));
        float hatch = step(0.35f, halfLambert * shadowFactor);
        finalColor = lerp(baseColor * (0.2f + 0.8f * hatch) + pointContrib * 0.5f, float3(0.05f, 0.05f, 0.07f), edge);
    } else {
        // Realistic PBR-lite + Hemisphere Ambient + Soft PCF Shadows + Dynamic Fire Light
        float3 skyAmbient    = float3(0.16f, 0.20f, 0.28f);
        float3 groundAmbient = float3(0.08f, 0.07f, 0.06f);
        float3 ambient       = lerp(groundAmbient, skyAmbient, N.y * 0.5f + 0.5f);
        finalColor = baseColor * (ambient + halfLambert * 0.85f * lightScale * shadowFactor)
                   + float3(spec, spec, spec) * lightScale * shadowFactor
                   + pointContrib
                   + baseColor * rim
                   + baseColor * ArtisticParams.w;
    }

    return float4(saturate(finalColor), Color.a);
}
