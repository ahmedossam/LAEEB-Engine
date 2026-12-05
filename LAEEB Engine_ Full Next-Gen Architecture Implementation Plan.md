# LAEEB Engine: Full Next-Gen Architecture Implementation Plan

## 0. Project Definition

**LAEEB Engine** is a full custom game engine designed around three complementary goals:

1. **Build Games**
2. **Teach Graphics Programming**
3. **Enable Next-Generation Rendering Research**

LAEEB is not intended to become only a rendering sandbox, shader playground, or research framework.

The foundation must remain a complete game engine capable of:

- Running gameplay
- Loading scenes
- Managing entities
- Handling input
- Simulating physics
- Playing animation
- Rendering graphics
- Loading and managing assets
- Providing an editor
- Packaging standalone games

The advanced graphics, education, neural-rendering, simulation, and AI systems extend this foundation.

They must not become mandatory dependencies of the core runtime.

---

# 1. Core Architectural Principle

> **LAEEB abstracts graphics APIs without hiding graphics programming.**

Most engines abstract the underlying graphics API so aggressively that users rarely see what happens beneath the engine.

LAEEB should provide both:

```text
HIGH LEVEL

Game
 ↓
Scene
 ↓
Renderer
 ↓
RHI
 ↓
GPU
```

and:

```text
INSPECTION

"What actually happened?"

Scene
 ↓
Renderer
 ↓
RHI Operation
 ↓
OpenGL / Vulkan / DX12 Command
 ↓
Shader
 ↓
Driver
 ↓
GPU
```

This dual architecture is one of the central identities of LAEEB.

---

# 2. LAEEB Product Modes

LAEEB should conceptually expose three major modes.

```text
                    LAEEB ENGINE

              ┌────────┼────────┐
              │        │        │
             PLAY     LEARN     LAB
```

---

## 2.1 PLAY

The normal game-development environment.

The developer works with:

```text
Scenes
Entities
Components
Materials
Lights
Cameras
Physics
Animation
Audio
Scripts
VFX
UI
Assets
```

without needing to understand low-level GPU implementation details.

Example:

```cpp
Entity player = scene.CreateEntity("Player");

player.AddComponent<TransformComponent>();
player.AddComponent<MeshRendererComponent>();
player.AddComponent<RigidBodyComponent>();
player.AddComponent<PlayerControllerComponent>();
```

---

## 2.2 LEARN

An educational inspection environment.

Users can inspect:

```text
What does DrawIndexed mean?

What did OpenGL execute?

What did Vulkan execute?

What does DX12 execute?

How did my shader compile?

What is SPIR-V?

Why was this shader optimized?

What is happening to GPU memory?

Why did this warning occur?
```

The learning layer must observe the engine without changing game behavior.

---

## 2.3 LAB

Experimental rendering and simulation research.

Possible LAEEB Lab systems include:

```text
GPU-Driven Rendering
Mesh Shaders
Task Shaders
Work Graphs
Sparse Resources
Fluid Simulation
Volume Rendering
Neural Rendering
Differentiable Rendering
Neural Materials
Neural Radiance Caching
Experimental GI
AI-assisted optimization
```

These features remain modular and experimental.

---

# 3. Top-Level Architecture

```text
LAEEB Engine
│
├── Core
│
├── Platform
│
├── Runtime
│
├── Scene
│
├── ECS
│
├── Assets
│
├── Renderer
│
├── Shader System
│
├── Materials
│
├── Physics
│
├── Animation
│
├── Audio
│
├── Input
│
├── VFX
│
├── UI
│
├── Editor
│
├── Scripting
│
├── Serialization
│
├── Build / Packaging
│
├── Debug
│
├── Learning
│
├── Simulation
│
├── Experimental
│
└── Automation
```

---

# 4. Recommended Repository Structure

```text
LAEEB/
│
├── engine/
│   │
│   ├── core/
│   │   ├── Application.h
│   │   ├── Engine.h
│   │   ├── EngineLoop.h
│   │   ├── Log.h
│   │   ├── Time.h
│   │   ├── UUID.h
│   │   ├── FileSystem.h
│   │   ├── Memory.h
│   │   ├── JobSystem.h
│   │   └── EventBus.h
│   │
│   ├── platform/
│   │   ├── Window.h
│   │   ├── Input.h
│   │   ├── Platform.h
│   │   └── Threading.h
│   │
│   ├── runtime/
│   │
│   ├── scene/
│   │   ├── Scene.h
│   │   ├── Entity.h
│   │   ├── Components.h
│   │   ├── SceneManager.h
│   │   └── SceneSerializer.h
│   │
│   ├── ecs/
│   │
│   ├── renderer/
│   │   ├── rhi/
│   │   ├── backend/
│   │   ├── rendergraph/
│   │   ├── scene/
│   │   ├── lighting/
│   │   ├── shadows/
│   │   ├── postprocess/
│   │   └── gpu/
│   │
│   ├── shader/
│   │
│   ├── material/
│   │
│   ├── assets/
│   │
│   ├── physics/
│   │
│   ├── animation/
│   │
│   ├── audio/
│   │
│   ├── scripting/
│   │
│   ├── vfx/
│   │
│   ├── ui/
│   │
│   ├── debug/
│   │
│   ├── learning/
│   │
│   ├── simulation/
│   │
│   ├── experimental/
│   │
│   └── automation/
│
├── editor/
│
├── runtime/
│
├── assets/
│   ├── shaders/
│   ├── textures/
│   ├── meshes/
│   ├── materials/
│   ├── scenes/
│   └── scripts/
│
├── examples/
│
├── tests/
│
├── tools/
│
├── third_party/
│
└── CMakeLists.txt
```

