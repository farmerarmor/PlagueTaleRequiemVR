#pragma once
#include <cstdint>
namespace BodyFacing197 {
using LogFn=void(*)(const char*,...);
bool Initialize(uintptr_t base,const wchar_t* directory,LogFn);
void Frame();
void Stop();
}
