#pragma once

#include "engine/core/UUID.h"
#include <string>
#include <memory>

namespace LAEEB {

    enum class AssetType {
        None = 0,
        Mesh,
        Texture,
        Material,
        Shader,
        Audio,
        Scene,
        Prefab
    };

    struct AssetMetadata {
        UUID ID;
        AssetType Type = AssetType::None;
        std::string FilePath;
        bool IsLoaded = false;
    };

    class Asset {
    public:
        virtual ~Asset() = default;

        UUID Handle;
        virtual AssetType GetType() const = 0;
    };

    using AssetRef = std::shared_ptr<Asset>;

} // namespace LAEEB
