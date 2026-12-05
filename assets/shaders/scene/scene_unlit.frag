#version 450

layout(location = 0) in vec3 fragNormal;
layout(location = 1) in vec4 fragColor;

layout(location = 0) out vec4 outColor;

void main() {
    // Simple half-Lambert directional shading from a fixed sun direction
    vec3 lightDir = normalize(vec3(0.5, 1.0, 0.8));
    float diff    = max(dot(normalize(fragNormal), lightDir), 0.0);
    float ambient = 0.25;

    vec3 shaded = fragColor.rgb * (ambient + diff * 0.75);
    outColor = vec4(shaded, fragColor.a);
}
