#version 450

layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 outColor;

layout(set = 0, binding = 0) uniform sampler3D densityTexture;
layout(set = 0, binding = 1) uniform sampler3D temperatureTexture;
layout(set = 0, binding = 2) uniform sampler3D occupancyTexture;

layout(push_constant) uniform VolumeParams {
    mat4 inverseViewProjection;
    vec3 cameraPosition;
    float stepSize;
    vec3 boxMin;
    float densityScale;
    vec3 boxMax;
    float temperatureScale;
} params;

bool intersectBox(vec3 origin, vec3 direction, out float nearDistance, out float farDistance) {
    vec3 inverseDirection = 1.0 / direction;
    vec3 t0 = (params.boxMin - origin) * inverseDirection;
    vec3 t1 = (params.boxMax - origin) * inverseDirection;
    vec3 lower = min(t0, t1);
    vec3 upper = max(t0, t1);
    nearDistance = max(max(lower.x, lower.y), lower.z);
    farDistance = min(min(upper.x, upper.y), upper.z);
    return farDistance > max(nearDistance, 0.0);
}

vec3 fireColor(float temperature) {
    float t = clamp(temperature * params.temperatureScale, 0.0, 1.0);
    vec3 cold = vec3(0.02, 0.03, 0.08);
    vec3 hot = vec3(1.0, 0.16, 0.01);
    vec3 whiteHot = vec3(1.0, 0.95, 0.55);
    return t < 0.7 ? mix(cold, hot, t / 0.7) : mix(hot, whiteHot, (t - 0.7) / 0.3);
}

void main() {
    vec2 ndc = uv * 2.0 - 1.0;
    vec4 farPoint = params.inverseViewProjection * vec4(ndc, 1.0, 1.0);
    farPoint /= farPoint.w;
    vec3 rayDirection = normalize(farPoint.xyz - params.cameraPosition);

    float nearDistance;
    float farDistance;
    if (!intersectBox(params.cameraPosition, rayDirection, nearDistance, farDistance)) {
        discard;
    }

        float distanceAlongRay = max(nearDistance, 0.0);
    vec3 accumulatedColor = vec3(0.0);
    float transmittance = 1.0;
    float previousDensity = 0.0;
    const int maxSteps = 256;
    for (int step = 0; step < maxSteps && distanceAlongRay < farDistance; ++step) {
        vec3 position = params.cameraPosition + rayDirection * distanceAlongRay;
        vec3 textureCoordinate = (position - params.boxMin) / (params.boxMax - params.boxMin);
        vec3 occupancyCoordinate = textureCoordinate;
        float majorant = textureLod(occupancyTexture, occupancyCoordinate, 0.0).r;
        if (majorant <= 0.0001) {
            // Occupancy is a conservative brick majorant. Advance by a brick-sized distance.
            distanceAlongRay += max(params.stepSize * 8.0, params.stepSize * 0.25);
            previousDensity = 0.0;
            continue;
        }
        float density = texture(densityTexture, textureCoordinate).r * params.densityScale;
        float temperature = texture(temperatureTexture, textureCoordinate).r;
        float densityGradient = abs(density - previousDensity);
        float activity = clamp(max(density, temperature * params.temperatureScale) + densityGradient * 2.0, 0.0, 1.0);
        // Conservative empty-space skipping: retain a minimum step to avoid losing thin smoke.
        bool emptySpace = density < 0.002 && densityGradient < 0.001 && temperature < 0.01;
        float alpha = 1.0 - exp(-density * params.stepSize);
        vec3 color = mix(vec3(0.12, 0.13, 0.16), fireColor(temperature), clamp(temperature * params.temperatureScale, 0.0, 1.0));
        accumulatedColor += transmittance * color * alpha;
        transmittance *= 1.0 - alpha;
        // Early termination removes the expensive tail of nearly opaque rays.
        if (transmittance < 0.015) break;
        previousDensity = density;
        // Empty or slowly varying regions use large steps; active regions use fine steps.
        float adaptiveStep = mix(params.stepSize * 3.0, params.stepSize * 0.55, activity);
        if (emptySpace) adaptiveStep = min(params.stepSize * 8.0, (farDistance - distanceAlongRay) * 0.5);
        distanceAlongRay += max(adaptiveStep, params.stepSize * 0.25);
    }


    outColor = vec4(accumulatedColor, 1.0 - transmittance);
}
