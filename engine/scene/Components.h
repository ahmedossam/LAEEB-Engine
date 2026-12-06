#pragma once

#include "engine/core/UUID.h"
#include <string>
#include <glm.hpp>
#include <gtc/matrix_transform.hpp>
#include <gtc/quaternion.hpp>

namespace LAEEB {

    struct IDComponent {
        UUID ID;

        IDComponent() = default;
        IDComponent(const UUID& id) : ID(id) {}
    };

    struct TagComponent {
        std::string Tag;

        TagComponent() = default;
        TagComponent(const std::string& tag) : Tag(tag) {}
    };

    struct TransformComponent {
        glm::vec3 Translation{ 0.0f, 0.0f, 0.0f };
        glm::vec3 Rotation{ 0.0f, 0.0f, 0.0f }; // Degrees
        glm::vec3 Scale{ 1.0f, 1.0f, 1.0f };

        TransformComponent() = default;
        TransformComponent(const glm::vec3& translation)
            : Translation(translation) {}

        glm::mat4 GetTransform() const {
            glm::mat4 rotation = glm::mat4_cast(glm::quat(glm::radians(Rotation)));
            return glm::translate(glm::mat4(1.0f), Translation)
                * rotation
                * glm::scale(glm::mat4(1.0f), Scale);
        }
    };

    struct CameraComponent {
        float FOV = 45.0f;
        float NearClip = 0.1f;
        float FarClip = 1000.0f;
        float AspectRatio = 1.777f;
        bool Primary = true;

        CameraComponent() = default;

        glm::mat4 GetProjection() const {
            return glm::perspective(glm::radians(FOV), AspectRatio, NearClip, FarClip);
        }
    };

    struct MeshRendererComponent {
        std::string MeshPath;
        std::string MaterialPath;
        bool CastShadows = true;

        MeshRendererComponent() = default;
        MeshRendererComponent(const std::string& meshPath)
            : MeshPath(meshPath) {}
    };

    struct MaterialComponent {
        glm::vec4 AlbedoColor      { 0.85f, 0.55f, 0.25f, 1.0f };
        float     Metallic         = 0.05f;
        float     Roughness        = 0.45f;
        float     EmissiveStrength = 0.0f;

        MaterialComponent() = default;
        explicit MaterialComponent(const glm::vec4& color, float roughness = 0.45f, float metallic = 0.05f)
            : AlbedoColor(color), Metallic(metallic), Roughness(roughness) {}
    };

    enum class LightType {
        Directional = 0,
        Point,
        Spot
    };

    struct LightComponent {
        LightType Type = LightType::Directional;
        glm::vec3 Color{ 1.0f, 1.0f, 1.0f };
        float Intensity = 1.0f;
        float Range = 10.0f;

        LightComponent() = default;
    };

    struct RigidBodyComponent {
        float Mass = 1.0f;
        bool IsKinematic = false;
        glm::vec3 Velocity{ 0.0f };

        RigidBodyComponent() = default;
    };

    struct ScriptComponent {
        std::string ScriptName;
        bool Enabled = true;

        ScriptComponent() = default;
        ScriptComponent(const std::string& name) : ScriptName(name) {}
    };

} // namespace LAEEB
