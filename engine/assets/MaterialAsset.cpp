#include "MaterialAsset.hpp"
#include <fstream>
#include <sstream>
namespace engine::assets {
static std::string value(const std::string& s,const std::string& key){auto p=s.find("\""+key+"\"");if(p==std::string::npos)return{};p=s.find(':',p);if(p==std::string::npos)return{};auto a=s.find_first_of("\"",p+1);if(a==std::string::npos)return{};auto b=s.find('"',a+1);return b==std::string::npos?std::string{}:s.substr(a+1,b-a-1);}
MaterialAsset MaterialImporter::fromSubstanceManifest(const std::string& path){std::ifstream f(path);std::stringstream ss;ss<<f.rdbuf();auto s=ss.str();MaterialAsset m;m.name=value(s,"name");m.baseColor=value(s,"baseColor");m.normal=value(s,"normal");m.metallic=value(s,"metallic");m.roughness=value(s,"roughness");m.occlusion=value(s,"occlusion");m.emissive=value(s,"emissive");return m;}
bool MaterialImporter::writeSubstanceManifest(const MaterialAsset& m,const std::string& path){std::ofstream f(path);if(!f)return false;f<<"{\n  \"name\": \""<<m.name<<"\",\n  \"baseColor\": \""<<m.baseColor<<"\",\n  \"normal\": \""<<m.normal<<"\",\n  \"metallic\": \""<<m.metallic<<"\",\n  \"roughness\": \""<<m.roughness<<"\",\n  \"occlusion\": \""<<m.occlusion<<"\",\n  \"emissive\": \""<<m.emissive<<"\"\n}\n";return true;}
}
