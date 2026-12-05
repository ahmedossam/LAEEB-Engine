#version 450

layout(push_constant) uniform PushConstants {
    mat4 viewProj;
    mat4 model;
    vec4 color;
} pc;

layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 inNormal;
layout(location = 2) in vec2 inUV;

layout(location = 0) out vec3 fragNormal;
layout(location = 1) out vec4 fragColor;

void main() {
    gl_Position = pc.viewProj * pc.model * vec4(inPosition, 1.0);
    // Transform normal to world space (no non-uniform scale, so model matrix is fine)
    fragNormal = mat3(pc.model) * inNormal;
    fragColor  = pc.color;
}
