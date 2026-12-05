#include "Frustum.h"

Frustum::Frustum(const glm::mat4& matrix)
{
    const glm::mat4 transposed = glm::transpose(matrix);
    m_planes[0] = transposed[3] + transposed[0];
    m_planes[1] = transposed[3] - transposed[0];
    m_planes[2] = transposed[3] + transposed[1];
    m_planes[3] = transposed[3] - transposed[1];
    m_planes[4] = transposed[3] + transposed[2];
    m_planes[5] = transposed[3] - transposed[2];
    for (glm::vec4& plane : m_planes)
        plane /= glm::length(glm::vec3(plane));
}

bool Frustum::Intersects(const Bounds& bounds) const
{
    for (const glm::vec4& plane : m_planes)
    {
        const glm::vec3 positive(plane.x >= 0 ? bounds.maximum.x : bounds.minimum.x,
                                 plane.y >= 0 ? bounds.maximum.y : bounds.minimum.y,
                                 plane.z >= 0 ? bounds.maximum.z : bounds.minimum.z);
        if (glm::dot(glm::vec3(plane), positive) + plane.w < 0.0f) return false;
    }
    return true;
}
