# Shader Toolchain Research

تستهلك Vulkan ملفات SPIR-V، وليس HLSL أو Slang النصية مباشرة. لذلك يمكن استخدام Slang أو DXC كمترجم أمامي مع بقاء `VkShaderModule` هو واجهة التشغيل النهائية. توضح وثائق Slang الرسمية أن target `spirv` مناسب لـVulkan، وأن Slang يدعم targets متعددة تشمل D3D وVulkan وMetal. كما توضح وثائق Vulkan أن HLSL في Vulkan يمر عبر HLSL-to-SPIR-V، وأن `[[vk::binding]]` وregister/space يمكنهما تثبيت descriptor bindings.

المسار المعتمد للمشروع هو:

```text
unified_pbr.hlsl أو unified_pbr.slang
→ slangc -target spirv أو dxc -spirv
→ SPIR-V
→ VkShaderModule
```

مسارات DXIL وMSL تُنتج كـartifacts منفصلة للـbackends الأخرى، ولا تُمرر إلى Vulkan. يجب تثبيت binding contract صريح لكل set/binding، ومطابقة stage interfaces والمصفوفة/الـmatrix layout. كما ينبغي استخدام specialization constants أو pipeline variants للـMaterialFlags بدل تفعيل جميع الفروع في كل مادة.

## References

[1] [Slang Supported Compilation Targets](https://shader-slang.org/slang/user-guide/targets)

[2] [Compiling Code with Slang](https://shader-slang.org/slang/user-guide/compiling)

[3] [Vulkan Guide: HLSL in Vulkan](https://docs.vulkan.org/guide/latest/hlsl.html)

[4] [DXC HLSL to SPIR-V Feature Mapping](https://github.com/microsoft/DirectXShaderCompiler/blob/main/docs/SPIR-V.rst)
