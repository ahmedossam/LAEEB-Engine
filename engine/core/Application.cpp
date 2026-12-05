#include "Application.h"
#include "Log.h"
#include "LAEEBTime.h"
#include "LAEEBMemory.h"
#include "EventBus.h"
#include "engine/platform/Window.h"

namespace LAEEB {

    Application* Application::s_Instance = nullptr;

    Application::Application(const std::string& name)
        : m_Name(name)
    {
        s_Instance = this;

        // Initialize Core Subsystems
        Log::Init();
        Memory::Init();
        Time::Init();

        LAEEB_LOG_INFO("Initializing LAEEB Application: ", m_Name);

        m_Window = std::unique_ptr<Window>(Window::Create(WindowProps(m_Name, 1600, 920)));

        // Subscribe to WindowCloseEvent
        EventBus::Subscribe<WindowCloseEvent>([this](const WindowCloseEvent&) {
            LAEEB_LOG_INFO("Window close event received.");
            m_IsRunning = false;
        });
    }

    Application::~Application()
    {
        LAEEB_LOG_INFO("Shutting down LAEEB Application.");
        Memory::Shutdown();
        Log::Shutdown();
        s_Instance = nullptr;
    }

    void Application::Run()
    {
        OnInit();

        while (m_IsRunning && !m_Window->ShouldClose())
        {
            Time::Update();
            float dt = Time::GetDeltaTime();
            // Clamp dt to prevent physics/simulation explosion after window drags or breakpoints
            if (dt > 0.1f) dt = 0.1f;

            m_FixedAccumulator += dt;
            int maxSubSteps = 4;
            while (m_FixedAccumulator >= m_FixedTimeStep && maxSubSteps-- > 0)
            {
                OnFixedUpdate(m_FixedTimeStep);
                m_FixedAccumulator -= m_FixedTimeStep;
            }

            OnUpdate(dt);
            OnRender();

            m_Window->OnUpdate();
        }

        OnShutdown();
        EventBus::Clear();
    }

    void Application::Close()
    {
        m_IsRunning = false;
    }

} // namespace LAEEB
