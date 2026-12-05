# SSR وVolumetric AO وGPU Uniform Grid

## SSR

يستخدم `assets/shaders/post/ssr_pyro.frag` depth وnormal وscene color لإعادة بناء موضع view-space وتتبع شعاع الانعكاس داخل الشاشة. عند العثور على تقاطع، تُمزج النتيجة مع اللون الأصلي. يضرب shader ثقة SSR في `exp(-density * pyroDensityScale)` حتى يحجب الدخان انعكاس البيئة تدريجيًا بدل ظهور انعكاس صلب فوق الحجم.

يُنشأ pass SSR عادة بعد opaque lighting وقبل Pyro composite أو ضمن composite موحد. يلزم إنشاء descriptor set يضم scene color/depth/normal وdensity 3D image، ثم استخدام `ScreenSpaceEffects::recordComposite` لتسجيل fullscreen triangle. يجب تنفيذ fallback إلى environment/sky reflection عندما يخرج الشعاع من الشاشة.

## Volumetric Ambient Occlusion

يستخدم `volumetric_ao.comp` ستة اتجاهات محلية حول كل voxel ويحوّل density إلى attenuation تقريبي. الناتج AO volume يمكن قراءته داخل Ray Marching، ثم ضرب ambient/in-scattering فيه. هذه التقنية ليست SSAO سطحيًا؛ إنها attenuation حجمي منخفض التكلفة، ولذلك لا ينبغي استخدامها بدل SSAO الخاص بـG-buffer.

## Uniform Grid Broad Phase

يتكون GPU broad phase من ثلاث مراحل:

| المرحلة | الوظيفة |
|---|---|
| Reset | تصفير `cellCounts` و`cellHeads` |
| Build | يحسب cell ID لكل جسيم ويزيد count ذريًا |
| Prefix scan | يحول counts إلى cell offsets |
| Scatter | يضع particle IDs داخل ranges مرتبة |

أضيف `GpuUniformGrid` لإنشاء buffers وdescriptor sets وpipelines لمرحلتي Build وScatter، مع `grid_build.comp` و`grid_scatter.comp`. قبل Build يجب تصفير counts، وبعد Build يجب تنفيذ prefix scan؛ يمكن تنفيذ scan بـGPU Blelloch أو hierarchical scan. لا يجوز تخطي هاتين المرحلتين لأن scatter يحتاج offsets صحيحة.

بعد اكتمال grid، يفحص collision solver الخلايا التي تتقاطع مع bounding volume للجسيم أو collider بدل مقارنة كل جسيم مع كل collider. التعقيد ينتقل تقريبيًا من `O(N × M)` إلى `O(N + K)`، حيث K عدد المرشحين الفعليين في الخلايا القريبة، مع اعتماد الأداء على توزيع الجسيمات وحجم الخلية.

## Barriers

بعد Build وقبل Scatter يلزم `VkBufferMemoryBarrier` من `VK_ACCESS_SHADER_WRITE_BIT` إلى `VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_SHADER_WRITE_BIT` في `VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT`. وبعد Scatter وقبل collision solver يستخدم حاجزًا من shader write إلى shader read. وفرت `ScreenSpaceEffects::transitionForCompute` و`transitionForFragment` نمطًا مختصرًا لانتقالات صور SSR وAO.

## قيود النسخة

تمت إضافة shaders وواجهات C++ وموارد pipeline، وتم التحقق من البناء والترجمة إلى SPIR-V. ما يزال دمج SSR وAO الكامل داخل VulkanRenderer يتطلب إنشاء images النهائية، render-pass/subpass أو dynamic-rendering attachments، descriptor pool مخصص، وprefix-scan pipeline للـUniform Grid. هذه العناصر يجب ربطها وفق swapchain والـG-buffer الفعليين بدل افتراض formats أو layouts غير موجودة.
