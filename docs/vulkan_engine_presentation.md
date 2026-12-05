# Vulkan Engine — Architecture & GPU Simulation

## Cover
Vulkan Engine
بنية محرك ألعاب حديثة بأسلوب Hazel Engine مع GPU Particles وPyro Volumetrics
Manus AI · C++20 · Vulkan

## Slide 1
لماذا نبني المحرك بهذه الطريقة؟

- نريد فصلًا واضحًا بين Core وRenderer وSimulation وTools.
- نستخدم Vulkan للوصول إلى GPU synchronization وcompute وgraphics pipelines.
- نستلهم من Hazel فكرة أن المحرك ليس لعبة واحدة؛ بل منصة قابلة لإعادة الاستخدام.
- الهدف الأول: إطار صغير قابل للفهم، ثم توسعة تدريجية مبنية على profiling.

## Slide 2
الطبقات تحدد المسؤوليات

- **Core:** دورة الحياة، الزمن، الأحداث، logging.
- **Platform:** GLFW، النافذة، الإدخال، وsurface.
- **Renderer:** Vulkan instance، device، swapchain، command buffers، resources.
- **Simulation:** الجسيمات، الحقول الحجمية، والـsolvers.
- **Tools:** ImGui، debug views، GPU timing، وinspector.

## Slide 3
منطق المحرك منفصل عن Vulkan

- `Engine` يدير الحلقة ولا يعرف تفاصيل descriptor allocation.
- `ISolver` يوفر عقدًا موحدًا لـCPU reference وGPU solver.
- `VulkanRenderer` يحول بيانات المحاكاة إلى أوامر GPU.
- يمكن إضافة OpenGL backend لاحقًا دون إعادة كتابة نظام المحاكاة.

## Slide 4
حلقة الإطار: من الزمن إلى الشاشة

- نثبت المحاكاة على fixed timestep لتقليل عدم الاستقرار.
- ننتظر fence ثم نستخدم `vkAcquireNextImageKHR` للحصول على صورة swapchain.
- نسجل أوامر compute قبل render pass.
- نسجل الأوامر الرسومية، ثم ننهي render pass وننفذ submit وpresent.

## Slide 5
نظام الجسيمات يعمل كبيانات GPU

- كل جسيم يخزن position وvelocity وlife في `VkBuffer` من نوع storage buffer.
- compute shader يوزع العمل على مجموعات من 256 invocation.
- descriptor set في binding 0 يربط buffer بالـshader.
- push constants تمرر `dt` والتسارع وعدد الجسيمات لكل dispatch.

## Slide 6
Pyro هو حقول، وليس كائنات منفردة

- الشبكة Eulerian تخزن density وtemperature وfuel وvelocity.
- الحقول الأربعة تعيش في 3D images، وتستخدم كـstorage images.
- كل خلية تعالج بالتوازي في مجموعات `8×8×8`.
- دورة الحل: advection، buoyancy، combustion، dissipation، ثم visualization.

## Slide 7
Descriptor Sets تربط المحاكاة بالـGPU

- particle layout: storage buffer واحد.
- pyro layout: أربع storage images للكثافة والحرارة والوقود والسرعة.
- descriptor pool يخصص مجموعتي الموارد مرة واحدة.
- pipeline layout يجمع descriptor set layout مع push constant range.

## Slide 8
Ray Marching يحول الحقول إلى دخان ونار

- نطلق شعاعًا من الكاميرا لكل pixel ونحسب تقاطعه مع volume bounds.
- نقرأ density وtemperature على خطوات متتابعة داخل الصندوق.
- نستخدم alpha compositing لتجميع الامتصاص واللون.
- transfer function تقريبية تربط الحرارة بألوان اللهب، بينما الكثافة تتحكم في شفافية الدخان.

## Slide 9
أسلوب Hazel: طبقة موارد صغيرة وقابلة للتوسع

- نبدأ بـ`GpuSimulation` واضح بدل abstraction ضخم مبكرًا.
- كل مورد له lifetime صريح: buffer، image، view، descriptor، pipeline.
- نحتفظ بـCPU reference solver لاختبار الصحة قبل تحسين GPU.
- نضيف ECS والمحرر بعد ثبات renderer والمحاكاة، لا قبل ذلك.

## Slide 10
خطة التطوير التالية

- إضافة barriers وانتقالات layout بين compute وgraphics.
- إنشاء graphics pipeline فعلي لـRay Marching وربطه بـ3D sampled images.
- إضافة particle render pipeline وindirect draw.
- إضافة profiling وdebug slices وtemperature/density visualization.
- الانتقال لاحقًا إلى sparse أو adaptive grids بعد قياس الشبكة المنتظمة.

## Slide 11
الخلاصة

- البنية تفصل اللعبة عن المنصة، والرسم عن المحاكاة.
- Vulkan يعطي مسارًا موحدًا لـcompute وgraphics وsynchronization.
- الجسيمات وPyro يشتركان في نموذج: موارد GPU + descriptor sets + command recording.
- المحرك يبدأ صغيرًا مثل Hazel، لكنه مصمم ليتوسع إلى أدوات ومحاكاة إنتاجية.
