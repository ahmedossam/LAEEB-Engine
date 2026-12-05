#pragma once
#include <cstdint>
#include <cstddef>
namespace engine::plugins {
struct EnginePluginContext { std::uint32_t apiVersion{1}; void* renderer{}; void* assetManager{}; };
class IEnginePlugin { public: virtual ~IEnginePlugin()=default; virtual const char* name()const=0; virtual bool onLoad(EnginePluginContext&)=0; virtual void onUpdate(float){} virtual void onUnload()=0; };
struct AssetProcessRequest { const char* sourceDirectory; const char* outputDirectory; const char* assetType; };
struct AssetProcessResult { bool success; std::uint32_t filesProcessed; char message[256]; };
class IAssetProcessorPlugin : public IEnginePlugin { public: virtual AssetProcessResult process(const AssetProcessRequest&)=0; };
using CreatePluginFn=IEnginePlugin*(*)(EnginePluginContext*); using DestroyPluginFn=void(*)(IEnginePlugin*);
}
#if defined(_WIN32)
#define ENGINE_PLUGIN_EXPORT extern "C" __declspec(dllexport)
#else
#define ENGINE_PLUGIN_EXPORT extern "C" __attribute__((visibility("default")))
#endif
#define ENGINE_PLUGIN_CREATE(T) ENGINE_PLUGIN_EXPORT engine::plugins::IEnginePlugin* createPlugin(engine::plugins::EnginePluginContext* c){static T p;return p.onLoad(*c)?&p:nullptr;} \
ENGINE_PLUGIN_EXPORT void destroyPlugin(engine::plugins::IEnginePlugin* p){if(p)p->onUnload();}
