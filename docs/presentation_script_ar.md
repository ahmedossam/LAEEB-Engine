# نص العرض التقديمي: Vulkan Engine GPU Systems

## الغلاف

مرحبًا بكم. يشرح هذا العرض البنية الحسابية والرسومية لمحرك Vulkan يركز على محاكاة الجسيمات وPyro. سنبدأ من مشكلة التصادمات واسعة النطاق، ثم ننتقل إلى Uniform Grid وGPU Prefix Scan، وبعدها نربط النتائج بالإضاءة الحجمية وScreen Space Reflections. الفكرة الأساسية هي الفصل بين بيانات المحاكاة، موارد GPU، وpasses الرسومية، بحيث يمكن تحسين كل طبقة دون إعادة تصميم بقية المحرك.

## الشريحة 1: لماذا نحتاج Broad Phase؟

في المسار الساذج، يختبر كل جسيم كل collider. هذا يعني أن عدد الاختبارات يتناسب تقريبًا مع حاصل ضرب عدد الجسيمات في عدد الأجسام الصلبة. المشكلة ليست في collision response نفسه، بل في كمية المرشحين التي تصل إليه. Uniform Grid يحل هذه المشكلة بفرض locality مكانية: الجسيم لا يحتاج إلى معرفة الأجسام البعيدة عنه، بل يبحث في الخلية الحالية والخلايا المجاورة فقط. بهذه الطريقة يصبح broad phase مرحلة ترشيح قبل solver الدقيق، وليس بديلًا عن الاستجابة الفيزيائية.

انتقالًا إلى الشريحة التالية، سنرى كيف تتحول هذه الفكرة المكانية إلى فهرس GPU بسيط.

## الشريحة 2: Uniform Grid يحول الفضاء إلى فهارس

نحسب cell ID من موقع الجسيم بطرح أصل الشبكة، والقسمة على حجم الخلية، ثم أخذ floor وclamp. النتيجة رقم صحيح يمكن تخزينه في buffer. بعد ذلك يستخدم shader عملية atomicAdd لزيادة عدد الجسيمات داخل الخلية. اختيار cell size قرار مهم: إذا كانت الخلية كبيرة جدًا فستحتوي على مرشحين كثيرين، وإذا كانت صغيرة جدًا فستزداد إدارة الخلايا وفحص الجيران.

الميزة هنا أن البيانات أصبحت SoA-friendly ومناسبة للـCompute Shader. لكن counts وحدها لا تخبرنا أين تبدأ قائمة كل خلية؛ لذلك نحتاج Prefix Scan.

## الشريحة 3: Prefix Scan يبني حدود الخلايا

لدينا counts مثل: عدد الجسيمات في الخلية الأولى، ثم الثانية، وهكذا. نريد تحويلها إلى exclusive offsets. في Blelloch Scan توجد مرحلتان. في up-sweep نبني شجرة مجاميع متوازية، وفي down-sweep نستبدل الجذر بصفر وننشر الحدود الحصرية. الناتج يخبرنا أن قائمة كل خلية تبدأ من offset محدد.

بعد ذلك يستطيع Scatter كتابة particle ID في الموضع offset[cell] زائد رأس الكتابة الذري. النسخة الأساسية من shader تعمل داخل workgroup يصل إلى 1024 عنصرًا. للجداول الكبيرة لا يكفي workgroup واحد، ولذلك نحتاج Hierarchical Multi-pass Scan: نفحص blocks، ننتج block sums، نفحص block sums بشكل متكرر، ثم نضيف block offsets إلى النتائج المحلية.

## الشريحة 4: تدفق GPU الكامل للتصادم

هذا هو ترتيب Command Buffer. أولًا نصفر counts وheads. ثانيًا نبني cell IDs ونحسب counts. ثالثًا ننفذ Prefix Scan. رابعًا ننفذ Scatter لترتيب particle IDs داخل نطاقات الخلايا. وأخيرًا يقرأ collision solver الخلايا المجاورة ويفحص المرشحين الفعليين.

بين كل مرحلة وأخرى توجد Memory Barrier من shader write إلى shader read أو write. بدون هذه الحواجز قد يقرأ Scatter بيانات قديمة، أو قد يقرأ solver offsets قبل اكتمال scan. عند استخدام Async Compute منفصل، نضيف timeline semaphores وqueue ownership transfers بدل الاكتفاء بحاجز داخل queue واحدة.

