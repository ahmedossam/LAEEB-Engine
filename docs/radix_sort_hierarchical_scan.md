# GPU Radix Sort وHierarchical Prefix Scan

## Radix Sort كبديل أو مكمل

يستخدم LSD Radix Sort مفاتيح 32-bit على أربع بتات في كل pass. لكل pass يُبنى histogram من 16 خانة، ثم تُحوّل الخانات إلى offsets عبر Prefix Scan صغير، وبعد ذلك يكتب scatter مفاتيح الجسيمات وIDs في ping-pong buffers. بعد ثمانية passes تصبح المفاتيح مرتبة بالكامل.

Radix Sort مناسب عندما نحتاج ترتيب particle IDs حسب cell key أو Morton key، أو عندما تريد passes متعددة إعادة استخدام القائمة المرتبة. Uniform Grid أكثر مباشرة عندما نحتاج فقط query للخلايا المجاورة، بينما Radix Sort يدفع كلفة ترتيب كاملة لكنه ينتج ranges مرتبة قابلة لإعادة الاستخدام. يمكن دمجهما: Radix Sort يرتب cell keys، ثم Uniform Grid يستخدم boundaries الناتجة بدل atomic heads.

الـshaderان المضافان هما `radix_histogram.comp` و`radix_scatter.comp`. واجهة C++ هي `GpuRadixSort.hpp/.cpp`. هذه الواجهة تحدد ترتيب passes وping-pong resources؛ ربط descriptor sets الفعلي يجب أن يستخدم buffers التي يملكها renderer، لأن ownership وmemory allocation مرتبطان بالجهاز والـqueue الحالية.

## Hierarchical Scan لشبكة 128×128×128

الشبكة تحتوي على 2,097,152 خلية. لا يمكن تشغيل Blelloch scan أحادي workgroup لكل الخلايا. في المستوى الأول تقسم القيم إلى blocks من 1024 عنصرًا. كل block ينتج offsets محلية وblock sum. بعد ذلك تُمسح block sums نفسها في مستوى أعلى، وتكرر العملية حتى يصبح لدينا block واحد. ثم تُضاف offsets العليا إلى كل نتيجة محلية عبر `scan_add_blocks.comp`.

لـ2,097,152 عنصرًا يكون المستوى الأول 2048 block sums، ثم يحتاج المستوى الثاني إلى blockين، ثم المستوى الثالث إلى block واحد. قبل كل pass نستخدم buffer barriers من shader write إلى shader read/write. وعند تنفيذ المستويات على Async Compute يمكن استعمال timeline semaphore واحد بقيم متزايدة، مع الانتظار بين المستوى السابق واللاحق.

## قيود مهمة

الكود الحالي يضيف shaders وواجهات C++ وترتيب التنفيذ، وقد نجح بناؤه وترجمة shaders إلى SPIR-V. ربط descriptor sets وallocation وmulti-level dispatch بالكامل يحتاج دمجًا مباشرًا داخل `VulkanRenderer` وب buffers فعلية لكل مستوى. لا ينبغي إخفاء هذه الخطوة خلف API وهمية، لأن حجم buffers، memory type، queue family، وbarriers كلها تؤثر في صحة التنفيذ والأداء.
