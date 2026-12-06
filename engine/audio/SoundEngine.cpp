#include "SoundEngine.h"
#include "engine/core/Log.h"

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <mmsystem.h>
#endif

#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

namespace LAEEB {

    namespace {
        bool s_Muted = false;
        std::vector<uint8_t> s_OrbWav;
        std::vector<uint8_t> s_HitWav;
        std::vector<uint8_t> s_StartWav;
        std::vector<uint8_t> s_OverWav;

        std::vector<uint8_t> SynthesizeWav(float durationSec, float freqStart, float freqEnd, float volume, bool addHarmonic) {
            constexpr uint32_t sampleRate = 22050;
            uint32_t numSamples = static_cast<uint32_t>(durationSec * sampleRate);
            uint32_t dataSize   = numSamples * sizeof(int16_t);
            uint32_t fileSize   = 36 + dataSize;

            std::vector<uint8_t> buf(44 + dataSize);
            auto writeU32 = [&](size_t off, uint32_t v) { std::memcpy(buf.data() + off, &v, 4); };
            auto writeU16 = [&](size_t off, uint16_t v) { std::memcpy(buf.data() + off, &v, 2); };

            std::memcpy(buf.data() + 0,  "RIFF", 4);
            writeU32(4, fileSize);
            std::memcpy(buf.data() + 8,  "WAVE", 4);
            std::memcpy(buf.data() + 12, "fmt ", 4);
            writeU32(16, 16);
            writeU16(20, 1); // PCM
            writeU16(22, 1); // Mono
            writeU32(24, sampleRate);
            writeU32(28, sampleRate * 2);
            writeU16(32, 2);
            writeU16(34, 16);
            std::memcpy(buf.data() + 36, "data", 4);
            writeU32(40, dataSize);

            int16_t* samples = reinterpret_cast<int16_t*>(buf.data() + 44);
            double phase = 0.0;
            constexpr double twoPi = 6.283185307179586;

            for (uint32_t i = 0; i < numSamples; ++i) {
                float t = static_cast<float>(i) / static_cast<float>(numSamples);
                float env = std::sin(t * 3.14159265f) * (1.0f - t * 0.4f);
                float freq = freqStart + (freqEnd - freqStart) * t;
                phase += twoPi * freq / sampleRate;
                float val = static_cast<float>(std::sin(phase));
                if (addHarmonic) {
                    val = val * 0.7f + static_cast<float>(std::sin(phase * 1.5)) * 0.3f;
                }
                float s = val * env * volume;
                if (s >  1.0f) s =  1.0f;
                if (s < -1.0f) s = -1.0f;
                samples[i] = static_cast<int16_t>(s * 32767.0f);
            }
            return buf;
        }

        void PlayMemoryWav(const std::vector<uint8_t>& wav) {
            if (s_Muted || wav.empty()) return;
#ifdef _WIN32
            PlaySoundA(reinterpret_cast<LPCSTR>(wav.data()), nullptr, SND_MEMORY | SND_ASYNC | SND_NODEFAULT);
#endif
        }
    }

    void SoundEngine::Init() {
        s_OrbWav   = SynthesizeWav(0.18f, 660.0f, 1180.0f, 0.35f, true);
        s_HitWav   = SynthesizeWav(0.24f, 180.0f,  55.0f,  0.50f, false);
        s_StartWav = SynthesizeWav(0.28f, 440.0f,  880.0f, 0.32f, true);
        s_OverWav  = SynthesizeWav(0.45f, 340.0f,  120.0f, 0.40f, false);
        LAEEB_LOG_INFO("SoundEngine initialized (procedural Windows audio SFX ready).");
    }

    void SoundEngine::Shutdown() {
#ifdef _WIN32
        PlaySoundA(nullptr, nullptr, 0);
#endif
        s_OrbWav.clear();
        s_HitWav.clear();
        s_StartWav.clear();
        s_OverWav.clear();
    }

    void SoundEngine::PlayOrbPickup() { PlayMemoryWav(s_OrbWav); }
    void SoundEngine::PlayFireHit()   { PlayMemoryWav(s_HitWav); }
    void SoundEngine::PlayGameStart() { PlayMemoryWav(s_StartWav); }
    void SoundEngine::PlayGameOver()  { PlayMemoryWav(s_OverWav); }

    void SoundEngine::SetMuted(bool muted) { s_Muted = muted; }
    bool SoundEngine::IsMuted()            { return s_Muted; }

} // namespace LAEEB
