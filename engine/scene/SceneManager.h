#pragma once

#include "Scene.h"
#include <memory>
#include <string>
#include <unordered_map>

namespace LAEEB {

    class SceneManager {
    public:
        static void Init();
        static void Shutdown();

        static void SetActiveScene(std::shared_ptr<Scene> scene);
        static std::shared_ptr<Scene> GetActiveScene();

        static std::shared_ptr<Scene> LoadScene(const std::string& path);
        static void SaveScene(std::shared_ptr<Scene> scene, const std::string& path);

    private:
        static std::shared_ptr<Scene> s_ActiveScene;
        static std::unordered_map<std::string, std::shared_ptr<Scene>> s_LoadedScenes;
    };

} // namespace LAEEB