## الشريحة 5: SSR يعكس البيئة خلف الدخان

SSR ليس طريقة لإظهار الدخان كسطح عاكس. هو pass للأجسام الصلبة التي لها color وdepth وnormal. نعيد بناء موضع view-space، ونطلق شعاع الانعكاس داخل screen space، ثم نبحث عن تقاطع مع depth buffer. إذا وجدنا تقاطعًا نأخذ لون المشهد من تلك النقطة.

تدخل Pyro هنا عبر transmittance. كلما زادت كثافة الدخان، تقل ثقة الانعكاس باستخدام عامل من نمط exp ناقص density. هذا يجعل السطح خلف الدخان أقل وضوحًا بدل ظهور انعكاس حاد فوق الحجم. وإذا خرج الشعاع من الشاشة نستخدم environment fallback.

## الشريحة 6: Volumetric AO يظلل داخل الحجم

SSAO السطحي يعتمد على depth وnormal ويعمل جيدًا مع الأجسام الصلبة. لكنه لا يصف حقيقة أن الدخان وسط مشارك للضوء. Volumetric AO يقرأ density field ويأخذ عينات محلية حول voxel. إذا كانت الكثافة مرتفعة في اتجاهات متعددة، نقلل ambient light عبر Beer-Lambert attenuation.

يُستخدم الناتج مع in-scattering وemission داخل Ray Marching. يجب ألا نضرب emission الحراري بقوة حتى لا تختفي النار؛ عادةً نخفض ambient وscattering بينما يبقى emission مرتبطًا بالحرارة والوقود. يمكن تنفيذ AO بدقة منخفضة ثم استخدام temporal accumulation لتقليل كلفته.

## الشريحة 7: Benchmark يجب أن يقيس GPU فعلًا

المقارنة الصحيحة لا تضع رقمًا واحدًا بلا سياق. نستخدم VkQueryPool من نوع timestamp، ونسجل زمن المسار الساذج، ثم Build وPrefix Scan وScatter وLocal Queries في مسار Uniform Grid. نقيس عدة أحجام من الجسيمات وعدة أعداد من colliders، ونختبر توزيعًا منتظمًا وآخر متجمعًا، لأن Uniform Grid يتأثر بشدة بالازدحام المكاني.

نزيل warm-up ونبلغ عن median وp95، ونفصل upload time عن GPU execution time. لم نضع أرقامًا مصطنعة في هذه النسخة؛ بيئة الاختبار الحالية تستخدم llvmpipe، كما أن التكامل الكامل لـVkQueryPool داخل renderer يحتاج ربطًا إضافيًا. الهدف هو أن يكون benchmark قابلًا لإعادة التشغيل على GPU فعلي.

## الشريحة 8: الخلاصة وخطة الإنتاج

البنية الحالية تفصل أربع أفكار. Uniform Grid يقلل مرشحي التصادم. Prefix Scan يحول counts إلى offsets. SSR يعالج انعكاس الأجسام الصلبة خلف الدخان. Volumetric AO يضيف حجبًا داخل density field. أضفنا كذلك shaders وواجهات C++ لمسار Radix Sort كخيار مكمل عندما نحتاج ترتيب particle keys أو cell IDs.

لشبكة 128×128×128، عدد الخلايا يتجاوز قدرة scan أحادي workgroup. الحل هو hierarchical scan متعدد المستويات: block scan، ثم scan على block sums، ثم add-block offsets. والخطوات الإنتاجية التالية هي ربط descriptor sets وpipelines بالكامل داخل renderer، إضافة prefix-scan levels المتكررة، ثم تشغيل benchmark على GPU حقيقي وقياس الفائدة بدل افتراضها.

## خاتمة شفوية

الخلاصة ليست أن Uniform Grid أو Radix Sort أفضل دائمًا. Uniform Grid ممتاز عندما نحتاج spatial queries محلية، بينما Radix Sort مفيد عندما نحتاج ترتيبًا عامًا مستقرًا أو إعادة استخدام keys في أكثر من pass. القرار الصحيح يعتمد على توزيع الجسيمات، عدد colliders، وتكلفة الذاكرة والحواجز. التصميم القابل للتوسع هو الذي يسمح بتبديل broad phase دون تغيير solver أو renderer.