---

# 5. Fundamental Dependency Rule

The architecture should obey this dependency direction:

```text
GAME
 ↓
HIGH-LEVEL ENGINE
 ↓
RENDERER
 ↓
RHI
 ↓
BACKEND
 ↓
GPU
```

Experimental systems may depend upon the engine:

```text
Experimental
     ↓
Renderer / Compute / Scene
```

But:

```text
Core Engine
```

must **never depend upon**:

```text
Neural Rendering
MAgArRO
LLM agents
Fluid Research
Learning UI
Experimental GPU systems
```

Therefore:

```text
Core → Experimental
```

is forbidden.

Instead:

```text
Experimental → Core
```

is allowed.

---

# 6. Core Engine Foundation

## Goal

Build a graphics-independent game-engine foundation.

### Core systems

```text
Application Lifecycle
Engine Loop
Time
Logging
Events
File System
Memory
Jobs
Threads
Configuration
UUID / Asset IDs
Profiling hooks
```

---

## Engine Loop

Recommended logical structure:

```text
Initialize
   ↓
Load Engine
   ↓
Load Project
   ↓
Load Scene
   ↓

──────── FRAME LOOP ────────

Input
 ↓
Gameplay
 ↓
Physics
 ↓
Animation
 ↓
Scene Update
 ↓
VFX
 ↓
Render
 ↓
Audio
 ↓
Editor / Debug
 ↓
Present

────────────────────────────

Shutdown
```

---

# 7. Platform Layer

The engine must isolate operating-system behavior.

```text
Platform
│
├── Window
├── Input
├── File dialogs
├── Clipboard
├── Threads
├── Dynamic libraries
├── Process launching
└── Native handles
```

Possible initial stack:

```text
SDL3
```

or equivalent.

The renderer may request native window information but should not own platform management.

---

# 8. Rendering Architecture

Do not create one giant `IRenderer` interface containing every graphics operation.

Instead separate:

```text
Scene Renderer
       ↓
Render Graph
       ↓
RHI
       ↓
Graphics Backend
```

---

# 9. Rendering Hardware Interface — RHI

The RHI is LAEEB's low-level graphics abstraction.

Directory:

```text
engine/renderer/rhi/
```

Core abstractions:

```text
RenderDevice
RenderContext
CommandList
Buffer
Texture
Sampler
ShaderModule
Pipeline
Descriptor / Binding
RenderTarget
Swapchain
Fence
Semaphore
Query
```

---

## Example RenderDevice

```cpp
class RenderDevice
{
public:

    virtual BufferHandle CreateBuffer(
        const BufferDesc& description) = 0;

    virtual TextureHandle CreateTexture(
        const TextureDesc& description) = 0;

    virtual ShaderHandle CreateShader(
        const ShaderDesc& description) = 0;

    virtual PipelineHandle CreateGraphicsPipeline(
        const GraphicsPipelineDesc& description) = 0;

    virtual CommandList* CreateCommandList() = 0;
};
```

---

# 10. Backend Architecture

```text
RHI
 │
 ├── OpenGL
 │
 ├── Vulkan
 │
 └── DirectX 12
```

High-level engine code must not contain:

```cpp
gl*
vk*
ID3D12*
```

outside their corresponding backend modules.

---

# 11. OpenGL Backend

OpenGL is not merely a legacy fallback.

In LAEEB it has three purposes:

1. Reference backend
2. Educational backend
3. Compatibility backend

Directory:

```text
engine/renderer/backend/opengl/
```

Suggested files:

```text
OpenGLDevice.cpp
OpenGLContext.cpp
OpenGLBuffer.cpp
OpenGLTexture.cpp
OpenGLSampler.cpp
OpenGLShader.cpp
OpenGLPipeline.cpp
OpenGLFramebuffer.cpp
OpenGLCommandList.cpp
OpenGLSwapchain.cpp
```

OpenGL provides a relatively transparent starting point for learning:

```text
Vertex Buffer
 ↓
Vertex Shader
 ↓
Primitive Assembly
 ↓
Rasterization
 ↓
Fragment Shader
 ↓
Framebuffer
```

---

# 12. Vulkan Backend

Vulkan represents the modern explicit graphics path.

Directory:

```text
engine/renderer/backend/vulkan/
```

Suggested files:

```text
VulkanInstance.cpp
VulkanDevice.cpp
VulkanContext.cpp
VulkanBuffer.cpp
VulkanTexture.cpp
VulkanSampler.cpp
VulkanShader.cpp
VulkanPipeline.cpp
VulkanCommandList.cpp
VulkanDescriptorManager.cpp
VulkanSwapchain.cpp
VulkanSync.cpp
```

Existing Vulkan implementation should be migrated progressively rather than rewritten all at once.

---

# 13. DirectX 12 Backend

DX12 enters after OpenGL and Vulkan abstractions are stable.

Directory:

```text
engine/renderer/backend/dx12/
```

Suggested systems:

```text
DX12Device
DX12CommandQueue
DX12CommandList
DX12DescriptorHeap
DX12Resource
DX12Pipeline
DX12Swapchain
DX12Fence
```

