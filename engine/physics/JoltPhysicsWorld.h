#pragma once

#include "engine/ecs/ECS.h"
#include "engine/scene/Scene.h"
#include <glm.hpp>
#include <memory>

namespace LAEEB {

    /// Multi-core rigid-body physics & collision world powered by jrouwe/JoltPhysics.
    class JoltPhysicsWorld {
    public:
        JoltPhysicsWorld();
        ~JoltPhysicsWorld();

        JoltPhysicsWorld(const JoltPhysicsWorld&) = delete;
        JoltPhysicsWorld& operator=(const JoltPhysicsWorld&) = delete;

        bool IsInitialized() const { return m_Initialized; }

        /// Reset all dynamic bodies and recreate the static floor
        void Reset();

        /// Step Jolt physics simulation and sync live transforms back to ECS RigidBodyComponent entities
        void Step(float dt, Scene& scene);

        /// Fast downward raycast against all Jolt static/dynamic bodies (Milestone 7 terrain height sampling!)
        float RaycastGroundHeight(float x, float z, float startY = 8.0f) const;

        /// Apply an external world impulse to an ECS entity's Jolt rigid body
        void ApplyImpulse(EntityID entity, const glm::vec3& impulse);

        /// Number of active Jolt rigid bodies currently tracked
        uint32_t GetBodyCount() const;

    private:
        struct Impl;
        std::unique_ptr<Impl> m_Impl;
        bool m_Initialized = false;
    };

} // namespace LAEEB
