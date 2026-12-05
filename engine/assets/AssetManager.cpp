#include "AssetManager.hpp"

#define STB_IMAGE_IMPLEMENTATION
#include <stb/stb_image.h>

#include <fstream>
#include <stdexcept>
#include <thread>

namespace engine::assets {

AssetManager::AssetManager(std::size_t workerCount) {
    if (workerCount == 0) workerCount = std::max<std::size_t>(1, std::thread::hardware_concurrency() / 2);
    jobs_.reserve(workerCount);
}

AssetManager::~AssetManager() {
    for (auto& job : jobs_) if (job.valid()) job.wait();
}

std::filesystem::path AssetManager::canonical(const std::filesystem::path& path) const {
    std::error_code error;
    const auto absolute = std::filesystem::absolute(path, error);
    return std::filesystem::weakly_canonical(error ? path : absolute, error);
}

std::shared_ptr<const ShaderAsset> AssetManager::loadShader(const std::filesystem::path& input) const {
    const auto path = canonical(input);
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file) throw std::runtime_error("Cannot open shader asset: " + path.string());
    const auto bytes = static_cast<std::size_t>(file.tellg());
    if (bytes == 0 || bytes % sizeof(std::uint32_t) != 0) throw std::runtime_error("Invalid SPIR-V asset: " + path.string());
    auto asset = std::make_shared<ShaderAsset>();
    asset->path = path;
    asset->spirv.resize(bytes / sizeof(std::uint32_t));
    file.seekg(0);
    file.read(reinterpret_cast<char*>(asset->spirv.data()), static_cast<std::streamsize>(bytes));
    return asset;
}

std::shared_ptr<const TextureAsset> AssetManager::loadTexture(const std::filesystem::path& input) const {
    const auto path = canonical(input);
    int width = 0, height = 0, channels = 0;
    stbi_uc* pixels = stbi_load(path.string().c_str(), &width, &height, &channels, STBI_rgb_alpha);
    if (!pixels) throw std::runtime_error("Cannot load texture asset: " + path.string() + " / " + stbi_failure_reason());
    auto asset = std::make_shared<TextureAsset>();
    asset->path = path;
    asset->width = static_cast<std::uint32_t>(width);
    asset->height = static_cast<std::uint32_t>(height);
    asset->channels = 4;
    asset->pixels.assign(pixels, pixels + static_cast<std::size_t>(width) * height * 4);
    stbi_image_free(pixels);
    return asset;
}

std::shared_future<std::shared_ptr<const ShaderAsset>> AssetManager::loadShaderAsync(const std::filesystem::path& input) {
    const auto key = canonical(input).string();
    std::lock_guard lock(mutex_);
    if (const auto it = shaderCache_.find(key); it != shaderCache_.end()) return it->second;
    auto future = std::async(std::launch::async, [this, path = std::filesystem::path(key)] {
        return loadShader(path);
    }).share();
    shaderCache_.emplace(key, future);
    return future;
}

std::shared_future<std::shared_ptr<const TextureAsset>> AssetManager::loadTextureAsync(const std::filesystem::path& input) {
    const auto key = canonical(input).string();
    std::lock_guard lock(mutex_);
    if (const auto it = textureCache_.find(key); it != textureCache_.end()) return it->second;
    auto future = std::async(std::launch::async, [this, path = std::filesystem::path(key)] {
        return loadTexture(path);
    }).share();
    textureCache_.emplace(key, future);
    return future;
}

void AssetManager::clear() {
    std::lock_guard lock(mutex_);
    shaderCache_.clear();
    textureCache_.clear();
}

} // namespace engine::assets