The purpose of DX12 is both production support and architectural comparison with Vulkan.

---

# 14. Backend Comparison Model

LAEEB should map one graphics concept onto multiple APIs.

Example:

| LAEEB Concept | OpenGL | Vulkan | DirectX 12 |
|---|---|---|---|
| Buffer | GL Buffer | VkBuffer | ID3D12Resource |
| Texture | GL Texture | VkImage | ID3D12Resource |
| Shader | GLSL Program | SPIR-V Module | DXIL Shader |
| Pipeline | GL State | VkPipeline | PSO |
| Bindings | glBind* | Descriptor Sets | Descriptor Heaps |
| Commands | Context calls | Command Buffers | Command Lists |
| Draw | glDraw* | vkCmdDraw* | Draw* |

The goal is:

> Learn the concept first, API implementation second.

---

# 15. Graphics Inspector

This should become a signature LAEEB feature.

Directory:

```text
engine/learning/graphics/
```

The RHI should optionally emit an event stream:

```text
CreateBuffer
CreateTexture
UploadBuffer
CompileShader
CreatePipeline
BindPipeline
BindTexture
Draw
DrawIndexed
Dispatch
Barrier
Present
```

Example UI:

```text
LAEEB Graphics Inspector

Frame: 1023

Draw #42

High Level
────────────
MeshRenderer::Draw()

RHI
────────────
CommandList::DrawIndexed(36)

OpenGL
────────────
glDrawElements(...)

Vulkan
────────────
vkCmdDrawIndexed(...)

DX12
────────────
DrawIndexedInstanced(...)
```

---

# 16. Shader Architecture

Shaders must be independent from renderer implementation.

Directory:

```text
engine/shader/
```

Core types:

```text
ShaderSource
ShaderLanguage
ShaderStage
ShaderTarget
ShaderCompiler
ShaderReflection
ShaderDiagnostics
ShaderBinary
ShaderCache
ShaderPermutation
```

---

# 17. Supported Shader Languages

LAEEB should eventually support:

```text
GLSL
HLSL
Slang
```

Do not replace GLSL immediately.

GLSL remains central to the OpenGL educational path.

HLSL provides direct DX-oriented learning.

Slang provides the modern multi-target and research path.

The advanced shader material in your source specifically focuses on Slang, shader permutations, interfaces, generics and automatic differentiation, so it fits well as a later advanced subsystem instead of replacing the entire shader stack on day one. fileciteturn0file0L60-L69

---

# 18. Shader Compilation Pipeline

LAEEB should expose shader transformation stages.

Example:

```text
GLSL
 ↓
Preprocessor
 ↓
Compiler
 ↓
SPIR-V
 ↓
Vulkan
```

OpenGL path:

```text
GLSL
 ↓
Preprocessor
 ↓
OpenGL Shader Compiler
 ↓
Driver
 ↓
GPU
```

DX12:

```text
HLSL / Slang
 ↓
Compiler
 ↓
DXIL
 ↓
DirectX 12
```

Modern cross-platform path:

```text
Slang
       │
 ┌─────┴─────┐
 ↓           ↓
SPIR-V      DXIL
 ↓           ↓
Vulkan      DX12
```

---

# 19. Shader Inspector

Directory:

```text
editor/panels/ShaderInspector/
```

UI:

```text
Shader Inspector

Source
────────────────

Preprocessed
────────────────

Diagnostics
────────────────

Intermediate Representation
────────────────

Reflection
────────────────

Resources
────────────────

Backend
────────────────

Performance Notes
────────────────
```

Users should eventually be able to click a compiler diagnostic and receive:

```text
WHAT

Unused shader input.

WHY

The vertex shader produces a varying
that the fragment shader never reads.

ENGINE IMPACT

The compiler may eliminate the value.

GPU IMPACT

No interpolation/register bandwidth
will be required after optimization.
```

---

# 20. Educational Compilation Mode

Add:

```text
Compile
Compile + Inspect
Compile + Explain
```

`Compile + Explain` should expose:

```text
Source
 ↓
Preprocessor
 ↓
Frontend
 ↓
Intermediate Representation
 ↓
Optimization
 ↓
Backend Code
 ↓
GPU
```

This functionality belongs to LEARN mode and must not be required during normal game builds.

---

# 21. Scene Renderer

The scene renderer sits above RHI.

```text
Scene
 ↓
Visibility
 ↓
Render Queue
 ↓
SceneRenderer
 ↓
RenderGraph
 ↓
RHI
```

Responsibilities:

```text
Camera
Mesh submission
Materials
Lighting
Shadows
Transparency
Post Processing
VFX
```

---

# 22. Render Graph

Directory:

```text
engine/renderer/rendergraph/
```

Core objects:

```text
RenderGraph
RenderPass
RenderResource
RenderDependency
RenderGraphBuilder
RenderGraphCompiler
```

Example frame:

```text
Depth Prepass
      ↓
GBuffer
      ↓
Shadow
      ↓
Lighting
      ↓
Transparency
      ↓
VFX
      ↓
Post Processing
      ↓
UI
      ↓
Present
```

The Render Graph should handle:

```text
Dependencies
Resource lifetime
Transient allocations
Transitions
Synchronization
Execution order
```

---

# 23. Educational Render Graph

In LEARN mode, the Render Graph can explain differences.

Example:

