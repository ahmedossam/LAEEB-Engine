#pragma once

#include <string>
#include <vector>
#include <memory>
#include <glm.hpp>

namespace LAEEB {

enum class StylePreset {
    Realistic = 0,
    Cel,
    Pixel,
    Ink,
    Custom
};

struct StyleProfile {
    std::string Name         = "Realistic";
    StylePreset Preset       = StylePreset::Realistic;

    // Stylization & Shading Ramps
    int         BandingSteps = 1;      // 1 = smooth/realistic, 3-4 = cel/toon, 2 = high-contrast posterized
    float       DensityScale = 1.0f;   // Artistic density multiplier
    float       LightIntensity = 2.0f; // Key light multiplier
    float       Roughness    = 0.5f;   // Surface microfacet roughness

    // Outlines & Edges
    float       OutlineWidth = 0.0f;   // 0.0 = no outlines, >0 = stylized silhouette
    glm::vec4   OutlineColor = glm::vec4(0.05f, 0.05f, 0.08f, 1.0f);

    // Color & Post-Processing
    glm::vec4   Tint         = glm::vec4(1.0f);
    float       DitherStrength = 0.0f; // 0.0 = off, 1.0 = retro ordered dithering
    float       Saturation   = 1.0f;
    float       Contrast     = 1.0f;
    float       Exposure     = 1.0f;

    bool SaveToFile(const std::string& filepath) const;
    bool LoadFromFile(const std::string& filepath);
};

class StyleProfileManager {
public:
    StyleProfileManager();

    const StyleProfile& GetActiveProfile() const { return m_ActiveProfile; }
    StyleProfile& GetActiveProfile() { return m_ActiveProfile; }
    void SetActiveProfile(const StyleProfile& profile);
    void ApplyPreset(StylePreset preset);

    const std::vector<StyleProfile>& GetLibrary() const { return m_Library; }
    void AddCustomProfile(const StyleProfile& profile);

    // Split Comparison Tool
    bool  IsSplitCompareEnabled() const { return m_SplitCompare; }
    void  SetSplitCompareEnabled(bool enabled) { m_SplitCompare = enabled; }
    float GetSplitPosition() const { return m_SplitPosition; }
    void  SetSplitPosition(float pos) { m_SplitPosition = pos; }

private:
    void InitPresets();

    StyleProfile               m_ActiveProfile;
    std::vector<StyleProfile>  m_Library;

    bool  m_SplitCompare  = false;
    float m_SplitPosition = 0.5f; // Center divider
};

} // namespace LAEEB
