cmake_minimum_required(VERSION 3.22)
project(LAEEBEngine VERSION 0.2.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(ENGINE_BUILD_SANDBOX "Build the sandbox editor application" ON)
option(LAEEB_ENABLE_DX11    "Enable DirectX 11 + HLSL backend (Windows default)" ON)
option(LAEEB_ENABLE_VULKAN  "Enable optional Vulkan + Slang backend" OFF)

if (LAEEB_ENABLE_VULKAN)
    find_package(Vulkan REQUIRED)
    find_package(glfw3 QUIET)
endif()

# ---------------------------------------------------------------------------
# Dear ImGui static library
# ---------------------------------------------------------------------------
set(IMGUI_SOURCES
    third_party/imgui/imgui.cpp
    third_party/imgui/imgui_draw.cpp
    third_party/imgui/imgui_tables.cpp
    third_party/imgui/imgui_widgets.cpp
)

if (WIN32 AND LAEEB_ENABLE_DX11)
    list(APPEND IMGUI_SOURCES
        third_party/imgui/backends/imgui_impl_win32.cpp
        third_party/imgui/backends/imgui_impl_dx11.cpp
    )
endif()

if (LAEEB_ENABLE_VULKAN)
    list(APPEND IMGUI_SOURCES
        third_party/imgui/backends/imgui_impl_glfw.cpp
        third_party/imgui/backends/imgui_impl_vulkan.cpp
    )
endif()

add_library(imgui STATIC ${IMGUI_SOURCES})
target_include_directories(imgui PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party/imgui
)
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
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party/glm/glm
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party/json/single_include
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party/imgui
)

target_link_libraries(engine PUBLIC imgui)

target_compile_definitions(engine PUBLIC
    ENGINE_SHADER_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets/shaders"
    ENGINE_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}"
)

if (WIN32 AND LAEEB_ENABLE_DX11)
    target_compile_definitions(engine PUBLIC LAEEB_ENABLE_DX11=1)
    target_link_libraries(engine PUBLIC d3d11 dxgi d3dcompiler dwmapi user32 gdi32 shell32)
endif()

if (LAEEB_ENABLE_VULKAN)
    target_compile_definitions(engine PUBLIC LAEEB_ENABLE_VULKAN=1 VK_ENABLE_BETA_EXTENSIONS=0)
    target_link_libraries(engine PUBLIC Vulkan::Vulkan)
    if (TARGET glfw)
        target_link_libraries(engine PUBLIC glfw)
    endif()
endif()

if (MSVC)
    target_compile_options(engine PRIVATE /W4 /wd4100 /wd4201)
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
        add_executable(sandbox WIN32 apps/sandbox/main.cpp)
        if (MSVC)
            target_link_options(sandbox PRIVATE /ENTRY:mainCRTStartup)
        endif()
    else()
        add_executable(sandbox apps/sandbox/main.cpp)
    endif()
    set_target_properties(sandbox PROPERTIES OUTPUT_NAME "LAEEB-Engine")
    target_link_libraries(sandbox PRIVATE engine imgui)
endif()
