#version 450
layout(location=0) in vec3 worldNormal;
layout(location=1) in vec2 uv;
layout(location=2) in vec3 worldPosition;
layout(location=0) out vec4 outColor;
layout(set=1,binding=0) uniform sampler2D baseColorMap;
layout(set=1,binding=1) uniform sampler2D normalMap;
layout(set=1,binding=2) uniform sampler2D metalRoughMap;
layout(set=1,binding=3) uniform sampler2D occlusionMap;
layout(set=1,binding=4) uniform sampler2D emissiveMap;
layout(push_constant) uniform Material { vec4 baseColorFactor; vec4 emissiveFactor; float metallicFactor; float roughnessFactor; float alphaCutoff; uint flags; } material;
const uint HAS_BASE=1u,HAS_NORMAL=2u,HAS_METALROUGH=4u,HAS_AO=8u,HAS_EMISSIVE=16u,ALPHA_MASK=32u;
void main(){vec4 albedo=material.baseColorFactor;if((material.flags&HAS_BASE)!=0u)albedo*=texture(baseColorMap,uv);if((material.flags&ALPHA_MASK)!=0u&&albedo.a<material.alphaCutoff)discard;float metallic=material.metallicFactor;float roughness=material.roughnessFactor;if((material.flags&HAS_METALROUGH)!=0u){vec4 mr=texture(metalRoughMap,uv);metallic*=mr.b;roughness*=mr.g;}float ao=(material.flags&HAS_AO)!=0u?texture(occlusionMap,uv).r:1.0;vec3 N=normalize(worldNormal);vec3 L=normalize(vec3(0.4,0.8,0.3));vec3 V=normalize(-worldPosition);float ndl=max(dot(N,L),0.0);vec3 diffuse=albedo.rgb*(1.0-metallic)*ndl;vec3 specular=mix(vec3(0.04),albedo.rgb,metallic)*pow(max(dot(reflect(-L,N),V),0.0),max(2.0,1.0/(roughness*roughness+0.001)));vec3 emission=(material.flags&HAS_EMISSIVE)!=0u?texture(emissiveMap,uv).rgb*material.emissiveFactor.rgb:material.emissiveFactor.rgb;outColor=vec4((diffuse+specular)*ao+emission,albedo.a);}
