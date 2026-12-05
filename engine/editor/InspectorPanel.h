#pragma once

#include "engine/scene/Scene.h"
#include "engine/ecs/ECS.h"
#include <imgui.h>
#include <memory>

namespace LAEEB::Editor {

class InspectorPanel {
public:
    explicit InspectorPanel(std::shared_ptr<Scene> scene);
    void SetScene(std::shared_ptr<Scene> scene) { m_Scene = scene; }
    void Draw(EntityID selected);

private:
    void DrawTransform(EntityID id);
    void DrawLight(EntityID id);
    void DrawCamera(EntityID id);
    void DrawMeshRenderer(EntityID id);
    void DrawPyroVolume(EntityID id);

    std::shared_ptr<Scene> m_Scene;
};

} // namespace LAEEB::Editor
