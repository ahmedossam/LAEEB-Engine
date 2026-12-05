#pragma once

#include "engine/ecs/ECS.h"
#include "engine/scene/Entity.h"
#include "engine/scene/Components.h"
#include "engine/renderer/rhi/RHIDevice.h"
#include <string>
#include <memory>

namespace LAEEB {

    class Scene {
    public:
        Scene(const std::string& name = "Untitled Scene");
        ~Scene();

        Entity CreateEntity(const std::string& name = "Entity");
        Entity CreateEntityWithUUID(UUID uuid, const std::string& name = "Entity");
        void DestroyEntity(Entity entity);
        void Clear() { m_Registry.Clear(); }

        void OnUpdate(float deltaTime);
        void OnRender(RHIDeviceRef device, RHICommandListRef cmdList);

        const std::string& GetName() const { return m_Name; }
        void SetName(const std::string& name) { m_Name = name; }

        Registry& GetRegistry() { return m_Registry; }
        const Registry& GetRegistry() const { return m_Registry; }

        static std::shared_ptr<Scene> Create(const std::string& name = "Untitled Scene");

    private:
        friend class Entity;

        std::string m_Name;
        Registry m_Registry;
    };

    // Entity Template Implementations
    template<typename T, typename... Args>
    T& Entity::AddComponent(Args&&... args) {
        return m_Scene->m_Registry.Emplace<T>(m_EntityHandle, std::forward<Args>(args)...);
    }

    template<typename T>
    T& Entity::GetComponent() {
        return m_Scene->m_Registry.Get<T>(m_EntityHandle);
    }

    template<typename T>
    const T& Entity::GetComponent() const {
        return m_Scene->m_Registry.Get<T>(m_EntityHandle);
    }

    template<typename T>
    bool Entity::HasComponent() const {
        return m_Scene->m_Registry.Has<T>(m_EntityHandle);
    }

    template<typename T>
    void Entity::RemoveComponent() {
        m_Scene->m_Registry.Remove<T>(m_EntityHandle);
    }

} // namespace LAEEB
