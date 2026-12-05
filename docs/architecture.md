# بنية محرك Vulkan Engine

## القرار العام

المحرك مبني على طبقات مستقلة. تبقى المحاكاة والبيانات الفيزيائية منفصلة عن Vulkan، بينما يتولى Vulkan تنفيذ العرض وحسابات GPU عبر compute shaders. هذا يسمح بتشغيل المحاكاة على CPU في وضع الاختبار، ثم نقل الأجزاء الثقيلة إلى GPU دون تغيير واجهة النظام.

## الطبقات

| الطبقة | المسؤولية | أمثلة |
|---|---|---|
| Core | دورة الحياة، الزمن، الأحداث، التسجيل | `Engine`, `Time`, `EventBus` |
| Platform | النافذة والإدخال والملفات | GLFW، لوحة المفاتيح، الماوس |
| Renderer | الواجهات الرسومية والموارد والأوامر | Vulkan، وبعدها OpenGL |
| Simulation | التوقيت، الخطوات، الحالات، الحقول | `SimulationWorld`, `Solver` |
| Particles | الجسيمات، emitters، forces، collisions | CPU/GPU particle buffers |
| Volumetrics | الشبكات الحجمية والعرض الحجمي | density, temperature, fuel, velocity |
| Gameplay | الكيانات والمكونات والمنطق | ECS، scripts، systems |
| Tools | المحرر، ImGui، profiling، debug views | inspect simulation fields |

## نظام الجسيمات

يستخدم النظام بنية بيانات **SoA** بدل كائنات منفردة، بحيث تكون المواقع والسرعات والعمر والكثافة في مصفوفات منفصلة. هذا أفضل للتحديث المتوازي ونقل البيانات إلى GPU. يجب أن يدعم النظام emitters متعددة، وقوى مثل الجاذبية والرياح والضوضاء، وحقول تصادم، وطرق عرض billboard وmesh.

الواجهة المقترحة هي `ParticleSystem::simulate(dt)` و`ParticleSystem::emit(command)` و`ParticleSystem::upload(renderer)`. لا يعتمد منطق الجسيمات على Vulkan مباشرة؛ إذ توجد طبقة GPU backend لاحقًا.

## إطار المحاكاة

كل محاكاة تنفذ واجهة موحدة:

```cpp
class ISolver {
public:
    virtual ~ISolver() = default;
    virtual void reset() = 0;
    virtual void step(float dt) = 0;
    virtual void upload() = 0;
};
```

يستخدم `SimulationWorld` زمنًا ثابتًا للمحاكاة، مثل 1/60 ثانية، مع إمكانية تنفيذ عدة substeps عند الحاجة. أما العرض فيستخدم interpolation بين حالتين لتقليل الاهتزاز.

## حلّال Pyro ثلاثي الأبعاد

النسخة الأولى ستكون **Eulerian grid solver** على شبكة منتظمة ثلاثية الأبعاد. تخزن الشبكة حقولًا منفصلة للكثافة، ودرجة الحرارة، والوقود، والسرعة، مع خلايا حدودية ghost cells. دورة الخطوة تكون على الترتيب التالي:

1. حقن الوقود والحرارة والدخان من emitters.
2. نقل velocity وdensity وtemperature وfuel بواسطة semi-Lagrangian advection.
3. إضافة buoyancy اعتمادًا على الحرارة والدخان.
4. تطبيق vorticity confinement اختياريًا لاستعادة التفاصيل البصرية.
5. حل الضغط وإسقاط السرعة لتقليل divergence.
6. تبديد الحقول وتحديث تفاعل الوقود والحرارة.
7. تصدير الحقول إلى image/3D texture للعرض الحجمي.

في مرحلة الإنتاج، تنفذ هذه العمليات في compute shaders منفصلة مع ping-pong 3D images. أما أول نموذج قابل للاختبار فيستخدم CPU reference solver على شبكة صغيرة، مثل `64 x 64 x 64`، للتحقق من صحة الحدود والتحديثات قبل تحسينه على GPU.

## العرض الحجمي

يعرض الدخان والنار بواسطة ray marching داخل صندوق المحاكاة. تستخدم كثافة الدخان للامتصاص، ودرجة الحرارة لربط الحقل بجدول ألوان blackbody أو transfer function. يجب أن يتضمن النظام debug modes لعرض density وtemperature وvelocity slices، لأن هذه الأدوات ضرورية لتشخيص solver.

## خارطة التنفيذ

يبدأ التنفيذ بالبنية والنافذة، ثم renderer minimal، ثم particle API، ثم CPU pyro reference، ثم compute backend، ثم ray marching. لا ينبغي البدء بـ sparse grids أو adaptive grids قبل إثبات صحة الشبكة المنتظمة وقياس عنق الزجاجة؛ يمكن إضافتها لاحقًا كتحسين منفصل.

## مراجع تقنية

[1]: https://developer.nvidia.com/gpugems/gpugems/part-vi-beyond-triangles/chapter-38-fast-fluid-dynamics-simulation-gpu "GPU Gems 1, Chapter 38: Fast Fluid Dynamics Simulation on the GPU"
[2]: https://developer.nvidia.com/gpugems/gpugems3/part-v-physics-simulation/chapter-30-real-time-simulation-and-rendering-3d-fluids "GPU Gems 3, Chapter 30: Real-Time Simulation and Rendering of 3D Fluids"
[3]: https://dl.acm.org/doi/10.1145/311535.311548 "Jos Stam, Stable Fluids"
[4]: https://www.jawset.com/turbulencefd/ "Jawset TurbulenceFD: voxel-based gas simulation overview"
