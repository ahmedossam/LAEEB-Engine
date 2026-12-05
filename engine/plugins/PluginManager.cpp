#include "PluginManager.hpp"
#include <stdexcept>
#if defined(_WIN32)
#include <windows.h>
#else
#include <dlfcn.h>
#endif
namespace engine::plugins {
PluginManager::PluginManager(EnginePluginContext c):context_(c){}
PluginManager::~PluginManager(){unloadAll();}
bool PluginManager::load(const std::string& path){
#if defined(_WIN32)
    HMODULE m=LoadLibraryA(path.c_str()); if(!m)return false;
    auto create=reinterpret_cast<CreatePluginFn>(GetProcAddress(m,"createPlugin")); auto destroy=reinterpret_cast<DestroyPluginFn>(GetProcAddress(m,"destroyPlugin"));
#else
    void* m=dlopen(path.c_str(),RTLD_NOW|RTLD_LOCAL); if(!m)return false;
    auto create=reinterpret_cast<CreatePluginFn>(dlsym(m,"createPlugin")); auto destroy=reinterpret_cast<DestroyPluginFn>(dlsym(m,"destroyPlugin"));
#endif
    if(!create||!destroy){
#if defined(_WIN32)
        FreeLibrary(m);
#else
        dlclose(m);
#endif
        return false;
    }
    IEnginePlugin* p=create(&context_); if(!p){
#if defined(_WIN32)
        FreeLibrary(m);
#else
        dlclose(m);
#endif
        return false;
    }
    plugins_.push_back({reinterpret_cast<void*>(m),p,destroy}); return true;
}
void PluginManager::update(float dt){for(auto& p:plugins_)if(p.instance)p.instance->onUpdate(dt);}
void PluginManager::unloadAll(){for(auto it=plugins_.rbegin();it!=plugins_.rend();++it){if(it->instance&&it->destroy)it->destroy(it->instance);
#if defined(_WIN32)
        if(it->module)FreeLibrary(reinterpret_cast<HMODULE>(it->module));
#else
        if(it->module)dlclose(it->module);
#endif
    }plugins_.clear();}
}
