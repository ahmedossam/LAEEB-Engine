#pragma once

#include "engine/ecs/ECS.h"
#include <cstdint>

namespace LAEEB {

    class Scene;

    class Entity {
    public:
        Entity() : m_EntityHandle(NullEntity), m_Scene(nullptr) {}
        Entity(EntityID handle, Scene* scene)
            : m_EntityHandle(handle), m_Scene(scene) {}

        template<typename T, typename... Args>
        T& AddComponent(Args&&... args);

        template<typename T>
        T& GetComponent();

        template<typename T>
        const T& GetComponent() const;

        template<typename T>
        bool HasComponent() const;

        template<typename T>
        void RemoveComponent();

        operator bool() const { return m_EntityHandle != NullEntity && m_Scene != nullptr; }
        
        operator uint32_t() const { return (uint32_t)m_EntityHandle; }

        bool operator==(const Entity& other) const {
            return m_EntityHandle == other.m_EntityHandle && m_Scene == other.m_Scene;
        }

        bool operator!=(const Entity& other) const {
            return !(*this == other);
        }

        EntityID GetID() const { return m_EntityHandle; }

    private:
        EntityID m_EntityHandle = NullEntity;
        Scene* m_Scene = nullptr;
    };

} // namespace LAEEB
