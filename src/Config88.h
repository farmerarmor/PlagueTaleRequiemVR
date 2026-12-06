#pragma once
#include <cstdint>
namespace Config88 {
struct Settings {
 bool dlss=true,headsetResolution=true,autoMenu=true;
 float resolutionScale=1.f,screenAspect=16.f/9.f;
 uint64_t effectMask=0;
};
using LogFn=void(*)(const char*,...);
const Settings& Get();
void Load(const wchar_t* directory,LogFn);
}
