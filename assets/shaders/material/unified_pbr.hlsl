struct CameraData { float4x4 viewProjection; float4x4 model; };
struct MaterialData { float4 baseColorFactor; float4 emissiveFactor; float metallicFactor; float roughnessFactor; float alphaCutoff; uint flags; };
[[vk::binding(0,0)]] ConstantBuffer<CameraData> Camera : register(b0, space0);
[[vk::binding(0,1)]] ConstantBuffer<MaterialData> Material : register(b0, space1);
[[vk::binding(0,2)]] Texture2D BaseColor : register(t0, space2);
[[vk::binding(1,2)]] SamplerState LinearSampler : register(s0, space2);
struct VSInput { float3 position:POSITION; float3 normal:NORMAL; float2 uv:TEXCOORD0; };
struct VSOutput { float4 position:SV_Position; float3 normal:NORMAL; float2 uv:TEXCOORD0; };
VSOutput VSMain(VSInput i){VSOutput o;float4 wp=mul(Camera.model,float4(i.position,1));o.position=mul(Camera.viewProjection,wp);o.normal=i.normal;o.uv=i.uv;return o;}
float4 PSMain(VSOutput i):SV_Target{float4 c=Material.baseColorFactor;if((Material.flags&1)!=0)c*=BaseColor.Sample(LinearSampler,i.uv);if((Material.flags&32)!=0&&c.a<Material.alphaCutoff)discard;return c;}
