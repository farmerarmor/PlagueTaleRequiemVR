#pragma once
#include <cstdint>
namespace Capture {
using LogFn=void(*)(const char*,...);
bool Initialize(void* renderer,uintptr_t base,const wchar_t* directory,LogFn log);
bool Record(void* renderer,unsigned slot,uint64_t frame,int eye);
void Poll();
void Trial(bool active);void Eye(int eye);
}
