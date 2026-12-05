struct CameraData { float4x4 viewProjection; float4x4 model; };
struct MaterialData { float4 baseColorFactor; float4 emissiveFactor; float metallicFactor; float roughnessFactor; float alphaCutoff; uint flags; };
[[vk::binding(0,0)]] ConstantBuffer<CameraData> camera;
[[vk::binding(0,1)]] ConstantBuffer<MaterialData> material;
[[vk::binding(0,2)]] Texture2D baseColorMap;
[[vk::binding(1,2)]] SamplerState linearSampler;
struct VSInput { float3 position:POSITION; float3 normal:NORMAL; float2 uv:TEXCOORD0; };
struct VSOutput { float4 position:SV_Position; float3 normal:NORMAL; float2 uv:TEXCOORD0; };
[shader("vertex")] VSOutput vertexMain(VSInput input){VSOutput o;o.position=mul(camera.viewProjection,mul(camera.model,float4(input.position,1)));o.normal=input.normal;o.uv=input.uv;return o;}
[shader("fragment")] float4 fragmentMain(VSOutput input):SV_Target { float4 albedo=material.baseColorFactor; if((material.flags&1)!=0) albedo*=baseColorMap.Sample(linearSampler,input.uv); return albedo; }
