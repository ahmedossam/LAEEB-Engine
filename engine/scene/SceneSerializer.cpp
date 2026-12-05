#include "SceneSerializer.h"
#include "engine/scene/Components.h"
#include "engine/core/Log.h"

#include <nlohmann/json.hpp>
#include <fstream>

using json = nlohmann::json;

namespace LAEEB {

SceneSerializer::SceneSerializer(const std::shared_ptr<Scene>& scene)
    : m_Scene(scene) {}

bool SceneSerializer::Serialize(const std::string& filepath) {
    if (!m_Scene) return false;

    json root;
    root["Scene"] = m_Scene->GetName();
    json entitiesJson = json::array();

    auto& reg = m_Scene->GetRegistry();
    auto* tagPool = reg.GetPool<TagComponent>();

    if (tagPool) {
        for (auto& [id, tagComp] : *tagPool) {
            json entityObj;

            // UUID
            if (reg.Has<IDComponent>(id)) {
                entityObj["ID"] = static_cast<uint64_t>(reg.Get<IDComponent>(id).ID);
            } else {
                entityObj["ID"] = static_cast<uint64_t>(id);
            }

            // Tag
            entityObj["Tag"] = tagComp.Tag;

            // Transform
            if (reg.Has<TransformComponent>(id)) {
                const auto& tc = reg.Get<TransformComponent>(id);
                entityObj["Transform"] = {
                    { "Translation", { tc.Translation.x, tc.Translation.y, tc.Translation.z } },
                    { "Rotation",    { tc.Rotation.x, tc.Rotation.y, tc.Rotation.z } },
                    { "Scale",       { tc.Scale.x, tc.Scale.y, tc.Scale.z } }
                };
            }

            // MeshRenderer
            if (reg.Has<MeshRendererComponent>(id)) {
                const auto& mc = reg.Get<MeshRendererComponent>(id);
                entityObj["MeshRenderer"] = {
                    { "MeshPath",     mc.MeshPath },
                    { "MaterialPath", mc.MaterialPath },
                    { "CastShadows",  mc.CastShadows }
                };
            }

            // Light
            if (reg.Has<LightComponent>(id)) {
                const auto& lc = reg.Get<LightComponent>(id);
                entityObj["Light"] = {
                    { "Type",      static_cast<int>(lc.Type) },
                    { "Color",     { lc.Color.x, lc.Color.y, lc.Color.z } },
                    { "Intensity", lc.Intensity },
                    { "Range",     lc.Range }
                };
            }

            // Camera
            if (reg.Has<CameraComponent>(id)) {
                const auto& cc = reg.Get<CameraComponent>(id);
                entityObj["Camera"] = {
                    { "FOV",         cc.FOV },
                    { "NearClip",    cc.NearClip },
                    { "FarClip",     cc.FarClip },
                    { "AspectRatio", cc.AspectRatio },
                    { "Primary",     cc.Primary }
                };
            }

            entitiesJson.push_back(entityObj);
        }
    }

    root["Entities"] = entitiesJson;

    std::ofstream out(filepath);
    if (!out.is_open()) {
        LAEEB_LOG_ERROR("SceneSerializer: Failed to write to file ", filepath);
        return false;
    }

    out << root.dump(4);
    LAEEB_LOG_INFO("SceneSerializer: Successfully saved scene to ", filepath);
    return true;
}

bool SceneSerializer::Deserialize(const std::string& filepath) {
    if (!m_Scene) return false;

    std::ifstream in(filepath);
    if (!in.is_open()) {
        LAEEB_LOG_ERROR("SceneSerializer: Could not open scene file ", filepath);
        return false;
    }

    json root;
    try {
        in >> root;
    } catch (const std::exception& e) {
        LAEEB_LOG_ERROR("SceneSerializer: JSON parse error: ", e.what());
        return false;
    }

    if (!root.contains("Scene") || !root.contains("Entities")) {
        LAEEB_LOG_ERROR("SceneSerializer: Invalid scene format in ", filepath);
        return false;
    }

    m_Scene->Clear();
    m_Scene->SetName(root["Scene"].get<std::string>());

    for (const auto& entityJson : root["Entities"]) {
        uint64_t uuid = entityJson.value("ID", 0ULL);
        std::string tag = entityJson.value("Tag", "Entity");

        Entity entity = m_Scene->CreateEntityWithUUID(UUID(uuid), tag);

        if (entityJson.contains("Transform")) {
            auto& tc = entity.GetComponent<TransformComponent>();
            const auto& t = entityJson["Transform"];
            if (t.contains("Translation")) {
                tc.Translation = { t["Translation"][0], t["Translation"][1], t["Translation"][2] };
            }
            if (t.contains("Rotation")) {
                tc.Rotation = { t["Rotation"][0], t["Rotation"][1], t["Rotation"][2] };
            }
            if (t.contains("Scale")) {
                tc.Scale = { t["Scale"][0], t["Scale"][1], t["Scale"][2] };
            }
        }

        if (entityJson.contains("MeshRenderer")) {
            const auto& m = entityJson["MeshRenderer"];
            auto& mc = entity.AddComponent<MeshRendererComponent>(m.value("MeshPath", "cube"));
            mc.MaterialPath = m.value("MaterialPath", "");
            mc.CastShadows  = m.value("CastShadows", true);
        }

        if (entityJson.contains("Light")) {
            const auto& l = entityJson["Light"];
            auto& lc = entity.AddComponent<LightComponent>();
            lc.Type = static_cast<LightType>(l.value("Type", 0));
            if (l.contains("Color")) {
                lc.Color = { l["Color"][0], l["Color"][1], l["Color"][2] };
            }
            lc.Intensity = l.value("Intensity", 1.0f);
            lc.Range     = l.value("Range", 10.0f);
        }

        if (entityJson.contains("Camera")) {
            const auto& c = entityJson["Camera"];
            auto& cc = entity.AddComponent<CameraComponent>();
            cc.FOV         = c.value("FOV", 45.0f);
            cc.NearClip    = c.value("NearClip", 0.1f);
            cc.FarClip     = c.value("FarClip", 1000.0f);
            cc.AspectRatio = c.value("AspectRatio", 1.777f);
            cc.Primary     = c.value("Primary", true);
        }
    }

    LAEEB_LOG_INFO("SceneSerializer: Successfully loaded scene from ", filepath);
    return true;
}

} // namespace LAEEB
