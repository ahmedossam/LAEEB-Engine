#pragma once

namespace LAEEB {

    /// Zero-dependency native Windows procedural audio synthesizer (in-memory WAV buffers).
    class SoundEngine {
    public:
        static void Init();
        static void Shutdown();

        static void PlayOrbPickup();
        static void PlayFireHit();
        static void PlayGameStart();
        static void PlayGameOver();

        static void SetMuted(bool muted);
        static bool IsMuted();
    };

} // namespace LAEEB