```text
Pass: Lighting

Reads:
Depth
Normals
Albedo

Writes:
HDRColor

Vulkan:
Image layout transitions generated.

DX12:
Resource barriers generated.

OpenGL:
Equivalent ordering handled through
OpenGL's state model.
```

This turns explicit API complexity into a teaching feature.

---

# 24. ECS

Recommended initial implementation:

**EnTT**

Directory:

```text
engine/ecs/
```

Do not expose EnTT across the entire public API.

LAEEB-facing API:

```cpp
Entity entity = scene.CreateEntity();

entity.AddComponent<TransformComponent>();
entity.AddComponent<MeshComponent>();
```

Possible components:

```text
TransformComponent
CameraComponent
MeshRendererComponent
LightComponent
RigidBodyComponent
ColliderComponent
AudioSourceComponent
ScriptComponent
ParticleEmitterComponent
```

A custom ECS can be explored later as an R&D project.

---

# 25. Scene System

Directory:

```text
engine/scene/
```

Provide:

```text
Scene
Entity
SceneManager
SceneSerializer
Prefab
Hierarchy
Transform Graph
```

Scenes should serialize into a human-readable development representation where practical.

Example:

```text
Arena.scene
```

---

# 26. Asset System

Directory:

```text
engine/assets/
```

Core asset types:

```text
Mesh
Texture
Material
Shader
Audio
Animation
Scene
Prefab
Script
Font
Volume
```

Core functionality:

```text
Asset UUID
Metadata
Importing
Caching
Dependency tracking
Hot reload
Serialization
```

---

# 27. Asset Pipeline

Eventually:

```text
SOURCE

FBX
PNG
EXR
WAV
GLTF
USD
VDB
etc.

 ↓

IMPORT

 ↓

LAEEB Asset Format

 ↓

RUNTIME RESOURCE
```

Editor formats should not need to be loaded directly by the shipping runtime.

---

# 28. Material System

Architecture:

```text
Material
 ↓
Shader
 ↓
Parameters
 ↓
Resources
 ↓
Pipeline
```

LAEEB should eventually support:

```text
Material Templates
Material Instances
Shader Variants
Parameter Blocks
Texture bindings
Render states
```

---

# 29. Uber Material

A production VFX/material system may expose:

```text
Base Color
Texture
UV Controls
Panning
Distortion
Dissolve
Fresnel
Emission
Mask
Flipbook
Depth Fade
Soft Particle
Vertex Animation
Blend Mode
Lighting Mode
```

However, advanced shader architecture should prevent uncontrolled permutation explosion.

The user's reference material explicitly treats shader permutation growth as one of the target architectural problems. fileciteturn0file0L60-L68

---

# 30. Data-Oriented Runtime

LAEEB should favor data-oriented design for performance-sensitive systems.

Avoid automatically interpreting:

```text
Data-Oriented
```

as:

```text
Everything must use SoA.
```

Instead choose layouts based on access patterns.

Examples:

```text
Particles        → likely SoA
Transforms       → potentially SoA / hybrid
Materials        → packed GPU records
Physics bodies   → data-oriented pools
Editor objects   → may remain conventional objects
```

---

# 31. GPU Memory Inspector

LEARN mode should eventually visualize:

```text
CPU Memory
 ↓
Upload
 ↓
GPU Resource
 ↓
VRAM
 ↓
Shader Access
```

Example:

```text
Particle Buffer

Position       12 MB
Velocity       12 MB
Lifetime        4 MB
Color          16 MB

Layout:
Structure of Arrays

Threads:
1,048,576

Access:
Sequential / Coalesced
```

This ties directly into the UBO/SSBO and memory-layout topics present in your pedagogical source. fileciteturn0file0L81-L89

---

# 32. Input

Provide abstractions for:

```text
Keyboard
Mouse
Gamepad
Touch
```

Example:

```cpp
if (Input::Pressed(Key::Space))
{
    player.Jump();
}
```

Game code should not access SDL or OS input directly.

---

# 33. Physics

Initial architecture:

```text
PhysicsWorld
RigidBody
Collider
CharacterController
Raycast
Trigger
Collision Events
```

Possible approach:

```text
Integrate external physics engine first
```

and only implement custom physics where research requires it.

---

# 34. Animation

Core systems:

```text
Skeleton
AnimationClip
Animator
State Machine
Blend Tree
Skinning
IK
```

GPU skinning should eventually interact with the GPU-driven rendering architecture.

---

# 35. Audio

Core:

```text
AudioDevice
AudioSource
AudioListener
Spatial Audio
Mixer
```

Audio remains independent from rendering.

---

# 36. UI

Two separate systems may exist:

```text
Editor UI
Runtime/Game UI
```

Do not make shipping games depend upon editor UI.

---

# 37. Scripting

LAEEB should eventually provide a gameplay scripting layer.

Possible initial options:

```text
C++
```

followed later by:

```text
Lua
C#
custom scripting
```

depending on project requirements.

Native C++ should remain available for engine-level functionality.

---

# 38. Editor Architecture

```text
LAEEB Editor
│
├── Scene View
├── Game View
├── Hierarchy
├── Inspector
├── Asset Browser
├── Material Editor
├── Shader Inspector
├── Graphics Inspector
├── Profiler
├── Render Graph Viewer
├── Console
└── Project Settings
```

Editor and Runtime must remain separate targets.

---

# 39. Editor ↔ Runtime Separation

Build targets:

```text
LAEEBEditor

LAEEBRuntime

LAEEBGame
```

