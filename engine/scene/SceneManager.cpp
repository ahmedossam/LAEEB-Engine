#include "SceneManager.h"
#include "engine/core/Log.h"

namespace LAEEB {

    std::shared_ptr<Scene> SceneManager::s_ActiveScene = nullptr;
    std::unordered_map<std::string, std::shared_ptr<Scene>> SceneManager::s_LoadedScenes;

    void SceneManager::Init() {
        LAEEB_LOG_INFO("SceneManager initialized.");
        s_ActiveScene = Scene::Create("Default Scene");
    }

    void SceneManager::Shutdown() {
        LAEEB_LOG_INFO("SceneManager shutdown.");
        s_ActiveScene.reset();
        s_LoadedScenes.clear();
    }

    void SceneManager::SetActiveScene(std::shared_ptr<Scene> scene) {
        s_ActiveScene = scene;
        if (s_ActiveScene) {
            LAEEB_LOG_INFO("Switched active scene to: ", s_ActiveScene->GetName());
        }
    }

    std::shared_ptr<Scene> SceneManager::GetActiveScene() {
        return s_ActiveScene;
    }

    std::shared_ptr<Scene> SceneManager::LoadScene(const std::string& path) {
        LAEEB_LOG_INFO("Loading scene from: ", path);
        auto scene = Scene::Create(path);
        s_LoadedScenes[path] = scene;
        s_ActiveScene = scene;
        return scene;
    }

    void SceneManager::SaveScene(std::shared_ptr<Scene> scene, const std::string& path) {
        if (!scene) return;
        LAEEB_LOG_INFO("Saving scene '", scene->GetName(), "' to: ", path);
    }

} // namespace LAEEB
