# Plugins وSubstance Painter وUnified Rendering

## Plugin SDK

يعتمد SDK على `IEnginePlugin` بسيط يملك دورة حياة `onLoad` و`onUpdate` و`onUnload`. `PluginManager` يحمل DLL على Windows أو SO على Linux عبر `LoadLibrary`/`dlopen`، ويحصل على `createPlugin` و`destroyPlugin` symbols. يجب تثبيت ABI version داخل `EnginePluginContext`، وعدم تمرير STL objects عبر حدود DLL في نسخة production. الأفضل أن تكون واجهة plugin C ABI وتستخدم handles opaque.

## Substance Painter workflow

Substance Painter لا يحتاج إلى تكامل runtime مباشر. المسار الصحيح هو تصدير texture set وmanifest إلى مجلد asset:

```text
Material.json
  baseColor.png
  normal.png
  metallic.png
  roughness.png
  ambientOcclusion.png
  emissive.png
```

`MaterialImporter` يقرأ manifest ويحول أسماء الخرائط إلى `MaterialAsset`. في الإنتاج ينبغي إضافة JSON parser حقيقي، والتحقق من color space: base color وemissive عادة sRGB، بينما normal وroughness وmetallic وAO بيانات linear. يمكن لاحقًا إضافة plugin يراقب مجلد التصدير ويستدعي AssetManager async عند تغير الملفات.

## Unified shader architecture

المقصود بـone shader هو material interface موحد، وليس shader واحدًا يفعّل كل ميزات المحرك في كل draw. `unified_pbr.vert/.frag` يستخدم flags للخرائط: base color، normal، metallic/roughness، AO، emissive، وalpha mask. للسرعة، يحول renderer flags إلى specialization variants أو pipeline cache؛ بذلك يتجنب branch غير الضروري في المواد البسيطة.

Pyro والparticles يظلان passes متخصصة لأن volumetric ray marching وcompute simulation لهما resource layouts مختلفة. لكنهما يشتركان مع PBR في camera buffers، material handles، render graph، وdescriptor allocation policy.

## الحالة

تمت إضافة Plugin SDK، PluginManager، MaterialAsset/MaterialImporter، وunified PBR shaders، ونجح البناء وترجمة shaders. ما يزال ربط material descriptor sets والـgraphics pipeline داخل VulkanRenderer خطوة تالية، مثلما أن plugin DLL يحتاج مشروع plugin مستقل واختبار ABI على Windows.
