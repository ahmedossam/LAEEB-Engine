# تحسين GPU Particles وPyro في Vulkan

## 1. لماذا نحتاج Memory Barriers؟

أمر `vkCmdDispatch` لا يعني أن shader التالي يستطيع قراءة نتائج shader السابق تلقائيًا. يجب وصف dependency بين producer وconsumer من خلال stage masks وaccess masks، كما يجب نقل image layout عندما يتغير استخدام المورد.

في المسار الحالي، تكتب Compute Shaders حقول Pyro في `VK_IMAGE_LAYOUT_GENERAL`. قبل Ray Marching تُنفذ حواجز تنتقل إلى `VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL`:

```cpp
vkCmdPipelineBarrier(
    commandBuffer,
    VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
    VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
    0,
    0, nullptr,
    0, nullptr,
    imageBarrierCount,
    imageBarriers);
```

يستخدم الحاجز `srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT | VK_ACCESS_SHADER_READ_BIT` و`dstAccessMask = VK_ACCESS_SHADER_READ_BIT`. وفي بداية الإطار التالي تُعاد الحقول إلى `GENERAL` قبل compute. هذا يمنع القراءة من layout غير صحيح ويضمن visibility لكتابات Pyro.

## 2. حواجز storage buffers للجسيمات

إذا كان compute shader يحدث `VkBuffer` ثم يستخدمه graphics pipeline كـvertex أو storage buffer، نضيف `VkBufferMemoryBarrier`:

```cpp
VkBufferMemoryBarrier barrier{VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER};
barrier.srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT;
barrier.dstAccessMask = VK_ACCESS_VERTEX_ATTRIBUTE_READ_BIT;
barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
barrier.buffer = particleBuffer;
barrier.offset = 0;
barrier.size = VK_WHOLE_SIZE;

vkCmdPipelineBarrier(
    commandBuffer,
    VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
    VK_PIPELINE_STAGE_VERTEX_INPUT_BIT,
    0, 0, nullptr, 1, &barrier, 0, nullptr);
```

لا ينبغي استخدام `VK_PIPELINE_STAGE_ALL_COMMANDS_BIT` أو `VK_ACCESS_MEMORY_READ_BIT` كحل عام؛ فهي تخفي dependency الحقيقية وقد تزيد stalls.

## 3. Async Compute

Async Compute يعني تسجيل compute workloads في queue تدعم `VK_QUEUE_COMPUTE_BIT` مستقلة عن graphics queue. لا يصبح المسار أسرع تلقائيًا؛ الفائدة تظهر عندما يكون compute قادرًا على التداخل مع عمل رسومي مستقل، وتوجد queue family مناسبة، ولا يحتاج compute والgraphics إلى نفس المورد في اللحظة نفسها.

التصميم المقترح هو:

| المرحلة | Queue | المورد | التزامن |
|---|---|---|---|
| Particle update | Compute queue | particle storage buffer | signal semaphore `particlesReady` |
| Pyro advection/buoyancy | Compute queue | 3D storage images | signal semaphore `pyroReady` |
| Opaque scene | Graphics queue | swapchain/depth | يمكن أن يتداخل مع compute |
| Volume pass | Graphics queue | density/temperature sampled images | ينتظر `pyroReady` |

عند اختلاف queue families يجب إضافة ownership transfer barriers باستخدام `srcQueueFamilyIndex` و`dstQueueFamilyIndex`. أما إذا كانت graphics وcompute من العائلة نفسها، يمكن غالبًا استخدام queue ثانية من العائلة نفسها مع synchronization أبسط.

## 4. Semaphore timeline أفضل من fence لكل dispatch

للمسار المستمر، تُفضل timeline semaphore لتتبع قيمة simulation tick بدل إنشاء semaphore ثنائي لكل عملية:

```cpp
VkTimelineSemaphoreSubmitInfo timeline{VK_STRUCTURE_TYPE_TIMELINE_SEMAPHORE_SUBMIT_INFO};
uint64_t signalValue = simulationTick + 1;
timeline.signalSemaphoreValueCount = 1;
timeline.pSignalSemaphoreValues = &signalValue;
submit.pNext = &timeline;
```

تستخدم graphics queue قيمة الانتظار نفسها لضمان أن Pyro field أصبح مرئيًا قبل Ray Marching. يجب أن تبقى كل قيمة monotonic وأن تستخدم ring-buffer من الموارد إذا احتاج compute إلى الكتابة بينما graphics ما زال يقرأ الإطار السابق.

