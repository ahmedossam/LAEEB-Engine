# Asset Management and Pyro Lighting

## Asset Manager غير المتزامن

يحتوي المشروع على `engine/assets/AssetManager.hpp` و`AssetManager.cpp`. يستخدم المدير مسارًا canonical لكل ملف كي لا يُحمّل الأصل نفسه مرتين، ويحتفظ بـ`shared_future` في cache. الواجهة تُرجع future يمكن للمحرك أو المحرر أو renderer مشاركته:

```cpp
auto shaderFuture = assets.loadShaderAsync("build/shaders/pyro_raymarch.frag.spv");
auto textureFuture = assets.loadTextureAsync("assets/textures/fire.png");

// لا نحجب حلقة اللعبة أثناء التحميل.
if (shaderFuture.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
    auto shader = shaderFuture.get();
    // إنشاء VkShaderModule على render thread.
}
```

التحميل من القرص وفك ضغط الصورة يحدثان خارج render thread. أما إنشاء `VkShaderModule` و`VkImage` ورفع staging buffer فيجب تنظيمه على render thread أو عبر upload queue مع timeline semaphore؛ فـAsset Manager لا يمرر Vulkan handles مباشرة حتى لا يربط IO بعمر موارد GPU.

## Shadow Mapping لـPyro

أفضل baseline هو shadow map من light space، مع depth-only pass قبل volume pass. نرسم occluders الصلبة إلى depth image، ثم يحول Ray Marching موضع العينة إلى light clip space ويقرأ shadow map عبر `sampler2DShadow`. للدخان نفسه يمكن إضافة self-shadow تقريبي: نسير من عينة الحجم باتجاه الضوء بعدد قليل من الخطوات ونراكم optical depth.

المسار الإنتاجي المقترح هو:

| المرحلة | الناتج |
|---|---|
| Light camera | `lightViewProjection` وfrustum مناسب للحجم |
| Depth pass | depth image وcomparison sampler |
| Volume sample | density وtemperature من 3D images |
| Shadow lookup | shadow map أو froxel shadow volume |
| Lighting | Beer-Lambert extinction + in-scattering + emission |

في المشاهد ذات ضوء شمسي يمكن استخدام cascaded shadow maps. أما ضوء النار المحلي فيناسبه cubemap shadow أو point-light shadow atlas. يجب تجنب جعل كل Ray March sample ينفذ shadow-map lookup عالي التكلفة دون filtering أو cache.

## Volumetric Lighting

يُحسب الضوء داخل الحجم من ثلاث كميات: extinction الناتج من density، emission الناتج من temperature، وin-scattering الناتج من اتجاه الضوء وphase function. صيغة عملية مبسطة لكل عينة هي:

```text
transmittance *= exp(-density * sigma_t * step)
inScattering += transmittance * density * sigma_s * phase * lightColor * step
emission += transmittance * blackbody(temperature) * emissiveScale * step
```

يستخدم shader `pyro_volumetric_lighting.comp` حقلًا إضافيًا `lightingField` وshadow volume، بينما يمكن للـRay Marching fragment shader قراءة lighting field مع density وtemperature. يفضل حساب lighting field على compute عندما تكون الإضاءة متعددة أو عندما نحتاج إعادة استخدام الضوء في أكثر من pass.

## تحسين الجودة والأداء

يجب استخدام `Beer-Lambert` بدل alpha عشوائي حتى تبقى الكثافة متماسكة عند تغيير step size. يمكن تخفيض shadow samples في المناطق منخفضة الكثافة، واستخدام adaptive stepping، ووقف الشعاع عندما تصبح transmittance قريبة من الصفر. كما يمكن تخزين shadow volume بدقة أقل من density volume ثم upscale مع filtering.

لا ينبغي إدخال shadow map وvolumetric lighting في نفس pass دون قياس. المسار العملي هو depth pass واحد، compute lighting field اختياري، ثم Ray Marching pass يقرأ الموارد عبر descriptor sets وMemory Barriers واضحة.

## مراجع تقنية

[1]: https://developer.nvidia.com/gpugems/gpugems3/part-v-physics-simulation/chapter-30-real-time-simulation-and-rendering-3d-fluids "GPU Gems 3: Real-Time Simulation and Rendering of 3D Fluids"

[2]: https://developer.nvidia.com/gpugems/gpugems/part-iii-materials/chapter-14-shadows "GPU Gems: Shadow Algorithms"

[3]: https://learnopengl.com/Advanced-Lighting/Shadows/Shadow-Mapping "LearnOpenGL: Shadow Mapping"
