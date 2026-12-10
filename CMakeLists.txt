cmake_minimum_required(VERSION 3.22)
project(LAEEBEngine VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(ENGINE_BUILD_SANDBOX "Build the sandbox editor application" ON)
option(LAEEB_ENABLE_DX11    "Enable DirectX 11 + HLSL backend (Windows default)" ON)
option(LAEEB_ENABLE_VULKAN  "Enable optional Vulkan + Slang backend" OFF)

# ---------------------------------------------------------------------------
# Auto-fetch header/source dependencies if not present in third_party/
# Makes fresh `git clone` builds work out-of-the-box with zero manual setup!
# ---------------------------------------------------------------------------
include(FetchContent)

set(LAEEB_IMGUI_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/imgui")
if (NOT EXISTS "${LAEEB_IMGUI_DIR}/imgui.cpp")
    FetchContent_Declare(imgui_fc
        GIT_REPOSITORY https://github.com/ocornut/imgui.git
        GIT_TAG        docking
        GIT_SHALLOW    TRUE
    )
    FetchContent_MakeAvailable(imgui_fc)
    set(LAEEB_IMGUI_DIR "${imgui_fc_SOURCE_DIR}")
endif()

set(LAEEB_GLM_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/glm/glm")
if (NOT EXISTS "${LAEEB_GLM_DIR}/glm.hpp")
    FetchContent_Declare(glm_fc
        GIT_REPOSITORY https://github.com/g-truc/glm.git
        GIT_TAG        1.0.1
        GIT_SHALLOW    TRUE
    )
    FetchContent_MakeAvailable(glm_fc)
    set(LAEEB_GLM_DIR "${glm_fc_SOURCE_DIR}/glm")
endif()

set(LAEEB_JSON_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/json/single_include")
if (NOT EXISTS "${LAEEB_JSON_DIR}/nlohmann/json.hpp")
    FetchContent_Declare(json_fc
        GIT_REPOSITORY https://github.com/nlohmann/json.git
        GIT_TAG        v3.11.3
        GIT_SHALLOW    TRUE
    )
    FetchContent_MakeAvailable(json_fc)
    set(LAEEB_JSON_DIR "${json_fc_SOURCE_DIR}/single_include")
endif()

# ---------------------------------------------------------------------------
# Jolt Physics (jrouwe/JoltPhysics — Multi-core Rigid Body & Collision Engine)
# ---------------------------------------------------------------------------
option(LAEEB_ENABLE_JOLT "Enable Jolt Physics multi-core rigid body engine" ON)
if (LAEEB_ENABLE_JOLT)
    set(TARGET_UNIT_TESTS        OFF CACHE BOOL "" FORCE)
    set(TARGET_HELLO_WORLD       OFF CACHE BOOL "" FORCE)
    set(TARGET_PERFORMANCE_TEST  OFF CACHE BOOL "" FORCE)
    set(TARGET_SAMPLES           OFF CACHE BOOL "" FORCE)
    set(TARGET_VIEWER            OFF CACHE BOOL "" FORCE)
    set(BUILD_SHARED_LIBS        OFF CACHE BOOL "" FORCE)
    set(USE_STATIC_MSVC_RUNTIME_LIBRARY OFF CACHE BOOL "" FORCE)
    set(ENABLE_ALL_WARNINGS      OFF CACHE BOOL "" FORCE)
    set(INTERPROCEDURAL_OPTIMIZATION OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(JoltPhysics
        GIT_REPOSITORY https://github.com/jrouwe/JoltPhysics.git
        GIT_TAG        v5.2.0
        GIT_SHALLOW    TRUE
        SOURCE_SUBDIR  Build
    )
    FetchContent_MakeAvailable(JoltPhysics)
endif()

if (LAEEB_ENABLE_VULKAN)
    find_package(Vulkan REQUIRED)
    find_package(glfw3 QUIET)
endif()

# ---------------------------------------------------------------------------
# Dear ImGui static library
# ---------------------------------------------------------------------------
set(IMGUI_SOURCES
    ${LAEEB_IMGUI_DIR}/imgui.cpp
    ${LAEEB_IMGUI_DIR}/imgui_draw.cpp
    ${LAEEB_IMGUI_DIR}/imgui_tables.cpp
    ${LAEEB_IMGUI_DIR}/imgui_widgets.cpp
)

if (WIN32 AND LAEEB_ENABLE_DX11)
    list(APPEND IMGUI_SOURCES
        ${LAEEB_IMGUI_DIR}/backends/imgui_impl_win32.cpp
        ${LAEEB_IMGUI_DIR}/backends/imgui_impl_dx11.cpp
    )
endif()

if (LAEEB_ENABLE_VULKAN)
    list(APPEND IMGUI_SOURCES
        ${LAEEB_IMGUI_DIR}/backends/imgui_impl_glfw.cpp
        ${LAEEB_IMGUI_DIR}/backends/imgui_impl_vulkan.cpp
    )
endif()

add_library(imgui STATIC ${IMGUI_SOURCES})
target_include_directories(imgui PUBLIC ${LAEEB_IMGUI_DIR})
if (WIN32 AND LAEEB_ENABLE_DX11)
    target_link_libraries(imgui PUBLIC d3d11 dxgi)
endif()
if (LAEEB_ENABLE_VULKAN)
    target_link_libraries(imgui PUBLIC Vulkan::Vulkan)
endif()

# ---------------------------------------------------------------------------
# LAEEB Engine Core Static Library
# ---------------------------------------------------------------------------
set(ENGINE_SOURCES
    # Core
    engine/core/Application.cpp
    engine/core/Log.cpp
    engine/core/LAEEBTime.cpp
    engine/core/UUID.cpp
    engine/core/LAEEBMemory.cpp
    engine/core/ProjectConfig.cpp

    # Platform
    engine/platform/ImGuiLayer.cpp

    # Learning & Inspector
    engine/learning/graphics/GraphicsInspector.cpp
    engine/learning/LearningModule.cpp

    # Scene & ECS
    engine/scene/Scene.cpp
    engine/scene/SceneManager.cpp
    engine/scene/Frustum.cpp
    engine/scene/PrimitiveMesh.cpp
    engine/scene/OrbitCamera.cpp
    engine/scene/SceneSerializer.cpp

    # Render Graph & Style Profiles
    engine/renderer/RenderGraph.cpp
    engine/renderer/StyleProfile.cpp

    # Editor Subsystem
    engine/editor/HierarchyPanel.cpp
    engine/editor/InspectorPanel.cpp
    engine/editor/ViewportPanel.cpp
    engine/editor/ConsolePanel.cpp
    engine/editor/PerformancePanel.cpp
    engine/editor/RenderGraphPanel.cpp
    engine/editor/ShaderEditorPanel.cpp
    engine/editor/StyleProfilePanel.cpp
    engine/editor/PyroLabPanel.cpp
    engine/editor/NeuralMotionPanel.cpp
    engine/editor/MAgArROPanel.cpp
    engine/editor/LearningPanel.cpp
    engine/editor/AIAssistantPanel.cpp
    engine/editor/EditorLayout.cpp

    # Shaders
    engine/shader/ShaderCompiler.cpp

    # Simulation (CPU reference solvers & Shared Neural Motion)
    engine/simulation/FluidSolver.cpp
    engine/simulation/ParticleSystem.cpp
    engine/simulation/PyroSolver.cpp
    engine/simulation/HumanoidCharacter.cpp
    engine/simulation/MotionClip.cpp
    engine/simulation/NeuralPolicy.cpp

    # Assets, Physics & Procedural Audio
    engine/assets/ObjLoader.cpp
    engine/audio/SoundEngine.cpp
    engine/physics/JoltPhysicsWorld.cpp

    # Built-in Playable Game
    engine/game/PyroArenaGame.cpp

    # Experimental Neural
    engine/experimental/neural/NeuralRadianceCache.cpp

    # Automation & Plugins
    engine/automation/AutomationServer.cpp
    engine/automation/AIAssistant.cpp
    plugins/MAgArRO/MAgArROPlugin.cpp
    engine/plugins/PluginManager.cpp
)

if (WIN32 AND LAEEB_ENABLE_DX11)
    list(APPEND ENGINE_SOURCES
        engine/platform/Win32Window.cpp
        engine/platform/Win32Input.cpp
        engine/renderer/backend/dx11/DX11Renderer.cpp
        engine/renderer/backend/dx11/DX11OffscreenViewport.cpp
        engine/renderer/backend/dx11/DX11SceneRenderer.cpp
        engine/renderer/backend/dx11/DX11PyroRenderer.cpp
        engine/renderer/backend/dx11/DX11ParticleRenderer.cpp
    )
endif()

if (LAEEB_ENABLE_VULKAN)
    list(APPEND ENGINE_SOURCES
        engine/core/Engine.cpp
        engine/platform/GLFWWindow.cpp
        engine/platform/GLFWInput.cpp
        engine/renderer/backend/vulkan/VulkanDevice.cpp
        engine/renderer/SceneRenderer.cpp
        engine/renderer/OffscreenViewport.cpp
        engine/renderer/MaterialDescriptorPool.cpp
        engine/renderer/ShaderHotReload.cpp
        engine/renderer/VulkanRenderer.cpp
        engine/renderer/GpuSimulation.cpp
        engine/renderer/GpuCollisionSolver.cpp
        engine/renderer/GpuUniformGrid.cpp
        engine/renderer/GpuPrefixScan.cpp
        engine/renderer/GpuRadixSort.cpp
        engine/renderer/HierarchicalPrefixScan.cpp
        engine/renderer/GpuParticleCulling.cpp
        engine/renderer/GpuGridCollisionDetection.cpp
        engine/renderer/GpuPyroCoupling.cpp
        engine/renderer/AsyncCompute.cpp
    )
endif()

add_library(engine STATIC ${ENGINE_SOURCES})

target_include_directories(engine PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/engine
    ${CMAKE_CURRENT_SOURCE_DIR}/engine/core
    ${CMAKE_CURRENT_SOURCE_DIR}/engine/platform
    ${CMAKE_CURRENT_SOURCE_DIR}/engine/renderer/rhi
    ${CMAKE_CURRENT_SOURCE_DIR}/engine/scene
    ${CMAKE_CURRENT_SOURCE_DIR}/engine/ecs
    ${CMAKE_CURRENT_SOURCE_DIR}/engine/learning
    ${CMAKE_CURRENT_SOURCE_DIR}/engine/simulation
    ${CMAKE_CURRENT_SOURCE_DIR}/engine/automation
    ${CMAKE_CURRENT_SOURCE_DIR}/engine/shader
    ${CMAKE_CURRENT_SOURCE_DIR}/engine/editor
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party
    ${LAEEB_GLM_DIR}
    ${LAEEB_JSON_DIR}
    ${LAEEB_IMGUI_DIR}
)

target_link_libraries(engine PUBLIC imgui)

target_compile_definitions(engine PUBLIC
    ENGINE_SHADER_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets/shaders"
    ENGINE_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}"
)

if (WIN32 AND LAEEB_ENABLE_DX11)
    target_compile_definitions(engine PUBLIC LAEEB_ENABLE_DX11=1)
    target_link_libraries(engine PUBLIC d3d11 dxgi d3dcompiler dwmapi winmm user32 gdi32 shell32)
endif()

if (LAEEB_ENABLE_JOLT)
    target_compile_definitions(engine PUBLIC LAEEB_ENABLE_JOLT=1)
    target_link_libraries(engine PUBLIC Jolt)
endif()

if (LAEEB_ENABLE_VULKAN)
    target_compile_definitions(engine PUBLIC LAEEB_ENABLE_VULKAN=1 VK_ENABLE_BETA_EXTENSIONS=0)
    target_link_libraries(engine PUBLIC Vulkan::Vulkan)
    if (TARGET glfw)
        target_link_libraries(engine PUBLIC glfw)
    endif()
endif()

if (MSVC)
    target_compile_options(engine PRIVATE /W4 /wd4100 /wd4201 /wd4244)
    target_compile_definitions(engine PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN _CRT_SECURE_NO_WARNINGS)
else()
    target_compile_options(engine PRIVATE -Wall -Wextra -Wpedantic)
endif()

# ---------------------------------------------------------------------------
# Optional Tools & Plugins
# ---------------------------------------------------------------------------
add_library(asset_processor_plugin MODULE engine/plugins/AssetProcessorPlugin.cpp)
target_include_directories(asset_processor_plugin PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
set_target_properties(asset_processor_plugin PROPERTIES PREFIX "")

# ---------------------------------------------------------------------------
# Sandbox Editor Application
# ---------------------------------------------------------------------------
if (ENGINE_BUILD_SANDBOX)
    if (WIN32)
        add_executable(sandbox WIN32 apps/sandbox/main.cpp apps/sandbox/laeeb.rc)
        if (MSVC)
            target_link_options(sandbox PRIVATE /ENTRY:mainCRTStartup)
        endif()
    else()
        add_executable(sandbox apps/sandbox/main.cpp)
    endif()
    set_target_properties(sandbox PROPERTIES OUTPUT_NAME "LAEEB-Engine")
    target_link_libraries(sandbox PRIVATE engine imgui)
endif()
