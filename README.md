<p align="center">
  <img src="assets/icons/laeeb_icon.png" alt="LAEEB Engine Icon" width="128" />
</p>

# LAEEB Engine v1.1 (لعّيب)

> **A Simple Real-Time 3D Game Engine powered by DirectX 11 + HLSL, Jolt Physics, GPU 3D Pyro Volumetrics, Shared Neural Motion, and Hybrid Real-Time MAgArRO AI Rendering.**

[![Release](https://img.shields.io/badge/Release-v1.1.0-2EA8D6?style=flat-square)](https://github.com/ahmedossam/LAEEB-Engine/releases)
[![C++20](https://img.shields.io/badge/C%2B%2B-20-00599C?style=flat-square&logo=cplusplus)](https://isocpp.org/)
[![DirectX 11](https://img.shields.io/badge/Graphics-DirectX%2011%20%2B%20HLSL-107C10?style=flat-square)](https://learn.microsoft.com/en-us/windows/win32/direct3d11/atoc-dx-graphics-direct3d-11)
[![Jolt Physics](https://img.shields.io/badge/Physics-JoltPhysics%20v5.2-FF6F00?style=flat-square)](https://github.com/jrouwe/JoltPhysics)
[![Platform](https://img.shields.io/badge/Platform-Windows%20x64-0078D6?style=flat-square)](#quick-start-windows)

---

## About

**LAEEB Engine** is an independent C++20 3D game engine designed around three unified pillars:

| Pillar | Purpose |
|---|---|
| **Play** | Build and run real-time 3D scenes, physics, lighting, and playable games inside a clean studio editor. |
| **Learn** | Abstract graphics APIs **without hiding graphics programming** — inspect shaders, render passes, fluid solvers, and RL rewards live. |
| **Lab** | Prototype next-generation ideas: **GPU 3D Pyro Volumetrics**, **Shared Neural Motion** (Euphoria-style physics locomotion across bodies), and **MAgArRO** (Multi-Agent AI Scene Rendering). |

Built with **zero external runtime DLLs on Windows** (native Win32 + DirectX 11 + HLSL SM 5.0 via Windows SDK), LAEEB compiles cleanly out of the box with Visual Studio and CMake.

---

## Key Features Implemented

### Core Engine & DirectX 11 + HLSL Renderer
- **Native Win32 + DirectX 11 Backend** (`DX11Renderer`, `DX11OffscreenViewport`, `DX11SceneRenderer`) with automatic GPU adapter detection and Windows 11 Dark Title Bar.
- **2048×2048 Directional Soft Shadows** (3×3 PCF hardware comparison filtering in HLSL).
- **Live HLSL Shader Workbench** (`scene_mesh.hlsl`): edit HLSL shaders inside the editor and hot-reload with **F5** (safe fallback on compile errors).
- **Style Profiles**: 1-click switching between **Realistic**, **Cel / Anime**, **Pixel Retro**, and **Ink Wash** shading.
- **3D Modeling Primitives**: Cube, Sphere, Cylinder, Cone, Torus, Capsule, and Floor Grid (`+ Create` menu in Hierarchy).
- **Interactive 3D Viewport Gizmos & Custom Vector Icons**: drag X/Y/Z handles directly in the 3D viewport, orbit/pan/zoom camera, and switch workspaces (**Minimal Scene**, **VFX & Pyro Lab**, **Full Workbench**).
- **60 Hz Fixed-Timestep Core + Backend-Agnostic Render Graph**.

### Full GPU 3D Pyro Fluid Simulation & Volumetric Raymarching
- **9 HLSL Compute Shaders** (`assets/shaders/pyro/pyro_sim.hlsl`): 3D directional jet injection, buoyancy & fuel combustion, vorticity confinement curls, Jacobi pressure projection, trilinear semi-Lagrangian advection, and a coarse $16^3$ occupancy grid for empty-space skipping.
- **Volumetric Raymarcher** (`assets/shaders/pyro/pyro_raymarch.hlsl`): Beer-Lambert absorption, 6-step sun self-shadowing, Henyey-Greenstein forward scattering, blackbody fire emission, and stylized smoke/cloud modes.
- **Scene-Driven Emitter Control**: switch between **Campfire**, **Slow Flamethrower**, **Explosion**, and **Cloud**, adjust 3D **Wind**, or rotate the `PyroCloudVolume` entity to aim the flame live.

### Shared Neural Motion (Milestones 1–5)
- **Articulated 13-Joint Physics Humanoid** with **PD Joint Control** ($\tau = k_p(\theta_{\text{target}} - \theta) - k_d\dot{\theta}$), ground contacts, balance torque, push-impulse recovery, and ragdoll collapse.
- **Shared Morphology Conditioning**: swap body proportions live (**Average Human**, **Tall Athlete**, **Compact Heavy**) or spawn **3 differently proportioned humanoids** controlled by one shared locomotion controller.
- **Motion Clip Player & `.bvh` Importer**: built-in Walk, Jog, and Idle biomechanical clips plus standard `.bvh` motion capture loading.
- **Python RL Trainer & ONNX Exporter** (`training/neural_motion/`): PyTorch PPO Actor-Critic environment matching LAEEB’s exact skeleton and DeepMimic reward function, exporting `shared_motion_policy.onnx`.

### Built-In Playable Mini-Game: *Pyro Arena*
- Click **`Play Pyro Arena`** inside the Viewport toolbar.
- Steer your PD-physics neural-motion humanoid with **`W / A / S / D`** + **`Shift`** (sprint), collect floating golden energy orbs, and dodge the live sweeping 3D GPU flamethrower.

### MAgArRO Multi-Agent AI Scene Renderer
- **In-Editor MAgArRO Panel**: exports your live scene (`assets/exports/magarro_scene.json` — camera, lights, ECS meshes, humanoid bones, Pyro bounds), streams the **Master (Gemini) / Analyst (Claude) / Knowledge Base (GPT-4o) / Workers (GLM × 4) / Execution (Manus / `bpy`)** Blackboard discussion, and visualizes a **4×4 complexity-balanced tile auction**.
- **Local Python Service** (`tools/magarro/magarro_service.py`): converts the exported LAEEB scene into a ready-to-run headless **Blender Cycles (`bpy`)** script.

---

## Screenshots

> *Fresh DirectX 11 + Pro Dark Studio screenshots are being captured — add your captures to `docs/screenshots/` using the filenames below to showcase them here!*

| Editor Workbench & 3D Pyro Fire | Playable *Pyro Arena* Mini-Game |
| :---: | :---: |
| ![LAEEB Editor Workbench](docs/screenshots/editor_workbench.png)<br>*DirectX 11 + HLSL Pro Dark Studio UI, 2048px soft shadows & live GPU 3D Pyro* | ![Pyro Arena Mini-Game](docs/screenshots/pyro_arena.png)<br>*WASD PD-physics humanoid collecting orbs & dodging the live GPU flamethrower* |

| Shared Neural Motion (3 Humanoids) | MAgArRO Multi-AI Scene Renderer |
| :---: | :---: |
| ![Shared Neural Motion](docs/screenshots/neural_motion.png)<br>*One shared controller driving Average, Tall Athlete & Compact Heavy bodies* | ![MAgArRO AI Renderer](docs/screenshots/magarro_panel.png)<br>*Live multi-agent Blackboard discussion & 4×4 complexity-balanced tile grid* |

---

## Quick Start (Windows)

### Prerequisites
- Windows 10 / 11 (x64)
- Visual Studio 2022 or newer (C++ Desktop Development workload + CMake)
- *(Zero external SDK downloads required for the default DirectX 11 + HLSL build!)*

### Build & Run

```powershell
git clone https://github.com/ahmedossam/LAEEB-Engine.git
cd LAEEB-Engine

cmake -S . -B build-dx11 -DLAEEB_ENABLE_DX11=ON -DLAEEB_ENABLE_VULKAN=OFF
cmake --build build-dx11 --config Release --target sandbox

.\build-dx11\Release\LAEEB-Engine.exe
```

### Optional: Train & Export the Shared Neural Motion ONNX Policy

```powershell
cd training\neural_motion
pip install -r requirements.txt
python train_ppo.py --epochs 150
```

### Optional: Run the MAgArRO Blender Render Generator

```powershell
python tools\magarro\magarro_service.py
# Then render photorealistically with Blender:
blender --background --python assets\exports\render_blender.py
```

---

## Coming Soon & Roadmap

- [ ] **DirectX 12 Backend** behind `RHIDevice` (reusing the exact same HLSL shaders + optional Slang → HLSL/DXIL pipeline)
- [ ] **`.glb` / `.gltf` 3D Model & PBR Texture Loader** (`cgltf` + `stb_image`) with skeletal skinning in HLSL
- [ ] **ONNX Runtime (C++) Live Policy Inference** running trained `shared_motion_policy.onnx` models directly inside LAEEB at 60 Hz
- [ ] **AI Auto-Rigging / Invisible Rig Pipeline** (drop any raw humanoid `.glb` mesh and inherit the shared motion brain automatically)
- [ ] **GPU 3D Particle System** (HLSL compute sparks, embers, trails, and rain coupled with Pyro velocity fields)
- [ ] **3D Spatial Audio & Gameplay Scripting** (`miniaudio` + hot-reloadable scripts)
- [ ] **MAgArRO Live Cloud & Headless Blender Streaming** (live photorealistic tile preview streamed straight back into the LAEEB viewport)
- [ ] **Standalone Game Exporter** (package scenes & games built in LAEEB into standalone Windows `.exe` builds)

---

## Repository Structure

```text
LAEEB-Engine/
├── apps/sandbox/            # Main LAEEB Editor & Sandbox entry point
├── assets/
│   ├── scenes/              # Serialized .scene files
│   ├── shaders/             # HLSL SM 5.0 (scene_mesh, pyro_sim, pyro_raymarch) + optional Slang
│   └── exports/             # MAgArRO exported scene JSON & Blender scripts
├── engine/
│   ├── core/                # Application (60Hz fixed-step), EventBus, Log, Time, Memory, Config
│   ├── ecs/                 # Entity-Component-System Registry
│   ├── editor/              # Pro Dark ImGui panels, EditorIcons, 3D Gizmos, MAgArRO & Neural Motion Labs
│   ├── game/                # Built-in playable Pyro Arena mini-game
│   ├── platform/            # Native Win32 Window, Input & ImGuiLayer (DX11 + optional Vulkan)
│   ├── renderer/            # RenderGraph, RHI, DX11 Renderer / Shadows / GPU Pyro
│   ├── scene/               # Scene, Components, PrimitiveMesh (6 primitives), OrbitCamera
│   ├── shader/              # Native HLSL D3DCompile + optional Slang compiler
│   └── simulation/          # HumanoidCharacter (PD controller), MotionClip (.bvh), PyroSolver
├── training/neural_motion/  # Milestone 3: Python PyTorch PPO RL trainer & ONNX exporter
└── tools/magarro/           # MAgArRO local multi-agent orchestrator & Blender bpy generator
```

---

## Author

Built with passion by **[Ahmed Ossam](https://github.com/ahmedossam)** — exploring modern graphics programming, real-time volumetrics, shared neural character motion, and multi-agent AI rendering.
