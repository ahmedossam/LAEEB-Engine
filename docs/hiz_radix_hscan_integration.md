# Hi-Z Depth Pyramid ودمج Radix Sort وHierarchical Scan

## Hi-Z Depth Pyramid

يُنشأ Hi-Z كـ`VkImage` من نوع `VK_FORMAT_R32_SFLOAT` مع `mipLevels = floor(log2(max(width,height))) + 1`. المستوى صفر يأخذ depth attachment بعد اكتمال depth pass. لكل مستوى تالٍ ينفذ `hiz_downsample.comp` ويقرأ أربعة texels من المستوى السابق ثم يكتب reduction إلى المستوى الحالي.

يجب إنشاء `VkImageView` منفصل لكل mip level، لأن كل dispatch يقرأ mip سابقًا ويكتب mip لاحقًا. قبل dispatch المستوى الأول، ينتقل المصدر من `DEPTH_STENCIL_ATTACHMENT_OPTIMAL` إلى `SHADER_READ_ONLY_OPTIMAL`، والهدف إلى `GENERAL`. بعد dispatch يوضع image barrier من `GENERAL` write إلى `SHADER_READ_ONLY_OPTIMAL` read، ثم يكرر المسار للمستوى التالي. في نهاية البناء يبقى آخر mip جاهزًا للـHi-Z queries.

لـstandard reversed-Z depth يمكن استخدام max reduction بدل min reduction. يجب اختيار reduction بما يتوافق مع convention الكاميرا؛ الخطأ هنا يؤدي إلى قبول أو رفض جسيمات بصورة معكوسة.

## Radix Sort resources

`GpuRadixSort::initialize` ينشئ layout للهستوغرام بربط keys وhistogram، وlayout للـscatter بربط keys وvalues وbinOffsets وbinHeads وoutKeys وoutValues. ينشئ descriptor pool، يخصص setين، يكتب `VkDescriptorBufferInfo`، ثم يبني pipeline layout مع push constants `{count, shift}` ويحمل:

```text
radix_histogram.comp.spv
radix_scatter.comp.spv
```

كل pass من أربعة bits يسجل histogram dispatch، حاجز compute، scatter dispatch، ثم حاجزًا ثانيًا. للإنتاج، يجب تصفير histogram وbinHeads في command buffer قبل كل pass، وتنفيذ Prefix Scan على histogram ذي 16 عنصرًا، ثم تبديل ping-pong descriptors بين passes. لا يكفي استخدام global atomic head إذا كانت الاستقرارية stable sort مطلوبة لكل block؛ عندها نحتاج block histograms وexclusive offsets لكل block.

## Hierarchical Prefix Scan resources

`HierarchicalPrefixScan::initialize` ينشئ block layout بثلاثة buffers: input، output، وblockSums. وينشئ add layout بربط output وblockOffsets. يبني pipeline من `scan_block.comp.spv` وpipeline من `scan_add_blocks.comp.spv`.

لعدد `N`، المستوى الأول يطلق `ceil(N/1024)` workgroups. بعد ذلك يجب إعادة استخدام نفس class recursively لمسح blockSums، مع buffer مستقل لكل مستوى أو allocator دائري. في شبكة 128³:

```text
2,097,152 values → 2,048 block sums → 2 block sums → 1 block sum
```

بعد اكتمال scan الأعلى، تسجل add-block passes من المستوى الأعلى إلى الأسفل. بين كل pass وآخر نستخدم `VkMemoryBarrier` من shader write إلى shader read/write. في Async Compute نستخدم timeline semaphore بدل انتظار CPU.

## ترتيب Vulkan command flow

```text
Depth pass
→ image barrier إلى Hi-Z mip 0
→ Hi-Z mip generation passes
→ particle culling reads final Hi-Z
→ buffer barrier
→ Radix histogram
→ scan 16 bins
→ Radix scatter
→ hierarchical scan عند الحاجة
→ collision queries
```

النسخة الحالية تحتوي على shader Hi-Z وتنفيذ descriptor/pipeline فعليًا لـRadix وblock/add scan، ونجح بناؤها وترجمة SPIR-V. ما يزال ربط mip image views الفعلية من depth attachment، تصفير histogram/heads، وrecursive level descriptors يحتاج تمرير موارد renderer الفعلية؛ لا ينبغي إنشاء هذه الموارد على صور أو buffers وهمية.
