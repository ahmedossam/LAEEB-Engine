#include "StyleProfile.h"
#include "engine/core/Log.h"

#include <nlohmann/json.hpp>
#include <fstream>

using json = nlohmann::json;

namespace LAEEB {

bool StyleProfile::SaveToFile(const std::string& filepath) const {
    json j;
    j["Name"]           = Name;
    j["Preset"]         = static_cast<int>(Preset);
    j["BandingSteps"]   = BandingSteps;
    j["DensityScale"]   = DensityScale;
    j["LightIntensity"] = LightIntensity;
    j["Roughness"]      = Roughness;
    j["OutlineWidth"]   = OutlineWidth;
    j["OutlineColor"]   = { OutlineColor.r, OutlineColor.g, OutlineColor.b, OutlineColor.a };
    j["Tint"]           = { Tint.r, Tint.g, Tint.b, Tint.a };
    j["DitherStrength"] = DitherStrength;
    j["Saturation"]     = Saturation;
    j["Contrast"]       = Contrast;
    j["Exposure"]       = Exposure;

    std::ofstream out(filepath);
    if (!out.is_open()) {
        LAEEB_LOG_WARN("StyleProfile: Failed to save style to ", filepath);
        return false;
    }
    out << j.dump(4);
    LAEEB_LOG_INFO("StyleProfile: Saved style profile to ", filepath);
    return true;
}

bool StyleProfile::LoadFromFile(const std::string& filepath) {
    std::ifstream in(filepath);
    if (!in.is_open()) {
        LAEEB_LOG_WARN("StyleProfile: Could not open ", filepath);
        return false;
    }
    try {
        json j;
        in >> j;
        Name           = j.value("Name", Name);
        Preset         = static_cast<StylePreset>(j.value("Preset", 0));
        BandingSteps   = j.value("BandingSteps", BandingSteps);
        DensityScale   = j.value("DensityScale", DensityScale);
        LightIntensity = j.value("LightIntensity", LightIntensity);
        Roughness      = j.value("Roughness", Roughness);
        OutlineWidth   = j.value("OutlineWidth", OutlineWidth);
        DitherStrength = j.value("DitherStrength", DitherStrength);
        Saturation     = j.value("Saturation", Saturation);
        Contrast       = j.value("Contrast", Contrast);
        Exposure       = j.value("Exposure", Exposure);

        if (j.contains("OutlineColor")) {
            auto c = j["OutlineColor"];
            OutlineColor = { c[0], c[1], c[2], c[3] };
        }
        if (j.contains("Tint")) {
            auto t = j["Tint"];
            Tint = { t[0], t[1], t[2], t[3] };
        }
        LAEEB_LOG_INFO("StyleProfile: Loaded style profile from ", filepath);
        return true;
    } catch (const std::exception& e) {
        LAEEB_LOG_WARN("StyleProfile: Error parsing ", filepath, ": ", e.what());
        return false;
    }
}

StyleProfileManager::StyleProfileManager() {
    InitPresets();
    m_ActiveProfile = m_Library[0]; // Default to Realistic
}

void StyleProfileManager::InitPresets() {
    m_Library.clear();

    // 1. Realistic
    {
        StyleProfile p;
        p.Name         = "Realistic PBR";
        p.Preset       = StylePreset::Realistic;
        p.BandingSteps = 1; // smooth
        p.DensityScale = 1.0f;
        p.LightIntensity = 2.0f;
        p.Roughness    = 0.5f;
        p.OutlineWidth = 0.0f;
        p.DitherStrength = 0.0f;
        p.Saturation   = 1.0f;
        p.Contrast     = 1.0f;
        p.Exposure     = 1.0f;
        p.Tint         = glm::vec4(1.0f);
        m_Library.push_back(p);
    }

    // 2. Cel / Anime
    {
        StyleProfile p;
        p.Name         = "Cel Shading";
        p.Preset       = StylePreset::Cel;
        p.BandingSteps = 3; // 3 distinct lighting bands
        p.DensityScale = 2.5f;
        p.LightIntensity = 2.8f;
        p.Roughness    = 0.2f;
        p.OutlineWidth = 2.5f;
        p.OutlineColor = glm::vec4(0.08f, 0.08f, 0.12f, 1.0f);
        p.DitherStrength = 0.0f;
        p.Saturation   = 1.35f; // Vibrant
        p.Contrast     = 1.25f;
        p.Exposure     = 1.1f;
        p.Tint         = glm::vec4(1.05f, 1.0f, 0.98f, 1.0f);
        m_Library.push_back(p);
    }

    // 3. Pixel Retro
    {
        StyleProfile p;
        p.Name         = "Pixel Retro";
        p.Preset       = StylePreset::Pixel;
        p.BandingSteps = 4;
        p.DensityScale = 1.8f;
        p.LightIntensity = 2.2f;
        p.Roughness    = 0.8f;
        p.OutlineWidth = 1.5f;
        p.OutlineColor = glm::vec4(0.02f, 0.02f, 0.05f, 1.0f);
        p.DitherStrength = 0.65f; // Ordered Bayer dithering
        p.Saturation   = 1.15f;
        p.Contrast     = 1.3f;
        p.Exposure     = 0.95f;
        p.Tint         = glm::vec4(0.95f, 1.02f, 0.92f, 1.0f); // Slight nostalgic CRT tint
        m_Library.push_back(p);
    }

    // 4. Japanese Ink Wash (Sumi-e)
    {
        StyleProfile p;
        p.Name         = "Ink Wash (Sumi-e)";
        p.Preset       = StylePreset::Ink;
        p.BandingSteps = 2; // High contrast 2-band wash
        p.DensityScale = 3.8f;
        p.LightIntensity = 1.8f;
        p.Roughness    = 0.9f;
        p.OutlineWidth = 3.5f;
        p.OutlineColor = glm::vec4(0.04f, 0.04f, 0.06f, 1.0f);
        p.DitherStrength = 0.3f;
        p.Saturation   = 0.15f; // Near monochrome with deep charcoal and parchment
        p.Contrast     = 1.5f;
        p.Exposure     = 1.05f;
        p.Tint         = glm::vec4(0.88f, 0.87f, 0.82f, 1.0f); // Japanese rice paper tone
        m_Library.push_back(p);
    }

    // 5. Custom
    {
        StyleProfile p;
        p.Name         = "Custom Workbench";
        p.Preset       = StylePreset::Custom;
        p.BandingSteps = 3;
        p.DensityScale = 1.5f;
        p.LightIntensity = 2.0f;
        p.Roughness    = 0.4f;
        p.OutlineWidth = 1.0f;
        p.DitherStrength = 0.1f;
        p.Saturation   = 1.0f;
        p.Contrast     = 1.0f;
        p.Exposure     = 1.0f;
        p.Tint         = glm::vec4(1.0f);
        m_Library.push_back(p);
    }
}

void StyleProfileManager::SetActiveProfile(const StyleProfile& profile) {
    m_ActiveProfile = profile;
    LAEEB_LOG_INFO("Active style profile set to: ", m_ActiveProfile.Name);
}

void StyleProfileManager::ApplyPreset(StylePreset preset) {
    for (const auto& p : m_Library) {
        if (p.Preset == preset) {
            SetActiveProfile(p);
            return;
        }
    }
}

void StyleProfileManager::AddCustomProfile(const StyleProfile& profile) {
    m_Library.push_back(profile);
    SetActiveProfile(profile);
}

} // namespace LAEEB
