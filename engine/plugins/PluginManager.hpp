#pragma once
#include "PluginAPI.hpp"
#include <memory>
#include <string>
#include <vector>
namespace engine::plugins {
class PluginManager {
public:
    explicit PluginManager(EnginePluginContext context); ~PluginManager();
    bool load(const std::string& path);
    void update(float dt);
    void unloadAll();
    [[nodiscard]] std::size_t size() const { return plugins_.size(); }
private:
    struct Loaded { void* module{}; IEnginePlugin* instance{}; DestroyPluginFn destroy{}; };
    EnginePluginContext context_{}; std::vector<Loaded> plugins_;
};
}
