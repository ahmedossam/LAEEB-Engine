#include "Light.h"
#include <algorithm>
#include <cmath>

namespace
{
struct alignas(16) GpuDirectional
{
    glm::vec4 directionIntensity;
    glm::vec4 colorAmbient;
};
struct alignas(16) GpuPoint
{
    glm::vec4 positionRange;
    glm::vec4 colorIntensity;
};
struct alignas(16) GpuSpot
{
    glm::vec4 positionRange;
    glm::vec4 directionInnerCos;
    glm::vec4 colorIntensity;
    glm::vec4 outerCosPadding;
};
struct alignas(16) GpuLightBlock
{
    glm::ivec4 counts;
    GpuDirectional directional;
    std::array<GpuPoint, LightCollection::MaxPointLights> points;
    std::array<GpuSpot, LightCollection::MaxSpotLights> spots;
};
}

LightCollection::LightCollection()
{
    glGenBuffers(1, &m_uniformBuffer);
    glBindBuffer(GL_UNIFORM_BUFFER, m_uniformBuffer);
    glBufferData(GL_UNIFORM_BUFFER, sizeof(GpuLightBlock), nullptr, GL_DYNAMIC_DRAW);
    glBindBufferBase(GL_UNIFORM_BUFFER, BufferBinding, m_uniformBuffer);
    glBindBuffer(GL_UNIFORM_BUFFER, 0);
}

LightCollection::~LightCollection()
{
    if (m_uniformBuffer) glDeleteBuffers(1, &m_uniformBuffer);
}

PointLight* LightCollection::AddPoint(const PointLight& light)
{
    if (m_pointCount == MaxPointLights) return nullptr;
    m_points[m_pointCount] = light;
    return &m_points[m_pointCount++];
}

SpotLight* LightCollection::AddSpot(const SpotLight& light)
{
    if (m_spotCount == MaxSpotLights) return nullptr;
    m_spots[m_spotCount] = light;
    return &m_spots[m_spotCount++];
}

void LightCollection::ClearLocalLights() { m_pointCount = m_spotCount = 0; }

void LightCollection::Upload()
{
    GpuLightBlock gpu{};
    gpu.counts = glm::ivec4(static_cast<int>(m_pointCount), static_cast<int>(m_spotCount), 0, 0);
    gpu.directional.directionIntensity = glm::vec4(glm::normalize(m_directional.direction), m_directional.intensity);
    gpu.directional.colorAmbient = glm::vec4(m_directional.color, m_directional.ambient);

    for (std::size_t i = 0; i < m_pointCount; ++i)
    {
        gpu.points[i].positionRange = glm::vec4(m_points[i].position, std::max(m_points[i].range, 0.001f));
        gpu.points[i].colorIntensity = glm::vec4(m_points[i].color, m_points[i].intensity);
    }
    for (std::size_t i = 0; i < m_spotCount; ++i)
    {
        const SpotLight& light = m_spots[i];
        gpu.spots[i].positionRange = glm::vec4(light.position, std::max(light.range, 0.001f));
        gpu.spots[i].directionInnerCos = glm::vec4(glm::normalize(light.direction),
                                                   std::cos(glm::radians(light.innerAngleDegrees)));
        gpu.spots[i].colorIntensity = glm::vec4(light.color, light.intensity);
        gpu.spots[i].outerCosPadding = glm::vec4(std::cos(glm::radians(light.outerAngleDegrees)), 0, 0, 0);
    }

    glBindBuffer(GL_UNIFORM_BUFFER, m_uniformBuffer);
    glBufferSubData(GL_UNIFORM_BUFFER, 0, sizeof(gpu), &gpu);
    glBindBufferBase(GL_UNIFORM_BUFFER, BufferBinding, m_uniformBuffer);
    glBindBuffer(GL_UNIFORM_BUFFER, 0);
}
