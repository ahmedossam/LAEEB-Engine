#pragma once

#include <cstdint>
#include <filesystem>
#include <future>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

namespace engine::assets {

struct ShaderAsset {
    std::filesystem::path path;
    std::vector<std::uint32_t> spirv;
};

struct TextureAsset {
    std::filesystem::path path;
    std::uint32_t width = 0;
    std::uint32_t height = 0;
    std::uint32_t channels = 0;
    std::vector<std::uint8_t> pixels;
};

class AssetManager {
public:
    explicit AssetManager(std::size_t workerCount = 0);
    ~AssetManager();

    AssetManager(const AssetManager&) = delete;
    AssetManager& operator=(const AssetManager&) = delete;

    std::shared_future<std::shared_ptr<const ShaderAsset>> loadShaderAsync(const std::filesystem::path& path);
    std::shared_future<std::shared_ptr<const TextureAsset>> loadTextureAsync(const std::filesystem::path& path);

    std::shared_ptr<const ShaderAsset> loadShader(const std::filesystem::path& path) const;
    std::shared_ptr<const TextureAsset> loadTexture(const std::filesystem::path& path) const;

    void clear();

private:
    using ShaderFuture = std::shared_future<std::shared_ptr<const ShaderAsset>>;
    using TextureFuture = std::shared_future<std::shared_ptr<const TextureAsset>>;
    std::filesystem::path canonical(const std::filesystem::path& path) const;

    mutable std::mutex mutex_;
    std::unordered_map<std::string, ShaderFuture> shaderCache_;
    std::unordered_map<std::string, TextureFuture> textureCache_;
    std::vector<std::future<void>> jobs_;
};

} // namespace engine::assets
