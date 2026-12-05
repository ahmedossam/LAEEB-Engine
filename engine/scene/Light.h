#ifndef LIGHT_H
#define LIGHT_H

#include <array>
#include <cstddef>
#include <glm.hpp>
#include "glad.h"

struct DirectionalLight
{
    glm::vec3 direction{-0.4f, -1.0f, -0.3f};
    glm::vec3 color{1.0f};
    float intensity = 1.0f;
    float ambient = 0.08f;
    bool castsShadows = true;
};

struct PointLight
{
    glm::vec3 position{0.0f};
    glm::vec3 color{1.0f};
    float intensity = 1.0f;
    float range = 20.0f;
    bool castsShadows = false;
};

struct SpotLight
{
    glm::vec3 position{0.0f};
    glm::vec3 direction{0.0f, -1.0f, 0.0f};
    glm::vec3 color{1.0f};
    float intensity = 1.0f;
    float range = 25.0f;
    float innerAngleDegrees = 18.0f;
    float outerAngleDegrees = 25.0f;
    bool castsShadows = false;
};

class LightCollection
{
public:
    static constexpr std::size_t MaxPointLights = 16;
    static constexpr std::size_t MaxSpotLights = 16;
    static constexpr GLuint BufferBinding = 2;

    LightCollection();
    ~LightCollection();
    LightCollection(const LightCollection&) = delete;
    LightCollection& operator=(const LightCollection&) = delete;

    DirectionalLight& Directional() { return m_directional; }
    const DirectionalLight& Directional() const { return m_directional; }
    PointLight* AddPoint(const PointLight& light = {});
    SpotLight* AddSpot(const SpotLight& light = {});
    void ClearLocalLights();
    std::size_t PointCount() const { return m_pointCount; }
    std::size_t SpotCount() const { return m_spotCount; }
    PointLight& Point(std::size_t index) { return m_points.at(index); }
    SpotLight& Spot(std::size_t index) { return m_spots.at(index); }
    void Upload();

private:
    DirectionalLight m_directional;
    std::array<PointLight, MaxPointLights> m_points{};
    std::array<SpotLight, MaxSpotLights> m_spots{};
    std::size_t m_pointCount = 0;
    std::size_t m_spotCount = 0;
    GLuint m_uniformBuffer = 0;
};

#endif
