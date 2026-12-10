// LAEEB Engine — DirectX 11 GPU 3D Glowing Ember & Spark Particles (HLSL SM 5.0)
// Renders camera-facing soft radial billboards with additive blending and heat-to-ember color fade.

cbuffer ParticleConstants : register(b0) {
    float4x4 ViewProj;
    float4   CameraRight; // xyz = camera right vector, w = baseSize
    float4   CameraUp;    // xyz = camera up vector,    w = time
};

struct ParticleInstance {
    float3 Position;
    float  LifeFrac; // 0 = freshly spawned (hot yellow-white), 1 = dying ember (deep red)
    float  Size;
    float3 Pad;
};

StructuredBuffer<ParticleInstance> Particles : register(t0);

struct PSInput {
    float4 Position : SV_POSITION;
    float2 UV       : TEXCOORD0;
    float  LifeFrac : TEXCOORD1;
};

PSInput VSMain(uint vid : SV_VertexID, uint iid : SV_InstanceID) {
    ParticleInstance p = Particles[iid];

    // 6-vertex quad per instance
    static const float2 corners[6] = {
        float2(-1.0f, -1.0f), float2(-1.0f,  1.0f), float2( 1.0f,  1.0f),
        float2(-1.0f, -1.0f), float2( 1.0f,  1.0f), float2( 1.0f, -1.0f)
    };
    float2 c = corners[vid % 6];
    float sz = p.Size * CameraRight.w * (1.0f - p.LifeFrac * 0.65f);
    float3 worldPos = p.Position + CameraRight.xyz * (c.x * sz) + CameraUp.xyz * (c.y * sz);

    PSInput o;
    o.Position = mul(ViewProj, float4(worldPos, 1.0f));
    o.UV       = c;
    o.LifeFrac = p.LifeFrac;
    return o;
}

float4 PSMain(PSInput input) : SV_TARGET {
    float d2 = dot(input.UV, input.UV);
    if (d2 > 1.0f) discard;

    float softGlow = exp(-d2 * 4.2f);
    float life     = saturate(input.LifeFrac);

    // Hot white-yellow core -> bright orange -> deep ember red
    float3 hot   = float3(1.00f, 0.96f, 0.72f);
    float3 mid   = float3(1.00f, 0.45f, 0.08f);
    float3 ember = float3(0.75f, 0.10f, 0.02f);
    float3 col   = (life < 0.45f)
        ? lerp(hot, mid, life / 0.45f)
        : lerp(mid, ember, (life - 0.45f) / 0.55f);

    float alpha = softGlow * (1.0f - life) * 0.92f;
    return float4(col * 1.4f, alpha);
}