A shipping game should not contain:

```text
Learning UI
Shader disassembly UI
Editor widgets
Agent tools
Research visualization
```

unless explicitly requested.

---

# 40. VFX Architecture

Directory:

```text
engine/vfx/
```

Initial path:

```text
CPU particles
      ↓
GPU particles
      ↓
Emitters
      ↓
Modules
      ↓
Renderer
```

Possible modules:

```text
Spawn
Lifetime
Velocity
Gravity
Color
Scale
Rotation
Noise
Collision
Attractor
Curl Noise
Flipbook
Trails
```

Eventually LAEEB can develop its own Niagara/VFX-Graph-style system.

---

# 41. GPU-Driven Rendering

Only begin once:

```text
RHI
Backends
Scene
Shader System
RenderGraph
```

are stable.

Features:

```text
GPU Scene
GPU Culling
Indirect Draw
Multi-Draw
Bindless Resources
Meshlets
Clustered Rendering
Instance compaction
LOD selection
```

Potential flow:

```text
Scene Data
 ↓
GPU Scene
 ↓
Compute Culling
 ↓
Visible Instances
 ↓
Indirect Arguments
 ↓
GPU Draw
```

---

# 42. Mesh Shader Research

LAB module:

```text
experimental/mesh/
```

Investigate:

```text
Meshlets
Task Shaders
Mesh Shaders
GPU LOD
Cluster Culling
Procedural Geometry
```

Do not make the standard renderer depend exclusively on mesh shaders.

Traditional vertex/index rendering must remain available.

---

# 43. Work Graph Research

Treat Work Graphs as experimental.

Possible use:

```text
Visibility
 ↓
Work Generation
 ↓
Material Processing
 ↓
Geometry Work
 ↓
Lighting
```

Backend capability detection must decide whether this path is usable.

---

# 44. Capability System

Because LAEEB supports multiple APIs and hardware generations, implement:

```text
GPUCapabilities
```

Example:

```cpp
struct GPUCapabilities
{
    bool bindless;
    bool meshShaders;
    bool rayTracing;
    bool workGraphs;
    bool sparseTextures;
    bool variableRateShading;
};
```

Then advanced features become capability-based.

---

# 45. Simulation Architecture

Directory:

```text
engine/simulation/
```

Do not start by attempting a complete EmberGen-class solver.

Development path:

```text
GPU Compute
 ↓
Particle Simulation
 ↓
2D Fluid
 ↓
3D Dense Fluid
 ↓
Pressure Projection
 ↓
Vorticity
 ↓
Sparse Grids
 ↓
Multigrid
 ↓
Volume Rendering
```

Your provided pedagogical material already gives a useful conceptual progression through Stable Fluids, pressure projection and vorticity confinement. fileciteturn0file0L113-L140

---

# 46. Fluid System

Later architecture:

```text
FluidDomain
VelocityField
DensityField
TemperatureField
PressureField
Obstacles
Emitter
Solver
```

Pipeline:

```text
Force Injection
 ↓
Advection
 ↓
Diffusion
 ↓
Pressure Solve
 ↓
Projection
 ↓
Vorticity
 ↓
Render
```

---

# 47. Fluid Solver Progression

Recommended order:

```text
Jacobi
 ↓
Red-Black / optimized iteration
 ↓
Multigrid experimentation
 ↓
Sparse representation
```

CPU implementations may remain as validation references.

---

# 48. Volume Rendering

Eventually provide:

```text
Dense Volume
Sparse Volume
VDB Import
Volume Texture
Raymarching
Blackbody Fire
Smoke Scattering
Shadowing
```

Sparse volume structures should live behind a generic volume interface.

---

# 49. Neural Rendering

Directory:

```text
engine/experimental/neural/
```

Neural systems must never be required by the base renderer.

Potential research:

```text
Neural Radiance Cache
Neural Denoising
Neural Materials
Neural Texture Compression
Neural Upscaling
Neural Lighting
Differentiable Rendering
```

Your source explicitly positions neural radiance caching and neural rendering as part of the advanced next-generation architecture rather than general game-engine plumbing. fileciteturn0file0L71-L79

---

# 50. Hybrid Rendering Philosophy

Do not structure LAEEB around:

```text
Neural replaces everything.
```

Instead:

```text
Rasterization
Ray Tracing
Compute
Neural
```

should be composable tools.

Example:

```text
Raster Primary Visibility
       +
Ray-Traced Sparse Samples
       +
Neural Indirect Lighting
       +
Temporal Reconstruction
```

---

# 51. Slang Integration

Slang should enter incrementally.

Stage 1:

```text
GLSL existing shaders
```

Stage 2:

```text
Shader compiler abstraction
```

Stage 3:

```text
Slang experimental shaders
```

Stage 4:

```text
Shared production shader libraries
```

Stage 5:

```text
Differentiable / neural shaders
```

This preserves LAEEB's educational GLSL pathway while opening the door to the Slang-oriented research material in the pedagogical model. fileciteturn0file0L29-L32

---

# 52. Shader Permutation System

Implement a formal permutation system.

Example:

```text
Material Features

NormalMap
Emission
AlphaTest
ClearCoat
Transmission
Skinning
Instancing
```

Instead of manually scattering:

```cpp
#ifdef FEATURE_X
```

across every shader.

Track:

```text
Feature definitions
Dependencies
Compilation
Caching
Variant IDs
Runtime selection
```

