# Particle Collisions, SSR, and SSAO with Pyro

## Particle Collision Solver

يستخدم `GpuCollisionSolver` storage buffer للجسيمات وstorage buffer آخر للأجسام الصلبة. كل collider يحمل نوعه في `data2.w`: مستوى، كرة، أو صندوق. يعمل `particle_collision.comp` على تصحيح موضع الجسيم عند الاختراق، ثم يعكس المركبة العمودية من السرعة باستخدام restitution ويطبق احتكاكًا تقريبيًا.

الترتيب المقترح داخل frame هو:

```text
particle integration → broad phase → collision dispatch → memory barrier → particle rendering
```

النسخة الحالية تستخدم اختبار كل جسيم مع كل collider، وهي مناسبة للـprototype وعدد قليل من الأجسام. عند زيادة العدد يجب إضافة broad phase على GPU، مثل uniform grid أو hashed grid، بحيث يفحص الجسيم الخلايا القريبة فقط. كما يجب فصل collision response عن integration إذا أردنا عدة substeps أو CCD للجسيمات السريعة.

## SSR مع Pyro والدخان

Screen Space Reflections تعتمد على depth وnormal وcolor buffer المتاح من الكاميرا. لذلك لا تستطيع رؤية انعكاسات خارج الشاشة، ولا تتعامل طبيعيًا مع volume غير opaque. أفضل استخدام لها هو عكس البيئة والأرض الرطبة خلف الدخان، وليس عكس الدخان نفسه كجسم صلب.

المسار المقترح هو:

| المرحلة | الاستخدام |
|---|---|
| Opaque G-buffer | depth وnormal وroughness للأرض والأجسام |
| SSR ray trace | تتبع شعاع في view space مع hierarchical Z |
| Pyro pass | يحسب extinction وemission ويفضل أن يُركب بعد SSR opaque |
| Composite | يخلط SSR مع fog/transmittance ويخفضه عند كثافة الدخان |

يمكن جعل SSR أكثر واقعية قرب Pyro بإضافة roughness-dependent cone stepping، ثم ضرب reflection confidence في `transmittance` الخارج من Ray Marching. عندما يكون الدخان كثيفًا، تقل الرؤية ويجب أن تخفت الانعكاسات بدل ظهور انعكاس واضح فوق volume.

## SSAO مع Pyro

SSAO مناسب للأجسام الصلبة المحيطة بمصدر الدخان، مثل الأرض والجدران والصخور. لا ينبغي تطبيق SSAO الخام على density volume، لأنه يعامل الدخان كسطح ويخلق هالات متسخة. يمكن بدلًا من ذلك استخدام ambient attenuation حجمي منخفض الدقة:

```text
ambientVolume = exp(-density * sigmaAmbient * step)
finalLight = directLight * shadowTerm * ambientVolume + emission
```

ينفذ SSAO عادة بعد depth/normal pass، ثم يُblur مع مراعاة depth edges. بعد ذلك يمر Pyro ويستخدم SSAO كعامل ambient للأجسام الصلبة، بينما يستخدم volume نفسه extinction وin-scattering. هذا يحافظ على فصل shading بين السطوح والحجم.

## الترتيب البصري المقترح

```text
1. Shadow depth pass
2. Opaque depth + normals + material buffers
3. SSAO / bilateral blur
4. Opaque lighting
5. SSR على الأجسام الصلبة
6. Pyro volumetric lighting وRay Marching
7. Composite: emission + in-scattering + reflections المخففة بالـtransmittance
8. TAA / bloom / tone mapping
```

## الأداء

يجب تخفيض SSR وSSAO إلى half resolution، واستخدام temporal accumulation، ورفض العينات خارج الشاشة بسرعة. بالنسبة إلى Pyro، تكون تكلفة Ray Marching غالبًا أكبر من SSAO؛ لذلك يفيد adaptive stepping وearly termination وshadow volume منخفض الدقة أكثر من إضافة samples كثيرة إلى SSR. يفضل قياس كل pass عبر GPU timestamps بدل افتراض أن queue أو effect معين سيحسن الأداء.
