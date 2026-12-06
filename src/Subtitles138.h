#pragma once
#include <cstdint>
namespace Subtitles138 {
using LogFn=void(*)(const char*,...);
using Setter=void(*)(void*,const float*);
bool Initialize(uintptr_t,const wchar_t*,LogFn);
void Frame(bool projectionActive);
void Poll();
bool Restored();
#ifdef REQUIEM_SUBTITLE_TESTING
void InitializeTesting(uintptr_t,Setter);
void SettingsTesting(float,bool);
#endif
}