---

# 53. Shader Cache

Cache compiled shaders by:

```text
Source Hash
Compiler Version
Language
Target
Defines
Optimization
Backend
```

Example key:

```text
SHA256(
    source +
    target +
    permutation +
    compilerVersion
)
```

---

# 54. Hot Reload

Development builds should support:

```text
Shader change
 ↓
Recompile
 ↓
Validate
 ↓
Recreate Pipeline
 ↓
Continue Runtime
```

Compiler errors should not necessarily terminate the editor.

---

# 55. Profiling

LAEEB should provide:

```text
CPU Profiler
GPU Profiler
Memory Profiler
Render Pass Profiler
Draw Call Inspector
Shader Profiler
Asset Profiler
```

Later integrate external tools such as:

```text
RenderDoc
Nsight Graphics
PIX
```

where supported.

---

# 56. Performance HUD

Example:

```text
FPS               144
Frame              6.94 ms

CPU                2.31 ms
GPU                4.52 ms

Draw Calls         382
Triangles          4.2 M

VRAM               3.8 GB

Simulation         0.72 ms
Lighting           1.14 ms
Post               0.43 ms
```

---

# 57. Educational Profiler

LEARN mode should explain performance.

Example:

```text
Warning

High CPU submission cost.

Observed:
4,821 draw calls.

Likely bottleneck:
CPU → graphics API command submission.

Possible techniques:
Instancing
Batching
Indirect rendering
GPU-driven visibility
```

---

# 58. Automation Layer

Directory:

```text
engine/automation/
```

Do not make the engine depend directly on ChatGPT, Claude, Gemini, or another specific model.

Instead expose generic commands:

```text
LoadScene
SaveScene
CreateEntity
DeleteEntity
SetTransform
SetMaterial
CompileShader
RunSimulation
SetParameter
CaptureFrame
RunBenchmark
StartProfiler
RenderImage
```

---

# 59. Automation API

Potential API:

```text
LAEEB
 ↓
Automation Server
 ↓
JSON-RPC / REST / WebSocket
 ↓
External Tools
```

Example:

```json
{
  "command": "SetProperty",
  "entity": "FireSimulation",
  "component": "FluidEmitter",
  "property": "Temperature",
  "value": 1400
}
```

---

# 60. Agent Architecture

External systems:

```text
ChatGPT
Claude
Gemini
Local Model
Python Script
CI System
Research Agent
```

should all use the same automation API.

---

# 61. MAgArRO

MAgArRO becomes:

```text
plugins/MAgArRO/
```

rather than:

```text
engine/core/
```

The pedagogical source describes it as a multi-agent rendering optimization framework, so it belongs naturally in automation/research rather than the engine foundation. fileciteturn0file0L91-L99

Possible architecture:

```text
MAgArRO
   ↓
LAEEB Automation API
   ↓
Scene
Renderer
Simulation
Profiler
```

---

# 62. Plugin Architecture

Eventually support:

```text
LAEEB Plugin
│
├── Editor module
├── Runtime module
├── Asset importer
├── Renderer extension
└── Tool extension
```

Plugins should be able to register:

```text
Components
Systems
Editor panels
Importers
Render passes
Commands
```

---

# 63. Runtime Build

Shipping runtime:

```text
LAEEBRuntime
```

contains only required modules.

Example:

```text
Core
Platform
Scene
Renderer
Physics
Audio
Gameplay
Required assets
```

It should not automatically include:

```text
Shader Inspector
Learning layer
Research UI
AI Agents
Editor
Debug symbols
```

---

# 64. Build Profiles

Provide:

```text
Debug
Development
Profile
Shipping
```

Potential specialized target:

```text
Research
```

for LAB functionality.

---

# 65. Build Architecture

Possible CMake structure:

```text
LAEEB_Core
LAEEB_Platform
LAEEB_RHI
LAEEB_OpenGL
LAEEB_Vulkan
LAEEB_DX12
LAEEB_Renderer
LAEEB_Scene
LAEEB_Assets
LAEEB_Physics
LAEEB_Audio
LAEEB_VFX
LAEEB_Editor
LAEEB_Learning
LAEEB_Experimental
LAEEB_Automation
```

This prevents the entire repository from becoming one monolithic target.

---

# 66. Testing Architecture

Tests should be divided into:

```text
Unit
Integration
Rendering
Backend Conformance
Performance
Golden Image
Simulation
```

---

# 67. RHI Conformance Tests

Every backend should execute equivalent tests:

```text
Initialize Device
Create Buffer
Upload Buffer
Create Texture
Create Sampler
Compile Shader
Create Pipeline
Draw Triangle
Draw Indexed
Render Texture
Dispatch Compute
Readback
Present
```

---

# 68. Backend Golden Scene

Create one permanent test scene.

```text
LAEEB_BackendTest.scene
```

Contents:

```text
Triangle
Textured Cube
Normal-Mapped Mesh
Directional Light
Point Light
Transparent Material
Particle System
Render Texture
Post Process
```

Run it under:

```text
OpenGL
Vulkan
DX12
```

Compare outputs.

---

# 69. Shader Tests

Automatically verify:

```text
Compile success
Reflection
Resource binding
SPIR-V output
DXIL output
Expected failure diagnostics
Permutation cache
Hot reload
```

---

# 70. Render Graph Validation

Detect:

```text
Read before write
Invalid resource lifetime
Circular dependencies
Missing transition
Unsupported resource usage
```

