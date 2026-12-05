#version 450
layout(location=0) in vec2 uv;
layout(location=0) out vec4 outColor;
layout(set=0,binding=0) uniform sampler2D sceneColor;
layout(set=0,binding=1) uniform sampler2D sceneDepth;
layout(set=0,binding=2) uniform sampler2D sceneNormal;
layout(set=0,binding=3) uniform sampler3D densityVolume;
layout(push_constant) uniform SSRParams { mat4 inverseProjection; mat4 projection; vec3 cameraPosition; float maxDistance; float stride; float thickness; float pyroDensityScale; } params;
vec3 viewPosition(vec2 p,float depth){ vec4 q=params.inverseProjection*vec4(p*2.0-1.0,depth,1.0); return q.xyz/q.w; }
void main(){ vec3 base=texture(sceneColor,uv).rgb; vec3 n=normalize(texture(sceneNormal,uv).xyz*2.0-1.0); float depth=texture(sceneDepth,uv).r; vec3 p=viewPosition(uv,depth); vec3 v=normalize(-p); vec3 r=reflect(-v,n); vec3 hit=base; float confidence=0.0; for(float d=params.stride;d<params.maxDistance;d+=params.stride){ vec3 q=p+r*d; vec4 clip=params.projection*vec4(q,1.0); vec2 suv=clip.xy/clip.w*0.5+0.5; if(any(lessThan(suv,vec2(0)))||any(greaterThan(suv,vec2(1))))break; float sceneZ=texture(sceneDepth,suv).r; vec3 sampleP=viewPosition(suv,sceneZ); if(abs(sampleP.z-q.z)<params.thickness){ hit=texture(sceneColor,suv).rgb; confidence=1.0-smoothstep(0.0,params.maxDistance,d); break; }} float pyro=texture(densityVolume,vec3(uv,0.5)).r*params.pyroDensityScale; float transmittance=exp(-pyro); outColor=vec4(mix(base,hit,confidence*transmittance),1.0); }
