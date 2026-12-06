#pragma once

#include "engine/scene/Scene.h"
#include "engine/ecs/ECS.h"
#include <imgui.h>
#include <memory>

namespace LAEEB::Editor {

class HierarchyPanel {
public:
    explicit HierarchyPanel(std::shared_ptr<Scene> scene);
    void SetScene(std::shared_ptr<Scene> scene) { m_Scene = scene; m_Selected = NullEntity; }
    void Draw();

    EntityID GetSelected() const { return m_Selected; }
    void     SetSelected(EntityID id) { m_Selected = id; }

private:
    std::shared_ptr<Scene> m_Scene;
    EntityID               m_Selected = NullEntity;
};

} // namespace LAEEB::Editor
