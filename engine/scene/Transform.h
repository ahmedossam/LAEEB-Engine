#ifndef TRANSFORM_H
#define TRANSFORM_H

#include <glm.hpp>
#include <gtc/matrix_transform.hpp>
#include <gtc/quaternion.hpp>

// Reusable scene transform. Euler angles are exposed for editor-friendly input,
// while quaternions are used internally to avoid axis-order surprises.
class Transform
{
public:
    const glm::vec3& Position() const { return m_position; }
    const glm::vec3& RotationDegrees() const { return m_rotationDegrees; }
    const glm::vec3& Scale() const { return m_scale; }

    void SetPosition(const glm::vec3& value) { m_position = value; m_dirty = true; }
    void SetRotationDegrees(const glm::vec3& value) { m_rotationDegrees = value; m_dirty = true; }
    void SetScale(const glm::vec3& value)
    {
        m_scale = glm::max(value, glm::vec3(0.0001f));
        m_dirty = true;
    }

    const glm::mat4& Matrix() const
    {
        if (m_dirty)
        {
            const glm::quat rotation = glm::quat(glm::radians(m_rotationDegrees));
            m_matrix = glm::translate(glm::mat4(1.0f), m_position)
                     * glm::mat4_cast(rotation)
                     * glm::scale(glm::mat4(1.0f), m_scale);
            m_dirty = false;
        }
        return m_matrix;
    }

private:
    glm::vec3 m_position{0.0f};
    glm::vec3 m_rotationDegrees{0.0f};
    glm::vec3 m_scale{1.0f};
    mutable glm::mat4 m_matrix{1.0f};
    mutable bool m_dirty = true;
};

#endif
