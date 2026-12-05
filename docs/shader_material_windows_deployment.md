# Slang Hot Reload, Substance Materials, and Windows Deployment

## Slang shader hot reload

`ShaderHotReload` watches the Slang source file and the generated SPIR-V outputs. `MaterialPipelineCache::pollHotReload()` is called from `VulkanRenderer::beginFrame()` after the current frame fence has completed. When the source is newer than the output, the configured `slangc` executable compiles a temporary SPIR-V file. The temporary file is renamed into place only after compilation succeeds, then `vkDeviceWaitIdle` is used before all cached graphics pipelines are destroyed. The next `get(flags)` call creates a pipeline from the new shader modules.

The default source is `assets/shaders/material/unified_pbr.slang`, while outputs are `build/shaders/unified_pbr.slang.vert.spv` and `build/shaders/unified_pbr.slang.frag.spv`. Set `SLANGC_PATH` to the Windows `slangc.exe` path for deployed builds.

This design intentionally performs compilation at a frame boundary. It is simple and safe for an editor prototype. A production editor can move `ShaderHotReload::poll()` to a worker thread and publish a completed SPIR-V artifact through a lock-free queue; Vulkan object creation and destruction should still occur on the render thread after waiting for in-flight frames.

## Unified PBR descriptor sets

The Slang shader uses three descriptor sets:

| Set | Binding | Resource | Owner |
|---:|---:|---|---|
| 0 | 0 | `CameraData` uniform buffer | Renderer camera system |
| 1 | 0 | `MaterialData` uniform buffer | Material instance system |
| 2 | 0 | Base-color texture and sampler | `MaterialDescriptorPool` |
| 2 | 1 | Normal/metal-roughness fallback texture and sampler | `MaterialDescriptorPool` |

`MaterialPipelineCache` now builds its pipeline layout in the same order: camera layout, material-data layout, and the texture layout exposed by `MaterialDescriptorPool`. A draw path should obtain the variant with `get(material.flags)` and call `bind(commandBuffer, flags, cameraSet, materialDataSet, material)`. The current shader intentionally exposes a small base interface; adding normal, metallic-roughness, AO, and emissive maps means extending set 2 and the Slang shader together, while preserving the set numbers.

## Windows packaging

Build the native packaging utility with:

```bash
cmake --build build --target package_windows
```

Run it from the project root or pass explicit source and destination directories:

```bash
./build/package_windows /path/to/vulkan-engine /path/to/vulkan-engine/dist/windows
```

For a MinGW cross-build, make sure `cmake`, `x86_64-w64-mingw32-gcc`, `x86_64-w64-mingw32-g++`, Vulkan Windows SDK files, and the Windows GLFW library are available. The utility invokes a Release CMake build, copies `sandbox.exe`, plugin DLLs, assets, SPIR-V files, MinGW runtime DLLs, and `vulkan-1.dll`, and optionally copies `slangc.exe` when `SLANG_WINDOWS_BIN` points to its directory.

The resulting directory is self-contained with respect to the engine files, but the target Windows machine still needs a Vulkan-capable GPU driver. A Linux MinGW build cannot validate presentation on a Windows GPU; that final verification must happen on Windows.