---

# 71. Simulation Validation

CPU reference implementations may validate GPU solvers.

Example:

```text
CPU Result
   ↕
GPU Result
```

Compare with tolerance.

---

# 72. Performance Testing

Do not initially hardcode universal requirements such as:

```text
Fluid Solver < 2.6ms
```

because performance depends on:

```text
GPU
Resolution
Solver
Iteration count
Scene
Precision
```

Instead benchmark configurations.

Example:

```text
RTX 5060 Ti

128³
256³
512³
```

and record timings.

---

# 73. Capability-Based Testing

Example:

```text
if GPU supports mesh shaders:
    run MeshShaderTests

if GPU supports ray tracing:
    run RayTracingTests

if GPU supports required neural path:
    run NeuralTests
```

---

# 74. Documentation

Every major system should contain:

```text
Concept
Architecture
API
Example
Performance implications
Backend differences
```

This supports LAEEB's teaching identity.

---

# 75. Interactive Documentation

Eventually integrate:

```text
Documentation
 +
Engine Inspector
```

Example:

User clicks:

```text
Descriptor Set
```

LAEEB can show:

```text
Concept
 ↓
Vulkan implementation
 ↓
DX12 equivalent
 ↓
OpenGL equivalent
 ↓
Current frame usage
```

---

# 76. Development Roadmap

## Phase 0 — Repository Cleanup

Before architectural expansion:

```text
Audit current Vulkan code
Audit current OpenGL code
Remove duplicated utilities
Establish namespaces
Create CMake modules
Define coding conventions
```

---

# Phase 1 — Core Engine

Implement:

```text
Application
Engine loop
Window
Input
Time
Logging
Events
File system
Configuration
```

Milestone:

> LAEEB starts, opens a window and runs a stable engine loop without renderer-specific engine logic.

---

# Phase 2 — RHI Foundation

Implement:

```text
RenderDevice
Buffer
Texture
Sampler
Shader
Pipeline
CommandList
Swapchain
```

Milestone:

> Rendering API-independent interfaces compile.

---

# Phase 3 — OpenGL Reference Backend

Move existing OpenGL code behind RHI.

Milestone:

```text
RHI
 ↓
OpenGL
 ↓
Triangle
```

Then:

```text
Texture
Mesh
Camera
Basic Material
```

---

# Phase 4 — Vulkan Backend

Move current Vulkan implementation behind the same RHI.

Milestone:

```text
Same scene

OpenGL
   ↕
Vulkan
```

without changing scene code.

---

# Phase 5 — Shader System

Implement:

```text
Shader compiler abstraction
GLSL
Reflection
Diagnostics
Caching
Hot reload
```

Milestone:

> LAEEB can compile, reload, inspect and bind shaders through engine APIs.

---

# Phase 6 — Graphics Learning Tools

Implement:

```text
Graphics Inspector
Shader Inspector
API comparison
Compilation visualization
Resource viewer
```

Milestone:

> User can inspect a draw and understand what LAEEB executed underneath.

---

# Phase 7 — Scene + ECS

Integrate EnTT.

Implement:

```text
Entity
Components
Scene
Hierarchy
Camera
MeshRenderer
Lights
Serialization
```

Milestone:

> Build and save a real LAEEB scene.

---

# Phase 8 — Asset System

Implement:

```text
UUID
Metadata
Asset database
Texture importer
Mesh importer
Shader asset
Material asset
Scene asset
```

Milestone:

> Assets survive editor restart and load predictably.

---

# Phase 9 — Editor MVP

Implement:

```text
Scene View
Game View
Hierarchy
Inspector
Asset Browser
Console
```

Milestone:

> LAEEB becomes usable as an actual game-development environment.

---

# Phase 10 — Game Runtime

Implement:

```text
Runtime target
Scene loading
Input
Gameplay
Physics
Audio
Build / Launch
```

Milestone:

> Create and run a standalone game.

This milestone is critical.

At this point LAEEB is unquestionably a game engine.

---

# Phase 11 — Render Graph

Implement:

```text
Pass graph
Transient resources
Resource lifetime
Synchronization
Pass debugging
```

Milestone:

> Modern frame construction no longer depends on manually ordered renderer code.

---

# Phase 12 — DirectX 12

Implement DX12 backend.

Milestone:

```text
OpenGL
Vulkan
DX12
```

render the same backend test scene.

---

# Phase 13 — Material System

Implement:

```text
Material templates
Material instances
Parameters
Textures
Render state
Variant management
```

---

# Phase 14 — VFX System

Implement:

```text
GPU particles
Emitters
Modules
Flipbooks
Trails
Distortion
Collision
```

---

# Phase 15 — GPU-Driven Rendering

Implement:

```text
GPU Scene
Compute culling
Indirect draw
Bindless
Instance compaction
LOD
```

---

# Phase 16 — Slang

Introduce advanced Slang path.

Implement:

```text
Slang compiler
Reflection
SPIR-V target
DXIL target
Shader modules
Generics
Interfaces
```

Maintain GLSL/HLSL support.

---

# Phase 17 — Advanced Rendering

Explore:

```text
Meshlets
Mesh shaders
Task shaders
Ray tracing
Sparse resources
Work Graphs
Advanced GI
```

---

# Phase 18 — Fluid Simulation

Implement progressively:

```text
GPU compute primitives
2D fluid
3D fluid
Pressure projection
Vorticity
Multigrid research
Sparse volumes
Volume rendering
```

