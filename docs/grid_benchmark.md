# Uniform Grid GPU Benchmark

## المقارنة

يقارن benchmark بين مسارين داخل Vulkan باستخدام timestamp queries على نفس command submission ونفس عدد الجسيمات:

| المسار | العمل |
|---|---|
| Naive | فحص كل جسيم مع كل collider، أي تقريبًا `N × M` مرشحًا |
| Uniform Grid | Build IDs → Blelloch Prefix Scan → Scatter → فحص الخلايا المجاورة |

يجب قياس كل مرحلة منفصلة، ثم قياس الزمن الكلي. لا يجوز مقارنة GPU dispatch بزمن CPU أو خلط زمن رفع البيانات من CPU في مسار واحد دون الإبلاغ عنه.

## القياس الصحيح

يستخدم renderer `VkQueryPool` من نوع `VK_QUERY_TYPE_TIMESTAMP`, ويسجل timestamps حول:

```text
naiveBegin / naiveEnd
buildBegin / buildEnd
scanBegin / scanEnd
scatterBegin / scatterEnd
gridCollisionBegin / gridCollisionEnd
```

تحول النتائج إلى نانوثانية باستخدام `timestampPeriod` من `VkPhysicalDeviceProperties`. يجب تكرار كل حالة عدة إطارات، تجاهل warm-up، والإبلاغ عن median وp95 بدل اختيار أفضل إطار.

## حالات الاختبار

ينبغي تشغيل أعداد مثل 1K و10K و100K و1M particles، مع 16 و128 و1024 colliders، وقياس توزيعين: uniform distribution وclustered distribution. حجم Uniform Grid يجب أن يساوي تقريبًا نطاق التفاعل؛ الخلايا الكبيرة تنتج مرشحين كثيرين، والخلايا الصغيرة ترفع كلفة إدارة grid.

## ملاحظة عن القياس الحالي

بيئة التطوير الحالية تستخدم llvmpipe كـVulkan CPU driver، كما أن dispatch integration الكامل للـUniform Grid داخل `VulkanRenderer` لم يكتمل بعد. لذلك لا أضع أرقامًا مصطنعة في التقرير. الحزمة تحتوي على shader وC++ Prefix Scan حقيقيين، وعلى هذا البروتوكول يمكن تشغيل القياس على GPU فعلي بعد ربط VkQueryPool بالمسار.
