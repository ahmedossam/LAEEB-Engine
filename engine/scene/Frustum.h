#ifndef FRUSTUM_H
#define FRUSTUM_H

#include <array>
#include <glm.hpp>

struct Bounds
{
    glm::vec3 minimum{0.0f};
    glm::vec3 maximum{0.0f};
};

class Frustum
{
public:
    explicit Frustum(const glm::mat4& viewProjection);
    bool Intersects(const Bounds& bounds) const;

private:
    std::array<glm::vec4, 6> m_planes{};
};

#endif
