#include "Scene.h"
#include "engine/core/Log.h"
#include "engine/learning/graphics/GraphicsInspector.h"

namespace LAEEB {

    std::shared_ptr<Scene> Scene::Create(const std::string& name) {
        return std::make_shared<Scene>(name);
    }

    Scene::Scene(const std::string& name)
        : m_Name(name)
    {
        LAEEB_LOG_INFO("Scene created: ", m_Name);
    }

    Scene::~Scene()
    {
        LAEEB_LOG_INFO("Scene destroyed: ", m_Name);
    }

    Entity Scene::CreateEntity(const std::string& name)
    {
        return CreateEntityWithUUID(UUID(), name);
    }

    Entity Scene::CreateEntityWithUUID(UUID uuid, const std::string& name)
    {
        EntityID id = m_Registry.Create();
        Entity entity(id, this);

        entity.AddComponent<IDComponent>(uuid);
        entity.AddComponent<TagComponent>(name.empty() ? "Entity" : name);
        entity.AddComponent<TransformComponent>();

        return entity;
    }

    void Scene::DestroyEntity(Entity entity)
    {
        m_Registry.Destroy(entity.GetID());
    }

    void Scene::OnUpdate(float deltaTime)
    {
        // Update physics, scripts, animations
        auto rigidBodies = m_Registry.GetPool<RigidBodyComponent>();
        if (rigidBodies) {
            for (auto& [entityID, rb] : *rigidBodies) {
                if (!rb.IsKinematic && m_Registry.Has<TransformComponent>(entityID)) {
                    auto& transform = m_Registry.Get<TransformComponent>(entityID);
                    // Simple gravity
                    rb.Velocity.y -= 9.81f * deltaTime;
                    transform.Translation += rb.Velocity * deltaTime;
                }
            }
        }
    }

    void Scene::OnRender(RHIDeviceRef device, RHICommandListRef cmdList)
    {
        (void)device;
        // Render meshes using camera
        auto cameras = m_Registry.GetPool<CameraComponent>();
        if (!cameras) return;

        glm::mat4 viewProj(1.0f);
        bool cameraFound = false;

        for (auto& [entityID, cam] : *cameras) {
            if (cam.Primary && m_Registry.Has<TransformComponent>(entityID)) {
                const auto& transform = m_Registry.Get<TransformComponent>(entityID);
                glm::mat4 view = glm::inverse(transform.GetTransform());
                viewProj = cam.GetProjection() * view;
                cameraFound = true;
                break;
            }
        }

        if (!cameraFound) return;

        auto meshPool = m_Registry.GetPool<MeshRendererComponent>();
        if (meshPool && cmdList) {
            for (auto& [entityID, mesh] : *meshPool) {
                // Record high-level render context
                RHIEventRecord record;
                record.FrameNumber = GraphicsInspector::GetCurrentFrame();
                record.Type = RHIEventType::DrawIndexed;
                record.Name = mesh.MeshPath;
                record.HighLevelContext = "MeshRenderer::Draw(" + mesh.MeshPath + ")";
                record.RHIOperation = "CommandList::DrawIndexed";
                record.OpenGLEquivalent = "glDrawElements";
                record.VulkanEquivalent = "vkCmdDrawIndexed";
                record.DX12Equivalent = "pCmdList->DrawIndexedInstanced";
                record.PedagogicalInsight = "Scene submitted mesh for rasterization using active camera view-projection matrix.";
                GraphicsInspector::RecordEvent(record);
                
                cmdList->DrawIndexed(3);
            }
        }
    }

} // namespace LAEEB
