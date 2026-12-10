// LAEEB Engine — Fullscreen Atmospheric Sky Gradient + Sun Disc (HLSL SM 5.0)
cbuffer SkyParams : register(b0) {
    float4x4 InvViewProj;
    float4   CameraPos;
    float4   SunDirAndInt;
};

struct PSInput {
    float4 Position : SV_POSITION;
    float2 NDC      : TEXCOORD0;
};

PSInput VSMain(uint vid : SV_VertexID) {
    PSInput o;
    float2 pos[3] = { float2(-1.0f, -1.0f), float2(-1.0f, 3.0f), float2(3.0f, -1.0f) };
    o.NDC      = pos[vid];
    o.Position = float4(pos[vid], 0.9999f, 1.0f);
    return o;
}

float4 PSMain(PSInput input) : SV_TARGET {
    float4 farW = mul(InvViewProj, float4(input.NDC, 1.0f, 1.0f));
    farW /= max(farW.w, 1e-5f);
    float3 dir = normalize(farW.xyz - CameraPos.xyz);

    float up = saturate(dir.y * 0.5f + 0.5f);
    float3 nadir   = float3(0.05f, 0.06f, 0.09f);
    float3 horizon = float3(0.11f, 0.15f, 0.23f);
    float3 zenith  = float3(0.04f, 0.07f, 0.15f);

    float3 sky = (dir.y >= 0.0f)
        ? lerp(horizon, zenith, pow(saturate(dir.y), 0.55f))
        : lerp(horizon, nadir,  pow(saturate(-dir.y), 0.65f));

    // Warm sun halo & disc
    float3 sunDir = normalize(-SunDirAndInt.xyz);
    float  sdot   = max(dot(dir, sunDir), 0.0f);
    float3 halo   = float3(1.0f, 0.72f, 0.42f) * pow(sdot, 18.0f) * 0.35f;
    float3 disc   = float3(1.0f, 0.95f, 0.85f) * smoothstep(0.9985f, 0.9996f, sdot) * 1.4f;

    return float4(saturate(sky + halo + disc), 1.0f);
}
