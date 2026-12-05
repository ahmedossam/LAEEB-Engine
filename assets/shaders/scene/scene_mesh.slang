// LAEEB Engine — Scene Mesh Slang Shader
// Real-time artistic workbench shader with live reflection & hot reload

struct PushConstants {
    float4x4 viewProj;
    float4x4 model;
    float4   baseColor;
    float    densityScale;
    float    lightIntensity;
    float    roughness;
    float    padding;
};

[[vk::push_constant]]
ConstantBuffer<PushConstants> push;

// Exposed artistic parameters for reflection & auto-generated UI
[UIGroup("Stylization")]
[UIRange(0.0, 4.0)]
float densityScale = 1.0;

[UIGroup("Lighting")]
[UIRange(0.0, 5.0)]
float lightIntensity = 2.0;

[UIGroup("Surface")]
[UIRange(0.0, 1.0)]
float roughness = 0.5;

struct VSInput {
    float3 position : POSITION;
    float3 normal   : NORMAL;
    float2 uv       : TEXCOORD0;
};

struct VSOutput {
    float4 position : SV_Position;
    float3 normal   : NORMAL;
    float3 worldPos : TEXCOORD0;
    float2 uv       : TEXCOORD1;
};

[shader("vertex")]
VSOutput vertexMain(VSInput input) {
    VSOutput output;
    float4 worldPos = mul(push.model, float4(input.position, 1.0));
    output.position = mul(push.viewProj, worldPos);
    output.worldPos = worldPos.xyz;
    output.normal   = normalize(mul((float3x3)push.model, input.normal));
    output.uv       = input.uv;
    return output;
}

[shader("fragment")]
float4 fragmentMain(VSOutput input) : SV_Target {
    float3 N = normalize(input.normal);
    float3 L = normalize(float3(0.5, 1.0, 0.3)); // Sun light direction
    float3 V = normalize(float3(0.0, 1.5, 5.0) - input.worldPos);
    float3 H = normalize(L + V);

    // Half-Lambert diffuse with artistic stylization
    float NdotL = dot(N, L);
    float halfLambert = pow(NdotL * 0.5 + 0.5, 1.5);

    // Effective intensity modulated by reflected workbench parameters
    float intensity = push.lightIntensity > 0.01 ? push.lightIntensity : lightIntensity;
    float density   = push.densityScale   > 0.01 ? push.densityScale   : densityScale;
    float rough     = push.roughness      > 0.01 ? push.roughness      : roughness;

    // Specular highlight
    float NdotH = max(dot(N, H), 0.0);
    float specPower = lerp(8.0, 64.0, 1.0 - rough);
    float specular = pow(NdotH, specPower) * 0.35;

    // Artistic stylization banding / density ramp
    float ramp = floor(halfLambert * density * 4.0 + 0.5) / (density * 4.0 + 0.001);
    float diffuse = lerp(halfLambert, ramp, 0.45);

    float3 ambient = float3(0.12, 0.14, 0.18);
    float3 lit = (ambient + diffuse * intensity + specular) * push.baseColor.rgb;

    return float4(lit, push.baseColor.a);
}
