#version 450

layout(location = 0) in vec3 position;
layout(push_constant) uniform ShadowMatrices {
    mat4 lightViewProjection;
    mat4 model;
} matrices;

void main() {
    gl_Position = matrices.lightViewProjection * matrices.model * vec4(position, 1.0);
}
