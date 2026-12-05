# GPU Culling وWindows Build

## الترتيب المقترح

يُنفذ المسار قبل Radix Sort بهذه الصورة:

```text
Reset visibleCount
→ Frustum Culling
→ Hi-Z Occlusion Culling
→ visibility barrier
→ Radix Histogram/Scan/Scatter
→ Hierarchical Prefix Scan عند الحاجة
→ collision queries / Pyro particle processing
```

Frustum Culling رخيص نسبيًا؛ يفحص موضع الجسيم أو bounding sphere مقابل view-projection. أما Occlusion Culling فيستخدم Hi-Z depth pyramid. لكل جسيم يُحوّل المركز إلى screen space، ويُقرأ مستوى مناسب من Hi-Z، ثم يُرفض الجسيم إذا كان depth خلف القيمة المحافظة مع bias. بالنسبة إلى Pyro، يفضل cull للـvolume bricks أو tiles بدل كل voxel؛ ويجب استخدام bounds محافظة حتى لا تختفي أطراف الدخان بسبب temporal motion أو low-resolution depth.

## الحواجز

بعد culling يجب وضع buffer barrier من `VK_ACCESS_SHADER_WRITE_BIT` إلى `VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_SHADER_WRITE_BIT` قبل أن يقرأ Radix Sort قائمة IDs. عند وجود queue مستقلة، يجب إضافة timeline semaphore أو queue-family ownership transfer حسب buffer sharing mode. في النسخة الحالية أضيف تسجيل هذا المسار داخل `VulkanRenderer` عندما تكون buffers وHi-Z view مهيأة.

## حالة Radix وHierarchical Scan

أنشئت كائنات `GpuRadixSort` و`HierarchicalPrefixScan` وربطت نقاط تسجيلهما داخل دورة الإطار. ما يزال إنشاء descriptor sets وpipelines الخاصة بالفرز متعدد الـpasses وربط buffers الفعلية لكل مستوى من hierarchical scan يحتاج استكمالًا؛ لا ينبغي اعتبار وجود واجهة `record` وحده تنفيذًا GPU كاملًا.

## Windows EXE

البيئة الحالية Linux وتنتج ELF Linux executable، وليس Windows `.exe`. إنتاج Windows EXE يحتاج MinGW أو MSVC، GLFW/Vulkan loader ومكتبات Vulkan Windows، وربط shader/runtime assets. الحزمة تحتوي binary Linux في `build/sandbox` والمصدر الكامل؛ لا أقدم هذا الملف على أنه EXE Windows.
