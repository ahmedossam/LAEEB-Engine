#pragma once

#include "engine/simulation/HumanoidCharacter.h"
#include "engine/simulation/MotionClip.h"
#include "engine/renderer/backend/dx11/DX11SceneRenderer.h"
#include "engine/renderer/backend/dx11/DX11PyroRenderer.h"

#include <glm.hpp>
#include <vector>

namespace LAEEB {

    struct CollectibleOrb {
        glm::vec3 Position{ 0.0f };
        float     Phase = 0.0f;
        bool      Collected = false;
    };

    /// Built-in playable 3D mini-game inside LAEEB Engine:
    /// Control the PD-physics Neural Motion humanoid with WASD + Shift,
    /// collect golden energy orbs, and dodge the live 3D GPU Pyro flamethrower!
    class PyroArenaGame {
    public:
        PyroArenaGame();

        void StartGame(HumanoidCharacter* player);
        void StopGame();
        void Restart(HumanoidCharacter* player);

        bool IsActive()   const { return m_Active; }
        bool IsGameOver() const { return m_GameOver; }

        void SetMultiHumanoidDemo(bool enabled);
        bool IsMultiHumanoidDemo() const { return m_MultiHumanoidDemo; }

        void OnFixedUpdate(float fixedDt, HumanoidCharacter* player, DX11PyroRenderer* gpuPyro);
        void RenderObjects(DX11SceneRenderer* renderer, const glm::mat4& viewProj, float elapsedTime) const;
        void RenderShadows(DX11SceneRenderer* renderer) const;
        void DrawHUD(float viewportX, float viewportY, float viewportW, float viewportH, HumanoidCharacter* player);

        int   GetScore()     const { return m_Score; }
        int   GetHighScore() const { return m_HighScore; }
        float GetHealth()    const { return m_Health; }

    private:
        void SpawnOrbs();

        bool  m_Active            = false;
        bool  m_GameOver          = false;
        bool  m_MultiHumanoidDemo = false;

        int   m_Score             = 0;
        int   m_HighScore         = 0;
        int   m_OrbsCollected     = 0;
        float m_Health            = 100.0f;
        float m_Elapsed           = 0.0f;
        float m_DamageCooldown    = 0.0f;
        float m_AnimTime          = 0.0f;
        float m_FlameAngle        = 0.0f;

        std::vector<CollectibleOrb>    m_Orbs;
        std::vector<HumanoidCharacter> m_Companions; // Tall Athlete + Compact Heavy (Milestone 5)

        MotionClip m_WalkClip;
        MotionClip m_JogClip;
        MotionClip m_IdleClip;
    };

} // namespace LAEEB
