#pragma once

#include "engine/scene/Scene.h"
#include "engine/ecs/ECS.h"
#include <imgui.h>
#include <functional>
#include <memory>
#include <string>

namespace LAEEB::Editor {

class HierarchyPanel {
public:
    explicit HierarchyPanel(std::shared_ptr<Scene> scene);
    void SetScene(std::shared_ptr<Scene> scene) { m_Scene = scene; m_Selected = NullEntity; }
    void SetOnImportObj(std::function<bool(const std::string& path, std::string& outMeshKey)> cb) { m_OnImportObj = std::move(cb); }
    void Draw();

    EntityID GetSelected() const { return m_Selected; }
    void     SetSelected(EntityID id) { m_Selected = id; }

private:
    std::shared_ptr<Scene> m_Scene;
    EntityID               m_Selected = NullEntity;
    char                   m_ObjPathBuf[256] = "assets/models/model.obj";
    std::string            m_ImportStatus;
    std::function<bool(const std::string&, std::string&)> m_OnImportObj;
};

} // namespace LAEEB::Editor
