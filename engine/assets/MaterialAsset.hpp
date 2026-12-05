#pragma once
#include <string>
namespace engine::assets {
struct MaterialAsset {
    std::string name; std::string baseColor; std::string normal; std::string metallic; std::string roughness; std::string occlusion; std::string emissive;
    float metallicFactor{0.0f}; float roughnessFactor{0.5f}; bool alphaMasked{false};
};
class MaterialImporter {
public: static MaterialAsset fromSubstanceManifest(const std::string& manifestPath);
    static bool writeSubstanceManifest(const MaterialAsset& material,const std::string& outputPath);
};
}
