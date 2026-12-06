#include "Config88.h"
#include <windows.h>
#include <algorithm>
#include <cmath>
#include <cwchar>
#include <cwctype>
#include <string>
namespace Config88 {namespace {
Settings settings;
struct Effect {const wchar_t* name;uint64_t bit;};
// Exact Requiem GOG1.6 viewport switches, independently verified in its debug UI.
constexpr Effect effects[]={
 {L"DisableVolumetricLights",0x10000},{L"DisableVolumetricClouds",0x20000},
 {L"DisableReflectionProbes",0x2000},{L"DisableDepthOfField",0x1000000},
 {L"DisableBloom",0x2000000},{L"DisableChromaticAberration",0x4000000},
 {L"DisableMotionBlur",0x40}};
float number(const wchar_t* section,const wchar_t* key,float fallback,float lo,float hi,const wchar_t* file){wchar_t value[128]{};GetPrivateProfileStringW(section,key,L"",value,128,file);if(!*value)return fallback;wchar_t* end{};float n=wcstof(value,&end);while(end&&iswspace(*end))++end;return end!=value&&end&&!*end&&std::isfinite(n)?std::clamp(n,lo,hi):fallback;}
}
const Settings& Get(){return settings;}
void Load(const wchar_t* directory,LogFn log){
 std::wstring file=std::wstring(directory)+L"\\RequiemVR.ini";settings={};
 settings.dlss=GetPrivateProfileIntW(L"Rendering",L"EnableDLSS",1,file.c_str())!=0;
 settings.headsetResolution=GetPrivateProfileIntW(L"Rendering",L"UseHeadsetResolution",1,file.c_str())!=0;
 settings.autoMenu=GetPrivateProfileIntW(L"UI",L"AutoMenuScreen",1,file.c_str())!=0;
 settings.resolutionScale=number(L"Rendering",L"ResolutionScale",1,.25f,1.5f,file.c_str());
 settings.screenAspect=number(L"UI",L"MenuScreenAspect",16.f/9.f,1.f,3.f,file.c_str());
 for(auto& e:effects){bool off=GetPrivateProfileIntW(L"Effects",e.name,1,file.c_str())!=0;if(off)settings.effectMask|=e.bit;}
 if(log)log("CONFIG EnableDLSS=%d DLSSPreset=game headsetResolution=%d scale=%g autoMenus=%d effectForceOff=%llx menuAspect=%g",settings.dlss,settings.headsetResolution,settings.resolutionScale,settings.autoMenu,settings.effectMask,settings.screenAspect);
}
}