## 5. قياس الأداء

قبل اختيار Async Compute يجب قياس GPU timestamps حول advection وbuoyancy وray marching وparticle dispatch. إذا كان Ray Marching يستهلك معظم وقت fragment، فلن يؤدي نقل particles إلى queue ثانية إلى تحسين محسوس. كما يجب مراقبة bandwidth الخاص بقراءة 3D textures، لأن تقليل الدقة أو step count قد يكون أكثر فاعلية من زيادة التوازي.

المسار الحالي يطبق compute-to-graphics image barriers داخل command buffer نفسه. الخطوة التالية للإنتاج هي فصل compute submission في queue مستقلة، ثم إضافة timeline semaphores وqueue ownership transfers بعد قياس hardware الفعلي.

## 6. Adaptive Ray Marching

الخطوة الثابتة تهدر العينات في الفراغ، لأن كثيرًا من الأشعة تمر عبر خلايا density قريبة من الصفر. المسار المضاف إلى shader يحسب `activity` من الكثافة وفرقها عن العينة السابقة، ثم يختار خطوة كبيرة في المناطق الهادئة وخطوة صغيرة قرب حدود الدخان واللهب:

```glsl
float densityGradient = abs(density - previousDensity);
float activity = clamp(max(density, temperature * temperatureScale)
                       + densityGradient * 2.0, 0.0, 1.0);
float adaptiveStep = mix(baseStep * 3.0, baseStep * 0.55, activity);
distanceAlongRay += adaptiveStep;
```

يمكن تحسين ذلك أكثر باستخدام min/max density bricks أو occupancy grid منخفضة الدقة. عند معرفة أن brick كاملًا فارغ، يمكن القفز مباشرة إلى نهايته بدل تنفيذ samples داخله. أما عند وجود gradient حاد، فيُخفض step size لتجنب فقدان حواف اللهب.

## 7. Early Ray Termination

بعد تراكم لون وشفافية كل عينة، تمثل `transmittance` مقدار الضوء المتبقي. عندما تصبح صغيرة جدًا، لن يغير باقي الحجم النتيجة المرئية بدرجة مفيدة:

```glsl
transmittance *= 1.0 - alpha;
if (transmittance < 0.015) {
    break;
}
```

اختيار threshold يعتمد على الدقة المطلوبة. قيمة أعلى تقلل الزمن لكنها قد تقطع هالات النار الضعيفة، بينما قيمة أقل تحافظ على التفاصيل وتزيد عدد العينات. يفضل تعديلها مع `densityScale` وtone mapping حتى لا يتغير المظهر بطريقة غير متوقعة.

| التقنية | ما الذي توفره | الخطر |
|---|---|---|
| Adaptive step | عينات أقل في الفراغ والمناطق الهادئة | banding إذا كبرت الخطوة أكثر من اللازم |
| Early termination | حذف الذيل المعتم من الشعاع | فقدان glow خافت خلف منطقة كثيفة |
| Empty-space skipping | قفز فوق bricks الفارغة | تكلفة occupancy structure وتحديثه |
| Temporal reprojection | إعادة استخدام عينات الإطار السابق | ghosting عند الحركة السريعة |

التوليفة العملية هي استخدام adaptive step محافظ، وearly termination بقيمة صغيرة، ثم إضافة empty-space skipping فقط بعد قياس GPU timestamps. يجب أن يبقى `maxSteps` حدًا أمنيًا لمنع الأشعة الشاذة من استهلاك وقت غير محدود.

## 8. Async Compute في النسخة الحالية

أضيف `AsyncComputeContext` لإنشاء queue compute مستقلة عند توفر queue family لا تحتوي على graphics، وإنشاء timeline semaphore بقيم monotonic، وcommand pool مستقل، وواجهات ownership release/acquire للصور. على جهاز llvmpipe الحالي لا تظهر queue family compute مستقلة، لذلك يبقى السياق غير فعال ويحدث fallback آمن بدل محاولة إنشاء queue غير موجودة.

هذا التفصيل مهم: وجود كود Async Compute لا يعني أن الجهاز الحالي يستطيع التداخل الحقيقي. التفعيل الكامل يحتاج تسجيل compute command buffer في `AsyncComputeContext::commandPool()`، إرسال قيمة timeline، ثم جعل graphics submit ينتظر القيمة عبر `VkTimelineSemaphoreSubmitInfo`، مع تنفيذ ownership release في compute وownership acquire في graphics عندما تختلف queue families.
