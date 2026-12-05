#pragma once

#include <memory>
#include <string>

namespace LAEEB {

    class Window;

    class Application {
    public:
        Application(const std::string& name = "LAEEB Engine App");
        virtual ~Application();

        void Run();
        void Close();

        Window& GetWindow() { return *m_Window; }
        static Application& Get() { return *s_Instance; }

        void SetFixedTimeStep(float fixedDt) { m_FixedTimeStep = fixedDt; }
        float GetFixedTimeStep() const { return m_FixedTimeStep; }

    protected:
        virtual void OnInit() {}
        virtual void OnFixedUpdate(float /*fixedDeltaTime*/) {}
        virtual void OnUpdate(float /*deltaTime*/) {}
        virtual void OnRender() {}
        virtual void OnShutdown() {}

    private:
        bool m_IsRunning = true;
        float m_FixedTimeStep = 1.0f / 60.0f;
        float m_FixedAccumulator = 0.0f;
        std::string m_Name;
        std::unique_ptr<Window> m_Window;

        static Application* s_Instance;
    };

} // namespace LAEEB
