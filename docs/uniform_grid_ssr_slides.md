## Cover
# Vulkan Engine GPU Systems
### Uniform Grid, Prefix Scan, SSR & Volumetric AO
عرض معماري تقني

## Slide 1
# لماذا نحتاج Broad Phase؟
- الفحص الساذج يختبر كل جسيم مع كل collider: `O(N × M)`.
- Uniform Grid يحول المشكلة إلى خلايا محلية وقوائم مرشحين.
- الهدف هو تقليل الاختبارات الدقيقة قبل collision solver.

## Slide 2
# Uniform Grid يحول الفضاء إلى فهارس
- كل جسيم يتحول إلى `cellId` من position وcell size.
- `cellCounts` يحصي الجسيمات في كل خلية باستخدام atomicAdd.
- حجم الخلية يجب أن يطابق تقريبًا نطاق التصادم.

## Slide 3
# Prefix Scan يبني حدود الخلايا
- Blelloch exclusive scan يحول counts إلى offsets.
- كل workgroup يعالج حتى 1024 عنصرًا في النسخة الأساسية.
- Scatter يستخدم `offset[cell] + atomicAdd(head[cell], 1)` لكتابة particle IDs.
- يجب تنفيذ reset وbarriers وprefix scan قبل collision queries.

## Slide 4
# تدفق GPU الكامل للتصادم
- Reset counts وheads.
- Build cell IDs وcounts.
- Prefix Scan لإنتاج cell offsets.
- Scatter إلى sorted particle IDs.
- Collision solver يفحص الخلايا المجاورة فقط.

## Slide 5
# SSR يعكس البيئة خلف الدخان
- SSR يستخدم color/depth/normal من opaque pass.
- Ray marching في screen space يبحث عن تقاطع مع depth buffer.
- كثافة Pyro تخفض reflection confidence عبر transmittance.
- عند الخروج من الشاشة نستخدم environment fallback.

## Slide 6
# Volumetric AO يظلل داخل الحجم
- AO الحجمي يُحسب من density field وليس من surface normals.
- عينات محلية حول voxel تنتج attenuation تقريبيًا.
- يستخدم مع in-scattering وemission، بينما SSAO يبقى للأجسام الصلبة.
- يمكن خفض دقته واستخدام temporal accumulation.

## Slide 7
# Benchmark يجب أن يقيس GPU فعلًا
- Naive: زمن `N × M` collision checks.
- Grid: Build + Prefix Scan + Scatter + local queries.
- القياس الصحيح يستخدم Vulkan timestamp queries وmedian/p95.
- النسخة الحالية تجهز الكود والبروتوكول؛ لا توجد أرقام مصطنعة لأن بيئة الاختبار llvmpipe.

## Slide 8
# الخلاصة وخطة الإنتاج
- Prefix Scan يربط Uniform Grid من counts إلى offsets.
- SSR مناسب للسطوح الصلبة خلف Pyro، لا للدخان كسطح عاكس.
- Volumetric AO يكمل shadowing وin-scattering داخل الحجم.
- الخطوات التالية: hierarchical scan، VkQueryPool integration، وG-buffer passes كاملة.