---

# Phase 19 — Neural Rendering

Experimental only.

Implement research prototypes such as:

```text
NRC
Neural Denoising
Neural Materials
Neural Reconstruction
```

---

# Phase 20 — Automation API

Expose:

```text
Scene manipulation
Parameter manipulation
Shader compilation
Rendering
Benchmarking
Profiling
Simulation control
```

---

# Phase 21 — Agent Plugins

Build:

```text
MAgArRO
AI Assistant
Automated optimization experiments
Research agents
```

on top of the generic automation API.

---

# 77. Near-Term Priority

Do **not** attempt this immediately:

```text
OpenGL
+
Vulkan
+
DX12
+
Slang
+
Fluid
+
Neural
+
AI Agents
```

at once.

The immediate sequence should be:

```text
CURRENT CODE

      ↓

CORE CLEANUP

      ↓

RHI

      ↓

OPENGL
REFERENCE BACKEND

      ↓

VULKAN
MODERN BACKEND

      ↓

SHADER SYSTEM

      ↓

GRAPHICS INSPECTOR

      ↓

SCENE + ECS

      ↓

ASSET SYSTEM

      ↓

EDITOR

      ↓

STANDALONE GAME

      ↓

RENDER GRAPH

      ↓

DX12

      ↓

ADVANCED SYSTEMS
```

---

# 78. Critical Architecture Rules

## Rule 1

**LAEEB is a game engine first.**

---

## Rule 2

Learning systems observe the engine.

They do not define engine behavior.

---

## Rule 3

Research systems extend the engine.

The engine must work without them.

---

## Rule 4

Graphics APIs are abstracted through RHI.

But LAEEB must allow users to inspect those abstractions.

---

## Rule 5

OpenGL remains a first-class educational/reference backend.

It is not simply a temporary compatibility layer.

---

## Rule 6

Vulkan is the primary explicit modern backend.

---

## Rule 7

DX12 becomes a first-class modern backend after RHI stability.

---

## Rule 8

GLSL remains supported.

Slang supplements the shader architecture rather than immediately replacing GLSL.

---

## Rule 9

Do not optimize architecture around speculative features.

Advanced systems must justify themselves through real engine requirements.

---

## Rule 10

Core systems must never depend on AI providers.

---

# 79. Final Architectural Model

```text
                             LAEEB ENGINE
                                   │
          ┌────────────────────────┼────────────────────────┐
          │                        │                        │
         PLAY                     LEARN                    LAB
          │                        │                        │
   Game Development         Graphics Education        Rendering R&D
          │                        │                        │
          └────────────────────────┼────────────────────────┘
                                   │
                             LAEEB EDITOR
                                   │
                                   ▼
                            GAME ENGINE LAYER
                                   │
     ┌──────────┬──────────┬───────┼───────┬──────────┬──────────┐
     │          │          │       │       │          │          │
    Scene      ECS       Assets  Physics Animation   Audio      VFX
                                   │
                                   ▼
                              RENDERER
                                   │
                            SCENE RENDERER
                                   │
                             RENDER GRAPH
                                   │
                                   ▼
                                  RHI
                                   │
                     ┌─────────────┼─────────────┐
                     │             │             │
                     ▼             ▼             ▼
                  OpenGL         Vulkan          DX12
                     │             │             │
                     └─────────────┼─────────────┘
                                   │
                                   ▼
                                  GPU


                    ───── INSPECTION LAYER ─────

                       Graphics Inspector
                        Shader Inspector
                       RenderGraph Viewer
                        Memory Inspector
                          Profiler

                                   │

                     "WHAT DID LAEEB DO?"


                     ───── EDUCATION LAYER ─────

                      Concepts + Explanations
                      API Mapping
                      Shader Compilation
                      GPU Architecture
                      Performance Reasoning

                                   │

                         "WHY DID IT DO IT?"


                      ───── RESEARCH LAYER ─────

                         GPU-Driven Rendering
                            Mesh Shaders
                             Work Graphs
                           Fluid Simulation
                           Sparse Volumes
                          Neural Rendering
                       Differentiable Shaders

                                   │

                         "WHAT CAN WE DO NEXT?"


                     ───── AUTOMATION LAYER ─────

                           LAEEB Commands
                                API
                                 │
               ┌─────────────────┼─────────────────┐
               │                 │                 │
              AI              Scripts             CI
               │
           MAgArRO
```

---

# 80. LAEEB Identity

LAEEB can be described as:

> **LAEEB is a modular multi-backend game engine built for gameplay, technical-art production, graphics education, and next-generation rendering research.**

A shorter product description:

> **Build the game. Understand the render. Experiment with what comes next.**

Or:

> **LAEEB Engine — Play. Learn. Build Beyond.**

---

# 81. Final Architectural Requirement

The following requirement should remain at the top of all future architectural decisions:

> **A game created with LAEEB must be able to build, package, launch, and run without the Learning, Neural Rendering, Research, or AI Automation layers enabled.**

Therefore the relationship is:

```text
                  LAEEB GAME ENGINE
                         │
              ┌──────────┼──────────┐
              ▼          ▼          ▼
            LEARN       LAB      AUTOMATE
```

not:

```text
Learn + Neural + AI
        ↓
      Engine
```

This preserves LAEEB as a true game engine while allowing it to become a powerful educational platform and rendering research environment.