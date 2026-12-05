#pragma once

#include "engine/scene/Scene.h"
#include <memory>
#include <string>

namespace LAEEB {

class SceneSerializer {
public:
    explicit SceneSerializer(const std::shared_ptr<Scene>& scene);

    bool Serialize(const std::string& filepath);
    bool Deserialize(const std::string& filepath);

private:
    std::shared_ptr<Scene> m_Scene;
};

} // namespace LAEEB
