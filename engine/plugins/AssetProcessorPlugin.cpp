#include "PluginAPI.hpp"
#include <filesystem>
#include <fstream>
#include <cstring>
namespace fs=std::filesystem;
namespace engine::plugins {
class AssetProcessorPlugin final: public IAssetProcessorPlugin {
public:
 const char* name()const override{return "SubstanceAssetProcessor";}
 bool onLoad(EnginePluginContext&)override{return true;}
 void onUnload()override{}
 AssetProcessResult process(const AssetProcessRequest& r)override{AssetProcessResult out{};if(!r.sourceDirectory||!r.outputDirectory){std::strncpy(out.message,"invalid request",sizeof(out.message)-1);return out;}try{fs::create_directories(r.outputDirectory);for(const auto& e:fs::recursive_directory_iterator(r.sourceDirectory)){if(!e.is_regular_file())continue;auto ext=e.path().extension().string();if(ext==".png"||ext==".jpg"||ext==".jpeg"||ext==".json"){auto dst=fs::path(r.outputDirectory)/e.path().filename();fs::copy_file(e.path(),dst,fs::copy_options::overwrite_existing);++out.filesProcessed;}}out.success=true;std::strncpy(out.message,"asset set processed",sizeof(out.message)-1);}catch(const std::exception& ex){std::strncpy(out.message,ex.what(),sizeof(out.message)-1);}return out;}
};
}
ENGINE_PLUGIN_CREATE(engine::plugins::AssetProcessorPlugin)
